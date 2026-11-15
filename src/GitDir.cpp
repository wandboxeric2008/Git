#include "../include/GitDir.h"

#include <algorithm>
#include <queue>
#include <set>

#include "../include/Tree.h"
#include "../include/Utils.h"

namespace {

const char* const HEAD_FILE = "HEAD";
const char* const REFS_FILE = "refs";
const char* const TAGS_FILE = "tags";
const char* const REMOTES_FILE = "remotes";
const char* const INDEX_FILE = "index";
const char* const OBJECTS_DIR = "objects";
const char* const HEAD_PREFIX = "ref: refs/heads/";
const char* const INITIAL_MESSAGE = "initial commit";

bool isHexDigit(char ch) {
    return (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f');
}

std::string readFirstLine(const std::string& path) {
    if (!Utils::isFile(path)) {
        return "";
    }
    std::string text = Utils::readContentsAsString(path);
    std::string::size_type newline = text.find('\n');
    if (newline != std::string::npos) {
        text = text.substr(0, newline);
    }
    if (!text.empty() && text.back() == '\r') {
        text.pop_back();
    }
    return text;
}

} // namespace

GitDir::GitDir(const std::string& directory)
    : directory_(directory),
      objects_(Utils::join(directory, OBJECTS_DIR)),
      refs_(Utils::join(directory, REFS_FILE)),
      tags_(Utils::join(directory, TAGS_FILE)),
      remotes_(Utils::join(directory, REMOTES_FILE)),
      index_(Utils::join(directory, INDEX_FILE)) {}

std::string GitDir::path(const std::string& name) const {
    return Utils::join(directory_, name);
}

bool GitDir::initialized() const {
    return Utils::isDirectory(directory_);
}

void GitDir::initialize() {
    Utils::createDirectories(directory_);
    Utils::createDirectories(objects_.directory());

    std::string initial = createCommit({}, {}, INITIAL_MESSAGE, 0);
    refs_.set("master", initial);
    headBranch_ = "master";
    save();
}

void GitDir::load() {
    refs_.load();
    tags_.load();
    remotes_.load();
    index_.load();

    std::string head = readFirstLine(path(HEAD_FILE));
    if (head.compare(0, std::string(HEAD_PREFIX).size(), HEAD_PREFIX) == 0) {
        head = head.substr(std::string(HEAD_PREFIX).size());
    }
    headBranch_ = head;
}

void GitDir::setHeadBranch(const std::string& branch) {
    headBranch_ = branch;
}

void GitDir::save() {
    saveRefs();
    saveTags();
    saveRemotes();
    saveIndex();
    Utils::writeContents(path(HEAD_FILE), HEAD_PREFIX + headBranch_ + "\n");
}

void GitDir::saveRefs() { refs_.save(); }
void GitDir::saveTags() { tags_.save(); }
void GitDir::saveRemotes() { remotes_.save(); }
void GitDir::saveIndex() { index_.save(); }

std::string GitDir::headCommitId() const {
    return refs_.get(headBranch_);
}

bool GitDir::hasBranch(const std::string& name) const {
    return refs_.contains(name);
}

std::string GitDir::branchHead(const std::string& name) const {
    return refs_.get(name);
}

void GitDir::setBranch(const std::string& name, const std::string& commitId) {
    refs_.set(name, commitId);
}

void GitDir::removeBranch(const std::string& name) {
    refs_.remove(name);
}

bool GitDir::hasTag(const std::string& name) const {
    return tags_.contains(name);
}

std::string GitDir::tagTarget(const std::string& name) const {
    return tags_.get(name);
}

void GitDir::setTag(const std::string& name, const std::string& commitId) {
    tags_.set(name, commitId);
}

bool GitDir::lookupCommit(const std::string& id, Commit& commit) const {
    std::string type;
    std::string payload;
    if (!objects_.read(id, type, payload) || type != "commit") {
        return false;
    }
    commit = Commit::parse(id, payload);
    return true;
}

Commit GitDir::readCommit(const std::string& id) const {
    Commit commit;
    if (!lookupCommit(id, commit)) {
        Utils::exitWithMessage("No commit with that id exists.");
    }
    return commit;
}

std::vector<std::string> GitDir::allCommitIds() const {
    std::vector<std::string> result;
    for (const std::string& id : objects_.ids()) {
        std::string type;
        std::string payload;
        if (objects_.read(id, type, payload) && type == "commit") {
            result.push_back(id);
        }
    }
    std::sort(result.begin(), result.end());
    return result;
}

std::string GitDir::resolveRevision(const std::string& revision) const {
    // 1. An exact tag name always wins, even if it looks like a hex prefix.
    if (tags_.contains(revision)) {
        return tags_.get(revision);
    }
    if (revision.empty()) {
        Utils::exitWithMessage("No commit with that id exists.");
    }

    // 2. A complete object id must name a commit.
    if (revision.size() == static_cast<std::size_t>(Utils::UID_LENGTH)) {
        bool allHex = true;
        for (char ch : revision) {
            if (!isHexDigit(ch)) {
                allHex = false;
                break;
            }
        }
        if (allHex && objects_.contains(revision)) {
            std::string type;
            std::string payload;
            if (objects_.read(revision, type, payload) && type == "commit") {
                return revision;
            }
        }
        Utils::exitWithMessage("No commit with that id exists.");
    }

    // 3. Otherwise pick the lexicographically smallest matching commit id.
    std::string best;
    for (const std::string& id : allCommitIds()) {
        if (id.compare(0, revision.size(), revision) == 0) {
            if (best.empty() || id < best) {
                best = id;
            }
        }
    }
    if (best.empty()) {
        Utils::exitWithMessage("No commit with that id exists.");
    }
    return best;
}

std::map<std::string, std::string> GitDir::snapshot(
    const std::string& commitId) const {
    Commit commit = readCommit(commitId);
    std::string type;
    std::string payload;
    if (!objects_.read(commit.treeId, type, payload) || type != "tree") {
        return {};
    }
    return Tree::parse(payload);
}

std::string GitDir::writeSnapshot(
    const std::map<std::string, std::string>& snapshot) {
    return objects_.writeTree(Tree::serialize(snapshot));
}

std::string GitDir::createCommit(
    const std::map<std::string, std::string>& snapshot,
    const std::vector<std::string>& parents, const std::string& message,
    long long timestamp) {
    Commit commit;
    commit.treeId = writeSnapshot(snapshot);
    commit.parents = parents;
    commit.timestamp = timestamp;
    commit.message = message;
    std::string id = objects_.writeCommit(commit.serialize());
    commit.id = id;
    return id;
}

bool GitDir::isAncestor(const std::string& ancestor,
                        const std::string& descendant) const {
    std::set<std::string> visited;
    std::vector<std::string> stack{descendant};
    while (!stack.empty()) {
        std::string current = stack.back();
        stack.pop_back();
        if (current == ancestor) {
            return true;
        }
        if (!visited.insert(current).second) {
            continue;
        }
        Commit commit;
        if (!lookupCommit(current, commit)) {
            continue;
        }
        for (const std::string& parent : commit.parents) {
            stack.push_back(parent);
        }
    }
    return false;
}

std::string GitDir::mergeBase(const std::string& current,
                              const std::string& given) const {
    // All ancestors of the current head, including itself.
    std::set<std::string> currentAncestors;
    std::vector<std::string> stack{current};
    while (!stack.empty()) {
        std::string id = stack.back();
        stack.pop_back();
        if (!currentAncestors.insert(id).second) {
            continue;
        }
        Commit commit;
        if (lookupCommit(id, commit)) {
            for (const std::string& parent : commit.parents) {
                stack.push_back(parent);
            }
        }
    }

    // Breadth-first search from the given head; parents are enqueued in
    // their stored order, which makes the result deterministic.
    std::queue<std::string> queue;
    std::set<std::string> seen;
    queue.push(given);
    seen.insert(given);
    while (!queue.empty()) {
        std::string id = queue.front();
        queue.pop();
        if (currentAncestors.find(id) != currentAncestors.end()) {
            return id;
        }
        Commit commit;
        if (!lookupCommit(id, commit)) {
            continue;
        }
        for (const std::string& parent : commit.parents) {
            if (seen.insert(parent).second) {
                queue.push(parent);
            }
        }
    }
    return "";
}

std::vector<std::string> GitDir::reachableCommits() const {
    std::vector<std::string> roots;
    for (const auto& entry : refs_.entries()) {
        roots.push_back(entry.second);
    }
    for (const auto& entry : tags_.entries()) {
        roots.push_back(entry.second);
    }

    std::set<std::string> visited;
    std::vector<std::string> stack(roots.begin(), roots.end());
    while (!stack.empty()) {
        std::string id = stack.back();
        stack.pop_back();
        if (!visited.insert(id).second) {
            continue;
        }
        Commit commit;
        if (!lookupCommit(id, commit)) {
            continue;
        }
        for (const std::string& parent : commit.parents) {
            stack.push_back(parent);
        }
    }
    return std::vector<std::string>(visited.begin(), visited.end());
}
