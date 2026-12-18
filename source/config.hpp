#pragma once

#include "types.hpp"

#include <string>
#include <unordered_map>

namespace vimo {

class ConfigStore {
public:
    AppSettings settings;
    std::unordered_map<std::string, BookState> books;

    void ensureDirectories() const;
    bool load();
    bool save() const;

    BookState& getOrCreateBook(const std::string& path, BookFormat format = BookFormat::Unknown);
    const BookState* findBook(const std::string& path) const;

    static int64_t currentTimestamp();
};

} // namespace vimo
