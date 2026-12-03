// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "client_api.hpp"
inline void truncate_destination_transport(spacevoyages::ClientApi& api,bool last=false){
#if OPENRAC_MOD_API_MINOR >= 20
    api.bridge_size=static_cast<std::uint32_t>(last?offsetof(space_voyages_bridge_v1,destination_cancel):offsetof(space_voyages_bridge_v1,destination_lookup));
#else
    api.size=static_cast<std::uint32_t>(last?offsetof(openrac_api,destination_cancel):offsetof(openrac_api,destination_lookup));
#endif
}
