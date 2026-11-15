#include <iostream>

#include "../include/Repository.h"
#include "../include/Utils.h"

GitDir Repository::openRemote(const std::string& name) const {
    const std::string MISSING = "Remote directory not found.";
    if (!git_.remotes().contains(name)) {
        Utils::exitWithMessage(MISSING);
    }
    GitDir remote(git_.remotes().get(name));
    if (!remote.initialized()) {
        Utils::exitWithMessage(MISSING);
    }
    remote.load();
    return remote;
}

void Repository::addRemote(const std::string& name, const std::string& path) {
    // Branch names and remote names share one namespace.
    if (git_.remotes().contains(name) || git_.hasBranch(name)) {
        Utils::exitWithMessage("A remote with that name already exists.");
    }
    git_.remotes().set(name, path);
    git_.saveRemotes();
}

void Repository::rmRemote(const std::string& name) {
    if (!git_.remotes().contains(name)) {
        Utils::exitWithMessage("A remote with that name does not exist.");
    }
    git_.remotes().remove(name);
    git_.saveRemotes();
}

void Repository::push(const std::string& name, const std::string& branchName) {
    GitDir remote = openRemote(name);
    const std::string localHead = git_.headCommitId();

    if (remote.hasBranch(branchName)) {
        const std::string remoteHead = remote.branchHead(branchName);
        if (!git_.isAncestor(remoteHead, localHead)) {
            Utils::exitWithMessage(
                "Please pull down remote changes before pushing.");
        }
    }

    // Copy commits, trees and blobs without overwriting remote objects.
    git_.objects().copyTo(remote.objects());
    remote.setBranch(branchName, localHead);
    remote.saveRefs();
}

void Repository::fetch(const std::string& name, const std::string& branchName) {
    GitDir remote = openRemote(name);
    if (!remote.hasBranch(branchName)) {
        Utils::exitWithMessage("That remote does not have that branch.");
    }

    const std::string remoteHead = remote.branchHead(branchName);
    remote.objects().copyTo(git_.objects());

    // Remote tracking branches use a '/' and live in the normal branch map.
    git_.setBranch(name + "/" + branchName, remoteHead);
    git_.saveRefs();
}

void Repository::pull(const std::string& name, const std::string& branchName) {
    // A failed fetch exits before merge is considered, as required.
    fetch(name, branchName);
    merge(name + "/" + branchName);
}
