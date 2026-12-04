// SPDX-License-Identifier: GPL-3.0-or-later
#include "psx_smb.h"
#include <array>
#include <cassert>
#include <cstring>
#include <iostream>

using namespace ns2smb;
int main() {
  Config c{};
  assert(parse("# PS1 SMB\r\nhost=192.168.10.42\r\nshare=Archives\r\nfolder=Sony/PS1 Games\r\n"
               "user=guest-reader\r\npassword=safe=pass\r\ndomain=WORKGROUP\r\n", c));
  assert(c.host == "192.168.10.42" && c.share == "Archives" && c.folder == "Sony/PS1 Games" &&
         c.user == "guest-reader" && c.password == "safe=pass" && c.domain == "WORKGROUP");
  constexpr char base[] = "host=1.2.3.4\nshare=games\nuser=ps1\npassword=pass\n";
  assert(parse(base, c) && c.folder.empty());
  for (const auto* suffix : {"folder=../PS1", "folder=/PS1", "folder=PS1/", "folder=PS1//games",
                             "folder=PS1\\games", "folder=.PS1", "folder=PS1. ", "host=5.6.7.8",
                             "unexpected=yes", "folder=Sony:PS1", "folder=Sony/..", "folder=bad\x01"})
    assert(!parse(std::string(base) + suffix, c));
  assert(c.host == "1.2.3.4" && c.folder.empty());
  for (const auto* bad : {"01.2.3.4", "256.2.3.4", "host.local", "1.2.3.4/path", "1.2.3", "::1"})
    assert(!parse(std::string("host=") + bad + "\nshare=games\nuser=reader\npassword=secret", c));
  assert(!parse(std::string(4097, 'x'), c));
  for (const auto* yes : {"Game.chd", "Metal Gear Solid.CHD", "My Game.pBp", "サイレントヒル.chd"})
    assert(game_name(yes));
  for (const auto* no : {".chd", "foo.nes", "foo.cue", "foo.bin", "foo.iso", "foo.pbp.bak",
                         "../foo.chd", "dir/foo.chd", "dir\\foo.pbp", "dir:foo.chd", ".foo.chd",
                         "foo.chd ", "foo?.chd", "foo\x7f.pbp"})
    assert(!game_name(no));

  std::array<std::uint8_t, 40> header{};
  std::memcpy(header.data(), "MComprHD", 8);
  header[11] = 124;
  header[15] = 5;
  assert(valid_game_header("game.CHD", header.data(), header.size(), 1000));
  assert(valid_game_header("game.chd", header.data(), header.size(), max_rom));
  assert(!valid_game_header("game.chd", header.data(), header.size(), max_rom + 1));
  assert(!valid_game_header("game.chd", header.data(), 15, 1000));
  assert(!valid_game_header("game.pbp", header.data(), header.size(), 1000));
  header[11] = 108;
  assert(!valid_game_header("game.chd", header.data(), header.size(), 1000));
  header[15] = 4;
  assert(valid_game_header("game.chd", header.data(), header.size(), 1000));

  header = {};
  std::memcpy(header.data(), "\0PBP", 4);
  for (std::size_t i = 8; i < 40; i += 4) header[i] = i == 36 ? 48 : 40;
  assert(valid_game_header("game.pbp", header.data(), header.size(), 1000));
  assert(!valid_game_header("game.pbp", header.data(), header.size(), 48));
  assert(!valid_game_header("game.pbp", header.data(), 39, 1000));
  header[32] = 39;
  assert(!valid_game_header("game.pbp", header.data(), header.size(), 1000));
  header[32] = 49;
  assert(!valid_game_header("game.pbp", header.data(), header.size(), 1000));
  std::cout << "SMB config, safe names, format headers and size-cap tests passed\n";
}
