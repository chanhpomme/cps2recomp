// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Muscle Bomber Duo x Ring of Destruction (Muscle Bomber Duo's program) as one of the games made from Slam Masters' program, whose sources it builds (games/slammast/src; places.h
// there): where the places those sources name are in this game.
#pragma once

#include <array>
#include <cstdint>

#include <vector>

namespace cps2recomp {
class Machine;
}

namespace cps2recomp::slammast::family {

struct Place {
    uint32_t slammast, here;
};
inline constexpr Place kPlaceList[] = {
    // places: begin (tools/places.py; a line ending "by hand" is kept)
    {0x010F38, 0x00F5A0}, // the attract show puts up the title: the first step of the object that draws the logo by hand
    {0x04B9AA, 0x04B2C4}, // an instruction, 5 on alike
    {0x04DB00, 0x04D33E}, // an instruction, 8 on alike
    {0x04E868, 0x04DF28}, // an instruction, 4 on alike
    {0xFF8D6D, 0xFF8D53}, // a variable the code names so (6/6)
    {0xFF90DA, 0xFF8FFE}, // a variable the code names so (59/59)
    {0xFFA0C4, 0xFFA008}, // a variable the code names so (77/78)
    {0xFFA0C8, 0xFFA00C}, // a variable the code names so (22/22)
    {0xFFA0CB, 0xFFA00F}, // a variable the code names so (2/2)
    {0xFFA2A5, 0xFFA239}, // a variable the code names so (3/3)
    {0xFFCB40, 0xFFCAD4}, // a variable the code names so (42/42)
    {0xFFCB58, 0xFFCAEC}, // a variable the code names so (22/22)
    // places: end
};
inline constexpr auto kPlaces = std::to_array(kPlaceList);

// What this game's own sources add: Ring of Destruction's colours and rings (src/)
void RegisterOwnSources();
void RegisterStages(); // (src/stages.cpp: a Ring of Destruction ring behind the match)
void EntranceColours(Machine &machine); // (the match's colours, after a skipped entrance)
bool InEntrance();     // (... and Duo's entrance being skipped: the steps before the match, shown black)
// ... and Duo's wrestlers drawn on its mat: the object list as the board takes it (Video::objectsTaken)
void OnTheRing(uint16_t *list, int &last);
bool InMatch(); // (the match's own steps, 12-16)
// (src/widescreen.cpp) The wide picture: set before each frame, and the feature
void WideFrame(Machine &machine);
void RegisterWide();
// (src/colours.cpp) Each wrestler's four outfits' colours (the first two Ring of Destruction's, the others Duo's), made
// ready from both programs
void PrepareColours(Machine &machine, const std::vector<uint8_t> &rod);
const uint16_t *OutfitColours(int who, int outfit);

} // namespace cps2recomp::slammast::family
