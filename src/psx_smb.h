// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace ns2smb {
struct Config {
  std::string host, share, folder, user, password, domain;
};
inline constexpr std::uint64_t max_rom = 900ULL * 1024 * 1024;
bool parse(const std::string& text, Config& output);
bool game_name(const std::string& name);
bool games(const Config& cfg, std::vector<std::string>& out);
bool valid_game_header(const std::string& name, const std::uint8_t* data,
                       std::size_t count, std::uint64_t file_size);

// The output and its sibling .part must not already exist. The worker owns these
// paths and the caller must keep any progress/cancellation atomics alive until it returns.
bool download_game(const Config& cfg, const std::string& name, const std::string& sd_path,
                   std::atomic<std::uint64_t>* bytes_written = nullptr,
                   std::atomic<std::uint64_t>* total_bytes = nullptr,
                   const std::atomic<bool>* cancel = nullptr);
}
