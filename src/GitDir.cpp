#include"../include/GitDir.h"
#include<algorithm>
#include<queue>
#include<set>
#include"../include/Tree.h"
#include"../include/Utils.h"

//本匿名命名空间内含本文件专用的常量与辅助函数：HEAD/refs/tags/remotes/index/objects 等文件名与固定前缀常量、isHexDigit（判断十六进制数字）、readFirstLine（读取文件第一行）
namespace{
    const char* const HEAD_FILE="HEAD",* const REFS_FILE="refs",* const TAGS_FILE="tags",* const REMOTES_FILE="remotes",* const INDEX_FILE="index",* const OBJECTS_DIR="objects",* const HEAD_PREFIX="ref: refs/heads/",* const INITIAL_MESSAGE="initial commit";
    //isHexDigit：判断ch是否为十六进制数字（0-9或a-f）；是返回true，否则返回false
    bool isHexDigit(char ch){
        return ((ch>='0'&&ch<='9')||(ch>='a'&&ch<='f'));
    }
    //readFirstLine：读取path对应文件的第一行（去掉行尾'\r'）；文件不存在返回空串
    std::string readFirstLine(const std::string& path){
        if(!Utils::isFile(path)){
            return "";
        }
        std::string text=Utils::readContentsAsString(path);
        std::string::size_type newline=text.find('\n');
        if(newline!=std::string::npos){
            text=text.substr(0,newline);
        }
        if(!text.empty()&&text.back()=='\r'){
            text.pop_back();
        }
        return text;
    }
}

//GitDir：构造函数。记录.gitlite目录路径，并初始化对象库、三本登记本与暂存区各自对应的磁盘路径
GitDir::GitDir(const std::string& directory):directory_(directory),objects_(Utils::join(directory,OBJECTS_DIR)),refs_(Utils::join(directory,REFS_FILE)),tags_(Utils::join(directory,TAGS_FILE)),remotes_(Utils::join(directory,REMOTES_FILE)),index_(Utils::join(directory,INDEX_FILE)){
}

//path：返回.gitlite目录内名为name的文件（或子路径）的完整路径
std::string GitDir::path(const std::string& name) const{
    return Utils::join(directory_,name);
}

//initialized：判断.gitlite目录是否存在（仓库是否已初始化）；存在返回true，否则返回false
bool GitDir::initialized() const{
    return Utils::isDirectory(directory_);
}

//initialize：建立.gitlite目录与对象库目录，创建内容固定的初始提交，把master分支与当前分支都设为master，并把全部状态保存到磁盘
void GitDir::initialize(){
    Utils::createDirectories(directory_);
    Utils::createDirectories(objects_.directory());
    std::string initial=createCommit({},{},INITIAL_MESSAGE,0);
    refs_.set("master",initial);
    headBranch_="master";
    save();
    return;
}

//load：读取三本登记本、暂存区与HEAD便签，恢复当前分支名（去掉"ref: refs/heads/"前缀）
void GitDir::load(){
    refs_.load();
    tags_.load();
    remotes_.load();
    index_.load();
    std::string head=readFirstLine(path(HEAD_FILE));
    if(head.compare(0,std::string(HEAD_PREFIX).size(),HEAD_PREFIX)==0){
        head=head.substr(std::string(HEAD_PREFIX).size());
    }
    headBranch_=head;
    return;
}

//setHeadBranch：把当前分支设为branch（只改内存，落盘由save完成）
void GitDir::setHeadBranch(const std::string& branch){
    headBranch_=branch;
    return;
}

//save：依次保存三本登记本与暂存区，并把当前分支名按"ref: refs/heads/<分支>\n"写入HEAD文件
void GitDir::save(){
    saveRefs();
    saveTags();
    saveRemotes();
    saveIndex();
    Utils::writeContents(path(HEAD_FILE),HEAD_PREFIX+headBranch_+"\n");
    return;
}

//saveRefs：把书签（分支）登记本写入磁盘
void GitDir::saveRefs(){
    refs_.save();
    return;
}

