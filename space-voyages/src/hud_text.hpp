// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "catalog.hpp"
#include "ship_identity.hpp"
#include <string>
#include <string_view>

namespace spacevoyages {
enum class HudLanguage { English, Italian };

// The game's language word uses the disc's text bank indexes. English is 0
// and Italian is 5. Other languages fall back to English for mod text.
constexpr HudLanguage hud_language_from_game(int language) noexcept {
    return language == 5 ? HudLanguage::Italian : HudLanguage::English;
}

struct HudText {
    std::string_view enter, unknown_coordinates, pause, resume;
};

constexpr HudText hud_text(HudLanguage language) noexcept {
    if (language == HudLanguage::Italian)
        return {"\x12 Entra - ", "Coordinate sconosciute", "Pausa", "START Riprendi"};
    return {"\x12 Enter - ", "Unknown coordinates", "Paused", "START Resume"};
}

struct ShipPauseText {
    std::string_view title, equipped, select, resume;
};

constexpr ShipPauseText ship_pause_text(HudLanguage language) noexcept {
    if (language == HudLanguage::Italian)
        return {"Navicella", "In uso", "\x10 Seleziona", "\x12 Riprendi"};
    return {"Ship", "Equipped", "\x10 Select", "\x12 Resume"};
}

inline std::string_view ship_name(ShipIdentity ship, HudLanguage language) noexcept {
    const bool italian=language==HudLanguage::Italian;
    switch(ship){
    case ShipIdentity::Green:return italian?"Nave corriere":"Courier Ship";
    case ShipIdentity::Red:return italian?"Navetta di Qwark":"Qwark's Shuttle";
    case ShipIdentity::Purple:return italian?"Caccia Blarg":"Blarg Fighter";
    case ShipIdentity::Original:return italian?"Navetta di Ratchet":"Ratchet's Ship";
    }
    return {};
}

inline std::string_view hud_destination_name(const Destination& destination, HudLanguage language) noexcept {
    if (language == HudLanguage::English) {
        switch (destination.level) {
        case 6: return "Blarg Station";
        case 13: return "Gemlik Base";
        case 17: return "Drek's Fleet";
        }
    }
    return destination.name;
}

inline std::string destination_prompt(const Destination& destination, bool unlocked, HudLanguage language) {
    const auto text = hud_text(language);
    if (!unlocked) return std::string(text.unknown_coordinates);
    std::string prompt(text.enter);
    prompt += hud_destination_name(destination, language);
    return prompt;
}
}
