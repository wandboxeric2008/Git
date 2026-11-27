#include"../include/Repository.h"
#include<algorithm>
#include<ctime>
#include<iostream>
#include<set>
#include"../include/HistoryFormatter.h"
#include"../include/ObjectStore.h"
#include"../include/Tree.h"
#include"../include/Utils.h"
#include"../include/WorkingTree.h"

//Repository：构造函数。定位.gitlite目录并读取保安名单（.gitliteignore）；若仓库已初始化则载入其全部状态
Repository::Repository():git_(getGitliteDir()),ignore_(IgnoreRules::load(".")){
    if(git_.initialized()){
        git_.load();
    }
}

//getGitliteDir：返回仓库元数据目录名".gitlite"
std::string Repository::getGitliteDir(){
    return WorkingTree::METADATA_DIR;
}

//headSnapshot：返回当前头提交的快照（文件名→文件盒编号的map）
std::map<std::string,std::string> Repository::headSnapshot() const{
    return git_.snapshot(git_.headCommitId());
}

//isIgnored：判断filename是否命中保安名单（.gitliteignore）；命中返回true，否则返回false
bool Repository::isIgnored(const std::string& filename) const{
    return ignore_.ignores(filename);
}

//blobContents：返回对象库中编号blobId的文件盒内容；对象不存在则返回空串
std::string Repository::blobContents(const std::string& blobId) const{
    std::string type,payload;
    if(!git_.objects().read(blobId,type,payload)){
        return "";
    }
    return payload;
}

//init：执行gitlite init。仓库已初始化则打印规定错误；否则建立.gitlite目录、内容固定的初始提交与master分支
void Repository::init(){
    if(git_.initialized()){
        Utils::exitWithMessage("A Gitlite version-control system already exists in the current directory.");
    }
    git_.initialize();
    return;
}

//add：执行gitlite add。文件不存在报错；保安名单只拦“未跟踪且未暂存”的文件；把文件内容存成blob并登记为待添加；若内容与当前提交相同则撤销全部登记
void Repository::add(const std::string& filename){
    if(!WorkingTree::isFile(filename)){
        Utils::exitWithMessage("File does not exist.");
    }
    std::map<std::string,std::string> tracked=headSnapshot();
    bool known=(tracked.find(filename)!=tracked.end()),staged=(git_.index().isStaged(filename));
    if(!known&&!staged&&isIgnored(filename)){
        return;
    }
    std::string blob=git_.objects().writeBlob(WorkingTree::read(filename));
    if(known&&(tracked[filename]==blob)){
        git_.index().unstage(filename);
    }
    else{
        git_.index().stage(filename,blob);
    }
    git_.saveIndex();
    return;
}

//commit：执行gitlite commit。消息为空或暂存区为空分别报错；以当前快照为底稿应用暂存区的添加与删除，创建新提交并把当前分支指向它，最后清空暂存区
void Repository::commit(const std::string& message){
    if(message.empty()){
        Utils::exitWithMessage("Please enter a commit message.");
    }
    if(git_.index().empty()){
        Utils::exitWithMessage("No changes added to the commit.");
    }
    std::map<std::string,std::string> snapshot=headSnapshot();
    for(const auto& addition:git_.index().additions()){
        snapshot[addition.first]=addition.second;
    }
    for(const std::string& removal:git_.index().removals()){
        snapshot.erase(removal);
    }
    std::string parent=git_.headCommitId(),id=git_.createCommit(snapshot,{parent},message,(long long)std::time(nullptr));
    git_.setBranch(git_.headBranch(),id);
    git_.index().clear();
    git_.save();
    return;
}

//rm：执行gitlite rm。仅暂存而未跟踪的文件只取消暂存并保留工作文件；被当前提交跟踪的文件登记删除并删除工作文件；两者皆非则打印规定错误
void Repository::rm(const std::string& filename){
    std::map<std::string,std::string> tracked=headSnapshot();
    bool known=(tracked.find(filename)!=tracked.end()),staged=git_.index().isStaged(filename);
    if(staged&&!known){
        git_.index().unstage(filename);
        git_.saveIndex();
        return;
    }
    if(known){
        git_.index().markRemoved(filename);
        git_.saveIndex();
        WorkingTree::remove(filename);
        return;
    }
    Utils::exitWithMessage("No reason to remove the file.");
    return;
}

//log：执行gitlite log。从当前头提交开始沿每张照片的第一个父提交逐个打印日志条目，直到初始提交
void Repository::log() const{
    std::string id=git_.headCommitId();
    while(!id.empty()){
        Commit commit;
        if(!git_.lookupCommit(id,commit)){
            break;
        }
        HistoryFormatter::printEntry(commit);
        if(commit.parents.empty()){
            break;
        }
        id=commit.parents[0];
    }
    return;
}

