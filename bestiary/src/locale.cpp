// SPDX-License-Identifier: GPL-3.0-or-later
#include "locale.hpp"
#include "catalog.hpp"
#include "locale_defaults.hpp"
#include "common/json.h"

#include <algorithm>
#include <fstream>
#include <initializer_list>
#include <stdexcept>
#include <utility>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace bestiary {
namespace {

namespace fs = std::filesystem;
using openrac::json::Value;

constexpr std::size_t kMaxLocaleBytes = 256 * 1024;
constexpr std::size_t kNativeNameBytes = 47;
constexpr std::size_t kDescriptionBytes = 1023;

bool ascii_letter(char ch) { return ch >= 'a' && ch <= 'z'; }

std::string language_key(std::string_view input) {
    if (input.size() < 2 || input.size() > 15) {
        return {};
    }
    std::string key(input);
    for (char& ch : key) {
        if (ch >= 'A' && ch <= 'Z') {
            ch = static_cast<char>(ch - 'A' + 'a');
        } else if (ch == '_') {
            ch = '-';
        }
    }
    const std::string_view base = std::string_view(key).substr(0, key.find('-'));
    if (base.size() < 2 || base.size() > 3 ||
        !std::all_of(base.begin(), base.end(), ascii_letter)) {
        return {};
    }
    for (std::size_t i = base.size(); i < key.size();) {
        const auto next = key.find('-', ++i);
        const auto suffix = std::string_view(key).substr(i, next - i);
        if (suffix.size() < 2 || suffix.size() > 8 ||
            !std::all_of(suffix.begin(), suffix.end(),
                         [](char ch) { return ascii_letter(ch) || (ch >= '0' && ch <= '9'); })) {
            return {};
        }
        i = next;
    }
    return key;
}

struct Layer {
    Value json;
    std::string name;
    bool invalid_fields = false;
};

using Layers = std::vector<Layer>;

std::string display_path(const fs::path& path) {
    const auto text = path.u8string();
    return {text.begin(), text.end()};
}

bool locale_document(const Value& root) {
    return root.is_object() &&
           std::all_of(root.members().begin(), root.members().end(), [](const auto& member) {
               const auto& [key, value] = member;
               return (key != "ui" && key != "entries") || value.is_object();
           });
}

void add_file(Layers& layers, Locale& locale, const fs::path& folder, std::string_view language) {
    if (folder.empty()) {
        return;
    }
    const auto path = folder / (std::string(language) + ".json");
    std::error_code status;
    if (!fs::exists(path, status) && !status) {
        return;
    }
    Layer layer{Value{}, display_path(path)};
    std::ifstream stream(path, std::ios::binary | std::ios::ate);
    const auto length = stream.tellg();
    if (length <= 0 || length > static_cast<std::streamoff>(kMaxLocaleBytes)) {
        locale.warnings.push_back(layer.name + ": invalid locale size or unreadable file");
        return;
    }
    std::string text(static_cast<std::size_t>(length), '\0');
    stream.seekg(0);
    if (!stream.read(text.data(), length)) {
        locale.warnings.push_back(layer.name + ": cannot read locale");
        return;
    }
    std::string_view json(text);
    if (json.starts_with("\xEF\xBB\xBF")) {
        json.remove_prefix(3);
    }
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, json.data(),
                            static_cast<int>(json.size()), nullptr, 0) <= 0) {
        locale.warnings.push_back(layer.name + ": invalid UTF-8 locale");
        return;
    }
    std::string error;
    if (!openrac::json::parse(json, layer.json, error) || !locale_document(layer.json)) {
        locale.warnings.push_back(layer.name + ": " +
                                  (error.empty() ? "expected a locale object" : error));
        return;
    }
    layers.push_back(std::move(layer));
}

void add_defaults(Layers& layers, std::string_view language) {
    const auto text = language == "it"
                          ? std::string_view{reinterpret_cast<const char*>(locale_defaults::it),
                                             sizeof(locale_defaults::it)}
                          : std::string_view{reinterpret_cast<const char*>(locale_defaults::en),
                                             sizeof(locale_defaults::en)};
    Layer layer{Value{}, "embedded " + std::string(language) + ".json"};
    std::string error;
    if (!openrac::json::parse(text, layer.json, error)) {
        throw std::runtime_error(layer.name + ": " + error);
    }
    layers.push_back(std::move(layer));
}

std::string lookup(Layers& layers, std::initializer_list<std::string_view> path,
                   std::size_t max_bytes, bool description = false) {
    for (auto& layer : layers) {
        const Value* value = &layer.json;
        for (const auto key : path) {
            if (!value->is_object() && !value->is_null()) {
                layer.invalid_fields = true;
            }
            value = &(*value)[key];
        }
        if (value->is_null()) {
            continue;
        }
        const auto& text = value->string();
        if (value->is_string() && (description || !text.empty()) && text.size() <= max_bytes &&
            std::none_of(text.begin(), text.end(), [description](unsigned char ch) {
                return (ch < 0x20 && !(description && ch == '\n')) || ch == 0x7F;
            })) {
            return text;
        }
        layer.invalid_fields = true;
    }
    return {};
}

} // namespace

const LocalizedEntry& Locale::entry(std::string_view id) const { return entries.at(id); }

std::string choose_language(std::string_view setting, std::string_view game_language) {
    const auto preferred = language_key(setting);
    if (!preferred.empty() && preferred != "auto") {
        return preferred;
    }
    const auto game = language_key(game_language);
    return game.empty() ? "en" : game;
}

Locale load_locale(const LocalePaths& paths, std::string_view language) {
    Locale locale;
    Layers layers;
    const std::string key = choose_language(language, {});
    const auto add_language = [&](std::string_view code) {
        add_file(layers, locale, paths.overrides, code);
        add_file(layers, locale, paths.packaged, code);
        if (code == "en" || code == "it") {
            add_defaults(layers, code);
        }
    };
    add_language(key);
    if (const auto separator = key.find('-'); separator != std::string::npos) {
        const auto base = std::string_view(key).substr(0, separator);
        add_language(base);
        if (base != "en") {
            add_language("en");
        }
    } else if (key != "en") {
        add_language("en");
    }

    locale.title = lookup(layers, {"ui", "title"}, kNativeNameBytes);
    for (const auto& entry : catalog()) {
        locale.entries.emplace(
            entry.id,
            LocalizedEntry{
                lookup(layers, {"entries", entry.id, "name"}, kNativeNameBytes),
                lookup(layers, {"entries", entry.id, "description"}, kDescriptionBytes, true),
            });
    }
    for (const auto& layer : layers) {
        if (layer.invalid_fields) {
            locale.warnings.push_back(layer.name + ": ignored invalid locale values");
        }
    }
    return locale;
}

} // namespace bestiary
