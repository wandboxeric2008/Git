#include"../include/Diff.h"
#include<algorithm>
#include<iostream>
#include<vector>

//本匿名命名空间内含本文件专用的类型与辅助函数：Line（一行文本）、OpType（操作类型枚举）、Op（一次操作）、splitLines（按行切分）、sameLine（行相等判断）、buildEditScript（计算编辑序列）、printLine（输出一行）、printHunks（输出改动段）
namespace{
    const int CONTEXT_LINES=3,MAX_GAP=2*CONTEXT_LINES;
    //struct Line：一行文本。成员：text-该行内容（'\n'之前的字节，可能含'\r'）；newline-该行是否以'\n'结尾
    struct Line{
        std::string text;
        bool newline;
    };
    //splitLines：把contents按'\n'切分成行列表（每行记录文本与是否以'\n'结尾）；末尾无换行的剩余内容作为最后一行，空内容得到空列表
    std::vector<Line> splitLines(const std::string& contents){
        std::vector<Line> lines;
        std::string::size_type start=0;
        while(start+1<=contents.size()){
            std::string::size_type end=contents.find('\n',start);
            if(end==std::string::npos){
                lines.push_back({contents.substr(start),false});
                return lines;
            }
            lines.push_back({contents.substr(start,end-start),true});
            start=end+1;
        }
        return lines;
    }
    //sameLine：判断两行是否相同（文本与是否以'\n'结尾都相同）；相同返回true，否则返回false
    bool sameLine(const Line& lhs,const Line& rhs){
        return lhs.newline==rhs.newline&&lhs.text==rhs.text;
    }
    enum class OpType{
        Equal,
        Delete,
        Insert
    };
    //struct Op：一次编辑操作。成员：type-操作类型（Equal不变/Delete删旧/Insert加新）；oldIndex-旧文件行号（Insert时为-1）；newIndex-新文件行号（Delete时为-1）
    struct Op{
        OpType type;
        __int128_t oldIndex;
        __int128_t newIndex;
    };
    //buildEditScript：用最长公共子序列计算从oldLines到newLines的编辑序列（Equal/Delete/Insert操作列表）；两侧行不同且删旧与加新得分相同时优先删旧
    std::vector<Op> buildEditScript(const std::vector<Line>& oldLines,const std::vector<Line>& newLines){
        __int128_t oldLinesSize=oldLines.size(),newLinesSize=newLines.size();
        std::vector<std::vector<int>> lcs(oldLinesSize+1,std::vector<int>(newLinesSize+1,0));
        for(__int128_t i=oldLinesSize-1;i>=0;i--){
            for(__int128_t j=newLinesSize-1;j>=0;j--){
                if(sameLine(oldLines[i],newLines[j])){
                    lcs[i][j]=lcs[i+1][j+1]+1;
                }
                else{
                    lcs[i][j]=std::max(lcs[i+1][j],lcs[i][j+1]);
                }
            }
        }
        std::vector<Op> ops;
        __int128_t i=0,j=0;
        while(i<=oldLinesSize-1&&j<=newLinesSize-1){
            if(sameLine(oldLines[i],newLines[j])){
                ops.push_back({OpType::Equal,i,j});
                i++,j++;
            }
            else if(lcs[i+1][j]>=lcs[i][j+1]){
                ops.push_back({OpType::Delete,i,-1});
                i++;
            }
            else{
                ops.push_back({OpType::Insert,-1,j});
                j++;
            }
        }
        while(i<=oldLinesSize-1){
            ops.push_back({OpType::Delete,i,-1});
            i++;
        }
        while(j<=newLinesSize-1){
            ops.push_back({OpType::Insert,-1,j});
            j++;
        }
        return ops;
    }
    //printLine：输出"prefix+行文本+\n"；若该行不以'\n'结尾，再输出"\ No newline at end of file\n"
    void printLine(const std::string& prefix,const Line& line){
        std::cout<<prefix<<line.text<<"\n";
        if(!line.newline){
            std::cout<<"\\ No newline at end of file\n";
        }
        return;
    }
    //printHunks：按编辑序列划分改动段（前后各保留3行上下文，相邻改动间隔不超过6行则合并），逐段输出"@@ -旧起,旧数 +新起,新数 @@\n"与段内每一行
    void printHunks(const std::vector<Line>& oldLines,const std::vector<Line>& newLines){
        std::vector<Op> ops=buildEditScript(oldLines,newLines);
        std::vector<std::size_t> changes;
        for(std::size_t i=0;i+1<=ops.size();i++){
            if(ops[i].type!=OpType::Equal){
                changes.push_back(i);
            }
        }
        if(changes.empty()){
            return;
        }
        std::size_t first=0;
        while(first+1<=changes.size()){
            std::size_t last=first;
            while((last+2<=changes.size())&&(changes[last+1]-changes[last]-1<=MAX_GAP)){
                last++;
            }
            std::size_t begin=changes[first],end=changes[last];
            std::size_t contextBefore;
            if(CONTEXT_LINES<=begin){
                contextBefore=CONTEXT_LINES;
            }
            else{
                contextBefore=begin;
            }
            begin-=contextBefore;
            std::size_t contextAfter;
            if(CONTEXT_LINES<=ops.size()-1-end){
                contextAfter=CONTEXT_LINES;
            }
            else{
                contextAfter=ops.size()-1-end;
            }
            end+=contextAfter;
            int oldBefore=0,newBefore=0;
            for(std::size_t i=0;i+1<=begin;i++){
                if(ops[i].type==OpType::Equal||ops[i].type==OpType::Delete){
                    oldBefore++;
                }
                if(ops[i].type==OpType::Equal||ops[i].type==OpType::Insert){
                    ++newBefore;
                }
            }
            int oldCount=0,newCount=0;
            for(std::size_t i=begin;i<=end;++i){
                if(ops[i].type==OpType::Equal||ops[i].type==OpType::Delete){
                    oldCount++;
                }
                if(ops[i].type==OpType::Equal||ops[i].type==OpType::Insert){
                    newCount++;
                }
            }
            int oldStart=oldBefore+((oldCount==0)?0:1),newStart=newBefore+((newCount==0)?0:1);
            std::cout<<"@@ -"<<oldStart<<","<<oldCount<<" +"<<newStart<<","<<newCount<<" @@\n";
            for(std::size_t i=begin;i<=end;i++){
                const Op& op=ops[i];
                if(op.type==OpType::Equal){
                    printLine(" ",oldLines[op.oldIndex]);
                }
                else if(op.type==OpType::Delete){
                    printLine("-",oldLines[op.oldIndex]);
                }
                else{
                    printLine("+",newLines[op.newIndex]);
                }
            }
            first=last+1;
        }
        return;
    }
}

