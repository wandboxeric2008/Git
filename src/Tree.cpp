#include"../include/Tree.h"
#include<sstream>

//本匿名命名空间内含本文件专用的常量：FILE_MODE（普通文件的模式"100644"）
namespace{
    const char* const FILE_MODE="100644";
}

//parse：把payload（树对象文本，每行"100644 文件盒编号\t文件名"）解析成“文件名→文件盒编号”的map；格式不完整的行跳过
std::map<std::string,std::string> Tree::parse(const std::string& payload){
    std::map<std::string,std::string> entries;
    std::istringstream lines(payload);
    std::string line;
    while(std::getline(lines,line)){
        std::string::size_type tab=line.find('\t');
        if(tab==std::string::npos){
            continue;
        }
        std::string left=line.substr(0,tab),name=line.substr(tab+1);
        std::string::size_type space=left.find(' ');
        if(space==std::string::npos){
            continue;
        }
        entries[name]=left.substr(space+1);
    }
    return entries;
}

//serialize：把“文件名→文件盒编号”的map按文件名（map天然字典序）序列化成每行"100644 编号\t文件名"的文本并返回
std::string Tree::serialize(const std::map<std::string,std::string>& entries){
    std::ostringstream out;
    for(const auto& entry:entries){
        out<<FILE_MODE<<" "<<entry.second<<"\t"<<entry.first<<"\n";
    }
    return out.str();
}
