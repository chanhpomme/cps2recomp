// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Ring of Destruction (ringdest) as a guest: its rings behind another game's wrestlers (fight/guest_stages.h), from a
// two-player match of its own played to a round on its board (its fighters never drawn). Muscle Bomber Duo x Ring of
// Destruction shows them (games/mbombrd_rod/src/stages.cpp, docs/plans/DUO-RING.md).
//
// Its places (src/ringdest.h, and found from its port's runs, 2026-12-09): A5 = FF8000. Its flow word FF7308: 1E from
// player select through the versus screen, 0E in a match; the byte FF732D 04 once a round is fought (its clock going).
// Credits FF726E; who is in FF7323 (bits 0 and 1). A two-player match's stage is taken at 09EBD0 (D0, the second
// player's home ring) and kept at FF72CE (and twice it at FF72D0, 0052EA); the hook at 09EBD4 gives D0 the stage. (A
// match against the computer takes it at 003DD0, from FF8B32.) The clock FF72CA (decimal). Its camera is a task
// (0A37F0) that eases its place (FF742C across, FF742E up) toward a target (FF7390, FF7392: 038C5E, from the fighters),
// 5 pixels a frame across and 8 up, and puts it in FF72D2 and FF72D4 (FF742E and the shake FF7430) at 0A3878: the place
// is set there (Guest::Camera::Set). Across, the target is kept between 1C0 and 2BF. Its layers: objects (its fighters, its
// mat, ropes and posts, ringside), scroll screens 2 and 3 (the crowd and what is behind it); scroll screen 1 is its panel.
// Its objects not the stage's: colour sets 00-08 (the fighters, their sparks and shadows) and 0F (the black bands over
// the picture's top and bottom lines).
#pragma once

#include "guest_stages.h"

#include <array>
#include <cstdint>

namespace ringdest_guest {

// Its rings, by its own numbers (0-13), each a wrestler's home: a two-player match is fought on the second player's
// (09EBCA: kHomeRing by his wrestler, a table its code reads as a PC-relative word, from the deciphered program)
inline constexpr std::array<const char *, 14> kStageNames{
    "Ring of Destruction: Oni's",      "Ring of Destruction: Biff's",     "Ring of Destruction: Black Widow's",
    "Ring of Destruction: Titan's",    "Ring of Destruction: Grater's",   "Ring of Destruction: Stingray's",
    "Ring of Destruction: Haggar's",   "Ring of Destruction: Gunloc's",   "Ring of Destruction: Saber's",
    "Ring of Destruction: Rasta's",    "Ring of Destruction: Wraith's",   "Ring of Destruction: Jumbo's",
    "Ring of Destruction: Scorpion's", "Ring of Destruction: Ortega's"};
// Each wrestler's home ring (Biff 0 ... Scorpion 9, Saber 10, Black Widow 11, Wraith 12, Ortega 13)
inline constexpr std::array<uint8_t, 14> kHomeRing{1, 7, 0, 3, 5, 6, 4, 9, 11, 12, 8, 2, 10, 13};

inline cps2recomp::guest_stages::Guest Description() {
    using namespace cps2recomp::guest_stages;
    Guest d;
    d.id = "ringdest";
    d.stageNames.assign(kStageNames.begin(), kStageNames.end());
    d.choosing = {{0xFF7308, 0x1E}};
    d.match = {{0xFF7308, 0x0E}};
    // (fought: its clock going. Not the flow word too: on some rings (Oni's, Biff's) a match's flow is 10 then 11, not
    // 0E, and a round looked for with it was never found, its board run to the limit, 20,000 frames, for nothing)
    d.fought = {{0xFF732D, 0x04, true}};
    d.credits = 0xFF726E;
    d.playersIn = 0xFF7323;
    d.stageAt = 0x09EBD4;
    d.setStage = [](cps2recomp::M68K &c, int stage) { c.d[0] = (c.d[0] & 0xFFFF0000u) | static_cast<uint32_t>(stage); };
    d.clock = 0xFF72CA;
    d.clockFull = 0x99;
    d.notTheStage = [](uint32_t, uint16_t attributes) {
        const unsigned set = attributes & 0x1F;
        return set <= 0x08 || set == 0x0F;
    };
    d.layers = 0xD; // (not scroll screen 1, its panel)
    d.cameraLeft = 0x1C0;
    d.cameraRight = 0x2BF;
    d.camera = Guest::Camera::Set;
    d.across = 0x0A3878;
    d.cameraAtX = 0xFF742C;
    d.cameraAtY = 0xFF742E;
    d.lowest = 0; // (its camera goes no lower than a round's start)
    return d;
}

} // namespace ringdest_guest
