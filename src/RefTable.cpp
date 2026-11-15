#include "../include/RefTable.h"

#include <sstream>

#include "../include/Utils.h"

RefTable::RefTable(const std::string& path) : path_(path) {}

void RefTable::load() {
    entries_.clear();
    if (!Utils::isFile(path_)) {
        return;
    }
    std::istringstream lines(Utils::readContentsAsString(path_));
    std::string line;
    while (std::getline(lines, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        std::string::size_type tab = line.find('\t');
        if (tab == std::string::npos) {
            continue;
        }
        entries_[line.substr(0, tab)] = line.substr(tab + 1);
    }
}

void RefTable::save() const {
    std::ostringstream out;
    for (const auto& entry : entries_) {
        out << entry.first << "\t" << entry.second << "\n";
    }
    Utils::writeContents(path_, out.str());
}

bool RefTable::contains(const std::string& name) const {
    return entries_.find(name) != entries_.end();
}

std::string RefTable::get(const std::string& name) const {
    auto it = entries_.find(name);
    return it == entries_.end() ? std::string() : it->second;
}

void RefTable::set(const std::string& name, const std::string& value) {
    entries_[name] = value;
}

bool RefTable::remove(const std::string& name) {
    return entries_.erase(name) > 0;
}