//globalLog：执行gitlite global-log。收集所有分支与标签可达的提交，去重后按时间降序（同时间按完整编号升序）逐个打印日志条目
void Repository::globalLog() const{
    std::vector<Commit> commits;
    for(const std::string& id:git_.reachableCommits()){
        Commit commit;
        if(git_.lookupCommit(id,commit)){
            commits.push_back(commit);
        }
    }
    std::sort(commits.begin(),commits.end(),[](const Commit& lhs,const Commit& rhs){
        if(lhs.timestamp!=rhs.timestamp){
            return (lhs.timestamp>rhs.timestamp);
        }
        return (lhs.id<rhs.id);
    });
    for(const Commit& commit:commits){
        HistoryFormatter::printEntry(commit);
    }
    return;
}

//listTags：执行gitlite tag。按字典序每行打印“标签名 完整提交编号”；没有标签则不输出
void Repository::listTags() const{
    for(const auto& entry:git_.tags().entries()){
        std::cout<<entry.first<<" "<<entry.second<<"\n";
    }
    return;
}

//tag：执行gitlite tag <name>。给当前头提交创建标签；同名标签已存在则打印规定错误
void Repository::tag(const std::string& name){
    if(git_.hasTag(name)){
        Utils::exitWithMessage("A tag with that name already exists.");
    }
    git_.setTag(name,git_.headCommitId());
    git_.saveTags();
    return;
}

//tag：执行gitlite tag <name> <revision>。解析revision得到提交编号后创建标签；同名标签已存在或revision无法解析分别打印规定错误
void Repository::tag(const std::string& name,const std::string& revision){
    if(git_.hasTag(name)){
        Utils::exitWithMessage("A tag with that name already exists.");
    }
    std::string id=git_.resolveRevision(revision);
    git_.setTag(name,id);
    git_.saveTags();
    return;
}

//status：执行gitlite status。对比当前快照、暂存区与工作目录，按规范打印分支、待添加、待删除、未暂存修改、未跟踪五个区段
void Repository::status() const{
    const std::map<std::string,std::string> tracked=headSnapshot();
    const Index& index=git_.index();
    std::cout<<"=== Branches ===\n";
    for(const auto& entry:git_.refs().entries()){
        std::cout<<(entry.first==git_.headBranch()?"*":"")<<entry.first<<"\n";
    }
    std::cout<<"\n=== Staged Files ===\n";
    for(const auto& addition:index.additions()){
        std::cout<<addition.first<<"\n";
    }
    std::cout<<"\n=== Removed Files ===\n";
    for(const std::string& removal:index.removals()){
        std::cout<<removal<<"\n";
    }
    std::cout<<"\n=== Modifications Not Staged For Commit ===\n";
    std::map<std::string,bool> candidates;
    for(const auto& entry:tracked){
        candidates[entry.first]=true;
    }
    for(const auto& addition:index.additions()){
        candidates[addition.first]=true;
    }
    for(const auto& candidate:candidates){
        const std::string& name=candidate.first;
        if(index.isRemoved(name)){
            continue;
        }
        bool isTracked=(tracked.find(name)!=tracked.end()),isStaged=index.isStaged(name);
        if(!isTracked&&!isStaged){
            continue;
        }
        if(!WorkingTree::isFile(name)){
            std::cout<<name<<" (deleted)\n";
            continue;
        }
        std::string blob=ObjectStore::blobId(WorkingTree::read(name)),reference=isStaged?index.stagedBlob(name):tracked.at(name);
        if(blob!=reference){
            std::cout<<name<<" (modified)\n";
        }
    }
    std::cout<<"\n=== Untracked Files ===\n";
    for(const std::string& name:WorkingTree::plainFiles()){
        if(index.isStaged(name)){
            continue;
        }
        bool isTracked=(tracked.find(name)!=tracked.end());
        if(isTracked&&!index.isRemoved(name)){
            continue;
        }
        if(isIgnored(name)&&!isTracked){
            continue;
        }
        std::cout<<name<<"\n";
    }
    return;
}

//branch：执行gitlite branch <name>。在当前头提交上创建分支（不切换）；与已有分支或远程重名则打印规定错误
void Repository::branch(const std::string& name){
    if(git_.hasBranch(name)||git_.remotes().contains(name)){
        Utils::exitWithMessage("A branch with that name already exists.");
    }
    git_.setBranch(name,git_.headCommitId());
    git_.saveRefs();
    return;
}

//rmBranch：执行gitlite rm-branch <name>。删除分支引用（不删除提交与对象）；分支不存在或为当前分支分别打印规定错误
void Repository::rmBranch(const std::string& name){
    if(!git_.hasBranch(name)){
        Utils::exitWithMessage("A branch with that name does not exist.");
    }
    if(name==git_.headBranch()){
        Utils::exitWithMessage("Cannot remove the current branch.");
    }
    git_.removeBranch(name);
    git_.saveRefs();
    return;
}
