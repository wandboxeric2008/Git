#ifndef WORKINGTREE_H
#define WORKINGTREE_H

#include<string>
#include<vector>

class WorkingTree{
    public:
        static const char* const METADATA_DIR;
        static std::vector<std::string> plainFiles();
        static bool exists(const std::string& name);
        static bool isFile(const std::string& name);
        static std::string read(const std::string& name);
        static void write(const std::string& name,const std::string& contents);
        static void remove(const std::string& name);
};

#endif
