#include"../include/HistoryFormatter.h"
#include<ctime>
#include<iostream>

//formatDate：把Unix秒数timestamp按本地时区格式化为“星期 月 日 时:分:秒 年 时区”文本（如Sun Nov 09 20:00:05 2025 +0800）；换算失败返回空串
std::string HistoryFormatter::formatDate(long long timestamp){
    std::time_t seconds=timestamp;
    std::tm* local=std::localtime(&seconds);
    if(local==nullptr){
        return "";
    }
    char buffer[64]={0};
    std::strftime(buffer,sizeof(buffer),"%a %b %d %H:%M:%S %Y %z",local);
    return std::string(buffer);
}

//printEntry：按规范输出commit的日志条目：===、commit编号、（合并提交的Merge行）、Date行、消息与末尾空行
void HistoryFormatter::printEntry(const Commit& commit){
    std::cout<<"===\n";
    std::cout<<"commit "<<commit.id<<"\n";
    if(commit.isMerge()){
        std::cout<<"Merge: "<<commit.parents[0].substr(0,7)<<" "<<commit.parents[1].substr(0,7)<<"\n";
    }
    std::cout<<"Date: "<<formatDate(commit.timestamp)<<"\n";
    std::cout<<commit.message<<"\n\n";
    return;
}
