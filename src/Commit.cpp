#include"../include/Commit.h"
#include<sstream>

//本匿名命名空间内含本文件专用的常量：TREE_PREFIX/PARENT_PREFIX/TIME_PREFIX（提交对象文本中各字段行的前缀）
namespace{
    const char* const TREE_PREFIX="tree ",* const PARENT_PREFIX="parent ",* const TIME_PREFIX="time ";
}

//parse：把data（提交对象的存储文本）解析成Commit：以第一个空行为界，表头按前缀取出清单编号、父提交编号与时间戳，其余部分作为消息，并写入编号id
Commit Commit::parse(const std::string& id,const std::string& data){
    Commit commit;
    commit.id=id;
    std::string::size_type split=data.find("\n\n");
    std::string header;
    if(split==std::string::npos){
        header=data;
    }
    else{
        header=data.substr(0,split);
    }
    if(split!=std::string::npos){
        commit.message=data.substr(split+2);
    }
    std::istringstream lines(header);
    std::string line;
    while(std::getline(lines,line)){
        if(line.compare(0,5,TREE_PREFIX)==0){
            commit.treeId=line.substr(5);
        }
        else if(line.compare(0,7,PARENT_PREFIX)==0){
            commit.parents.push_back(line.substr(7));
        }
        else if(line.compare(0,5,TIME_PREFIX)==0){
            commit.timestamp=std::stoll(line.substr(5));
        }
    }
    return commit;
}

//serialize：把本提交按“tree行/parent行/time行/空行/消息”格式序列化为文本并返回（对该文本算SHA-1即得到提交编号）
std::string Commit::serialize() const{
    std::ostringstream out;
    out<<TREE_PREFIX<<treeId<<"\n";
    for(const std::string& parent:parents){
        out<<PARENT_PREFIX<<parent<<"\n";
    }
    out<<TIME_PREFIX<<timestamp<<"\n\n";
    out<<message;
    return out.str();
}
