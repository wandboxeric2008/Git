#ifndef REPOSITORY_H
#define REPOSITORY_H

#include<map>
#include<string>
#include<vector>
#include"Diff.h"
#include"GitDir.h"
#include"IgnoreRules.h"

class Repository{
    public:
        Repository();
        static std::string getGitliteDir();
        void init();
        void add(const std::string& filename);
        void commit(const std::string& message);
        void rm(const std::string& filename);
        void log() const;
        void globalLog() const;
        void listTags() const;
        void tag(const std::string& name);
        void tag(const std::string& name,const std::string& revision);
        void status() const;
        void branch(const std::string& name);
        void rmBranch(const std::string& name);
        void checkoutBranch(const std::string& name);
        void checkoutFile(const std::string& filename);
        void checkoutFileInCommit(const std::string& revision,const std::string& filename);
        void reset(const std::string& revision);
        void merge(const std::string& branchName);
        void addRemote(const std::string& name,const std::string& path);
        void rmRemote(const std::string& name);
        void push(const std::string& name,const std::string& branchName);
        void fetch(const std::string& name,const std::string& branchName);
        void pull(const std::string& name,const std::string& branchName);
        void diff();
        void diffWithCommit(const std::string& revision);
        void diffBetween(const std::string& revision1,const std::string& revision2);
        void show();
        void show(const std::string& revision);
    private:
        GitDir git_;
        IgnoreRules ignore_;
        std::map<std::string,std::string> headSnapshot() const;
        bool isIgnored(const std::string& filename) const;
        std::string blobContents(const std::string& blobId) const;
        void requireNoUntrackedFiles(const std::map<std::string,std::string>& target) const;
        void applySnapshot(const std::map<std::string,std::string>& target);
        Diff::FileSet commitFileSet(const std::string& commitId) const;
        Diff::FileSet workingFileSet(const std::map<std::string,std::string>& snapshot) const;
        void showCommit(const std::string& commitId);
        GitDir openRemote(const std::string& name) const;
};

#endif
