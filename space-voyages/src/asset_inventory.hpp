// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <filesystem>

namespace spacevoyages {
// Verifies cache-inventory.sha256 with native Windows SHA-256. Every regular
// file must be covered, except this inventory, cache-ready.txt and the
// self-describing asset-manifest.json receipt (avoids a hash cycle). No links,
// path aliases or writes are accepted. SceneAssets::read still validates the
// manifest references and runtime formats after this integrity check.
// Unsupported hashing platforms and every malformed/incomplete cache fail closed.
enum class AssetInventoryKind { Canonical, NativeSdk42 };
bool verify_asset_inventory(const std::filesystem::path& root,
                            AssetInventoryKind kind=AssetInventoryKind::Canonical) noexcept;
}
