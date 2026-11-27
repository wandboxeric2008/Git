#ifndef HISTORYFORMATTER_H
#define HISTORYFORMATTER_H

#include<string>
#include"Commit.h"

class HistoryFormatter{
    public:
        static std::string formatDate(long long timestamp);
        static void printEntry(const Commit& commit);
};

#endif
