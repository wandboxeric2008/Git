#ifndef REPOSITORY_H
#define REPOSITORY_H

#include <map>
#include <string>
#include <vector>

#include "Diff.h"
#include "GitDir.h"
#include "IgnoreRules.h"

/**
 * A Gitlite repository seen from the working directory.
 *
 * GitDir owns the persisted state; Repository implements the command
 * semantics (staging, history, branches, merging, remotes, diffs) on top of
 * it.  All public methods correspond one-to-one to a Gitlite command and
 * print the messages required by the specification.
 */
class Repository {
public:
    Repository();

    /** Metadata directory name; main.cpp uses this to detect a repository. */
    static std::string getGitliteDir();

    // ---- Subtask 1 ----------------------------------------------------
    void init();
    void add(const std::string& filename);
    void commit(const std::string& message);
    void rm(const std::string& filename);

    // ---- Subtask 2 ----------------------------------------------------
    void log() const;
    void globalLog() const;
    void listTags() const;
    void tag(const std::string& name);
    void tag(const std::string& name, const std::string& revision);

    // ---- Subtask 3 ----------------------------------------------------
    void status() const;
    void branch(const std::string& name);
    void rmBranch(const std::string& name);

    // ---- Subtask 4 ----------------------------------------------------
    void checkoutBranch(const std::string& name);
    void checkoutFile(const std::string& filename);
    void checkoutFileInCommit(const std::string& revision,
                              const std::string& filename);
    void reset(const std::string& revision);

    // ---- Subtask 5 ----------------------------------------------------
    void merge(const std::string& branchName);

    // ---- Bonus: remotes ----------------------------------------------
    void addRemote(const std::string& name, const std::string& path);
    void rmRemote(const std::string& name);
    void push(const std::string& name, const std::string& branchName);
    void fetch(const std::string& name, const std::string& branchName);
    void pull(const std::string& name, const std::string& branchName);

    // ---- Bonus: diff / show ------------------------------------------
    void diff();
    void diffWithCommit(const std::string& revision);
    void diffBetween(const std::string& revision1, const std::string& revision2);
    void show();
    void show(const std::string& revision);

private:
    GitDir git_;
    IgnoreRules ignore_;

    // Working-tree and index helpers.
    std::map<std::string, std::string> headSnapshot() const;
    bool isIgnored(const std::string& filename) const;
    std::string blobContents(const std::string& blobId) const;

    /** Refuse to overwrite a work file that no commit or staged addition
     *  knows about (ignored files are allowed to be overwritten). */
    void requireNoUntrackedFiles(
        const std::map<std::string, std::string>& target) const;

    /** Check out a whole snapshot: write every target file and delete the
     *  files tracked by the current commit but absent from the target. */
    void applySnapshot(const std::map<std::string, std::string>& target);

    Diff::FileSet commitFileSet(const std::string& commitId) const;
    Diff::FileSet workingFileSet(
        const std::map<std::string, std::string>& snapshot) const;

    /** Shared implementation of both show forms: never resolves the id. */
    void showCommit(const std::string& commitId);

    // Remote helpers.
    GitDir openRemote(const std::string& name) const;
};

#endif // REPOSITORY_H
