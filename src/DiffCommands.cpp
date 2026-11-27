#include<map>
#include"../include/HistoryFormatter.h"
#include"../include/Repository.h"
#include"../include/WorkingTree.h"

//commitFileSet：把commitId对应提交的快照逐文件展开成Diff::FileSet（每个文件记为存在，内容取自对象库中的文件盒）
Diff::FileSet Repository::commitFileSet(const std::string& commitId) const{
    Diff::FileSet files;
    for(const auto& entry:git_.snapshot(commitId)){
        files[entry.first]={true,blobContents(entry.second)};
    }
    return files;
}

//workingFileSet：按snapshot中的文件名逐份读取工作目录现状，展开成Diff::FileSet；工作文件不存在则记为“不存在”
Diff::FileSet Repository::workingFileSet(const std::map<std::string,std::string>& snapshot) const{
    Diff::FileSet files;
    for(const auto& entry:snapshot){
        const std::string& name=entry.first;
        if(WorkingTree::isFile(name)){
            files[name]={true,WorkingTree::read(name)};
        }
        else{
            files[name]={false,""};
        }
    }
    return files;
}

//diff：执行gitlite diff。比较当前头提交与工作目录并打印差异（忽略暂存区）
void Repository::diff(){
    Diff::FileSet oldFiles=commitFileSet(git_.headCommitId()),newFiles=workingFileSet(git_.snapshot(git_.headCommitId()));
    Diff::print(oldFiles,newFiles);
    return;
}

//diffWithCommit：执行gitlite diff <revision>。解析revision后比较该提交与工作目录并打印差异（忽略暂存区）；revision无法解析则打印规定错误
void Repository::diffWithCommit(const std::string& revision){
    const std::string id=git_.resolveRevision(revision);
    Diff::FileSet oldFiles=commitFileSet(id),newFiles=workingFileSet(git_.snapshot(id));
    Diff::print(oldFiles,newFiles);
    return;
}

//diffBetween：执行gitlite diff <revision1> <revision2>。解析两个revision后比较两个提交并打印差异；任一revision无法解析则打印规定错误
void Repository::diffBetween(const std::string& revision1,const std::string& revision2){
    const std::string first=git_.resolveRevision(revision1),second=git_.resolveRevision(revision2);
    Diff::FileSet oldFiles=commitFileSet(first),newFiles=commitFileSet(second);
    Diff::print(oldFiles,newFiles);
    return;
}

//show：执行gitlite show。打印当前头提交的日志条目及其相对第一父提交的差异
void Repository::show(){
    showCommit(git_.headCommitId());
    return;
}

//show：执行gitlite show <revision>。解析revision后打印该提交的日志条目及其相对第一父提交的差异；revision无法解析则打印规定错误
void Repository::show(const std::string& revision){
    showCommit(git_.resolveRevision(revision));
    return;
}

//showCommit：打印id对应提交的日志条目；若有第一父提交则打印其相对第一父的差异，否则与空快照比较（初始提交因此无diff）
void Repository::showCommit(const std::string& id){
    Commit commit=git_.readCommit(id);
    HistoryFormatter::printEntry(commit);
    Diff::FileSet oldFiles;
    if(!commit.parents.empty()){
        oldFiles=commitFileSet(commit.parents[0]);
    }
    Diff::FileSet newFiles=commitFileSet(id);
    Diff::print(oldFiles,newFiles);
    return;
}
