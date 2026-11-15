#include "../include/Tree.h"

#include <sstream>

namespace {
const char* const FILE_MODE = "100644";
}

std::map<std::string, std::string> Tree::parse(const std::string& payload) {
    std::map<std::string, std::string> entries;
    std::istringstream lines(payload);
    std::string line;
    while (std::getline(lines, line)) {
        // Format: "<mode> <blob id>\t<name>"
        std::string::size_type tab = line.find('\t');
        if (tab == std::string::npos) {
            continue;
        }
        std::string left = line.substr(0, tab);
        std::string name = line.substr(tab + 1);
        std::string::size_type space = left.find(' ');
        if (space == std::string::npos) {
            continue;
        }
        entries[name] = left.substr(space + 1);
    }
    return entries;
}

std::string Tree::serialize(const std::map<std::string, std::string>& entries) {
    std::ostringstream out;
    for (const auto& entry : entries) {
        out << FILE_MODE << " " << entry.second << "\t" << entry.first << "\n";
    }
    return out.str();
}
