// SPDX-License-Identifier: GPL-3.0-or-later
#include "catalog.hpp"
#include "locale.hpp"
#include "portraits.hpp"

#include <openrac/openrac_mod.h>

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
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
    std::string plugins, data, setting;
    std::vector<std::string> warnings;
    int root = -1;
    int shown = -1;
    int target = -1;
    bool italian;
    bool legacy_root = false;

    explicit Fixture(const char* disc, bool use_italian) : italian(use_italian) {
        active = this;
        api.size = sizeof(api);
        api.api_major = 1;
        api.api_minor = 43;
        api.game = "rac1";
        api.version = disc;
        api.plugins_folder = +[](char* out, uint32_t size) {
            const auto& folder = active->plugins;
            if (folder.empty() || folder.size() >= size) {
                return 0;
            }
            std::memcpy(out, folder.c_str(), folder.size() + 1);
            return static_cast<int>(folder.size());
        };
        api.data_dir = +[](openrac_mod*) { return active->data.c_str(); };
        api.setting_string = +[](openrac_mod*, const char*) { return active->setting.c_str(); };
        api.log = +[](openrac_mod*, int severity, const char* text) {
            if (severity == OPENRAC_LOG_WARN) {
                active->warnings.emplace_back(text);
            }
        };
        api.fail = +[](openrac_mod*, const char* err) { std::cerr << err << '\n'; };
        api.game_language = +[](char* code, uint32_t size) {
            if (size >= 3) {
                std::memcpy(code, active->italian ? "it" : "en", 3);
            }
            return 2;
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
            if (active->legacy_root && active->root >= 0) {
                return OPENRAC_HOOK_TOO_LATE;
            }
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

void menus(const char* disc, bool italian) {
    Fixture fixture(disc, italian);
    const auto locale = bestiary::load_locale({}, italian ? "it" : "en");
    require(openrac_mod_load(&fixture.api, nullptr) == 0, "Load failed on a supported disc");
    require(fixture.pages.size() == 1 && fixture.root == 0 && fixture.root_en == locale.title &&
                fixture.root_it == locale.title,
            "The localized root entry must open the catalog directly");
    fixture.show(0);
    require(!locale.title.empty() && fixture.page().title == locale.title,
            "The catalog title must match the game language");
    require((fixture.page().flags & OPENRAC_UI_LONG_LIST) != 0 &&
                (fixture.page().flags & OPENRAC_UI_OWN_BACK) == 0 && fixture.page().preview,
            "The catalog must use the continuous list, portrait and game's native back behavior");
    const auto rows = fixture.page().rows;
    require(rows.size() == bestiary::catalog().size(),
            "The entire catalog must fit in one scrollable list without paging rows");

    std::set<std::string> seen;
    const std::set<std::string> blank_cards{
        "bomb-plant", "pollution-tanker", "spiderbot", "fleet-turret"};
    bool seen_boss = false;
    int earliest_level = -1;
    for (std::size_t slot = 0; slot < rows.size(); ++slot) {
        const unsigned articles = fixture.page().article_calls;
        fixture.pages[0].cursor = static_cast<int>(slot);
        fixture.event(OPENRAC_UI_FRAME);
        require(fixture.page().article_calls == articles + (slot != 0 ? 1u : 0u),
                "The article should update once when the highlight moves");
        const auto entry = std::find_if(
            bestiary::catalog().begin(), bestiary::catalog().end(), [&](const auto& entry) {
                const auto& text = locale.entry(entry.id);
                const std::string_view expected =
                    text.description.empty() ? std::string_view(" ") : text.description;
                return text.name == rows[slot] && fixture.page().article == expected;
            });
        require(entry != bestiary::catalog().end(),
                "Each list row must show the localized card for the highlighted enemy");
        require(locale.entry(entry->id).description.empty() ==
                    blank_cards.contains(std::string(entry->id)),
                "Only entries without a description in the report should be blank");
        require(seen.insert(std::string(entry->id)).second, "A catalog title is duplicated");
        if (entry->boss != seen_boss) {
            require(entry->boss, "Bosses must follow regular enemies");
            seen_boss = true;
            earliest_level = -1;
        }
        const int level = *std::min_element(entry->levels.begin(), entry->levels.end());
        require(level >= earliest_level, "Each group must follow campaign order");
        earliest_level = level;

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

void write_text(const fs::path& file, std::string_view text) {
    fs::create_directories(file.parent_path());
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    out.write(text.data(), static_cast<std::streamsize>(text.size()));
    require(static_cast<bool>(out), "Write locale fixture");
}

std::string utf8_text(const fs::path& path) {
    const auto bytes = path.u8string();
    return {bytes.begin(), bytes.end()};
}

void select_creature(Fixture& fixture, std::string_view name) {
    const auto& rows = fixture.page().rows;
    const auto row = std::find(rows.begin(), rows.end(), name);
    require(row != rows.end(), "Localized creature must be present in the list");
    fixture.pages[0].cursor = static_cast<int>(row - rows.begin());
    fixture.event(OPENRAC_UI_FRAME);
}

void localized_files() {
    const auto base = fs::canonical(fs::current_path());
    const auto unique = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto scratch = base / ("bestiary-locales-" + std::to_string(unique));
    const auto plugins = scratch / "plugins";
    const auto data = scratch / "mod-data" / "bestiary";
    const bestiary::LocalePaths paths{plugins / "bestiary" / "locales", data / "locales"};
    const auto packaged_fr = paths.packaged / "fr.json";
    const auto override_fr = paths.overrides / "fr.json";
    constexpr std::string_view fallback_story = "Crapaud observé sur Veldin.\nNouvelle ligne.";
    write_text(packaged_fr, R"({"ui":{"title":"Bestiaire"},"entries":{"horned-toad":{
        "name":"Crapaud cornu","description":"Crapaud observé sur Veldin.\nNouvelle ligne."
    }}})");
    write_text(override_fr, R"({"ui":{"title":"Carnet des créatures"},"entries":{"horned-toad":{
        "name":"Crapaud de Veldin","description":null
    }}})");
    require(bestiary::choose_language("../fr", "it") == "it" &&
                bestiary::choose_language("auto", "it") == "it" &&
                bestiary::choose_language("Fr_CA", "en") == "fr-ca",
            "Locale codes must normalize without admitting a filesystem path");

    const auto en = bestiary::load_locale({}, "en");
    const auto fr = bestiary::load_locale(paths, "fr-CA");
    require(fr.warnings.empty() && fr.title == "Carnet des créatures" &&
                fr.entry("horned-toad").name == "Crapaud de Veldin" &&
                fr.entry("horned-toad").description == fallback_story &&
                fr.entry("electroid").description == en.entry("electroid").description,
            "Partial overrides must fall through to the packaged locale and then English");

    {
        Fixture fixture("pal", true);
        fixture.plugins = utf8_text(plugins);
        fixture.data = utf8_text(data);
        fixture.setting = "fr";
        require(openrac_mod_load(&fixture.api, nullptr) == 0, "Load explicit French fixture");
        fixture.show(0);
        require(fixture.root_en == fr.title && fixture.page().title == fr.title,
                "The explicit locale applies to the pause entry and native page");
        select_creature(fixture, "Crapaud de Veldin");
        require(fixture.page().article == fallback_story,
                "The native article preserves JSON line breaks");

        write_text(override_fr, R"({"ui":{"title":"Créatures"},"entries":{"horned-toad":{
            "description":"Un texte modifié pendant le jeu."
        }}})");
        fixture.show(0);
        require(fixture.root_it == "Créatures" && fixture.page().title == "Créatures" &&
                    fixture.page().rows[static_cast<std::size_t>(fixture.page().cursor)] ==
                        "Crapaud cornu" &&
                    fixture.page().article == "Un texte modifié pendant le jeu.",
                "Reopening must reload every field and keep the selected creature");

        fixture.legacy_root = true;
        constexpr const char* invalid = "{ corrupted";
        write_text(override_fr, invalid);
        fixture.show(0);
        require(fixture.page().title == "Bestiaire" && fixture.page().article == fallback_story &&
                    fixture.root_it == "Créatures",
                "Malformed overrides fall back and older hosts can keep the earlier root label");
        require(std::any_of(
                    fixture.warnings.begin(), fixture.warnings.end(),
                    [](const auto& text) { return text.find("fr.json:") != std::string::npos; }),
                "A malformed locale is reported to the mod log");
        std::ifstream saved(override_fr, std::ios::binary);
        std::string original;
        std::getline(saved, original);
        require(original == invalid, "Reloading must not rewrite a user's locale file");
    }
    require(fs::canonical(scratch).parent_path() == base,
            "Locale fixture stays under the test build");
    fs::remove_all(scratch);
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
    localized_files();
    std::cout << "Bestiary menu and catalog checks passed\n";
}
