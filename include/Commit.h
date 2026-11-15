#ifndef COMMIT_H
#define COMMIT_H

#include <string>
#include <vector>

/**
 * A snapshot of the whole working tree together with its history metadata.
 *
 * Objects are immutable: a commit is addressed by the SHA-1 of its
 * serialized form, so every field below participates in the commit ID.
 */
struct Commit {
    std::string id;                  // 40 hexadecimal characters, empty if not stored yet
    std::string treeId;              // id of the root tree object
    std::vector<std::string> parents;// first parent first; at most two parents
    long long timestamp = 0;         // seconds since the Unix epoch
    std::string message;             // free-form commit message

    /** Rebuild a commit from the payload of a stored commit object. */
    static Commit parse(const std::string& id, const std::string& data);

    /** Serialize everything except the id; hashing this text yields the id. */
    std::string serialize() const;

    bool isMerge() const { return parents.size() > 1; }
};

#endif // COMMIT_H
