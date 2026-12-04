// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>
#include <string_view>
#include <vector>

namespace owned_model_raster {

using Pixels = std::vector<std::uint8_t>;

struct Camera {
    std::array<float, 3> direction{1.8f, -2.8f, 1.9f};
    float ambient_light = .55f;
};

struct Pose {
    int sequence = -1;
    float phase = .25f;
};

struct Model {
    Model(const std::filesystem::path& path, std::string_view format_version);
    ~Model();
    Model(const Model&) = delete;
    Model& operator=(const Model&) = delete;

    std::uint64_t fingerprint() const noexcept;
    Pixels render(unsigned side, Camera camera = {}, Pose pose = {}) const;

  private:
    struct Data;
    std::unique_ptr<Data> data_;
};

std::uint64_t content_hash(std::span<const std::uint8_t> bytes);
std::filesystem::path utf8_path(std::string_view text);

std::filesystem::path levels_from_arguments(std::span<const std::filesystem::path> arguments,
                                            std::string_view version,
                                            const std::filesystem::path& environment_data = {});
std::filesystem::path levels_for_process(std::string_view version);

} // namespace owned_model_raster
