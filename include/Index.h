#ifndef INDEX_H
#define INDEX_H

#include <map>
#include <set>
#include <string>

/**
 * The staging area: blob ids waiting to be committed plus paths marked
 * for removal.
 *
 * Persisted as one line per entry:
 *   "A\t<blob id>\t<file name>"   (staged addition)
 *   "R\t<file name>"              (staged removal)
 */
class Index {
public:
    explicit Index(const std::string& path);

    void load();
    void save() const;

    bool empty() const { return additions_.empty() && removals_.empty(); }
    void clear();

    bool isStaged(const std::string& name) const;
    bool isRemoved(const std::string& name) const;
    std::string stagedBlob(const std::string& name) const;

    void stage(const std::string& name, const std::string& blobId);
    void markRemoved(const std::string& name);
    void unstage(const std::string& name);

    const std::map<std::string, std::string>& additions() const { return additions_; }
    const std::set<std::string>& removals() const { return removals_; }

private:
    std::string path_;
    std::map<std::string, std::string> additions_;
    std::set<std::string> removals_;
};

#endif // INDEX_H
