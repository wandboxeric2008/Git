#include"../include/SomeObj.h"
#include"../include/Repository.h"

//init：执行gitlite init（在当前目录建立仓库），直接转交Repository::init
void SomeObj::init(){
    Repository().init();
    return;
}

//add：执行gitlite add <filename>（把工作文件加入暂存区），直接转交Repository::add
void SomeObj::add(const std::string& filename){
    Repository().add(filename);
    return;
}

//commit：执行gitlite commit <message>（把暂存区保存为新提交），直接转交Repository::commit
void SomeObj::commit(const std::string& message){
    Repository().commit(message);
    return;
}

//rm：执行gitlite rm <filename>（取消暂存或标记删除），直接转交Repository::rm
void SomeObj::rm(const std::string& filename){
    Repository().rm(filename);
    return;
}

//log：执行gitlite log（打印当前分支第一父链的提交日志），直接转交Repository::log
void SomeObj::log(){
    Repository().log();
    return;
}

//globalLog：执行gitlite global-log（打印全部可达提交的日志），直接转交Repository::globalLog
void SomeObj::globalLog(){
    Repository().globalLog();
    return;
}

//listTags：执行gitlite tag（列出所有标签），直接转交Repository::listTags
void SomeObj::listTags(){
    Repository().listTags();
    return;
}

//tag：执行gitlite tag <name>（给当前头提交创建标签），直接转交Repository::tag
void SomeObj::tag(const std::string& name){
    Repository().tag(name);
    return;
}

//tag：执行gitlite tag <name> <revision>（给指定提交创建标签），直接转交Repository::tag
void SomeObj::tag(const std::string& name,const std::string& revision){
    Repository().tag(name,revision);
    return;
}

//status：执行gitlite status（显示分支与工作区状态），直接转交Repository::status
void SomeObj::status(){
    Repository().status();
    return;
}

//branch：执行gitlite branch <name>（创建分支，不切换），直接转交Repository::branch
void SomeObj::branch(const std::string& name){
    Repository().branch(name);
    return;
}

//rmBranch：执行gitlite rm-branch <name>（删除分支引用），直接转交Repository::rmBranch
void SomeObj::rmBranch(const std::string& name){
    Repository().rmBranch(name);
    return;
}

//checkoutBranch：执行gitlite checkout <name>（切换到指定分支），直接转交Repository::checkoutBranch
void SomeObj::checkoutBranch(const std::string& name){
    Repository().checkoutBranch(name);
    return;
}

//checkoutFile：执行gitlite checkout -- <filename>（用当前提交覆盖工作文件），直接转交Repository::checkoutFile
void SomeObj::checkoutFile(const std::string& filename){
    Repository().checkoutFile(filename);
    return;
}

//checkoutFileInCommit：执行gitlite checkout <revision> -- <filename>（用指定提交覆盖工作文件），直接转交Repository::checkoutFileInCommit
void SomeObj::checkoutFileInCommit(const std::string& revision,const std::string& filename){
    Repository().checkoutFileInCommit(revision,filename);
    return;
}

//reset：执行gitlite reset <revision>（把当前分支头移到指定提交并检出其快照），直接转交Repository::reset
void SomeObj::reset(const std::string& revision){
    Repository().reset(revision);
    return;
}

//merge：执行gitlite merge <name>（把指定分支合并进当前分支），直接转交Repository::merge
void SomeObj::merge(const std::string& name){
    Repository().merge(name);
    return;
}

//addRemote：执行gitlite add-remote <name> <path>（登记一个远程仓库），直接转交Repository::addRemote
void SomeObj::addRemote(const std::string& name,const std::string& path){
    Repository().addRemote(name,path);
    return;
}

//rmRemote：执行gitlite rm-remote <name>（删除远程登记），直接转交Repository::rmRemote
void SomeObj::rmRemote(const std::string& name){
    Repository().rmRemote(name);
    return;
}

//push：执行gitlite push <name> <branch>（把当前分支推送到远程分支），直接转交Repository::push
void SomeObj::push(const std::string& name,const std::string& branch){
    Repository().push(name,branch);
    return;
}

//fetch：执行gitlite fetch <name> <branch>（从远程分支抓取对象到本地），直接转交Repository::fetch
void SomeObj::fetch(const std::string& name,const std::string& branch){
    Repository().fetch(name,branch);
    return;
}

//pull：执行gitlite pull <name> <branch>（fetch后合并远程跟踪分支），直接转交Repository::pull
void SomeObj::pull(const std::string& name,const std::string& branch){
    Repository().pull(name,branch);
    return;
}

//diff：执行gitlite diff（比较当前提交与工作目录），直接转交Repository::diff
void SomeObj::diff(){
    Repository().diff();
    return;
}

//diffWithCommit：执行gitlite diff <revision>（比较指定提交与工作目录），直接转交Repository::diffWithCommit
void SomeObj::diffWithCommit(const std::string& revision){
    Repository().diffWithCommit(revision);
    return;
}

//diffBetween：执行gitlite diff <revision1> <revision2>（比较两个提交），直接转交Repository::diffBetween
void SomeObj::diffBetween(const std::string& revision1,const std::string& revision2){
    Repository().diffBetween(revision1,revision2);
    return;
}

//show：执行gitlite show（显示当前提交的日志与差异），直接转交Repository::show
void SomeObj::show(){
    Repository().show();
    return;
}

//show：执行gitlite show <revision>（显示指定提交的日志与差异），直接转交Repository::show
void SomeObj::show(const std::string& revision){
    Repository().show(revision);
    return;
}
