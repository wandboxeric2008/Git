#ifndef DIFF_H
#define DIFF_H

#include<map>
#include<string>

class Diff{
    public:
        //一份文件
        //【成员】bool    exists   本仓库是否存在此文件
        //        string contents 文件内容
        struct File{
            bool exists=false;//本仓库是否存在此文件
            std::string contents;//文件内容
        };

        using FileSet=std::map<std::string,File>;
        
        static void print(const FileSet& oldFiles,const FileSet& newFiles);
};

#endif