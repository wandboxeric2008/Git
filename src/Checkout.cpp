#include"../include/Repository.h"
#include"../include/Utils.h"
#include"../include/WorkingTree.h"

//requireNoUntrackedFiles：检查target要覆盖的路径中是否存在“当前提交未跟踪、未暂存且未被忽略”的工作文件；存在则打印规定错误并退出，不修改任何状态
void Repository::requireNoUntrackedFiles(const std::map<std::string,std::string>& target) const{
    std::map<std::string,std::string> current=headSnapshot();
    for(const auto& entry:target){
        const std::string& name=entry.first;
        if(!WorkingTree::exists(name)){
            continue;
        }
        if(current.find(name)!=current.end()){
            continue;
        }
        if(git_.index().isStaged(name)){
            continue;
        }
        if(isIgnored(name)){
            continue;
        }
        Utils::exitWithMessage("There is an untracked file in the way; delete it, or add and commit it first.");
    }
    return;
}

//applySnapshot：按target清单重写工作目录：写入target中的全部文件，删除当前提交有而target没有的文件，最后清空暂存区
void Repository::applySnapshot(const std::map<std::string,std::string>& target){
    std::map<std::string,std::string> current=headSnapshot();
    for(const auto& entry:target){
        WorkingTree::write(entry.first,blobContents(entry.second));
    }
    for(const auto& entry:current){
        if(target.find(entry.first)==target.end()){
            WorkingTree::remove(entry.first);
        }
    }
    git_.index().clear();
    git_.saveIndex();
    return;
}

//checkoutBranch：执行gitlite checkout <name>。分支不存在或已是当前分支分别报错；清场检查后按目标快照重写工作目录，切换当前分支并保存全部状态
void Repository::checkoutBranch(const std::string& name){
    if(!git_.hasBranch(name)){
        Utils::exitWithMessage("No such branch exists.");
    }
    if(name==git_.headBranch()){
        Utils::exitWithMessage("No need to checkout the current branch.");
    }
    std::map<std::string,std::string> target=git_.snapshot(git_.branchHead(name));
    requireNoUntrackedFiles(target);
    applySnapshot(target);
    git_.setHeadBranch(name);
    git_.save();
    return;
}

//checkoutFile：执行gitlite checkout -- <filename>。用当前提交中的版本覆盖工作文件；该文件不在当前提交中则打印规定错误
void Repository::checkoutFile(const std::string& filename){
    std::map<std::string,std::string> snapshot=headSnapshot();
    auto it=snapshot.find(filename);
    if(it==snapshot.end()){
        Utils::exitWithMessage("File does not exist in that commit.");
    }
    WorkingTree::write(filename,blobContents(it->second));
    return;
}

//checkoutFileInCommit：执行gitlite checkout <revision> -- <filename>。解析revision后，用该提交中的版本覆盖工作文件；revision无法解析或文件不在该提交中分别打印规定错误
void Repository::checkoutFileInCommit(const std::string& revision,const std::string& filename){
    std::string id=git_.resolveRevision(revision);
    std::map<std::string,std::string> snapshot=git_.snapshot(id);
    auto it=snapshot.find(filename);
    if(it==snapshot.end()){
        Utils::exitWithMessage("File does not exist in that commit.");
    }
    WorkingTree::write(filename,blobContents(it->second));
    return;
}

//reset：执行gitlite reset <revision>。解析revision，清场检查后按该提交重写工作目录，把当前分支头移到该提交并清空暂存区；不切换分支
void Repository::reset(const std::string& revision){
    std::string id=git_.resolveRevision(revision);
    std::map<std::string,std::string> target=git_.snapshot(id);
    requireNoUntrackedFiles(target);
    applySnapshot(target);
    git_.setBranch(git_.headBranch(),id);
    git_.saveRefs();
    return;
}
