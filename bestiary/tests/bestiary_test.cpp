// SPDX-License-Identifier: GPL-3.0-or-later
#include "catalog.hpp"
#include "portraits.hpp"

#include <openrac/openrac_mod.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <set>
#include <string>
#include <vector>

extern "C" int openrac_mod_load(const openrac_api*, openrac_mod*);
extern "C" void openrac_mod_unload();

namespace {

namespace fs = std::filesystem;

void require(bool valid, const char* message) {
    if (!valid) {
        std::cerr << message << '\n';
        std::exit(1);
    }
}

struct TestPage {
    std::uint32_t flags = 0;
    openrac_ui_fn callback = nullptr;
    void* user = nullptr;
    std::string title;
    std::string article;
    unsigned article_calls = 0;
    std::vector<std::string> rows;
    int cursor = 0;
    bool preview = false;
};

struct Fixture {
    static inline Fixture* active = nullptr;
    openrac_api api{};
    std::vector<TestPage> pages;
    std::string root_en, root_it;
    int root = -1;
    int shown = -1;
    int target = -1;
    bool italian;

    explicit Fixture(const char* disc, bool use_italian) : italian(use_italian) {
        active = this;
        api.size = sizeof(api);
        api.api_major = 1;
        api.api_minor = 43;
        api.game = "rac1";
        api.version = disc;
        api.plugins_folder = +[](char*, uint32_t) { return 0; };
        api.log = +[](openrac_mod*, int, const char*) {};
        api.fail = +[](openrac_mod*, const char* err) { std::cerr << err << '\n'; };
        api.game_language = +[](char* code, uint32_t size) {
            if (size >= 3) {
                std::memcpy(code, active->italian ? "it" : "en", 3);
            }
            return 2;
        };
        api.level_name = +[](int level) -> const char* {
            constexpr static const char* names[] = {
                "Veldin", "Novalis",       "Aridia",       "Kerwan",         "Eudora",
                "Rilgar", "Blarg Station", "Umbris",       "Batalia",        "Gaspar",
                "Orxon",  "Pokitaru",      "Hoven",        "Gemlik Base",    "Oltanis",
                "Quartu", "Kalebo III",    "Drek's Fleet", "Veldin (final)",
            };
            return level >= 0 && level < 19 ? names[level] : nullptr;
        };
        api.ui_page = +[](openrac_mod*, uint32_t flags, openrac_ui_fn fn, void* user) {
            TestPage page;
            page.flags = flags;
            page.callback = fn;
            page.user = user;
            const auto id = static_cast<int>(active->pages.size());
            active->pages.push_back(std::move(page));
            return id;
        };
        api.ui_pause_root_item = +[](openrac_mod*, const char* en, const char* it, int page) {
            active->root = page;
            active->root_en = en;
            active->root_it = it;
            return OPENRAC_HOOK_OK;
        };
        api.ui_pause_preview = +[](openrac_mod*, int page, int) {
            active->pages.at(static_cast<std::size_t>(page)).preview = true;
            return OPENRAC_HOOK_OK;
        };
        api.ui_pause_article = +[](openrac_mod*, int page, const char* text) {
            auto& current = active->pages.at(static_cast<std::size_t>(page));
            current.article = text;
            ++current.article_calls;
            require(current.article.size() <= 1023, "Native article overflow");
            return OPENRAC_HOOK_OK;
        };
        api.overlay_image_create = +[](openrac_mod*, const openrac_overlay_image*) { return 7; };
        api.overlay_image_destroy = +[](openrac_mod*, int) { return OPENRAC_HOOK_OK; };
        api.ui_open = +[](openrac_mod*, int page) {
            active->target = page;
            return OPENRAC_HOOK_OK;
        };
        api.ui_set = +[](openrac_mod*, int page, const openrac_ui_content* body) {
            auto& current = active->pages.at(static_cast<std::size_t>(page));
            current.title = body->title;
            current.rows.clear();
            const std::uint32_t max = (current.flags & OPENRAC_UI_LONG_LIST) != 0
                                          ? OPENRAC_UI_LONG_ITEMS_MAX
                                          : OPENRAC_UI_ITEMS_MAX;
            require(body->item_count <= max, "Native page overflow");
            require(current.title.size() <= OPENRAC_UI_TEXT_MAX, "Native title overflow");
            for (std::size_t i = 0; i < body->item_count; ++i) {
                current.rows.emplace_back(body->items[i].label);
                require(body->items[i].kind == OPENRAC_UI_BUTTON, "List rows are selectable");
                require(current.rows.back().size() <= OPENRAC_UI_TEXT_MAX, "Native row overflow");
            }
            return OPENRAC_HOOK_OK;
        };
        api.ui_cursor = +[](openrac_mod*, int page, int item) {
            auto& cursor = active->pages.at(static_cast<std::size_t>(page)).cursor;
            if (item >= 0) {
                cursor = item;
            }
            return cursor;
        };
    }

    ~Fixture() { openrac_mod_unload(); }

    const TestPage& page() const { return pages.at(static_cast<std::size_t>(shown)); }

    void event(std::uint32_t kind, int item = -1) {
        const auto& current = page();
        openrac_ui_event event{sizeof(openrac_ui_event), kind, item, 0, 0, current.cursor};
        current.callback(current.user, shown, &event);
    }

