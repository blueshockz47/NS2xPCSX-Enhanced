// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include "libretro.h"
namespace psx {
struct Picture { std::vector<uint32_t> pixels; unsigned w=0,h=0; };
struct Pad { unsigned digital=0; int16_t lx=0,ly=0,rx=0,ry=0; };
bool open(const std::string& path, const std::string& system, const std::string& save, std::string& error, bool enhanced=false);
void close();
bool active();
std::string discSerial();
void applyCheats(const std::vector<std::string>& codes);
void reset();
void tick(Pad playerOne,Pad playerTwo={});
const Picture& picture();
const std::vector<int16_t>& audio();
double fps();
double rate();
uint8_t* memoryCard();
size_t memoryCardSize();
bool saveState(std::vector<uint8_t>& out);
bool loadState(const std::vector<uint8_t>& data);
}
