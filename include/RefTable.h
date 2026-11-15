#ifndef REFTABLE_H
#define REFTABLE_H

#include <map>
#include <string>

/**
 * A small text database mapping names to values, used for branches,
 * tags and remotes.
 *
 * File format: one "<name>\t<value>" entry per line.  Keeping every
 * reference in a single file avoids the physical file/directory conflict
 * that names containing '/' (remote tracking branches) would otherwise
 * cause.
 */
class RefTable {
public:
    explicit RefTable(const std::string& path);

    void load();
    void save() const;

    bool contains(const std::string& name) const;
    std::string get(const std::string& name) const;  // empty when absent
    void set(const std::string& name, const std::string& value);
    bool remove(const std::string& name);

    const std::map<std::string, std::string>& entries() const { return entries_; }
    void clear() { entries_.clear(); }

private:
    std::string path_;
    std::map<std::string, std::string> entries_;
};

#endif // REFTABLE_H
