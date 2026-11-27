#ifndef COMMIT_H
#define COMMIT_H

#include<string>
#include<vector>

//一张照片
//【成员】string          id        本照片的id
//        string         treeId    本照片的内容清单的id
//        vector<string> parents   父照片的id（第1父在前，至多2个）
//        long long      timestamp 本照片的拍摄时间
//        string         message   本照片背面的日记
struct Commit{
    std::string id;//本照片的id
    std::string treeId;//本照片的内容清单的id
    std::vector<std::string> parents;//父照片的id（第1父在前，至多2个）
    long long timestamp=0;//本照片的拍摄时间
    std::string message;//本照片背面的日记
    
    static Commit parse(const std::string& id,const std::string& data);
    std::string serialize() const;
    
    //判断本提交是否由merge产生
    bool isMerge() const{
        return (bool)(parents.size()==2);
    }
};

#endif