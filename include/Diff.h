#ifndef DIFF_H
#define DIFF_H

#include <map>
#include <string>

/**
 * Line-oriented diff used by the `diff` and `show` commands.
 *
 * Files are compared byte by byte; only '\n' ends a line, so CRLF input
 * keeps its '\r' inside the line text.  The edit script is computed with a
 * longest-common-subsequence table and rendered in a unified-diff format.
 */
class Diff {
public:
    struct File {
        bool exists = false;
        std::string contents;
    };
    using FileSet = std::map<std::string, File>;

    /** Print the differences between two snapshots (sorted by file name). */
    static void print(const FileSet& oldFiles, const FileSet& newFiles);
};

#endif // DIFF_H
