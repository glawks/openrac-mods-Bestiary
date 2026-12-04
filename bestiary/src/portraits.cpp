// SPDX-License-Identifier: GPL-3.0-or-later
#include "portraits.hpp"
#include "../../shared/owned-model-raster/raster.hpp"
#include "common/json.h"

#include <atomic>
#include <array>
#include <format>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <utility>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace bestiary {
namespace {

namespace fs = std::filesystem;
namespace raster = owned_model_raster;
constexpr std::size_t kPixelBytes = Portrait::side * Portrait::side * 4;
constexpr std::uint64_t kCacheMagic = 0x3154524f50524142;
using CacheHeader = std::array<std::uint64_t, 3>;

fs::path owned_mesh(const fs::path& levels, const Model& model) {
    const auto root = levels / std::format("level_{:02}", model.level);
    std::ifstream stream(root / "manifest.json", std::ios::binary | std::ios::ate);
    const auto length = stream.tellg();
    if (length <= 0 || length > 16 * 1024 * 1024) {
        return {};
    }

    stream.seekg(0);
    std::string json(static_cast<std::size_t>(length), '\0');
    if (!stream.read(json.data(), length)) {
        return {};
    }
    openrac::json::Value manifest;
    std::string error;
    if (!openrac::json::parse(json, manifest, error)) {
        return {};
    }
    const auto relative =
        manifest["classes"]["moby"][std::to_string(model.moby_class)]["mesh"].string();
    if (relative.empty()) {
        return {};
    }

    std::error_code status;
    const fs::path canonical_root = fs::weakly_canonical(root, status);
    if (status) {
        return {};
    }
    const fs::path candidate = fs::canonical(root / raster::utf8_path(relative), status);
    if (status) {
        return {};
    }
    const fs::path within = candidate.lexically_relative(canonical_root);
    if (within.empty() || within.is_absolute() || *within.begin() == ".." ||
        !fs::is_regular_file(candidate, status)) {
        return {};
    }
    return candidate;
}

bool read_cache(const fs::path& file, std::uint64_t fingerprint, Portrait& portrait) {
    std::ifstream stream(file, std::ios::binary | std::ios::ate);
    if (stream.tellg() != static_cast<std::streamoff>(sizeof(CacheHeader) + kPixelBytes)) {
        return false;
    }
    stream.seekg(0);
    CacheHeader header{};
    stream.read(reinterpret_cast<char*>(header.data()), sizeof(header));
    if (header[0] != kCacheMagic || header[1] != fingerprint) {
        return false;
    }
    raster::Pixels pixels(kPixelBytes);
    if (!stream.read(reinterpret_cast<char*>(pixels.data()), pixels.size()) ||
        header[2] != raster::content_hash(pixels)) {
        return false;
    }
    portrait.pixels = std::move(pixels);
    return true;
}

void cache_portrait(const fs::path& file, std::uint64_t fingerprint, const Portrait& portrait) {
    std::error_code status;
    fs::create_directories(file.parent_path(), status);
    if (status) {
        return;
    }
    static std::atomic_uint sequence = 0;
    auto temporary = file;
    temporary += std::format(".{}.{}.tmp", GetCurrentProcessId(), sequence.fetch_add(1));
    std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
    const CacheHeader header{kCacheMagic, fingerprint, raster::content_hash(portrait.pixels)};
    stream.write(reinterpret_cast<const char*>(header.data()), sizeof(header));
    stream.write(reinterpret_cast<const char*>(portrait.pixels.data()), portrait.pixels.size());
    stream.close();
    if (!stream || !MoveFileExW(temporary.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        fs::remove(temporary, status);
    }
}

} // namespace

Portrait load_portrait(const fs::path& levels, const fs::path& cache, const Entry& entry) {
    if (levels.empty()) {
        return {{}, "OpenRAC's extracted level directory is missing"};
    }

    Portrait result{{}, "no extracted model matches the catalog entry"};
    for (const auto& reference : entry.models) {
        try {
            const auto source = owned_mesh(levels, reference);
            if (source.empty()) {
                continue;
            }
            const raster::Model model(source, "bestiary-portrait-v2-256");
            const auto fingerprint = model.fingerprint();
            const auto target = cache / std::format("{}-{:016x}.rgba", entry.id, fingerprint);
            if (cache.empty() || !read_cache(target, fingerprint, result)) {
                result.pixels =
                    model.render(Portrait::side, {{1.8f, -2.8f, 1.65f}, .68f}, {0, .22f});
                if (!cache.empty()) {
                    cache_portrait(target, fingerprint, result);
                }
            }
            result.error.clear();
            return result;
        } catch (const std::exception& error) {
            result.pixels.clear();
            result.error = error.what();
        }
    }
    return result;
}

Portraits::Portraits(fs::path levels, fs::path cache)
    : levels_(std::move(levels)), cache_(std::move(cache)),
      worker_([this](std::stop_token stop) { run(stop); }) {}

void Portraits::request(const Entry* entry) {
    {
        const std::scoped_lock lock(mutex_);
        wanted_ = entry;
        result_.reset();
        ++revision_;
    }
    ready_.notify_one();
}

std::optional<Portrait> Portraits::take(const Entry& entry) {
    const std::scoped_lock lock(mutex_);
    if (wanted_ != &entry) {
        return {};
    }
    return std::exchange(result_, std::nullopt);
}

void Portraits::run(std::stop_token stop) {
    std::uint64_t seen = 0;
    while (!stop.stop_requested()) {
        std::unique_lock lock(mutex_);
        if (!ready_.wait(lock, stop, [&] { return revision_ != seen; })) {
            break;
        }
        seen = revision_;
        const Entry* target = wanted_;
        if (target == nullptr) {
            continue;
        }
        lock.unlock();
        auto portrait = load_portrait(levels_, cache_, *target);
        lock.lock();
        if (seen == revision_) {
            result_ = std::move(portrait);
        }
    }
}

} // namespace bestiary
