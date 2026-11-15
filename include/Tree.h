#ifndef TREE_H
#define TREE_H

#include <map>
#include <string>

/**
 * A flat directory listing: file name -> blob id.
 *
 * Gitlite only version-controls regular files in the repository root, so
 * one tree object per commit is enough.  The serialized form keeps entries
 * sorted by name, which makes tree ids deterministic.
 */
class Tree {
public:
    static std::map<std::string, std::string> parse(const std::string& payload);
    static std::string serialize(const std::map<std::string, std::string>& entries);
};

#endif // TREE_H
