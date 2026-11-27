#include<ctime>
#include<set>
#include"../include/Repository.h"
#include"../include/Utils.h"
#include"../include/WorkingTree.h"

//本匿名命名空间内含本文件专用的三个辅助函数：terminateLine（给缺少换行的文本补'\n'）、sameVersion（判断两个版本是否相同）、wasModified（判断某版本相对基准是否被改动）
namespace{
    //terminateLine：若text非空且不以'\n'结尾，返回text+'\n'；否则原样返回text（用于拼接合并冲突内容）
    std::string terminateLine(const std::string& text){
        if(text.size()>=1&&text[text.size()-1]!='\n'){
            return (text+"\n");
        }
        return text;
    }

    //sameVersion：判断两个版本（用指针表示，nullptr代表该侧没有此文件）是否完全相同；相同返回true，否则返回false
    bool sameVersion(const std::string* lhs,const std::string* rhs){
        return (lhs==nullptr&&rhs==nullptr||lhs!=nullptr&&rhs!=nullptr&&*lhs==*rhs);
    }

    //wasModified：判断current相对base是否被改动（新增、删除、内容变化都算改动）；被改动返回true，否则返回false
    bool wasModified(const std::string* current,const std::string* base){
        return (!sameVersion(current,base));
    }
}

//merge：执行gitlite merge <branchName>。依次检查暂存区为空、分支存在、非自身合并后，求两个分支头提交的最近公共祖先；祖先情况打印提示；快进情况前移当前分支并检出给定快照；普通合并按三方对比逐文件得到结果（冲突写冲突标记），创建双亲合并提交并清空暂存区，冲突时打印提示
void Repository::merge(const std::string& branchName){
    if(!git_.index().empty()){
        Utils::exitWithMessage("You have uncommitted changes.");
    }
    if(!git_.hasBranch(branchName)){
        Utils::exitWithMessage("A branch with that name does not exist.");
    }
    const std::string currentName=git_.headBranch();
    if(branchName==currentName){
        Utils::exitWithMessage("Cannot merge a branch with itself.");
    }
    const std::string currentId=git_.headCommitId(),givenId=git_.branchHead(branchName);
    const std::map<std::string,std::string> current=git_.snapshot(currentId),given=git_.snapshot(givenId);
    const std::string baseId=git_.mergeBase(currentId,givenId);
    const std::map<std::string,std::string> base=git_.snapshot(baseId);
    if(baseId==givenId){
        Utils::exitWithMessage("Given branch is an ancestor of the current branch.");
    }
    if(baseId==currentId){
        requireNoUntrackedFiles(given);
        applySnapshot(given);
        git_.setBranch(currentName,givenId);
        git_.saveRefs();
        Utils::message("Current branch fast-forwarded.");
        return;
    }
    std::set<std::string> names;
    for(const auto& entry:base){
        names.insert(entry.first);
    }
    for(const auto& entry:current){
        names.insert(entry.first);
    }
    for(const auto& entry:given){
        names.insert(entry.first);
    }
    std::map<std::string,std::string> result,conflictTexts;
    std::set<std::string> conflicts;
    for(const std::string& name:names){
        auto baseIt=base.find(name),currentIt=current.find(name),givenIt=given.find(name);
        const std::string* baseBlob=baseIt==base.end()?nullptr:&baseIt->second,*currentBlob=currentIt==current.end()?nullptr:&currentIt->second,*givenBlob=givenIt==given.end()?nullptr:&givenIt->second;
        bool changedCurrent=wasModified(currentBlob,baseBlob),changedGiven=wasModified(givenBlob,baseBlob);
        if(changedCurrent&&changedGiven){
            if(sameVersion(currentBlob,givenBlob)){
                if(currentBlob!=nullptr){
                    result[name]=*currentBlob;
                }
            }
            else{
                std::string text="<<<<<<< HEAD\n";
                text+=terminateLine(currentBlob?blobContents(*currentBlob):"");
                text+="=======\n";
                text+=terminateLine(givenBlob?blobContents(*givenBlob):"");
                text+=">>>>>>>\n";
                conflictTexts[name]=text;
                result[name]=std::string();
                conflicts.insert(name);
            }
        }
        else if(changedGiven){
            if(givenBlob!=nullptr){
                result[name]=*givenBlob;
            }
        }
        else{
            if(currentBlob!=nullptr){
                result[name]=*currentBlob;
            }
        }
    }
    std::vector<std::string> writes,deletes;
    for(const auto& entry:result){
        auto currentIt=current.find(entry.first);
        if(currentIt==current.end()||currentIt->second!=entry.second){
            writes.push_back(entry.first);
        }
    }
    for(const auto& entry:current){
        if(result.find(entry.first)==result.end()){
            deletes.push_back(entry.first);
        }
    }
    for(const std::string& name:writes){
        if(!WorkingTree::exists(name)){
            continue;
        }
        if(current.find(name)!=current.end()){
            continue;
        }
        if(git_.index().isStaged(name)||isIgnored(name)){
            continue;
        }
        Utils::exitWithMessage("There is an untracked file in the way; delete it, or add and commit it first.");
    }
    for(const auto& entry:conflictTexts){
        result[entry.first]=git_.objects().writeBlob(entry.second);
    }
    writes.clear();
    deletes.clear();
    for(const auto& entry:result){
        auto currentIt=current.find(entry.first);
        if(currentIt==current.end()||currentIt->second!=entry.second){
            writes.push_back(entry.first);
        }
    }
    for(const auto& entry:current){
        if(result.find(entry.first)==result.end()){
            deletes.push_back(entry.first);
        }
    }
    for(const std::string& name:writes){
        WorkingTree::write(name,blobContents(result[name]));
    }
    for(const std::string& name:deletes){
        WorkingTree::remove(name);
    }
    std::string message="Merged "+branchName+" into "+currentName+".",mergeId=git_.createCommit(result,{currentId,givenId},message,(long long)std::time(nullptr));
    git_.setBranch(currentName,mergeId);
    git_.index().clear();
    git_.save();
    if(!conflicts.empty()){
        Utils::message("Encountered a merge conflict.");
    }
    return;
}
