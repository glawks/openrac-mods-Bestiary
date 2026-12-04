// SPDX-License-Identifier: GPL-3.0-or-later
#include "catalog.hpp"
#include "portraits.hpp"
#include "../../shared/owned-model-raster/raster.hpp"

#include <openrac/openrac_mod.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <filesystem>
#include <format>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace bestiary {
namespace {

namespace fs = std::filesystem;

fs::path cache_dir(const openrac_api& api) {
    std::array<char, 4096> path{};
    if (api.plugins_folder(path.data(), static_cast<std::uint32_t>(path.size())) <= 0) {
        return {};
    }
    return owned_model_raster::utf8_path(path.data()).parent_path() / "bestiary-cache" /
           api.version;
}

class Bestiary {
  public:
    Bestiary(const openrac_api& api, openrac_mod* mod)
        : api_(api), mod_(mod),
          portraits_(owned_model_raster::levels_for_process(api.version), cache_dir(api)) {}

    void load() {
        list_ = api_.ui_page(mod_, OPENRAC_UI_LONG_LIST, dispatch, this);
        if (list_ < 0 ||
            api_.ui_pause_root_item(mod_, "Bestiary", "Bestiario", list_) != OPENRAC_HOOK_OK ||
            api_.ui_pause_preview(mod_, list_, -1) != OPENRAC_HOOK_OK) {
            throw std::runtime_error("OpenRAC could not register the Bestiary's native pause page");
        }
        show_list();
    }

  private:
    static void dispatch(void* user, int page, const openrac_ui_event* event) noexcept {
        auto& self = *static_cast<Bestiary*>(user);
        try {
            self.event(page, *event);
        } catch (const std::exception& failure) {
            self.api_.log(self.mod_, OPENRAC_LOG_WARN, failure.what());
        }
    }

    std::string_view label(std::string_view en, std::string_view it) const {
        return italian_ ? it : en;
    }

    void update_language() {
        char code[3] = {};
        api_.game_language(code, sizeof(code));
        italian_ = std::string_view(code) == "it";
    }

    void set(std::string_view title, const std::vector<std::string>& rows) {
        const std::string owned_title(title);
        std::vector<openrac_ui_item> items;
        items.reserve(rows.size());
        for (const auto& row : rows) {
            items.push_back({OPENRAC_UI_BUTTON, 0, row.c_str(), nullptr, 0, 0});
        }
        const openrac_ui_content page_content{
            sizeof(openrac_ui_content),
            owned_title.c_str(),
            items.data(),
            static_cast<std::uint32_t>(items.size()),
            nullptr,
            0,
        };
        api_.ui_set(mod_, list_, &page_content);
    }

    void show_list() {
        update_language();
        entries_.clear();
        for (const Entry& entry : catalog()) {
            entries_.push_back(&entry);
        }
        std::stable_sort(entries_.begin(), entries_.end(), [this](const Entry* a, const Entry* b) {
            if (a->boss != b->boss) {
                return !a->boss;
            }
            const auto first = [](const Entry* entry) {
                const auto level = std::min_element(entry->levels.begin(), entry->levels.end());
                return level == entry->levels.end() ? std::numeric_limits<int>::max() : *level;
            };
            const int a_first = first(a), b_first = first(b);
            if (a_first != b_first) {
                return a_first < b_first;
            }
            return label(a->name_en, a->name_it) < label(b->name_en, b->name_it);
        });

        std::vector<std::string> rows;
        rows.reserve(entries_.size());
        for (const Entry* entry : entries_) {
            rows.emplace_back(label(entry->name_en, entry->name_it));
        }
        set(label("Bestiary", "Bestiario"), rows);
        const auto previous = std::find(entries_.begin(), entries_.end(), last_entry_);
        const int desired =
            previous == entries_.end() ? 0 : static_cast<int>(previous - entries_.begin());
        const int cursor = api_.ui_cursor(mod_, list_, desired);
        update_highlight(cursor, true);
    }

    std::string planets(const Entry& entry) const {
        std::vector<std::string_view> visited;
        for (const int level : entry.levels) {
            const auto name = planet_name(level);
            if (name.empty() || std::find(visited.begin(), visited.end(), name) != visited.end()) {
                continue;
            }
            visited.emplace_back(name);
        }
        if (visited.empty()) {
            return {};
        }
        std::string detail;
        for (const auto name : visited) {
            if (name != visited.front()) {
                detail += ", ";
            }
            detail += name;
        }
        return detail;
    }

    std::string_view planet_name(int level) const {
        if (italian_) {
            switch (level) {
            case 6:
                return "Stazione Blarg";
            case 13:
                return "Base Gemlik";
            case 17:
                return "Flotta di Drek";
            case 18:
                return "Veldin (finale)";
            }
        }
        const char* name = api_.level_name(level);
        return name != nullptr ? name : "";
    }

