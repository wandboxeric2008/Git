#include "../include/Diff.h"

#include <algorithm>
#include <iostream>
#include <vector>

namespace {

const int CONTEXT_LINES = 3;
const int MAX_GAP = 2 * CONTEXT_LINES;

struct Line {
    std::string text;   // bytes before the terminating '\n' (may contain '\r')
    bool newline;       // whether the line is terminated by '\n'
};

std::vector<Line> splitLines(const std::string& contents) {
    std::vector<Line> lines;
    std::string::size_type start = 0;
    while (start < contents.size()) {
        std::string::size_type end = contents.find('\n', start);
        if (end == std::string::npos) {
            lines.push_back({contents.substr(start), false});
            return lines;
        }
        lines.push_back({contents.substr(start, end - start), true});
        start = end + 1;
    }
    return lines;
}

bool sameLine(const Line& lhs, const Line& rhs) {
    return lhs.newline == rhs.newline && lhs.text == rhs.text;
}

enum class OpType { Equal, Delete, Insert };

struct Op {
    OpType type;
    int oldIndex;   // line index in the old file (Equal/Delete)
    int newIndex;   // line index in the new file (Equal/Insert)
};

/**
 * Longest-common-subsequence edit script.  On ties the old line is
 * deleted first, matching the specification.
 */
std::vector<Op> buildEditScript(const std::vector<Line>& oldLines,
                                const std::vector<Line>& newLines) {
    const std::size_t rows = oldLines.size() + 1;
    const std::size_t columns = newLines.size() + 1;
    std::vector<std::vector<int>> lcs(rows, std::vector<int>(columns, 0));
    for (std::size_t i = oldLines.size(); i-- > 0;) {
        for (std::size_t j = newLines.size(); j-- > 0;) {
            if (sameLine(oldLines[i], newLines[j])) {
                lcs[i][j] = lcs[i + 1][j + 1] + 1;
            } else {
                lcs[i][j] = std::max(lcs[i + 1][j], lcs[i][j + 1]);
            }
        }
    }

    std::vector<Op> ops;
    std::size_t i = 0;
    std::size_t j = 0;
    while (i < oldLines.size() && j < newLines.size()) {
        if (sameLine(oldLines[i], newLines[j])) {
            ops.push_back({OpType::Equal, static_cast<int>(i), static_cast<int>(j)});
            ++i;
            ++j;
        } else if (lcs[i + 1][j] >= lcs[i][j + 1]) {
            // Deleting the old line is at least as good as inserting the
            // new one, so prefer the deletion.
            ops.push_back({OpType::Delete, static_cast<int>(i), -1});
            ++i;
        } else {
            ops.push_back({OpType::Insert, -1, static_cast<int>(j)});
            ++j;
        }
    }
    while (i < oldLines.size()) {
        ops.push_back({OpType::Delete, static_cast<int>(i), -1});
        ++i;
    }
    while (j < newLines.size()) {
        ops.push_back({OpType::Insert, -1, static_cast<int>(j)});
        ++j;
    }
    return ops;
}

void printLine(const std::string& prefix, const Line& line) {
    std::cout << prefix << line.text << "\n";
    if (!line.newline) {
        std::cout << "\\ No newline at end of file\n";
    }
}

void printHunks(const std::vector<Line>& oldLines,
                const std::vector<Line>& newLines) {
    std::vector<Op> ops = buildEditScript(oldLines, newLines);

    std::vector<std::size_t> changes;
    for (std::size_t i = 0; i < ops.size(); ++i) {
        if (ops[i].type != OpType::Equal) {
            changes.push_back(i);
        }
    }
    if (changes.empty()) {
        return;
    }

    std::size_t first = 0;
    while (first < changes.size()) {
        std::size_t last = first;
        // Merge adjacent change groups separated by at most 2*context
        // unchanged lines.
        while (last + 1 < changes.size()
               && changes[last + 1] - changes[last] - 1 <=
                      static_cast<std::size_t>(MAX_GAP)) {
            ++last;
        }

        std::size_t begin = changes[first];
        std::size_t end = changes[last];
        std::size_t contextBefore = std::min<std::size_t>(CONTEXT_LINES, begin);
        begin -= contextBefore;
        std::size_t contextAfter =
            std::min<std::size_t>(CONTEXT_LINES, ops.size() - 1 - end);
        end += contextAfter;

        int oldBefore = 0;
        int newBefore = 0;
        for (std::size_t i = 0; i < begin; ++i) {
            if (ops[i].type == OpType::Equal || ops[i].type == OpType::Delete) {
                ++oldBefore;
            }
            if (ops[i].type == OpType::Equal || ops[i].type == OpType::Insert) {
                ++newBefore;
            }
        }

        int oldCount = 0;
        int newCount = 0;
        for (std::size_t i = begin; i <= end; ++i) {
            if (ops[i].type == OpType::Equal || ops[i].type == OpType::Delete) {
                ++oldCount;
            }
            if (ops[i].type == OpType::Equal || ops[i].type == OpType::Insert) {
                ++newCount;
            }
        }

        int oldStart = oldBefore + (oldCount == 0 ? 0 : 1);
        int newStart = newBefore + (newCount == 0 ? 0 : 1);
        std::cout << "@@ -" << oldStart << "," << oldCount << " +" << newStart
                  << "," << newCount << " @@\n";

        for (std::size_t i = begin; i <= end; ++i) {
            const Op& op = ops[i];
            if (op.type == OpType::Equal) {
                printLine(" ", oldLines[op.oldIndex]);
            } else if (op.type == OpType::Delete) {
                printLine("-", oldLines[op.oldIndex]);
            } else {
                printLine("+", newLines[op.newIndex]);
            }
        }

        first = last + 1;
    }
}

} // namespace

void Diff::print(const FileSet& oldFiles, const FileSet& newFiles) {
    // The union is sorted because FileSet is a std::map.
    std::map<std::string, bool> names;
    for (const auto& entry : oldFiles) {
        names[entry.first] = true;
    }
    for (const auto& entry : newFiles) {
        names[entry.first] = true;
    }

    for (const auto& nameEntry : names) {
        const std::string& name = nameEntry.first;
        auto oldIt = oldFiles.find(name);
        auto newIt = newFiles.find(name);
        bool oldExists = oldIt != oldFiles.end() && oldIt->second.exists;
        bool newExists = newIt != newFiles.end() && newIt->second.exists;

        if (oldExists && newExists && oldIt->second.contents == newIt->second.contents) {
            continue;
        }
        if (!oldExists && !newExists) {
            continue;
        }

        std::cout << "diff --gitlite a/" << name << " b/" << name << "\n";
        std::cout << "--- " << (oldExists ? "a/" + name : "/dev/null") << "\n";
        std::cout << "+++ " << (newExists ? "b/" + name : "/dev/null") << "\n";

        std::vector<Line> oldLines =
            oldExists ? splitLines(oldIt->second.contents) : std::vector<Line>();
        std::vector<Line> newLines =
            newExists ? splitLines(newIt->second.contents) : std::vector<Line>();
        if (oldLines.empty() && newLines.empty()) {
            continue;   // added or removed empty file: header only
        }
        printHunks(oldLines, newLines);
    }
}
