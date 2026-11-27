#ifndef GITDIR_H
#define GITDIR_H

#include<map>
#include<string>
#include<vector>
#include"Commit.h"
#include"Index.h"
#include"ObjectStore.h"
#include"RefTable.h"

class GitDir{
    public:
        explicit GitDir(const std::string& directory);
        bool initialized() const;
        void initialize();
        void load();

        //directory：返回本.gitlite目录路径的只读引用
        const std::string& directory() const{
            return directory_;
        }

        std::string path(const std::string& name) const;

        //objects：返回对象库（保险柜区）的引用，可修改
        ObjectStore& objects(){
            return objects_;
        }

        //objects：返回对象库（保险柜区）的只读引用
        const ObjectStore& objects() const{
            return objects_;
        }

        //refs：返回书签（分支）登记本的引用，可修改
        RefTable& refs(){
            return refs_;
        }

        //refs：返回书签（分支）登记本的只读引用
        const RefTable& refs() const{
            return refs_;
        }

        //tags：返回贴纸（标签）登记本的引用，可修改
        RefTable& tags(){
            return tags_;
        }

        //tags：返回贴纸（标签）登记本的只读引用
        const RefTable& tags() const{
            return tags_;
        }

        //remotes：返回远程仓库登记本的引用，可修改
        RefTable& remotes(){
            return remotes_;
        }

        //remotes：返回远程仓库登记本的只读引用
        const RefTable& remotes() const{
            return remotes_;
        }

        //index：返回暂存区（快递箱）的引用，可修改
        Index& index(){
            return index_;
        }

        //index：返回暂存区（快递箱）的只读引用
        const Index& index() const{
            return index_;
        }

        //headBranch：返回当前书签名（当前分支名）的只读引用
        const std::string& headBranch() const{
            return headBranch_;
        }

        void setHeadBranch(const std::string& branch);
        void save();
        void saveRefs();
        void saveTags();
        void saveRemotes();
        void saveIndex();
        std::string headCommitId() const;
        bool hasBranch(const std::string& name) const;
        std::string branchHead(const std::string& name) const;
        void setBranch(const std::string& name,const std::string& commitId);
        void removeBranch(const std::string& name);
        bool hasTag(const std::string& name) const;
        std::string tagTarget(const std::string& name) const;
        void setTag(const std::string& name,const std::string& commitId);
        bool lookupCommit(const std::string& id,Commit& commit) const;
        Commit readCommit(const std::string& id) const;
        std::string resolveRevision(const std::string& revision) const;
        std::map<std::string,std::string> snapshot(const std::string& commitId) const;
        std::string writeSnapshot(const std::map<std::string,std::string>& snapshot);
        std::string createCommit(const std::map<std::string,std::string>& snapshot,const std::vector<std::string>& parents,const std::string& message,long long timestamp);
        bool isAncestor(const std::string& ancestor,const std::string& descendant) const;
        std::string mergeBase(const std::string& current,const std::string& given) const;
        std::vector<std::string> reachableCommits() const;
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

#endif
