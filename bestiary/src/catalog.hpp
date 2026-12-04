// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <span>
#include <string_view>

namespace bestiary {

struct Model {
    int level;
    int moby_class;
};

struct Entry {
    std::string_view id;
    std::string_view name_en, name_it;
    std::string_view summary_en, summary_it;
    std::string_view tip_en, tip_it;
    bool boss;
    std::span<const int> levels;
    std::span<const Model> models;
};

std::span<const Entry> catalog();

}  // namespace bestiary
