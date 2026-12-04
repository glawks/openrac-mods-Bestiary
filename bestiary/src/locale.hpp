// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <filesystem>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace bestiary {

struct LocalePaths {
    std::filesystem::path packaged;
    std::filesystem::path overrides;
};

struct LocalizedEntry {
    std::string name;
    std::string description;
};

struct Locale {
    std::string title;
    std::map<std::string_view, LocalizedEntry, std::less<>> entries;
    std::vector<std::string> warnings;

    const LocalizedEntry& entry(std::string_view id) const;
};

std::string choose_language(std::string_view setting, std::string_view game_language);
Locale load_locale(const LocalePaths& paths, std::string_view language);

} // namespace bestiary
