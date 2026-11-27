#ifndef TREE_H
#define TREE_H

#include<map>
#include<string>

class Tree{
    public:
        static std::map<std::string,std::string> parse(const std::string& payload);
        static std::string serialize(const std::map<std::string,std::string>& entries);
};

#endif
