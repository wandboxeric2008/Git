#include "../include/Commit.h"

#include <sstream>

namespace {
const char* const TREE_PREFIX = "tree ";
const char* const PARENT_PREFIX = "parent ";
const char* const TIME_PREFIX = "time ";
}

Commit Commit::parse(const std::string& id, const std::string& data) {
    Commit commit;
    commit.id = id;

    // The header is everything up to the first empty line; the commit
    // message is the remainder and may itself contain empty lines.
    std::string::size_type split = data.find("\n\n");
    std::string header = (split == std::string::npos) ? data : data.substr(0, split);
    if (split != std::string::npos) {
        commit.message = data.substr(split + 2);
    }

    std::istringstream lines(header);
    std::string line;
    while (std::getline(lines, line)) {
        if (line.compare(0, 5, TREE_PREFIX) == 0) {
            commit.treeId = line.substr(5);
        } else if (line.compare(0, 7, PARENT_PREFIX) == 0) {
            commit.parents.push_back(line.substr(7));
        } else if (line.compare(0, 5, TIME_PREFIX) == 0) {
            commit.timestamp = std::stoll(line.substr(5));
        }
    }
    return commit;
}

std::string Commit::serialize() const {
    std::ostringstream out;
    out << TREE_PREFIX << treeId << "\n";
    for (const std::string& parent : parents) {
        out << PARENT_PREFIX << parent << "\n";
    }
    out << TIME_PREFIX << timestamp << "\n\n";
    out << message;
    return out.str();
}
