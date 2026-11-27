#include"../include/Index.h"
#include<sstream>
#include"../include/Utils.h"

//Index：构造函数。记录暂存区文件路径
Index::Index(const std::string& path):path_(path){
}

//load：读取暂存区文件，按A行（待添加：文件盒编号+文件名）与R行（待删除：文件名）恢复两份清单；文件不存在则保持为空
void Index::load(){
    additions_.clear();
    removals_.clear();
    if(!Utils::isFile(path_)){
        return;
    }
    std::istringstream lines(Utils::readContentsAsString(path_));
    std::string line;
    while(std::getline(lines,line)){
        if(!line.empty()&&line.back()=='\r'){
            line.pop_back();
        }
        if(line.size()<=1){
            continue;
        }
        if(line[0]=='A'&&line.size()>=3&&line[1]=='\t'){
            std::string rest=line.substr(2);
            std::string::size_type tab=rest.find('\t');
            if((tab!=std::string::npos)&&(!rest.substr(tab+1).empty())&&(!rest.substr(0,tab).empty())){
                additions_[rest.substr(tab+1)]=rest.substr(0,tab);
            }
        }
        else if(line[0]=='R'&&line.size()>=3&&line[1]=='\t'){
            removals_.insert(line.substr(2));
        }
    }
    return;
}

//save：把“待添加”“待删除”两份清单按A行/R行格式写回暂存区文件
void Index::save() const{
    std::ostringstream out;
    for(const auto& addition:additions_){
        out<<"A\t"<<addition.second<<"\t"<<addition.first<<"\n";
    }
    for(const std::string& removal:removals_){
        out<<"R\t"<<removal<<"\n";
    }
    Utils::writeContents(path_,out.str());
    return;
}

//clear：清空“待添加”与“待删除”两份清单
void Index::clear(){
    additions_.clear();
    removals_.clear();
    return;
}

//isStaged：判断文件名name是否在“待添加”清单中；是返回true，否则返回false
bool Index::isStaged(const std::string& name) const{
    return (additions_.find(name)!=additions_.end());
}

//isRemoved：判断文件名name是否在“待删除”清单中；是返回true，否则返回false
bool Index::isRemoved(const std::string& name) const{
    return (removals_.find(name)!=removals_.end());
}

//stagedBlob：返回“待添加”清单中文件名name对应的文件盒编号；不存在返回空串
std::string Index::stagedBlob(const std::string& name) const{
    auto it=additions_.find(name);
    if(it==additions_.end()){
        return std::string();
    }
    return it->second;
}

//stage：把文件名name登记为待添加（记录其文件盒编号blobId），并取消其待删除标记
void Index::stage(const std::string& name,const std::string& blobId){
    additions_[name]=blobId;
    removals_.erase(name);
    return;
}

//markRemoved：把文件名name登记为待删除，并取消其待添加记录
void Index::markRemoved(const std::string& name){
    removals_.insert(name);
    additions_.erase(name);
    return;
}

//unstage：同时删除文件名name的待添加记录与待删除标记
void Index::unstage(const std::string& name){
    additions_.erase(name);
    removals_.erase(name);
    return;
}