    void show(int page) {
        if (shown >= 0) {
            event(OPENRAC_UI_HIDE);
        }
        shown = page;
        target = -1;
        event(OPENRAC_UI_SHOW);
    }
};

void check_card(const Fixture& fixture, const bestiary::Entry& entry, bool italian) {
    const auto& article = fixture.page().article;
    const auto summary = italian ? entry.summary_it : entry.summary_en;
    const auto tip = italian ? entry.tip_it : entry.tip_en;
    const auto summary_heading = std::string(italian ? "Comportamento\t" : "Behavior\t");
    const auto planet_heading = std::string(italian ? "\nPianeti\t" : "\nPlanets\t");
    const auto tip_heading = std::string(italian ? "\nConsiglio\t" : "\nTip\t");
    const auto start = summary_heading + std::string(summary) + planet_heading;
    require(article.starts_with(start),
            "The complete description and location should share one article");
    require(article.ends_with(tip_heading + std::string(tip)),
            "The complete combat tip must be available with the other sections");
    require(article.size() > start.size() + tip_heading.size() + tip.size(),
            "Each article should list at least one planet");
    require(std::count(article.begin(), article.end(), '\n') == 2,
            "The three story blocks have one line break between them");
}

void menus(const char* disc, bool italian) {
    Fixture fixture(disc, italian);
    require(openrac_mod_load(&fixture.api, nullptr) == 0, "Load failed on a supported disc");
    require(fixture.pages.size() == 1 && fixture.root == 0 && fixture.root_en == "Bestiary" &&
                fixture.root_it == "Bestiario",
            "The root entry must open the catalog directly");
    fixture.show(0);
    require(fixture.page().title == (italian ? "Bestiario" : "Bestiary"),
            "The catalog title must match the game language");
    require((fixture.page().flags & OPENRAC_UI_LONG_LIST) != 0 &&
                (fixture.page().flags & OPENRAC_UI_OWN_BACK) == 0 && fixture.page().preview,
            "The catalog must use the continuous list, portrait and game's native back behavior");
    const auto rows = fixture.page().rows;
    require(rows.size() == bestiary::catalog().size(),
            "The entire catalog must fit in one scrollable list without paging rows");

    std::set<std::string> seen;
    bool seen_boss = false;
    int earliest_level = -1;
    for (std::size_t slot = 0; slot < rows.size(); ++slot) {
        const unsigned articles = fixture.page().article_calls;
        fixture.pages[0].cursor = static_cast<int>(slot);
        fixture.event(OPENRAC_UI_FRAME);
        require(fixture.page().article_calls == articles + (slot != 0 ? 1u : 0u),
                "The article should update once when the highlight moves");
        const auto behavior = italian ? "Comportamento\t" : "Behavior\t";
        const auto entry = std::find_if(
            bestiary::catalog().begin(), bestiary::catalog().end(), [&](const auto& entry) {
                const auto name = italian ? entry.name_it : entry.name_en;
                const auto summary = italian ? entry.summary_it : entry.summary_en;
                return name == rows[slot] &&
                       fixture.page().article.starts_with(std::string(behavior) +
                                                          std::string(summary) + "\n");
            });
        require(entry != bestiary::catalog().end(), "Every list row must describe its enemy");
        require(seen.insert(std::string(entry->id)).second, "A catalog title is duplicated");
        if (entry->boss != seen_boss) {
            require(entry->boss, "Bosses must follow regular enemies");
            seen_boss = true;
            earliest_level = -1;
        }
        const int level = *std::min_element(entry->levels.begin(), entry->levels.end());
        require(level >= earliest_level, "Each group must follow campaign order");
        earliest_level = level;
        check_card(fixture, *entry, italian);

        const unsigned latest = fixture.page().article_calls;
        fixture.event(OPENRAC_UI_FRAME);
        fixture.event(OPENRAC_UI_CHOOSE, static_cast<int>(slot));
        require(fixture.shown == 0 && fixture.page().rows == rows &&
                    fixture.page().article_calls == latest && fixture.target == -1,
                "Continuing to read and pressing Cross should stay on the same list");
    }
    require(seen_boss, "The same list must contain the bosses");
    const int remembered = fixture.page().cursor;
    const std::string last_card = fixture.page().article;
    fixture.event(OPENRAC_UI_HIDE);
    fixture.shown = -1;
    fixture.pages[0].cursor = 0; // the native menu started again at the first row
    fixture.show(0);
    require(fixture.page().cursor == remembered && fixture.page().article == last_card,
            "Reopening must keep the last highlighted enemy");
}

int audit(const fs::path& levels, const fs::path& cache) {
    int failures = 0;
    for (const auto& entry : bestiary::catalog()) {
        const auto portrait = bestiary::load_portrait(levels, cache, entry);
        int visible = 0;
        for (std::size_t i = 3; i < portrait.pixels.size(); i += 4) {
            visible += portrait.pixels[i] != 0;
        }
        if (visible < 100) {
            ++failures;
            std::cerr << entry.id << "\tMissing or empty\t" << portrait.error << '\n';
        } else {
            std::cout << entry.id << '\t' << visible << '\n';
        }
    }
    return failures == 0 ? 0 : 1;
}

} // namespace

int wmain(int argc, wchar_t** argv) {
    if (argc == 3) {
        return audit(argv[1], argv[2]);
    }
    menus("pal", true);
    menus("ntsc", false);
    std::cout << "Bestiary menu and catalog checks passed\n";
}
