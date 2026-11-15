#ifndef GITDIR_H
#define GITDIR_H

#include <map>
#include <string>
#include <vector>

#include "Commit.h"
#include "Index.h"
#include "ObjectStore.h"
#include "RefTable.h"

/**
 * Persistence layer of a single repository, i.e. everything inside one
 * ".gitlite" directory.
 *
 * Layout:
 *   HEAD        current branch name
 *   refs        branch name -> commit id (includes remote tracking branches)
 *   tags        tag name -> commit id
 *   remotes     remote name -> raw repository path given by the user
 *   index       staging area (see Index)
 *   objects/    content-addressed blobs, trees and commits
 */
class GitDir {
public:
    explicit GitDir(const std::string& directory);

    bool initialized() const;
    void initialize();

    /** Read every metadata file; safe to call on a missing directory. */
    void load();

    const std::string& directory() const { return directory_; }
    std::string path(const std::string& name) const;

    ObjectStore& objects() { return objects_; }
    const ObjectStore& objects() const { return objects_; }
    RefTable& refs() { return refs_; }
    const RefTable& refs() const { return refs_; }
    RefTable& tags() { return tags_; }
    const RefTable& tags() const { return tags_; }
    RefTable& remotes() { return remotes_; }
    const RefTable& remotes() const { return remotes_; }
    Index& index() { return index_; }
    const Index& index() const { return index_; }

    const std::string& headBranch() const { return headBranch_; }
    void setHeadBranch(const std::string& branch);

    void save();
    void saveRefs();
    void saveTags();
    void saveRemotes();
    void saveIndex();

    // ---- Commit graph -------------------------------------------------
    std::string headCommitId() const;
    bool hasBranch(const std::string& name) const;
    std::string branchHead(const std::string& name) const;
    void setBranch(const std::string& name, const std::string& commitId);
    void removeBranch(const std::string& name);

    bool hasTag(const std::string& name) const;
    std::string tagTarget(const std::string& name) const;
    void setTag(const std::string& name, const std::string& commitId);

    bool lookupCommit(const std::string& id, Commit& commit) const;
    Commit readCommit(const std::string& id) const;

    /**
     * Resolve a tag name, a full commit id or an unambiguous commit-id
     * prefix.  Prints the documented error and exits when nothing matches.
     */
    std::string resolveRevision(const std::string& revision) const;

    std::map<std::string, std::string> snapshot(const std::string& commitId) const;
    std::string writeSnapshot(const std::map<std::string, std::string>& snapshot);

    std::string createCommit(const std::map<std::string, std::string>& snapshot,
                             const std::vector<std::string>& parents,
                             const std::string& message, long long timestamp);

    /** True when ancestor is reachable from descendant through all parents. */
    bool isAncestor(const std::string& ancestor, const std::string& descendant) const;

    /** Deterministic merge base: BFS from the given commit, first commit
     *  that is also an ancestor of the current commit. */
    std::string mergeBase(const std::string& current, const std::string& given) const;

    /** Every commit id reachable from all local/remote branches and tags. */
    std::vector<std::string> reachableCommits() const;

    /** All stored commit ids (used for prefix resolution). */
    std::vector<std::string> allCommitIds() const;

private:
    std::string directory_;
    std::string headBranch_;
    ObjectStore objects_;
    RefTable refs_;
    RefTable tags_;
    RefTable remotes_;
    Index index_;
};

#endif // GITDIR_H
