// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <cstdint>
namespace ns2ui {
constexpr std::uint64_t HintHoldNs=2200000000ULL;
constexpr std::uint64_t HintFadeNs=1000000000ULL;
constexpr unsigned hintOpacity(std::uint64_t started,std::uint64_t now) {
  if(!started||now<started)return 0;
  auto elapsed=now-started;
  if(elapsed<=HintHoldNs)return 255;
  if(elapsed>=HintHoldNs+HintFadeNs)return 0;
  return static_cast<unsigned>((HintHoldNs+HintFadeNs-elapsed)*255/HintFadeNs);
}
}
