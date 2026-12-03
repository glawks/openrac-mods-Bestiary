// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "assets.hpp"
#include "ship_pause.hpp"
#include "space_voyages_ships.h"
#include <array>
#include <string>
namespace spacevoyages {
// Definitions remain stable throughout a graphics scene. The Session rejects
// mutations while a renderer/native menu/transition owns any live resources.
class ShipRegistry final {
public:
 static constexpr std::size_t capacity=SPACE_VOYAGES_CUSTOM_SHIPS_MAX;
 static_assert(capacity+ship_profile_count==ship_effect_slot_count,"Every provider owns a separate bounded exhaust slot");
 static constexpr std::size_t per_ship_bytes=8u*1024u*1024u,total_bytes=32u*1024u*1024u;
 struct Entry {
  std::uint32_t token{};ShipIdentity base{};
  std::string id,name_en,name_it,group;
  std::vector<MeshAsset> meshes;ShipExhaustMounts mounts;
  std::size_t bytes{};
  void* user{};space_voyages_ship_available_v1 available{};
  space_voyages_ship_select_v1 before_select{};space_voyages_ship_event_v1 event{};
 };
 int add(const space_voyages_ship_definition_v1*,std::uint32_t*,bool busy);
 int remove(std::uint32_t,bool busy);
 const Entry* find(std::uint32_t)const noexcept;
 const std::array<Entry,capacity>& entries()const noexcept{return entries_;}
 std::size_t effect_slot(std::uint32_t token)const noexcept;
 bool allowed(const Entry&,const space_voyages_ship_context_v1&);
 bool accept(const Entry&,const space_voyages_ship_context_v1&);
 void notify(const Entry&,std::uint32_t,const space_voyages_ship_context_v1&);
 bool in_callback()const noexcept{return in_callback_;}
private:
 std::array<Entry,capacity> entries_{};
 std::uint32_t next_token_=1;bool in_callback_{};
};
}
