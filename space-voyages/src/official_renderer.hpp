// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "assets.hpp"
#include "voyage.hpp"
#include "ship_registry.hpp"
#include "ship_pause.hpp"
#include "hud_text.hpp"
#include "control_labels.hpp"
#include <openrac/openrac_mod.h>
#include <filesystem>
#include <memory>
namespace spacevoyages {
// Public-SDK renderer: native props/camera and native overlay only. No private
// transport, renderer handles, graphics entrypoints or guest addresses.
class OfficialRenderer final {
public:
 struct Stats {unsigned props{},asteroids{},projectiles{},thrusters{},effects{};int prompt_candidate=-1;unsigned prompt_glyphs{},font_texture{};float prompt_alpha{},prompt_x{},prompt_y{},prompt_width{};};
 OfficialRenderer(const openrac_api*,openrac_mod*,const SceneAssets&,const ShipRegistry&);
 ~OfficialRenderer();
 OfficialRenderer(const OfficialRenderer&)=delete;
 OfficialRenderer& operator=(const OfficialRenderer&)=delete;
 // CPU-only discovery. Paths must be under the installed plugin folder because
 // official prop_create/sound_load deliberately reject external asset paths.
 void configure(const std::filesystem::path& plugin_root,const std::string& prefix="assets/native-sdk42");
 bool supports_ship(ShipIdentity)const noexcept;
 void begin(const VoyageController&,bool engine_flames=true);
 bool initialized()const noexcept;
 void set_language(HudLanguage)noexcept;
 void set_control_labels(const ControlLabels&)noexcept;
 void update(const VoyageController&,const FlightState&,ShipIdentity,bool paused,
     float entry_progress,float approach_progress,float scene_seconds,
     const ShipDamageState* damage=nullptr,int waypoint=-1,bool map_available=false,
     bool map_backdrop=false,const ShipPauseMenu* ship_menu=nullptr,std::uint32_t custom_token=0);
 // The host calls this on its render thread. Only the immutable presentation
 // snapshot and overlay functions are touched; all prop/camera calls stay on
 // the game thread. This is safe with SDK42's native rendering worker.
 void overlay(const openrac_overlay*)const;
 void suspend();
 void resume();
 void close()noexcept;
 std::uint64_t presentation_serial()const noexcept;
 std::uint64_t presented_serial()const noexcept;
 const Stats& last_stats()const noexcept;
 static constexpr std::size_t asteroid_slots_per_variant=64,projectile_slots=64,flame_slots=16;
private:
 struct Impl;std::unique_ptr<Impl> impl_;
};
}
