#include"../include/WorkingTree.h"
#include<dirent.h>
#include<sys/stat.h>
#include<algorithm>
#include<cstdio>
#include"../include/Utils.h"

const char* const WorkingTree::METADATA_DIR=".gitlite";

//本匿名命名空间内含本文件专用的辅助函数：statIsRegular（用stat判断路径是否为普通文件）
namespace{
    //statIsRegular：判断path是否为普通文件；是返回true，否则返回false
    bool statIsRegular(const std::string& path){
        struct stat info;
        return (stat(path.c_str(),&info)==0&&S_ISREG(info.st_mode));
    }
}

//plainFiles：列出当前目录中除"."、".."与.gitlite外的全部普通文件名，按字典序返回；打不开当前目录则返回空列表
std::vector<std::string> WorkingTree::plainFiles(){
    std::vector<std::string> files;
    DIR* dir=opendir(".");
    if(dir==nullptr){
        return files;
    }
    struct dirent* entry;
    while((entry=readdir(dir))!=nullptr){
        std::string name=entry->d_name;
        if(name=="."||name==".."||name==METADATA_DIR){
            continue;
        }
        if(statIsRegular(name)){
            files.push_back(name);
        }
    }
    closedir(dir);
    std::sort(files.begin(),files.end());
    return files;
}

//exists：判断当前目录中路径name是否存在（文件或目录）；存在返回true，否则返回false
bool WorkingTree::exists(const std::string& name){
    return Utils::exists(name);
}

//isFile：判断name是否为普通文件；是返回true，否则返回false
bool WorkingTree::isFile(const std::string& name){
    return statIsRegular(name);
}

//read：返回文件name的完整内容（原始字节）
std::string WorkingTree::read(const std::string& name){
    return Utils::readContentsAsString(name);
}

//write：把contents原样写入（覆盖）文件name，必要时先创建各级父目录
void WorkingTree::write(const std::string& name,const std::string& contents){
    Utils::writeContents(name,contents);
    return;
}

//remove：若name是普通文件则删除之（不是普通文件不做任何事）
void WorkingTree::remove(const std::string& name){
    if(statIsRegular(name)){
        std::remove(name.c_str());
    }
    return;
}
