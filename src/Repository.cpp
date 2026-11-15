#include "../include/Repository.h"

#include <algorithm>
#include <ctime>
#include <iostream>
#include <set>

#include "../include/HistoryFormatter.h"
#include "../include/ObjectStore.h"
#include "../include/Tree.h"
#include "../include/Utils.h"
#include "../include/WorkingTree.h"

Repository::Repository()
    : git_(getGitliteDir()), ignore_(IgnoreRules::load(".")) {
    if (git_.initialized()) {
        git_.load();
    }
}

std::string Repository::getGitliteDir() {
    return WorkingTree::METADATA_DIR;
}

std::map<std::string, std::string> Repository::headSnapshot() const {
    return git_.snapshot(git_.headCommitId());
}

bool Repository::isIgnored(const std::string& filename) const {
    return ignore_.ignores(filename);
}

std::string Repository::blobContents(const std::string& blobId) const {
    std::string type;
    std::string payload;
    if (!git_.objects().read(blobId, type, payload)) {
        return "";
    }
    return payload;
}

// ---------------------------------------------------------------------------
// Subtask 1: init, add, commit, rm
// ---------------------------------------------------------------------------

void Repository::init() {
    if (git_.initialized()) {
        Utils::exitWithMessage(
            "A Gitlite version-control system already exists in the current directory.");
    }
    git_.initialize();
}

void Repository::add(const std::string& filename) {
    if (!WorkingTree::isFile(filename)) {
        Utils::exitWithMessage("File does not exist.");
    }

    std::map<std::string, std::string> tracked = headSnapshot();
    bool known = tracked.find(filename) != tracked.end();
    bool staged = git_.index().isStaged(filename);

    // Ignored files are silently skipped unless a commit already tracks them
    // or they are already staged.
    if (!known && !staged && isIgnored(filename)) {
        return;
    }

    std::string blob = git_.objects().writeBlob(WorkingTree::read(filename));
    if (known && tracked[filename] == blob) {
        // Restoring the committed version cancels any pending change.
        git_.index().unstage(filename);
    } else {
        git_.index().stage(filename, blob);
    }
    git_.saveIndex();
}

void Repository::commit(const std::string& message) {
    if (message.empty()) {
        Utils::exitWithMessage("Please enter a commit message.");
    }
    if (git_.index().empty()) {
        Utils::exitWithMessage("No changes added to the commit.");
    }

    std::map<std::string, std::string> snapshot = headSnapshot();
    for (const auto& addition : git_.index().additions()) {
        snapshot[addition.first] = addition.second;
    }
    for (const std::string& removal : git_.index().removals()) {
        snapshot.erase(removal);
    }

    std::string parent = git_.headCommitId();
    std::string id = git_.createCommit(
        snapshot, {parent}, message, static_cast<long long>(std::time(nullptr)));

    git_.setBranch(git_.headBranch(), id);
    git_.index().clear();
    git_.save();
}

void Repository::rm(const std::string& filename) {
    std::map<std::string, std::string> tracked = headSnapshot();
    bool known = tracked.find(filename) != tracked.end();
    bool staged = git_.index().isStaged(filename);

    if (staged && !known) {
        // A staged-but-untracked file is simply unstaged; the file stays.
        git_.index().unstage(filename);
        git_.saveIndex();
        return;
    }
    if (known) {
        git_.index().markRemoved(filename);
        git_.saveIndex();
        WorkingTree::remove(filename);
        return;
    }
    Utils::exitWithMessage("No reason to remove the file.");
}

// ---------------------------------------------------------------------------
// Subtask 2: log, global-log, tag
// ---------------------------------------------------------------------------

void Repository::log() const {
    std::string id = git_.headCommitId();
    while (!id.empty()) {
        Commit commit;
        if (!git_.lookupCommit(id, commit)) {
            break;
        }
        HistoryFormatter::printEntry(commit);
        if (commit.parents.empty()) {
            break;
        }
        id = commit.parents[0];
    }
}