//saveTags：把贴纸（标签）登记本写入磁盘
void GitDir::saveTags(){
    tags_.save();
    return;
}

//saveRemotes：把远程仓库登记本写入磁盘
void GitDir::saveRemotes(){
    remotes_.save();
    return;
}

//saveIndex：把暂存区（快递箱清单）写入磁盘
void GitDir::saveIndex(){
    index_.save();
    return;
}

//headCommitId：返回当前分支指向的提交编号
std::string GitDir::headCommitId() const{
    return refs_.get(headBranch_);
}

//hasBranch：判断书签（分支）登记本中是否存在名为name的分支；存在返回true，否则返回false
bool GitDir::hasBranch(const std::string& name) const{
    return refs_.contains(name);
}

//branchHead：返回分支name指向的提交编号；分支不存在返回空串
std::string GitDir::branchHead(const std::string& name) const{
    return refs_.get(name);
}

//setBranch：把分支name指向提交commitId
void GitDir::setBranch(const std::string& name,const std::string& commitId){
    refs_.set(name,commitId);
    return;
}

//removeBranch：从书签（分支）登记本删除分支name（不删除任何提交或对象）
void GitDir::removeBranch(const std::string& name){
    refs_.remove(name);
    return;
}

//hasTag：判断贴纸（标签）登记本中是否存在名为name的标签；存在返回true，否则返回false
bool GitDir::hasTag(const std::string& name) const{
    return tags_.contains(name);
}

//tagTarget：返回标签name指向的提交编号；标签不存在返回空串
std::string GitDir::tagTarget(const std::string& name) const{
    return tags_.get(name);
}

//setTag：把标签name指向提交commitId
void GitDir::setTag(const std::string& name,const std::string& commitId){
    tags_.set(name,commitId);
    return;
}

//lookupCommit：从对象库读取编号id的对象，确认是提交对象后解析到commit；成功返回true，对象缺失或类型不对返回false
bool GitDir::lookupCommit(const std::string& id,Commit& commit) const{
    std::string type,payload;
    if(!objects_.read(id,type,payload)||type!="commit"){
        return false;
    }
    commit=Commit::parse(id,payload);
    return true;
}

//readCommit：读取编号id的提交并返回；读取失败打印规定错误并退出
Commit GitDir::readCommit(const std::string& id) const{
    Commit commit;
    if(!lookupCommit(id,commit)){
        Utils::exitWithMessage("No commit with that id exists.");
    }
    return commit;
}

//allCommitIds：返回对象库中全部提交对象的编号（按字典序），供按前缀解析提交编号使用
std::vector<std::string> GitDir::allCommitIds() const{
    std::vector<std::string> result;
    for(const std::string& id:objects_.ids()){
        std::string type,payload;
        if(objects_.read(id,type,payload)&&type=="commit"){
            result.push_back(id);
        }
    }
    std::sort(result.begin(),result.end());
    return result;
}

//resolveRevision：把revision解析为提交编号：空串报错；与某标签重名按标签解析；40位十六进制完整编号直接使用；否则按前缀匹配取字典序最小的编号；找不到打印规定错误并退出
std::string GitDir::resolveRevision(const std::string& revision) const{
    if(revision.empty()){
        Utils::exitWithMessage("No commit with that id exists.");
    }
    if(tags_.contains(revision)){
        return tags_.get(revision);
    }
    if(revision.size()==Utils::UID_LENGTH){
        bool allHex=true;
        for(char ch:revision){
            if(!isHexDigit(ch)){
                allHex=false;
                break;
            }
        }
        if(allHex&&objects_.contains(revision)){
            std::string type,payload;
            if(objects_.read(revision,type,payload)&&type=="commit"){
                return revision;
            }
        }
        Utils::exitWithMessage("No commit with that id exists.");
    }
    std::string best;
    for(const std::string& id:allCommitIds()){
        if(id.compare(0,revision.size(),revision)==0){
            if(best.empty()||id<best){
                best=id;
            }
        }
    }
    if(best.empty()){
        Utils::exitWithMessage("No commit with that id exists.");
    }
    return best;
}

