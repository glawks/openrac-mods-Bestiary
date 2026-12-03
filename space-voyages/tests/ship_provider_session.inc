// SPDX-License-Identifier: GPL-3.0-or-later
// Included by session_test.cpp: production Session, ordinary fake host/ROM state.
{
 reset_world();SceneAssets data;
 for(const auto& profile:ship_profiles){MeshAsset mesh;mesh.id=profile.asset_id;data.meshes.push_back(std::move(mesh));}
 Session extension(&fake_api,nullptr,disc::ntsc_u,std::move(data));
 struct State {Session* owner;bool gate=true,veto=false;unsigned selected{},deselected{},revoked{},nested{};} hook{&extension};
 space_voyages_ship_vertex_v1 vertices[]={{{0,0,0},{0,0,1},{0,0}},{{1,0,0},{0,0,1},{1,0}},{{0,1,0},{0,0,1},{0,1}}};
 const std::uint32_t indices[]={0,1,2};const std::uint8_t pixel[]={191,11,101,255};
 const space_voyages_ship_mesh_v1 mesh{sizeof(mesh),vertices,3,indices,3,pixel,1,1,0,.5f};
 space_voyages_ship_definition_v1 definition{sizeof(definition),"session.scout","Scout","Esploratore",SPACE_VOYAGES_SHIP_GREEN,&mesh,1,nullptr,0,{1,1,1,1},&hook,nullptr,nullptr,nullptr};
 definition.available=+[](void* user,const space_voyages_ship_context_v1*){auto& h=*static_cast<State*>(user);if(h.owner->select_custom_ship(0)==SPACE_VOYAGES_SHIP_BUSY)++h.nested;return h.gate?1:0;};
 definition.before_select=+[](void* user,const space_voyages_ship_context_v1*){return static_cast<State*>(user)->veto?0:1;};
 definition.event=+[](void* user,std::uint32_t event,const space_voyages_ship_context_v1*){auto& h=*static_cast<State*>(user);if(event==SPACE_VOYAGES_SHIP_SELECTED)++h.selected;if(event==SPACE_VOYAGES_SHIP_DESELECTED)++h.deselected;if(event==SPACE_VOYAGES_SHIP_GATE_CLOSED)++h.revoked;};
 std::uint32_t token{},red{};
 require(extension.ship_registry.add(&definition,&token,extension.ship_registry_busy())==SPACE_VOYAGES_SHIP_OK,"production Session accepts grounded authored presentation");
 definition.id="session.locked-red";definition.base_identity=SPACE_VOYAGES_SHIP_RED;
 require(extension.ship_registry.add(&definition,&red,extension.ship_registry_busy())==SPACE_VOYAGES_SHIP_OK,"definition can register before its canonical base is acquired");
 extension.frame();require(extension.voyage.departure_complete(),"provider fixture follows ordinary boarding into flight");
 const auto before_memory=fake_memory;const auto before_flight=extension.voyage.flight();
 require(extension.ship_registry.remove(token,extension.ship_registry_busy())==SPACE_VOYAGES_SHIP_BUSY,"armed transition refuses provider removal");
 require(extension.select_custom_ship(red)==SPACE_VOYAGES_SHIP_UNAVAILABLE,"provider cannot grant locked Red ownership");
 hook.veto=true;require(extension.select_custom_ship(token)==SPACE_VOYAGES_SHIP_UNAVAILABLE&&!extension.custom_ship_token,"before_select veto preserves canonical visual");
 hook.veto=false;
 require(extension.select_custom_ship(token)==SPACE_VOYAGES_SHIP_OK&&extension.custom_ship_token==token&&hook.selected==1,"custom model selected through production Session");
 require(extension.ship==531&&extension.identity==ShipIdentity::Green&&extension.voyage.ship_identity()==ShipIdentity::Green&&fake_memory==before_memory&&length(extension.voyage.flight().position-before_flight.position)==0,"custom choice preserves carrier physics position and native unlock RAM");
 extension.update_ship_pause(0);require(extension.ship_menu.custom_count==1&&extension.ship_menu.active_custom==token&&hook.nested,"fallback menu includes only owned available custom choice and blocks reentry");
 extension.ship_menu.open(ShipIdentity::Green);extension.ship_menu.move(1);
 require(extension.ship_menu.custom_cursor==token,"fallback navigation reaches provider presentation after canonical rows");
 extension.ship_menu.move(1);require(!extension.ship_menu.custom_cursor&&extension.ship_menu.cursor==ShipIdentity::Green,"fallback custom navigation wraps to canonical choice");
 extension.select_ship(ShipIdentity::Green);require(!extension.custom_ship_token&&hook.deselected==1,"same-base canonical menu choice restores its original visual");
 extension.select_custom_ship(token);hook.gate=false;extension.validate_custom_ship();
 require(!extension.custom_ship_token&&hook.revoked==1&&extension.ship==531,"revoked gate returns to canonical model without changing landing carrier");
 hook.gate=true;extension.select_custom_ship(token);extension.voyage.cancel();put<int>(disc::ntsc_u.cinematic_mode.value,0);extension.frame();
 require(!extension.custom_ship_token&&hook.deselected==2,"presentation lifetime ends when voyage finishes");
 extension.armed=false;extension.in_scene=false;
 require(extension.ship_registry.remove(token,extension.ship_registry_busy())==SPACE_VOYAGES_SHIP_OK,"grounded Session releases provider callback and copied resources");
}
// Exercise both exported tables, not only direct C++ methods. The travel ABI
// remains independently queryable and the new table observes Session guards.
{
 reset_world();put<int>(disc::ntsc_u.cinematic_mode.value,0);
 require(!openrac_space_voyages_query(1)&&!openrac_space_voyages_ships_query(1),"both exports reject unavailable Session");
 session=std::make_unique<Session>(&fake_api,nullptr,disc::ntsc_u,SceneAssets{});
 const auto* travel=openrac_space_voyages_query(1);const auto* ships=openrac_space_voyages_ships_query(1);
 require(travel&&travel->size==sizeof(space_voyages_api_v1)&&travel->version==1&&ships&&ships->size==sizeof(space_voyages_ships_api_v1),"original v1 travel export and additive provider export remain separate tables");
 require(!openrac_space_voyages_query(2)&&!openrac_space_voyages_ships_query(2),"exports reject unsupported ABI versions");
 space_voyages_state_v1 status{};status.size=sizeof(status);
 require(travel->get_state(&status)==1&&status.phase==0,"original v1 state call remains operational");
 space_voyages_ship_selection_v1 selection{};selection.size=sizeof(selection);
 require(ships->get_selection(&selection)==SPACE_VOYAGES_SHIP_OK&&selection.base_identity==SPACE_VOYAGES_SHIP_GREEN&&!selection.token,"public selection query names original canonical base");
 space_voyages_ship_vertex_v1 vertices[]={{{0,0,0},{0,0,1},{0,0}},{{1,0,0},{0,0,1},{1,0}},{{0,1,0},{0,0,1},{0,1}}};
 const std::uint32_t indices[]={0,1,2};const std::uint8_t pixel[]={191,11,101,255};
 const space_voyages_ship_mesh_v1 mesh{sizeof(mesh),vertices,3,indices,3,pixel,1,1,0,.5f};
 const space_voyages_ship_definition_v1 definition{sizeof(definition),"export.scout","Scout","Esploratore",SPACE_VOYAGES_SHIP_GREEN,&mesh,1,nullptr,0,{1,1,1,1},nullptr,nullptr,nullptr,nullptr};
 std::uint32_t token{};require(ships->register_ship(&definition,&token)==SPACE_VOYAGES_SHIP_OK,"export registers copied definition while grounded");
 session->in_scene=true;require(ships->unregister_ship(token)==SPACE_VOYAGES_SHIP_BUSY,"export refuses removal during transient scene ownership even at Ground");session->in_scene=false;
 require(ships->select_ship(token)==SPACE_VOYAGES_SHIP_UNAVAILABLE,"export refuses custom selection outside freeflight");
 require(ships->unregister_ship(token)==SPACE_VOYAGES_SHIP_OK,"export releases grounded provider ownership");
 session.reset();require(!openrac_space_voyages_query(1)&&!openrac_space_voyages_ships_query(1),"exports become unavailable after Session shutdown");
}
