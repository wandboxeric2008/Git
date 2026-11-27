#include"../include/IgnoreRules.h"
#include<vector>
#include"../include/Utils.h"

//本匿名命名空间内含本文件专用的常量：IGNORE_FILE（保安名单文件名".gitliteignore"）
namespace{
    const char* const IGNORE_FILE=".gitliteignore";
}

//load：读取root/.gitliteignore并逐行解析成规则列表返回；文件不存在返回空名单（谁都不忽略）
IgnoreRules IgnoreRules::load(const std::string& root){
    IgnoreRules rules;
    std::string path=Utils::join(root,IGNORE_FILE);
    if(!Utils::isFile(path)){
        return rules;
    }
    std::string contents=Utils::readContentsAsString(path);
    std::string::size_type start=0;
    while(start<=contents.size()){
        std::string::size_type end=contents.find('\n',start);
        std::string line;
        if(end==std::string::npos){
            line=contents.substr(start);
        }
        else{
            line=contents.substr(start,end-start);
        }
        if(line.size()>=1&&line[line.size()-1]=='\r'){
            line.pop_back();
        }
        Rule rule;
        if(parseLine(line,rule)){
            rules.rules_.push_back(rule);
        }
        if(end==std::string::npos){
            break;
        }
        start=end+1;
    }
    return rules;
}

//parseLine：解析名单中的一行并存入rule：空行与'#'开头返回false；'!'开头记为反选；去掉行首的'/'或'\'后，其余部分作为匹配模式，返回true
bool IgnoreRules::parseLine(const std::string& line,Rule& rule){
    if(line.size()==0){
        return false;
    }
    std::string::size_type pos=0;
    if(line[0]=='#'){
        return false;
    }
    if(line[0]=='!'){
        rule.negated=true;
        pos=1;
    }
    if(pos+1<=line.size()&&(line[pos]=='/'||line[pos]=='\\')){
        pos++;
    }
    rule.pattern=line.substr(pos);
    return true;
}

//ignores：按顺序用每条规则匹配filename，最后一条命中的规则决定结果；最终判定为忽略返回true，否则返回false
bool IgnoreRules::ignores(const std::string& filename) const{
    bool ignored=false;
    for(const Rule& rule:rules_){
        if(globMatch(rule.pattern,filename)){
            ignored=!rule.negated;
        }
    }
    return ignored;
}

//globMatch：判断文件名name是否与模式pattern整体匹配（支持'*'匹配任意长度、'?'匹配单个字符、反斜杠转义下一个字符）；匹配返回true，否则返回false
bool IgnoreRules::globMatch(const std::string& pattern,const std::string& name){
    enum TokenKind{
        LITERAL,
        ANY_ONE,
        ANY_MANY
    };
    //struct Token：模式切分后的一块积木。成员：kind-积木类型（字面/单个任意/任意长度）；literal-字面积木的字符（其他类型忽略）
    struct Token{
        TokenKind kind;
        char literal;
    };
    std::vector<Token> tokens;
    for(std::string::size_type i=0;i+1<=pattern.size();i++){
        char ch=pattern[i];
        if(ch=='\\'&&i+2<=pattern.size()){
            tokens.push_back({LITERAL,pattern[i+1]});
            i++;
        }
        else if(ch=='*'){
            tokens.push_back({ANY_MANY,0});
        }
        else if(ch=='?'){
            tokens.push_back({ANY_ONE,0});
        }
        else{
            tokens.push_back({LITERAL,ch});
        }
    }
    std::vector<std::vector<bool>> matches(tokens.size()+1,std::vector<bool>(name.size()+1,false));
    matches[0][0]=true;
    for(std::size_t i=0;i+1<=tokens.size();i++){
        for(std::size_t j=0;j<=name.size();j++){
            if(!matches[i][j]){
                continue;
            }
            switch(tokens[i].kind){
                case ANY_MANY:{
                    matches[i+1][j]=true;
                    if(j+1<=name.size()){
                        matches[i][j+1]=true;
                    }
                    break;
                }
                case ANY_ONE:{
                    if(j+1<=name.size()){
                        matches[i+1][j+1]=true;
                    }
                    break;
                }
                case LITERAL:{
                    if(j+1<=name.size()&&name[j]==tokens[i].literal){
                        matches[i+1][j+1]=true;
                    }
                    break;
                }
            }
        }
    }
    return matches[tokens.size()][name.size()];
}
