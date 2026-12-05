// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <array>
namespace ns2ui {
enum class Setting { Theme, WaveMotion, Resolution, Screen, Fps, Audio, Filter,
                     ThreeD, Pair, RefreshNas, RescanCovers, None };
struct SettingsTab {
 const char* title;
 const char* description;
 std::array<Setting,5> rows;
 int count;
};
inline constexpr std::array<SettingsTab,4> settingsTabs{{
 {"Display","Choose how the library and game picture look.",
  {Setting::Theme,Setting::WaveMotion,Setting::Resolution,Setting::Screen,Setting::Fps},5},
 {"Playback","Adjust game sound, filtering and 3D rendering.",
  {Setting::Audio,Setting::Filter,Setting::ThreeD,Setting::None,Setting::None},3},
 {"Controls","Pair one sideways Joy-Con per player for local two-player games.",
  {Setting::Pair,Setting::None,Setting::None,Setting::None,Setting::None},1},
 {"Library","Refresh games from your NAS or reload cover art.",
  {Setting::RefreshNas,Setting::RescanCovers,Setting::None,Setting::None,Setting::None},2}
}};
constexpr int moveTab(int tab,int step){
 constexpr int n=settingsTabs.size();
 return (tab+n+step)%n;
}
}
