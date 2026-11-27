#include"../include/RefTable.h"
#include<sstream>
#include"../include/Utils.h"

//RefTable：构造函数。记录登记本文件路径
RefTable::RefTable(const std::string& path):path_(path){
}

//load：读取登记本文件，按每行“名字\t值”恢复entries_（行首缺名字或值则跳过）；文件不存在则保持为空
void RefTable::load(){
    entries_.clear();
    if(!Utils::isFile(path_)){
        return;
    }
    std::istringstream lines(Utils::readContentsAsString(path_));
    std::string line;
    while(std::getline(lines,line)){
        if(!line.empty()&&line.back()=='\r'){
            line.pop_back();
        }
        std::string::size_type tab=line.find('\t');
        if((tab!=std::string::npos)&&(!line.substr(0,tab).empty())&&(!line.substr(0,tab).empty())){
            entries_[line.substr(0,tab)]=line.substr(tab+1);
        }
    }
    return;
}

//save：把entries_按每行“名字\t值”写回登记本文件
void RefTable::save() const{
    std::ostringstream out;
    for(const auto& entry:entries_){
        out<<entry.first<<"\t"<<entry.second<<"\n";
    }
    Utils::writeContents(path_,out.str());
    return;
}

//contains：判断登记本中是否存在名字name；存在返回true，否则返回false
bool RefTable::contains(const std::string& name) const{
    return (entries_.find(name)!=entries_.end());
}

//get：返回名字name对应的值；不存在返回空串
std::string RefTable::get(const std::string& name) const{
    auto it=entries_.find(name);
    std::string commit_id="";
    if(it!=entries_.end()){
        commit_id=it->second;
    }
    return commit_id;
}

//set：把名字name对应的值写入（或更新为）value
void RefTable::set(const std::string& name,const std::string& value){
    entries_[name]=value;
    return;
}

//remove：从登记本删除名字name；确实删除过返回true，原本不存在返回false
bool RefTable::remove(const std::string& name){
    return (entries_.erase(name)>=1);
}
