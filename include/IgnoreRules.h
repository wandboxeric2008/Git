#ifndef IGNORERULES_H
#define IGNORERULES_H

#include<string>
#include<vector>

class IgnoreRules{
    public:
        static IgnoreRules load(const std::string& root);
        bool ignores(const std::string& filename) const;

        //empty：判断保安名单是否为空（没有任何规则）；是返回true，否则返回false
        bool empty() const{
            return (rules_.size()==0);
        }
    private:
        //struct Rule：保安名单中的一条规则。成员：negated-是否为反选（放行）规则；pattern-匹配模式（含*、?和反斜杠转义）
        struct Rule{
            bool negated=false;
            std::string pattern;
        };
        static bool globMatch(const std::string& pattern,const std::string& name);
        static bool parseLine(const std::string& line,Rule& rule);
        std::vector<Rule> rules_;
};

#endif
