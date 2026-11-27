#include<iostream>
#include"../include/Repository.h"
#include"../include/Utils.h"

//openRemote：按远程名从地址本取出路径并打开对应的.gitlite目录（读入其状态）并返回该GitDir；远程名未登记或路径不是目录时打印规定错误并退出
GitDir Repository::openRemote(const std::string& name) const{
    const std::string MISSING="Remote directory not found.";
    if(!git_.remotes().contains(name)){
        Utils::exitWithMessage(MISSING);
    }
    GitDir remote(git_.remotes().get(name));
    if(!remote.initialized()){
        Utils::exitWithMessage(MISSING);
    }
    remote.load();
    return remote;
}

//addRemote：执行gitlite add-remote。把远程名与路径记入地址本（不检查路径是否存在）；与已有远程或分支重名则打印规定错误
void Repository::addRemote(const std::string& name,const std::string& path){
    if(git_.remotes().contains(name)||git_.hasBranch(name)){
        Utils::exitWithMessage("A remote with that name already exists.");
    }
    git_.remotes().set(name,path);
    git_.saveRemotes();
    return;
}

//rmRemote：执行gitlite rm-remote。从地址本删除远程记录；远程不存在则打印规定错误
void Repository::rmRemote(const std::string& name){
    if(!git_.remotes().contains(name)){
        Utils::exitWithMessage("A remote with that name does not exist.");
    }
    git_.remotes().remove(name);
    git_.saveRemotes();
    return;
}

//push：执行gitlite push。打开远程后：远程分支已存在时要求其头提交是本地头提交的祖先，否则报错；把本地全部对象复制到远程（不覆盖已有），并把远程分支指向本地头提交
void Repository::push(const std::string& name,const std::string& branchName){
    GitDir remote=openRemote(name);
    const std::string localHead=git_.headCommitId();
    if(remote.hasBranch(branchName)){
        const std::string remoteHead=remote.branchHead(branchName);
        if(!git_.isAncestor(remoteHead,localHead)){
            Utils::exitWithMessage("Please pull down remote changes before pushing.");
        }
    }
    git_.objects().copyTo(remote.objects());
    remote.setBranch(branchName,localHead);
    remote.saveRefs();
    return;
}

//fetch：执行gitlite fetch。打开远程后：远程没有该分支则报错；把远程全部对象复制回本地（不覆盖已有），并创建或更新“远程名/分支名”远程跟踪分支
void Repository::fetch(const std::string& name,const std::string& branchName){
    GitDir remote=openRemote(name);
    if(!remote.hasBranch(branchName)){
        Utils::exitWithMessage("That remote does not have that branch.");
    }
    const std::string remoteHead=remote.branchHead(branchName);
    remote.objects().copyTo(git_.objects());
    git_.setBranch(name+"/"+branchName,remoteHead);
    git_.saveRefs();
    return;
}

//pull：执行gitlite pull。先fetch（失败即停），再把“远程名/分支名”远程跟踪分支合并进当前分支
void Repository::pull(const std::string& name,const std::string& branchName){
    fetch(name,branchName);
    merge(name+"/"+branchName);
    return;
}
