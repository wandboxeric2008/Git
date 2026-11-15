#include <ctime>
#include <set>

#include "../include/Repository.h"
#include "../include/Utils.h"
#include "../include/WorkingTree.h"

namespace {

/** Add a final newline when the content is non-empty and lacks one. */
std::string terminateLine(const std::string& text) {
    if (!text.empty() && text.back() != '\n') {
        return text + "\n";
    }
    return text;
}

bool sameVersion(const std::string* lhs, const std::string* rhs) {
    if ((lhs == nullptr) != (rhs == nullptr)) {
        return false;
    }
    return lhs == nullptr || *lhs == *rhs;
}

bool wasModified(const std::string* current, const std::string* base) {
    return !sameVersion(current, base);
}

} // namespace

void Repository::merge(const std::string& branchName) {
    if (!git_.index().empty()) {
        Utils::exitWithMessage("You have uncommitted changes.");
    }
    if (!git_.hasBranch(branchName)) {
        Utils::exitWithMessage("A branch with that name does not exist.");
    }

    const std::string currentName = git_.headBranch();
    if (branchName == currentName) {
        Utils::exitWithMessage("Cannot merge a branch with itself.");
    }

    const std::string currentId = git_.headCommitId();
    const std::string givenId = git_.branchHead(branchName);
    const std::map<std::string, std::string> current = git_.snapshot(currentId);
    const std::map<std::string, std::string> given = git_.snapshot(givenId);
    const std::string baseId = git_.mergeBase(currentId, givenId);
    const std::map<std::string, std::string> base = git_.snapshot(baseId);

    if (baseId == givenId) {
        Utils::exitWithMessage(
            "Given branch is an ancestor of the current branch.");
    }

    if (baseId == currentId) {
        // Fast-forward: the current branch simply moves to the given head.
        requireNoUntrackedFiles(given);
        applySnapshot(given);
        git_.setBranch(currentName, givenId);
        git_.saveRefs();
        Utils::message("Current branch fast-forwarded.");
        return;
    }

    std::set<std::string> names;
    for (const auto& entry : base) {
        names.insert(entry.first);
    }
    for (const auto& entry : current) {
        names.insert(entry.first);
    }
    for (const auto& entry : given) {
        names.insert(entry.first);
    }

    std::map<std::string, std::string> result;
    std::map<std::string, std::string> conflictTexts;
    std::set<std::string> conflicts;

    for (const std::string& name : names) {
        auto baseIt = base.find(name);
        auto currentIt = current.find(name);
        auto givenIt = given.find(name);
        const std::string* baseBlob = baseIt == base.end() ? nullptr : &baseIt->second;
        const std::string* currentBlob =
            currentIt == current.end() ? nullptr : &currentIt->second;
        const std::string* givenBlob =
            givenIt == given.end() ? nullptr : &givenIt->second;

        bool changedCurrent = wasModified(currentBlob, baseBlob);
        bool changedGiven = wasModified(givenBlob, baseBlob);

        if (changedCurrent && changedGiven) {
            if (sameVersion(currentBlob, givenBlob)) {
                // Rule 3: identical changes on both sides.
                if (currentBlob != nullptr) {
                    result[name] = *currentBlob;
                }
            } else {
                // Rule 8: both sides changed differently -> conflict.
                std::string text = "<<<<<<< HEAD\n";
                text += terminateLine(currentBlob ? blobContents(*currentBlob) : "");
                text += "=======\n";
                text += terminateLine(givenBlob ? blobContents(*givenBlob) : "");
                text += ">>>>>>>\n";
                // Defer writing the blob until the untracked-file check has
                // passed, so a failing merge leaves the repository untouched.
                conflictTexts[name] = text;
                result[name] = std::string();
                conflicts.insert(name);
            }
        } else if (changedGiven) {
            // Rule 1/5/6: only the given branch changed this path.
            if (givenBlob != nullptr) {
                result[name] = *givenBlob;
            }
        } else {
            // Rule 2/3/4/7: keep the current version (which may be absent).
            if (currentBlob != nullptr) {
                result[name] = *currentBlob;
            }
        }
    }

    // Only paths whose merged version differs from the current commit are
    // touched in the working directory.
    std::vector<std::string> writes;
    std::vector<std::string> deletes;
    for (const auto& entry : result) {
        auto currentIt = current.find(entry.first);
        if (currentIt == current.end() || currentIt->second != entry.second) {
            writes.push_back(entry.first);
        }
    }
    for (const auto& entry : current) {
        if (result.find(entry.first) == result.end()) {
            deletes.push_back(entry.first);
        }
    }

    for (const std::string& name : writes) {
        if (!WorkingTree::exists(name)) {
            continue;
        }
        if (current.find(name) != current.end()) {
            continue;
        }
        if (git_.index().isStaged(name) || isIgnored(name)) {
            continue;
        }
        Utils::exitWithMessage(
            "There is an untracked file in the way; delete it, or add and commit it first.");
    }

    // The untracked-file check succeeded: materialize conflict blobs now.
    for (const auto& entry : conflictTexts) {
        result[entry.first] = git_.objects().writeBlob(entry.second);
    }

    // Recompute the write set with the real blob ids.
    writes.clear();
    deletes.clear();
    for (const auto& entry : result) {
        auto currentIt = current.find(entry.first);
        if (currentIt == current.end() || currentIt->second != entry.second) {
            writes.push_back(entry.first);
        }
    }
    for (const auto& entry : current) {
        if (result.find(entry.first) == result.end()) {
            deletes.push_back(entry.first);
        }
    }

    for (const std::string& name : writes) {
        WorkingTree::write(name, blobContents(result[name]));
    }
    for (const std::string& name : deletes) {
        WorkingTree::remove(name);
    }

    std::string message = "Merged " + branchName + " into " + currentName + ".";
    std::string mergeId = git_.createCommit(
        result, {currentId, givenId}, message,
        static_cast<long long>(std::time(nullptr)));
    git_.setBranch(currentName, mergeId);
    git_.index().clear();
    git_.save();

    if (!conflicts.empty()) {
        Utils::message("Encountered a merge conflict.");
    }
}
