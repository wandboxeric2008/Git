#ifndef INDEX_H
#define INDEX_H

#include<map>
#include<set>
#include<string>

class Index{
    public:
        explicit Index(const std::string& path);
        void load();
        void save() const;

        //empty：判断暂存区是否为空（既没有待添加也没有待删除的文件）；是返回true，否则返回false
        bool empty() const{
            return (additions_.size()==0&&removals_.size()==0);
        }

        void clear();
        bool isStaged(const std::string& name) const;
        bool isRemoved(const std::string& name) const;
        std::string stagedBlob(const std::string& name) const;
        void stage(const std::string& name,const std::string& blobId);
        void markRemoved(const std::string& name);
        void unstage(const std::string& name);

        //additions：返回“待添加”清单（文件名→文件盒编号）的只读引用
        const std::map<std::string,std::string>& additions() const{
            return additions_;
        }

        //removals：返回“待删除”文件名集合的只读引用
        const std::set<std::string>& removals() const{
            return removals_;
        }
    private:
        std::string path_;
        std::map<std::string,std::string> additions_;
        std::set<std::string> removals_;
};

#endif
