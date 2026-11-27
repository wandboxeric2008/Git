#ifndef OBJECTSTORE_H
#define OBJECTSTORE_H

#include<string>
#include<vector>

class ObjectStore{
    public:
        explicit ObjectStore(const std::string& directory);

        //directory：返回对象库目录路径的只读引用
        const std::string& directory() const{
            return directory_;
        }

        bool contains(const std::string& id) const;
        bool read(const std::string& id,std::string& type,std::string& payload) const;
        std::string writeBlob(const std::string& content);
        std::string writeTree(const std::string& payload);
        std::string writeCommit(const std::string& payload);
        std::vector<std::string> ids() const;
        void copyTo(ObjectStore& destination) const;
        static std::string blobId(const std::string& content);
        static std::string hashOf(const std::string& type,const std::string& payload);
    private:
        std::string pathFor(const std::string& id) const;
        std::string write(const std::string& type,const std::string& payload);
        std::string directory_;
};

#endif
