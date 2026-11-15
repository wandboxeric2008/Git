#include "../include/Repository.h"

#include "../include/Utils.h"
#include "../include/WorkingTree.h"

void Repository::requireNoUntrackedFiles(
    const std::map<std::string, std::string>& target) const {
    std::map<std::string, std::string> current = headSnapshot();
    for (const auto& entry : target) {
        const std::string& name = entry.first;
        if (!WorkingTree::exists(name)) {
            continue;
        }
        if (current.find(name) != current.end()) {
            continue;   // tracked: overwriting is allowed
        }
        if (git_.index().isStaged(name)) {
            continue;
        }
        if (isIgnored(name)) {
            continue;
        }
        Utils::exitWithMessage(
            "There is an untracked file in the way; delete it, or add and commit it first.");
    }
}

void Repository::applySnapshot(
    const std::map<std::string, std::string>& target) {
    std::map<std::string, std::string> current = headSnapshot();

    for (const auto& entry : target) {
        WorkingTree::write(entry.first, blobContents(entry.second));
    }
    for (const auto& entry : current) {
        if (target.find(entry.first) == target.end()) {
            WorkingTree::remove(entry.first);
        }
    }

    git_.index().clear();
    git_.saveIndex();
}

void Repository::checkoutBranch(const std::string& name) {
    if (!git_.hasBranch(name)) {
        Utils::exitWithMessage("No such branch exists.");
    }
    if (name == git_.headBranch()) {
        Utils::exitWithMessage("No need to checkout the current branch.");
    }

    std::map<std::string, std::string> target = git_.snapshot(git_.branchHead(name));
    requireNoUntrackedFiles(target);
    applySnapshot(target);

    git_.setHeadBranch(name);
    git_.save();
}

void Repository::checkoutFile(const std::string& filename) {
    std::map<std::string, std::string> snapshot = headSnapshot();
    auto it = snapshot.find(filename);
    if (it == snapshot.end()) {
        Utils::exitWithMessage("File does not exist in that commit.");
    }
    WorkingTree::write(filename, blobContents(it->second));
}

void Repository::checkoutFileInCommit(const std::string& revision,
                                       const std::string& filename) {
    std::string id = git_.resolveRevision(revision);
    std::map<std::string, std::string> snapshot = git_.snapshot(id);
    auto it = snapshot.find(filename);
    if (it == snapshot.end()) {
        Utils::exitWithMessage("File does not exist in that commit.");
    }
    WorkingTree::write(filename, blobContents(it->second));
}

void Repository::reset(const std::string& revision) {
    std::string id = git_.resolveRevision(revision);
    std::map<std::string, std::string> target = git_.snapshot(id);

    requireNoUntrackedFiles(target);
    applySnapshot(target);

    git_.setBranch(git_.headBranch(), id);
    git_.saveRefs();
}
