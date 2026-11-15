#include "../include/HistoryFormatter.h"

#include <ctime>
#include <iostream>

std::string HistoryFormatter::formatDate(long long timestamp) {
    std::time_t seconds = static_cast<std::time_t>(timestamp);
    std::tm* local = std::localtime(&seconds);
    if (local == nullptr) {
        return "";
    }
    char buffer[64] = {0};
    // %d is zero padded, which the required format asks for.
    std::strftime(buffer, sizeof(buffer), "%a %b %d %H:%M:%S %Y %z", local);
    return std::string(buffer);
}

void HistoryFormatter::printEntry(const Commit& commit) {
    std::cout << "===\n";
    std::cout << "commit " << commit.id << "\n";
    if (commit.isMerge()) {
        std::cout << "Merge: " << commit.parents[0].substr(0, 7) << " "
                  << commit.parents[1].substr(0, 7) << "\n";
    }
    std::cout << "Date: " << formatDate(commit.timestamp) << "\n";
    std::cout << commit.message << "\n\n";
}
