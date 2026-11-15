#include "../include/WorkingTree.h"

#include <dirent.h>
#include <sys/stat.h>

#include <algorithm>
#include <cstdio>

#include "../include/Utils.h"

const char* const WorkingTree::METADATA_DIR = ".gitlite";

namespace {

bool statIsRegular(const std::string& path) {
    struct stat info;
    return stat(path.c_str(), &info) == 0 && S_ISREG(info.st_mode);
}

} // namespace

std::vector<std::string> WorkingTree::plainFiles() {
    std::vector<std::string> files;
    DIR* dir = opendir(".");
    if (dir == nullptr) {
        return files;
    }
    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        std::string name(entry->d_name);
        if (name == "." || name == ".." || name == METADATA_DIR) {
            continue;
        }
        // Do not trust d_type: some mounted filesystems report DT_UNKNOWN.
        if (statIsRegular(name)) {
            files.push_back(name);
        }
    }
    closedir(dir);
    std::sort(files.begin(), files.end());
    return files;
}

bool WorkingTree::exists(const std::string& name) {
    return Utils::exists(name);
}

bool WorkingTree::isFile(const std::string& name) {
    return statIsRegular(name);
}

std::string WorkingTree::read(const std::string& name) {
    return Utils::readContentsAsString(name);
}

void WorkingTree::write(const std::string& name, const std::string& contents) {
    Utils::writeContents(name, contents);
}

void WorkingTree::remove(const std::string& name) {
    if (statIsRegular(name)) {
        std::remove(name.c_str());
    }
}