//print：按文件名字典序对比oldFiles与newFiles两份文件集合并输出diff：两侧都有且内容相同则跳过；新增/删除的文件头写/dev/null；两侧都为空只输出文件头；其余交给printHunks输出改动
void Diff::print(const FileSet& oldFiles,const FileSet& newFiles){
    std::map<std::string,bool> names;
    for(const auto& entry:oldFiles){
        names[entry.first]=true;
    }
    for(const auto& entry:newFiles){
        names[entry.first]=true;
    }
    for(const auto& nameEntry:names){
        const std::string& name=nameEntry.first;
        auto oldIt=oldFiles.find(name),newIt=newFiles.find(name);
        bool oldExists=(oldIt!=oldFiles.end()&&oldIt->second.exists),newExists=(newIt!=newFiles.end()&&(newIt->second).exists);
        if(!oldExists&&!newExists||oldExists&&newExists&&(oldIt->second).contents==(newIt->second).contents){
            continue;
        }
        std::cout<<"diff --gitlite a/"<<name<<" b/"<<name<<"\n";
        std::cout<<"--- "<<(oldExists?("a/"+name):"/dev/null")<<"\n";
        std::cout<<"+++ "<<(newExists?("b/"+name):"/dev/null")<<"\n";
        std::vector<Line> oldLines=oldExists?splitLines(oldIt->second.contents):std::vector<Line>(),newLines=newExists?splitLines(newIt->second.contents):std::vector<Line>();
        if(oldLines.empty()&&newLines.empty()){
            continue;
        }
        printHunks(oldLines,newLines);
    }
    return;
}