//snapshot：返回commitId对应提交的快照（文件名→文件盒编号的map）；清单对象缺失返回空map
std::map<std::string,std::string> GitDir::snapshot(const std::string& commitId) const{
    Commit commit=readCommit(commitId);
    std::string type,payload;
    if(!objects_.read(commit.treeId,type,payload)||type!="tree"){
        return {};
    }
    return Tree::parse(payload);
}

//writeSnapshot：把快照（文件名→文件盒编号的map）序列化为树对象写入对象库并返回其编号
std::string GitDir::writeSnapshot(const std::map<std::string,std::string>& snapshot){
    return objects_.writeTree(Tree::serialize(snapshot));
}

//createCommit：以快照、父提交列表、消息与时间戳创建提交对象（先写清单再写提交）并返回新提交编号
std::string GitDir::createCommit(const std::map<std::string,std::string>& snapshot,const std::vector<std::string>& parents,const std::string& message,long long timestamp){
    Commit commit;
    commit.treeId=writeSnapshot(snapshot);
    commit.parents=parents;
    commit.timestamp=timestamp;
    commit.message=message;
    std::string id=objects_.writeCommit(commit.serialize());
    commit.id=id;
    return id;
}

//isAncestor：沿全部父引用回溯，判断ancestor是否为descendant的祖先（含相等）；是返回true，否则返回false
bool GitDir::isAncestor(const std::string& ancestor,const std::string& descendant) const{
    std::set<std::string> visited;
    std::vector<std::string> stack={descendant};
    while(!stack.empty()){
        std::string current=stack.back();
        stack.pop_back();
        if(!visited.insert(current).second){
            continue;
        }
        if(current==ancestor){
            return true;
        }
        Commit commit;
        if(!lookupCommit(current,commit)){
            continue;
        }
        for(const std::string& parent:commit.parents){
            stack.push_back(parent);
        }
    }
    return false;
}

//mergeBase：返回current与given两个提交的最近公共祖先编号：先收集current的全部祖先，再对given做广度优先搜索，返回第一个也属于current祖先的提交；找不到返回空串
std::string GitDir::mergeBase(const std::string& current,const std::string& given) const{
    std::set<std::string> currentAncestors;
    std::vector<std::string> stack={current};
    while(!stack.empty()){
        std::string id=stack.back();
        stack.pop_back();
        if(!currentAncestors.insert(id).second){
            continue;
        }
        Commit commit;
        if(lookupCommit(id,commit)){
            for(const std::string& parent:commit.parents){
                stack.push_back(parent);
            }
        }
    }
    std::queue<std::string> queue;
    std::set<std::string> seen;
    queue.push(given);
    seen.insert(given);
    while(!queue.empty()){
        std::string id=queue.front();
        queue.pop();
        if(currentAncestors.find(id)!=currentAncestors.end()){
            return id;
        }
        Commit commit;
        if(!lookupCommit(id,commit)){
            continue;
        }
        for(const std::string& parent:commit.parents){
            if(seen.insert(parent).second){
                queue.push(parent);
            }
        }
    }
    return "";
}

//reachableCommits：从所有分支与标签出发沿全部父引用遍历，返回所有可达提交的编号（去重）
std::vector<std::string> GitDir::reachableCommits() const{
    std::vector<std::string> roots;
    for(const auto& entry:refs_.entries()){
        roots.push_back(entry.second);
    }
    for(const auto& entry:tags_.entries()){
        roots.push_back(entry.second);
    }
    std::set<std::string> visited;
    std::vector<std::string> stack(roots.begin(),roots.end());
    while(!stack.empty()){
        std::string id=stack.back();
        stack.pop_back();
        if(!visited.insert(id).second){
            continue;
        }
        Commit commit;
        if(!lookupCommit(id,commit)){
            continue;
        }
        for(const std::string& parent:commit.parents){
            stack.push_back(parent);
        }
    }
    return std::vector<std::string>(visited.begin(),visited.end());
}
