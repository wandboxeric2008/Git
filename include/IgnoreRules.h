#ifndef IGNORERULES_H
#define IGNORERULES_H

#include <string>
#include <vector>

/**
 * Interpreter for the optional .gitliteignore file.
 *
 * Supported syntax: blank lines, '#' comments, '!' negation, a leading '/'
 * (which is meaningless for the flat root layout), backslash escapes, '*'
 * and '?'.  The last matching rule decides the outcome.
 */
class IgnoreRules {
public:
    IgnoreRules() = default;

    /** Read <root>/.gitliteignore; a missing file means "ignore nothing". */
    static IgnoreRules load(const std::string& root);

    bool ignores(const std::string& filename) const;
    bool empty() const { return rules_.empty(); }

private:
    struct Rule {
        bool negated = false;
        std::string pattern;
    };

    static bool globMatch(const std::string& pattern, const std::string& name);
    static bool parseLine(const std::string& line, Rule& rule);

    std::vector<Rule> rules_;
};

#endif // IGNORERULES_H
