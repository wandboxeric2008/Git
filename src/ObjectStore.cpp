#include "../include/ObjectStore.h"

#include <algorithm>
#include <cstddef>
#include <dirent.h>
#include <sys/stat.h>

#include "../include/Utils.h"

namespace {

std::string serializeObject(const std::string& type, const std::string& payload) {
    return type + " " + std::to_string(payload.size()) + "\n" + payload;
}

bool isDirectoryEntry(const std::string& path) {
    struct stat info;
    return stat(path.c_str(), &info) == 0 && S_ISDIR(info.st_mode);
}

} // namespace

ObjectStore::ObjectStore(const std::string& directory) : directory_(directory) {}

std::string ObjectStore::hashOf(const std::string& type, const std::string& payload) {
    return Utils::sha1(serializeObject(type, payload));
}

std::string ObjectStore::blobId(const std::string& content) {
    return hashOf("blob", content);
}

std::string ObjectStore::pathFor(const std::string& id) const {
    if (id.size() != static_cast<std::size_t>(Utils::UID_LENGTH)) {
        return "";
    }
    return Utils::join(directory_, id.substr(0, 2), id.substr(2));
}

bool ObjectStore::contains(const std::string& id) const {
    std::string path = pathFor(id);
    return !path.empty() && Utils::isFile(path);
}

std::string ObjectStore::write(const std::string& type, const std::string& payload) {
    std::string serialized = serializeObject(type, payload);
    std::string id = Utils::sha1(serialized);
    std::string path = pathFor(id);
    // Rewriting an identical object is harmless and keeps the code simple.
    Utils::writeContents(path, serialized);
    return id;
}

std::string ObjectStore::writeBlob(const std::string& content) {
    return write("blob", content);
}

std::string ObjectStore::writeTree(const std::string& payload) {
    return write("tree", payload);
}

std::string ObjectStore::writeCommit(const std::string& payload) {
    return write("commit", payload);
}

bool ObjectStore::read(const std::string& id, std::string& type,
                       std::string& payload) const {
    std::string path = pathFor(id);
    if (path.empty() || !Utils::isFile(path)) {
        return false;
    }
    std::vector<unsigned char> bytes = Utils::readContents(path);
    std::string serialized(bytes.begin(), bytes.end());

    std::string::size_type space = serialized.find(' ');
    std::string::size_type newline = serialized.find('\n');
    if (space == std::string::npos || newline == std::string::npos || space > newline) {
        return false;
    }
    type = serialized.substr(0, space);
    payload = serialized.substr(newline + 1);
    return true;
}

std::vector<std::string> ObjectStore::ids() const {
    std::vector<std::string> result;
    DIR* dir = opendir(directory_.c_str());
    if (dir == nullptr) {
        return result;
    }
    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        std::string name(entry->d_name);
        if (name.size() != 2) {
            continue;
        }
        std::string subdirectory = Utils::join(directory_, name);
        if (!isDirectoryEntry(subdirectory)) {
            continue;
        }
        DIR* sub = opendir(subdirectory.c_str());
        if (sub == nullptr) {
            continue;
        }
        struct dirent* file;
        while ((file = readdir(sub)) != nullptr) {
            std::string suffix(file->d_name);
            if (suffix.size() == 38) {
                result.push_back(name + suffix);
            }
        }
        closedir(sub);
    }
    closedir(dir);
    std::sort(result.begin(), result.end());
    return result;
}

void ObjectStore::copyTo(ObjectStore& destination) const {
    for (const std::string& id : ids()) {
        if (destination.contains(id)) {
            continue;
        }
        std::string type;
        std::string payload;
        if (read(id, type, payload)) {
            Utils::writeContents(destination.pathFor(id),
                                 serializeObject(type, payload));
        }
    }
}
