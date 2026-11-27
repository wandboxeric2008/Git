#ifndef SOME_OBJ_H
#define SOME_OBJ_H

#include<string>

class SomeObj{
    public:
        void init();
        void add(const std::string& f);
        void commit(const std::string& m);
        void rm(const std::string& f);
        void log();
        void globalLog();
        void listTags();
        void tag(const std::string& n);
        void tag(const std::string& n,const std::string& rev);
        void status();
        void branch(const std::string& b);
        void rmBranch(const std::string& b);
        void checkoutBranch(const std::string& b);
        void checkoutFile(const std::string& f);
        void checkoutFileInCommit(const std::string& rev,const std::string& f);
        void reset(const std::string& rev);
        void merge(const std::string& b);
        void addRemote(const std::string& n,const std::string& p);
        void rmRemote(const std::string& n);
        void push(const std::string& n,const std::string& b);
        void fetch(const std::string& n,const std::string& b);
        void pull(const std::string& n,const std::string& b);
        void diff();
        void diffWithCommit(const std::string& rev);
        void diffBetween(const std::string& rev1,const std::string& rev2);
        void show();
        void show(const std::string& rev);
};

#endif
