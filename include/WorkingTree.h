#ifndef WORKINGTREE_H
#define WORKINGTREE_H

#include <string>
#include <vector>

/**
 * Helpers for the repository root directory.
 *
 * Gitlite only manages regular files directly inside the root, so every
 * method here is intentionally non-recursive.  All content is handled as
 * raw bytes: no newline translation is performed.
 */
class WorkingTree {
public:
    static const char* const METADATA_DIR;   // ".gitlite"

    /** Names of the regular files in the current directory, sorted. */
    static std::vector<std::string> plainFiles();

    static bool exists(const std::string& name);
    static bool isFile(const std::string& name);

    static std::string read(const std::string& name);
    static void write(const std::string& name, const std::string& contents);
    static void remove(const std::string& name);
};

#endif // WORKINGTREE_H
