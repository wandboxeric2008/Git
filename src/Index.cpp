#include "../include/Index.h"

#include <sstream>

#include "../include/Utils.h"

Index::Index(const std::string& path) : path_(path) {}

void Index::load() {
    additions_.clear();
    removals_.clear();
    if (!Utils::isFile(path_)) {
        return;
    }

    std::istringstream lines(Utils::readContentsAsString(path_));
    std::string line;
    while (std::getline(lines, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.size() < 2) {
            continue;
        }
        if (line[0] == 'A' && line.size() > 2 && line[1] == '\t') {
            std::string rest = line.substr(2);
            std::string::size_type tab = rest.find('\t');
            if (tab != std::string::npos) {
                additions_[rest.substr(tab + 1)] = rest.substr(0, tab);
            }
        } else if (line[0] == 'R' && line.size() > 2 && line[1] == '\t') {
            removals_.insert(line.substr(2));
        }
    }
}

void Index::save() const {
    std::ostringstream out;
    for (const auto& addition : additions_) {
        out << "A\t" << addition.second << "\t" << addition.first << "\n";
    }
    for (const std::string& removal : removals_) {
        out << "R\t" << removal << "\n";
    }
    Utils::writeContents(path_, out.str());
}

void Index::clear() {
    additions_.clear();
    removals_.clear();
}

bool Index::isStaged(const std::string& name) const {
    return additions_.find(name) != additions_.end();
}

bool Index::isRemoved(const std::string& name) const {
    return removals_.find(name) != removals_.end();
}

std::string Index::stagedBlob(const std::string& name) const {
    auto it = additions_.find(name);
    return it == additions_.end() ? std::string() : it->second;
}

void Index::stage(const std::string& name, const std::string& blobId) {
    additions_[name] = blobId;
    removals_.erase(name);
}

void Index::markRemoved(const std::string& name) {
    removals_.insert(name);
    additions_.erase(name);
}

void Index::unstage(const std::string& name) {
    additions_.erase(name);
    removals_.erase(name);
}
