// SPDX-License-Identifier: GPL-3.0-or-later
#include "catalog.hpp"
#include "locale.hpp"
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

fs::path plugins_dir(const openrac_api& api) {
    std::array<char, 4096> path{};
    if (api.plugins_folder(path.data(), static_cast<std::uint32_t>(path.size())) <= 0) {
        return {};
    }
    return owned_model_raster::utf8_path(path.data());
}

fs::path cache_dir(const fs::path& plugins, std::string_view version) {
    return plugins.empty() ? fs::path{} : plugins.parent_path() / "bestiary-cache" / version;
}

LocalePaths locale_paths(const openrac_api& api, openrac_mod* mod, const fs::path& plugins) {
    const char* data = api.data_dir != nullptr ? api.data_dir(mod) : nullptr;
    return {
        plugins.empty() ? fs::path{} : plugins / "bestiary" / "locales",
        data == nullptr || *data == '\0' ? fs::path{}
                                         : owned_model_raster::utf8_path(data) / "locales",
    };
}

class Bestiary {
  public:
    Bestiary(const openrac_api& api, openrac_mod* mod, const fs::path& plugins)
        : api_(api), mod_(mod), paths_(locale_paths(api, mod, plugins)),
          portraits_(owned_model_raster::levels_for_process(api.version),
                     cache_dir(plugins, api.version)) {}

    void load() {
        list_ = api_.ui_page(mod_, OPENRAC_UI_LONG_LIST, dispatch, this);
        if (list_ < 0) {
            throw std::runtime_error("OpenRAC could not register the Bestiary's native pause page");
        }
        reload_locale(true);
        if (api_.ui_pause_preview(mod_, list_, -1) != OPENRAC_HOOK_OK) {
            throw std::runtime_error("OpenRAC could not register the Bestiary's portrait pane");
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

    void reload_locale(bool registering = false) {
        std::array<char, 32> game_language{};
        api_.game_language(game_language.data(), static_cast<std::uint32_t>(game_language.size()));
        const char* setting =
            api_.setting_string != nullptr ? api_.setting_string(mod_, "language") : nullptr;
        const auto key = choose_language(setting != nullptr ? setting : "", game_language.data());
        const std::string old_title = locale_.title;
        locale_ = load_locale(paths_, key);
        for (const auto& warning : locale_.warnings) {
            api_.log(mod_, OPENRAC_LOG_WARN, warning.c_str());
        }
        if (registering || locale_.title != old_title) {
            const auto code =
                api_.ui_pause_root_item(mod_, locale_.title.c_str(), locale_.title.c_str(), list_);
            if (code != OPENRAC_HOOK_OK && (registering || code != OPENRAC_HOOK_TOO_LATE)) {
                throw std::runtime_error(
                    "OpenRAC could not register the Bestiary's localized pause entry");
            }
        }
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
            return locale_.entry(a->id).name < locale_.entry(b->id).name;
        });

        std::vector<std::string> rows;
        rows.reserve(entries_.size());
        for (const Entry* entry : entries_) {
            rows.push_back(locale_.entry(entry->id).name);
        }
        set(locale_.title, rows);
        const auto previous = std::find(entries_.begin(), entries_.end(), last_entry_);
        const int desired =
            previous == entries_.end() ? 0 : static_cast<int>(previous - entries_.begin());
        const int cursor = api_.ui_cursor(mod_, list_, desired);
        update_highlight(cursor, true);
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
        const auto& article = locale_.entry(entry->id).description;
        // A blank card still uses the description panel and its Back-only footer.
        if (api_.ui_pause_article(mod_, list_, article.empty() ? " " : article.c_str()) !=
            OPENRAC_HOOK_OK) {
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
            reload_locale();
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
    const LocalePaths paths_;
    Locale locale_;
    Portraits portraits_;
    std::vector<const Entry*> entries_;
    const Entry* last_entry_ = nullptr;
    const Entry* portrait_entry_ = nullptr;
    int list_ = -1;
    int image_ = -1;
};

std::unique_ptr<Bestiary> bestiary;

} // namespace
} // namespace bestiary

extern "C" {
OPENRAC_MOD_DEFINE("bestiary", "0.2.0")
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
        auto instance =
            std::make_unique<bestiary::Bestiary>(*api, mod, bestiary::plugins_dir(*api));
        instance->load();
        bestiary::bestiary = std::move(instance);
        return 0;
    } catch (const std::exception& error) {
        api->fail(mod, error.what());
        return 1;
    }
}

extern "C" OPENRAC_MOD_EXPORT void openrac_mod_unload() { bestiary::bestiary.reset(); }
