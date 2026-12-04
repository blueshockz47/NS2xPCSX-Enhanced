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

// A single optional cache entry owned by this app session. Never serialized.
struct DiscStamp {
  std::uint64_t size=0, mtime=0, mtime_ns=0, ctime=0, ctime_ns=0;
  bool matches(const DiscStamp& other) const {
    return size!=0 && mtime!=0 && size==other.size && mtime==other.mtime &&
           mtime_ns==other.mtime_ns && ctime==other.ctime && ctime_ns==other.ctime_ns;
  }
};
struct CachedDisc {std::string path; DiscStamp stamp;};

// Output and sibling .part must not exist. Reuse is checked against the live
// server and never falls back to playing an unverified offline copy.
bool download_game(const Config& cfg, const std::string& name, const std::string& sd_path,
                   std::atomic<std::uint64_t>* bytes_written = nullptr,
                   std::atomic<std::uint64_t>* total_bytes = nullptr,
                   const std::atomic<bool>* cancel = nullptr,
                   const CachedDisc* cached = nullptr, DiscStamp* stamp = nullptr,
                   bool* reused = nullptr);
}