void Repository::globalLog() const {
    std::vector<Commit> commits;
    for (const std::string& id : git_.reachableCommits()) {
        Commit commit;
        if (git_.lookupCommit(id, commit)) {
            commits.push_back(commit);
        }
    }

    std::sort(commits.begin(), commits.end(),
              [](const Commit& lhs, const Commit& rhs) {
                  if (lhs.timestamp != rhs.timestamp) {
                      return lhs.timestamp > rhs.timestamp;
                  }
                  return lhs.id < rhs.id;
              });

    for (const Commit& commit : commits) {
        HistoryFormatter::printEntry(commit);
    }
}

void Repository::listTags() const {
    for (const auto& entry : git_.tags().entries()) {
        std::cout << entry.first << " " << entry.second << "\n";
    }
}

void Repository::tag(const std::string& name) {
    if (git_.hasTag(name)) {
        Utils::exitWithMessage("A tag with that name already exists.");
    }
    git_.setTag(name, git_.headCommitId());
    git_.saveTags();
}

void Repository::tag(const std::string& name, const std::string& revision) {
    if (git_.hasTag(name)) {
        Utils::exitWithMessage("A tag with that name already exists.");
    }
    std::string id = git_.resolveRevision(revision);
    git_.setTag(name, id);
    git_.saveTags();
}

// ---------------------------------------------------------------------------
// Subtask 3: status, branch, rm-branch
// ---------------------------------------------------------------------------

void Repository::status() const {
    const std::map<std::string, std::string> tracked = headSnapshot();
    const Index& index = git_.index();

    // Branches, sorted by name (the '*' marker does not affect ordering).
    std::cout << "=== Branches ===\n";
    for (const auto& entry : git_.refs().entries()) {
        std::cout << (entry.first == git_.headBranch() ? "*" : "") << entry.first
                  << "\n";
    }

    std::cout << "\n=== Staged Files ===\n";
    for (const auto& addition : index.additions()) {
        std::cout << addition.first << "\n";
    }

    std::cout << "\n=== Removed Files ===\n";
    for (const std::string& removal : index.removals()) {
        std::cout << removal << "\n";
    }

    // Modified/deleted in the working tree but not staged.
    std::cout << "\n=== Modifications Not Staged For Commit ===\n";
    std::map<std::string, bool> candidates;
    for (const auto& entry : tracked) {
        candidates[entry.first] = true;
    }
    for (const auto& addition : index.additions()) {
        candidates[addition.first] = true;
    }
    for (const auto& candidate : candidates) {
        const std::string& name = candidate.first;
        if (index.isRemoved(name)) {
            continue;   // a staged removal is shown in its own section
        }
        bool isTracked = tracked.find(name) != tracked.end();
        bool isStaged = index.isStaged(name);
        if (!isTracked && !isStaged) {
            continue;
        }
        if (!WorkingTree::isFile(name)) {
            std::cout << name << " (deleted)\n";
            continue;
        }
        std::string blob = ObjectStore::blobId(WorkingTree::read(name));
        std::string reference = isStaged ? index.stagedBlob(name) : tracked.at(name);
        if (blob != reference) {
            std::cout << name << " (modified)\n";
        }
    }

    std::cout << "\n=== Untracked Files ===\n";
    for (const std::string& name : WorkingTree::plainFiles()) {
        if (index.isStaged(name)) {
            continue;
        }
        bool isTracked = tracked.find(name) != tracked.end();
        if (isTracked && !index.isRemoved(name)) {
            continue;
        }
        // A path that the current commit still tracks is always shown, even
        // when its name matches an ignore rule (staged-removal case).
        if (isIgnored(name) && !isTracked) {
            continue;
        }
        std::cout << name << "\n";
    }
}

void Repository::branch(const std::string& name) {
    // Branches and remotes share the top-level namespace.
    if (git_.hasBranch(name) || git_.remotes().contains(name)) {
        Utils::exitWithMessage("A branch with that name already exists.");
    }
    git_.setBranch(name, git_.headCommitId());
    git_.saveRefs();
}

void Repository::rmBranch(const std::string& name) {
    if (!git_.hasBranch(name)) {
        Utils::exitWithMessage("A branch with that name does not exist.");
    }
    if (name == git_.headBranch()) {
        Utils::exitWithMessage("Cannot remove the current branch.");
    }
    git_.removeBranch(name);
    git_.saveRefs();
}
