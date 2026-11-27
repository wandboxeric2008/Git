#include<iostream>
#include<vector>
#include<string>
#include<cctype>
#include"include/SomeObj.h"
#include"include/Repository.h"
#include"include/Utils.h"

//检查当前目录是否已创建Gitlite仓库（存在.gitlite目录），未创建则报错退出
void checkCWD(){
    if(!Utils::isDirectory(Repository::getGitliteDir())){
        Utils::exitWithMessage("Not in an initialized Gitlite directory.");
    }
    return;
}

//检查参数args是否为空（size=0），是则报错退出
void checkNoArgs(const std::vector<std::string>& args){
    if(args.size()==0){
        Utils::exitWithMessage("Please enter a command.");
    }
    return;
}

//检查参数args是否恰为n个（size=n），不是则报错退出
void checkArgsNum(const std::vector<std::string>& args,int n){
    if(args.size()!=n){
        Utils::exitWithMessage("Incorrect operands.");
    }
    return;
}

//判断name是否符合格式[0\~9a\~zA\~Z][0\~9a\~zA\~Z._-]*
bool isSimpleName(const std::string& name){
    if(name.size()==0||(int)name[0]<=-1||!std::isalnum((int)name[0])){
        return false;
    }
    for(int i=1;i+1<=name.size();i++){
        if((int)name[i]<=-1||(!std::isalnum((int)name[i])&&name[i]!='.'&&name[i]!='_'&&name[i]!='-')){
            return false;
        }
    }
    return true;
}

//检查参数name是否符合格式[0\~9a\~zA\~Z][0\~9a\~zA\~Z._-]*，不符合则报错退出
void checkSimpleName(const std::string& name){
    if(!isSimpleName(name)){
        Utils::exitWithMessage("Incorrect operands.");
    }
    return;
}

//检查文件名name是否为根目录下的文件名（非空且不含'/'或'\'），不是则报错退出
void checkWorkFilename(const std::string& name){
    if(name.size()==0||name.find('/')!=std::string::npos||name.find('\\')!=std::string::npos){
        Utils::exitWithMessage("Incorrect operands.");
    }
    return;
}

//收集命令行参数，并根据命令名（第1个参数）调用对应函数完成任务，存在非法操作则报错退出
int main(int argc,char* argv[]){
    std::vector<std::string> args;//命令行参数
    //跳过固定的程序路径名args[0]
    for(int i=1;i<=argc-1;i++){
        args.push_back((std::string)argv[i]);
    }
    checkNoArgs(args);
    SomeObj bloop;
    std::string firstArg=args[0];//命令名（第1个参数）
    if(firstArg=="init"){
        checkArgsNum(args,1);
        bloop.init();
    }
    else if(firstArg=="add-remote"){
        checkCWD();
        checkArgsNum(args,3);
        checkSimpleName(args[1]);
        bloop.addRemote(args[1],args[2]);
    }
    else if(firstArg=="rm-remote"){
        checkCWD();
        checkArgsNum(args,2);
        checkSimpleName(args[1]);
        bloop.rmRemote(args[1]);
    }
    else if(firstArg=="add"){
        checkCWD();
        checkArgsNum(args,2);
        checkWorkFilename(args[1]);
        bloop.add(args[1]);
    }
    else if(firstArg=="commit"){
        checkCWD();
        checkArgsNum(args,2);
        bloop.commit(args[1]);
    }
    else if(firstArg=="rm"){
        checkCWD();
        checkArgsNum(args,2);
        checkWorkFilename(args[1]);
        bloop.rm(args[1]);
    }
    else if(firstArg=="log"){
        checkCWD();
        checkArgsNum(args,1);
        bloop.log();
    }
    else if(firstArg=="global-log"){
        checkCWD();
        checkArgsNum(args,1);
        bloop.globalLog();
    }
    else if(firstArg=="tag"){
        checkCWD();
        if(args.size()==1){
            bloop.listTags();
        }
        else if(args.size()==2){
            checkSimpleName(args[1]);
            bloop.tag(args[1]);
        }
        else if(args.size()==3){
            checkSimpleName(args[1]);
            bloop.tag(args[1],args[2]);
        }
        else{
            Utils::exitWithMessage("Incorrect operands.");
        }
    }
    else if(firstArg=="status"){
        checkCWD();
        checkArgsNum(args,1);
        bloop.status();
    }
    else if(firstArg=="checkout"){
        checkCWD();
        if(args.size()==2){
            bloop.checkoutBranch(args[1]);
        }
        else if(args.size()==3){
            if(args[1]!="--"){
                Utils::exitWithMessage("Incorrect operands.");
            }
            checkWorkFilename(args[2]);
            bloop.checkoutFile(args[2]);
        }
        else if(args.size()==4){
            if(args[2]!="--"){
                Utils::exitWithMessage("Incorrect operands.");
            }
            checkWorkFilename(args[3]);
            bloop.checkoutFileInCommit(args[1],args[3]);
        }
        else{
            Utils::exitWithMessage("Incorrect operands.");
        }
    }
    else if(firstArg=="branch"){
        checkCWD();
        checkArgsNum(args,2);
        checkSimpleName(args[1]);
        bloop.branch(args[1]);
    }
    else if(firstArg=="rm-branch"){
        checkCWD();
        checkArgsNum(args,2);
        checkSimpleName(args[1]);
        bloop.rmBranch(args[1]);
    }
    else if(firstArg=="reset"){
        checkCWD();
        checkArgsNum(args,2);
        bloop.reset(args[1]);
    }
    else if(firstArg=="merge"){
        checkCWD();
        checkArgsNum(args,2);
        bloop.merge(args[1]);
    }
    else if(firstArg=="push"){
        checkCWD();
        checkArgsNum(args,3);
        checkSimpleName(args[1]);
        checkSimpleName(args[2]);
        bloop.push(args[1],args[2]);
    }
    else if(firstArg=="fetch"){
        checkCWD();
        checkArgsNum(args,3);
        checkSimpleName(args[1]);
        checkSimpleName(args[2]);
        bloop.fetch(args[1],args[2]);
    }
    else if(firstArg=="pull"){
        checkCWD();
        checkArgsNum(args,3);
        checkSimpleName(args[1]);
        checkSimpleName(args[2]);
        bloop.pull(args[1],args[2]);
    }
    else if(firstArg=="diff"){
        checkCWD();
        if(args.size()==1){
            bloop.diff();
        }
        else if(args.size()==2){
            bloop.diffWithCommit(args[1]);
        }
        else if(args.size()==3){
            bloop.diffBetween(args[1],args[2]);
        }
        else{
            Utils::exitWithMessage("Incorrect operands.");
        }
    }
    else if(firstArg=="show"){
        checkCWD();
        if(args.size()==1){
            bloop.show();
        }
        else if(args.size()==2){
            bloop.show(args[1]);
        }
        else{
            Utils::exitWithMessage("Incorrect operands.");
        }
    }
    else{
        std::cout<<"No command with that name exists."<<"\n";
    }
    return 0;
}