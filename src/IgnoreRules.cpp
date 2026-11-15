#include "../include/IgnoreRules.h"

#include <vector>

#include "../include/Utils.h"

namespace {
const char* const IGNORE_FILE = ".gitliteignore";
}

IgnoreRules IgnoreRules::load(const std::string& root) {
    IgnoreRules rules;
    std::string path = Utils::join(root, IGNORE_FILE);
    if (!Utils::isFile(path)) {
        return rules;
    }

    std::string contents = Utils::readContentsAsString(path);
    std::string::size_type start = 0;
    while (start <= contents.size()) {
        std::string::size_type end = contents.find('\n', start);
        std::string line = (end == std::string::npos)
                               ? contents.substr(start)
                               : contents.substr(start, end - start);
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        Rule rule;
        if (parseLine(line, rule)) {
            rules.rules_.push_back(rule);
        }
        if (end == std::string::npos) {
            break;
        }
        start = end + 1;
    }
    return rules;
}

bool IgnoreRules::parseLine(const std::string& line, Rule& rule) {
    if (line.empty()) {
        return false;
    }

    std::string::size_type pos = 0;
    // A '#' in the first column starts a comment; "\#" is a literal '#'.
    if (line[0] == '#') {
        return false;
    }
    if (line[0] == '!') {
        rule.negated = true;
        pos = 1;
    }
    // A leading slash anchors the pattern to the working-directory root.
    // Gitlite is flat, so it never changes the meaning.
    if (pos < line.size() && line[pos] == '/') {
        ++pos;
    }
    rule.pattern = line.substr(pos);
    return true;
}

bool IgnoreRules::ignores(const std::string& filename) const {
    bool ignored = false;
    for (const Rule& rule : rules_) {
        if (globMatch(rule.pattern, filename)) {
            ignored = !rule.negated;
        }
    }
    return ignored;
}

bool IgnoreRules::globMatch(const std::string& pattern, const std::string& name) {
    // Tokenize the pattern first: escapes turn metacharacters into literals.
    enum TokenKind { LITERAL, ANY_ONE, ANY_MANY };
    struct Token {
        TokenKind kind;
        char literal;
    };
    std::vector<Token> tokens;
    for (std::string::size_type i = 0; i < pattern.size(); ++i) {
        char ch = pattern[i];
        if (ch == '\\' && i + 1 < pattern.size()) {
            tokens.push_back({LITERAL, pattern[++i]});
        } else if (ch == '*') {
            tokens.push_back({ANY_MANY, 0});
        } else if (ch == '?') {
            tokens.push_back({ANY_ONE, 0});
        } else {
            tokens.push_back({LITERAL, ch});
        }
    }

    // Wildcard matching by dynamic programming over (token, character).
    std::vector<std::vector<bool>> matches(
        tokens.size() + 1, std::vector<bool>(name.size() + 1, false));
    matches[0][0] = true;
    for (std::size_t i = 0; i < tokens.size(); ++i) {
        for (std::size_t j = 0; j <= name.size(); ++j) {
            if (!matches[i][j]) {
                continue;
            }
            switch (tokens[i].kind) {
                case ANY_MANY:
                    matches[i + 1][j] = true;
                    if (j < name.size()) {
                        matches[i][j + 1] = true;
                    }
                    break;
                case ANY_ONE:
                    if (j < name.size()) {
                        matches[i + 1][j + 1] = true;
                    }
                    break;
                case LITERAL:
                    if (j < name.size() && name[j] == tokens[i].literal) {
                        matches[i + 1][j + 1] = true;
                    }
                    break;
            }
        }
    }
    return matches[tokens.size()][name.size()];
}
