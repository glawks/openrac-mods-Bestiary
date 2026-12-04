// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "catalog.hpp"

#include <condition_variable>
#include <cstdint>
#include <filesystem>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace bestiary {

struct Portrait {
    static constexpr int side = 256;
    std::vector<std::uint8_t> pixels;
    std::string error;
};

Portrait load_portrait(const std::filesystem::path& levels, const std::filesystem::path& cache,
                       const Entry& entry);

class Portraits {
  public:
    Portraits(std::filesystem::path levels, std::filesystem::path cache);

    void request(const Entry* entry);
    std::optional<Portrait> take(const Entry& entry);

  private:
    void run(std::stop_token stop);

    const std::filesystem::path levels_;
    const std::filesystem::path cache_;
    std::mutex mutex_;
    std::condition_variable_any ready_;
    const Entry* wanted_ = nullptr;
    std::uint64_t revision_ = 0;
    std::optional<Portrait> result_;
    std::jthread worker_;
};

} // namespace bestiary
