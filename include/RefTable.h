#ifndef REFTABLE_H
#define REFTABLE_H

#include<map>
#include<string>

class RefTable{
    public:
        explicit RefTable(const std::string& path);
        void load();
        void save() const;
        bool contains(const std::string& name) const;
        std::string get(const std::string& name) const;
        void set(const std::string& name,const std::string& value);
        bool remove(const std::string& name);

        //entries：返回登记本内容（名字→值）的只读引用
        const std::map<std::string,std::string>& entries() const{
            return entries_;
        }

        //clear：清空登记本的所有条目
        void clear(){
            entries_.clear();
        }
    private:
        std::string path_;
        std::map<std::string,std::string> entries_;
};

#endif
