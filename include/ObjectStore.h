#ifndef OBJECTSTORE_H
#define OBJECTSTORE_H

#include <string>
#include <vector>

/**
 * A content-addressed store of blobs, trees and commits.
 *
 * Every object is written as "<type> <size>\n<payload>" into
 * <repository>/objects/<first two hex digits>/<remaining 38 digits>.
 * The object id is the SHA-1 of the full serialized object, so equal
 * contents always map to the same file.
 */
class ObjectStore {
public:
    explicit ObjectStore(const std::string& directory);

    const std::string& directory() const { return directory_; }

    bool contains(const std::string& id) const;

    /** Read a stored object; returns false when it is missing or malformed. */
    bool read(const std::string& id, std::string& type, std::string& payload) const;

    /** Store a blob and return its id. */
    std::string writeBlob(const std::string& content);

    /** Store a tree payload (see Tree::serialize) and return its id. */
    std::string writeTree(const std::string& payload);

    /** Store a commit payload (see Commit::serialize) and return its id. */
    std::string writeCommit(const std::string& payload);

    /** All object ids currently present, in unspecified order. */
    std::vector<std::string> ids() const;

    /** Copy every object that the destination does not already have. */
    void copyTo(ObjectStore& destination) const;

    /** Id that a blob with this content would receive. */
    static std::string blobId(const std::string& content);

    /** Hash of the serialized form of an object. */
    static std::string hashOf(const std::string& type, const std::string& payload);

private:
    std::string pathFor(const std::string& id) const;
    std::string write(const std::string& type, const std::string& payload);

    std::string directory_;
};

#endif // OBJECTSTORE_H