    std::string entry_article(const Entry& entry) const {
        std::string article;
        const auto section = [&](std::string_view heading, std::string_view body) {
            if (body.empty()) {
                return;
            }
            if (!article.empty()) {
                article += '\n';
            }
            article.append(heading);
            article += '\t';
            article.append(body);
        };
        section(label("Behavior", "Comportamento"), label(entry.summary_en, entry.summary_it));
        section(label("Planets", "Pianeti"), planets(entry));
        section(label("Tip", "Consiglio"), label(entry.tip_en, entry.tip_it));
        return article;
    }

    void update_highlight(int cursor, bool refresh_article = false) {
        const auto row = static_cast<std::size_t>(cursor);
        if (cursor < 0 || row >= entries_.size()) {
            return;
        }
        const auto* entry = entries_[row];
        if (entry != portrait_entry_) {
            release_image();
            last_entry_ = portrait_entry_ = entry;
            portraits_.request(entry);
        } else if (!refresh_article) {
            return;
        }
        const auto article = entry_article(*entry);
        if (api_.ui_pause_article(mod_, list_, article.c_str()) != OPENRAC_HOOK_OK) {
            throw std::runtime_error("OpenRAC could not display the Bestiary article");
        }
    }

    void release_image() {
        if (image_ >= 0) {
            api_.ui_pause_preview(mod_, list_, -1);
            api_.overlay_image_destroy(mod_, image_);
            image_ = -1;
        }
    }

    void draw_portrait() {
        if (portrait_entry_ == nullptr || image_ >= 0) {
            return;
        }
        const auto result = portraits_.take(*portrait_entry_);
        if (!result) {
            return;
        }
        if (result->pixels.empty()) {
            const auto message =
                std::format("Portrait {} unavailable: {}", portrait_entry_->id, result->error);
            api_.log(mod_, OPENRAC_LOG_WARN, message.c_str());
            return;
        }
        const openrac_overlay_image portrait{
            sizeof(openrac_overlay_image), Portrait::side, Portrait::side, result->pixels.data(),
            OPENRAC_OVERLAY_IMAGE_SMOOTH,
        };
        const int image = api_.overlay_image_create(mod_, &portrait);
        if (image >= 0) {
            if (api_.ui_pause_preview(mod_, list_, image) == OPENRAC_HOOK_OK) {
                image_ = image;
            } else {
                api_.overlay_image_destroy(mod_, image);
            }
        }
    }

    void event(int page, const openrac_ui_event& event) {
        if (page != list_) {
            return;
        }
        if (event.kind == OPENRAC_UI_SHOW) {
            show_list();
        } else if (event.kind == OPENRAC_UI_FRAME) {
            update_highlight(event.cursor);
            draw_portrait();
        } else if (event.kind == OPENRAC_UI_HIDE) {
            release_image();
            portrait_entry_ = nullptr;
            portraits_.request(nullptr);
        }
    }

    const openrac_api& api_;
    openrac_mod* mod_;
    Portraits portraits_;
    std::vector<const Entry*> entries_;
    const Entry* last_entry_ = nullptr;
    const Entry* portrait_entry_ = nullptr;
    int list_ = -1;
    int image_ = -1;
    bool italian_ = false;
};

std::unique_ptr<Bestiary> bestiary;

} // namespace
} // namespace bestiary

extern "C" {
OPENRAC_MOD_DEFINE("bestiary", "0.1.0")
}

extern "C" OPENRAC_MOD_EXPORT int openrac_mod_load(const openrac_api* api, openrac_mod* mod) {
    if (api == nullptr ||
        api->size < offsetof(openrac_api, ui_pause_article) + sizeof(api->ui_pause_article) ||
        api->api_major != 1 || api->api_minor < 43 || api->ui_pause_article == nullptr) {
        return 1;
    }
    try {
        if (api->game == nullptr || api->version == nullptr ||
            std::string_view(api->game) != "rac1" ||
            (std::string_view(api->version) != "pal" && std::string_view(api->version) != "ntsc")) {
            throw std::runtime_error("Bestiary supports Ratchet & Clank PAL v2.00 and NTSC-U");
        }
        auto instance = std::make_unique<bestiary::Bestiary>(*api, mod);
        instance->load();
        bestiary::bestiary = std::move(instance);
        return 0;
    } catch (const std::exception& error) {
        api->fail(mod, error.what());
        return 1;
    }
}

extern "C" OPENRAC_MOD_EXPORT void openrac_mod_unload() { bestiary::bestiary.reset(); }
