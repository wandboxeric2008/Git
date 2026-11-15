#include <map>

#include "../include/HistoryFormatter.h"
#include "../include/Repository.h"
#include "../include/WorkingTree.h"

Diff::FileSet Repository::commitFileSet(const std::string& commitId) const {
    Diff::FileSet files;
    for (const auto& entry : git_.snapshot(commitId)) {
        files[entry.first] = {true, blobContents(entry.second)};
    }
    return files;
}

Diff::FileSet Repository::workingFileSet(
    const std::map<std::string, std::string>& snapshot) const {
    Diff::FileSet files;
    for (const auto& entry : snapshot) {
        const std::string& name = entry.first;
        if (WorkingTree::isFile(name)) {
            files[name] = {true, WorkingTree::read(name)};
        } else {
            files[name] = {false, ""};
        }
    }
    return files;
}

void Repository::diff() {
    Diff::FileSet oldFiles = commitFileSet(git_.headCommitId());
    Diff::FileSet newFiles = workingFileSet(git_.snapshot(git_.headCommitId()));
    Diff::print(oldFiles, newFiles);
}

void Repository::diffWithCommit(const std::string& revision) {
    const std::string id = git_.resolveRevision(revision);
    Diff::FileSet oldFiles = commitFileSet(id);
    Diff::FileSet newFiles = workingFileSet(git_.snapshot(id));
    Diff::print(oldFiles, newFiles);
}

void Repository::diffBetween(const std::string& revision1,
                             const std::string& revision2) {
    const std::string first = git_.resolveRevision(revision1);
    const std::string second = git_.resolveRevision(revision2);

    Diff::FileSet oldFiles = commitFileSet(first);
    Diff::FileSet newFiles = commitFileSet(second);
    Diff::print(oldFiles, newFiles);
}

void Repository::show() {
    showCommit(git_.headCommitId());
}

void Repository::show(const std::string& revision) {
    showCommit(git_.resolveRevision(revision));
}

void Repository::showCommit(const std::string& id) {
    Commit commit = git_.readCommit(id);
    HistoryFormatter::printEntry(commit);

    Diff::FileSet oldFiles;
    if (!commit.parents.empty()) {
        oldFiles = commitFileSet(commit.parents[0]);
    }
    Diff::FileSet newFiles = commitFileSet(id);
    Diff::print(oldFiles, newFiles);
}
