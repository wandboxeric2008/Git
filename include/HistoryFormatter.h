#ifndef HISTORYFORMATTER_H
#define HISTORYFORMATTER_H

#include <string>

#include "Commit.h"

/**
 * Rendering of commits for `log`, `global-log` and `show`.
 */
class HistoryFormatter {
public:
    /** "EEE MMM dd HH:mm:ss yyyy Z" in the local time zone. */
    static std::string formatDate(long long timestamp);

    /** One complete log entry, including the "===" separator and the
     *  trailing blank line. */
    static void printEntry(const Commit& commit);
};

#endif // HISTORYFORMATTER_H
