#include"../include/ObjectStore.h"
#include<algorithm>
#include<cstddef>
#include<dirent.h>
#include<sys/stat.h>
#include"../include/Utils.h"

//本匿名命名空间内含本文件专用的两个辅助函数：serializeObject（把对象拼成"类型 大小\n内容"的完整字节串）、isDirectoryEntry（判断路径是否为目录）
namespace{
    //serializeObject：把类型type与内容payload拼成对象文件的完整字节串（"type 大小\npayload"），用于算指纹与落盘
    std::string serializeObject(const std::string& type,const std::string& payload){
        return (type+" "+std::to_string(payload.size())+"\n"+payload);
    }
    //isDirectoryEntry：判断path是否为目录；是返回true，否则返回false
    bool isDirectoryEntry(const std::string& path){
        struct stat info;
        return stat(path.c_str(),&info)==0&&S_ISDIR(info.st_mode);
    }
}

//ObjectStore：构造函数。记录对象库目录路径
ObjectStore::ObjectStore(const std::string& directory):directory_(directory){
}

//hashOf：返回类型type与内容payload拼成的完整对象串的SHA-1指纹（40位十六进制）
std::string ObjectStore::hashOf(const std::string& type,const std::string& payload){
    return Utils::sha1(serializeObject(type,payload));
}

//blobId：返回文件内容content对应blob对象的编号（hashOf("blob",content)）
std::string ObjectStore::blobId(const std::string& content){
    return hashOf("blob",content);
}

//pathFor：返回编号id对应对象文件的磁盘路径（前2位为目录、后38位为文件名）；id长度不是40返回空串
std::string ObjectStore::pathFor(const std::string& id) const{
    if(id.size()!=Utils::UID_LENGTH){
        return "";
    }
    return Utils::join(directory_,id.substr(0,2),id.substr(2));
}

//contains：判断编号id的对象文件是否存在；存在返回true，否则返回false
bool ObjectStore::contains(const std::string& id) const{
    std::string path=pathFor(id);
    return (!path.empty()&&Utils::isFile(path));
}

//write：把类型type与内容payload写入对象库并返回其编号（同样内容重复写无害）
std::string ObjectStore::write(const std::string& type,const std::string& payload){
    std::string serialized=serializeObject(type,payload),id=Utils::sha1(serialized),path=pathFor(id);
    Utils::writeContents(path,serialized);
    return id;
}

//writeBlob：以blob类型把文件内容content写入对象库并返回其编号
std::string ObjectStore::writeBlob(const std::string& content){
    return write("blob",content);
}

//writeTree：以tree类型把清单内容payload写入对象库并返回其编号
std::string ObjectStore::writeTree(const std::string& payload){
    return write("tree",payload);
}

//writeCommit：以commit类型把提交内容payload写入对象库并返回其编号
std::string ObjectStore::writeCommit(const std::string& payload){
    return write("commit",payload);
}

//read：读取编号id的对象，把类型写入type、内容写入payload；成功返回true，对象缺失或标签损坏返回false
bool ObjectStore::read(const std::string& id,std::string& type,std::string& payload) const{
    std::string path=pathFor(id);
    if(path.empty()||!Utils::isFile(path)){
        return false;
    }
    std::vector<unsigned char> bytes=Utils::readContents(path);
    std::string serialized(bytes.begin(),bytes.end());
    std::string::size_type space=serialized.find(' '),newline=serialized.find('\n');
    if(space==std::string::npos||newline==std::string::npos||space+1>=newline){
        return false;
    }
    type=serialized.substr(0,space);
    payload=serialized.substr(newline+1);
    return true;
}

//ids：遍历对象库目录（两层结构），返回全部对象编号（按字典序）
std::vector<std::string> ObjectStore::ids() const{
    std::vector<std::string> result;
    DIR* dir=opendir(directory_.c_str());
    if(dir==nullptr){
        return result;
    }
    struct dirent* entry;
    while((entry=readdir(dir))!=nullptr){
        std::string name=entry->d_name;
        if(name.size()!=2){
            continue;
        }
        std::string subdirectory=Utils::join(directory_,name);
        if(!isDirectoryEntry(subdirectory)){
            continue;
        }
        DIR* sub=opendir(subdirectory.c_str());
        if(sub==nullptr){
            continue;
        }
        struct dirent* file;
        while((file=readdir(sub))!=nullptr){
            std::string suffix=file->d_name;
            if(suffix.size()==38){
                result.push_back(name+suffix);
            }
        }
        closedir(sub);
    }
    closedir(dir);
    std::sort(result.begin(),result.end());
    return result;
}

//copyTo：把本对象库中目标对象库destination没有的对象全部复制过去（不覆盖对方已有对象）
void ObjectStore::copyTo(ObjectStore& destination) const{
    for(const std::string& id:ids()){
        if(destination.contains(id)){
            continue;
        }
        std::string type,payload;
        if(read(id,type,payload)){
            Utils::writeContents(destination.pathFor(id),serializeObject(type,payload));
        }
    }
    return;
}
