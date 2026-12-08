// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Chanh Allaux
//
// Capcom Sports Club, Soccer only: the markers over the players' characters (03C952: "1P", "2P", the CPU's "COM").
//
// - 2P VS CPU: player 2's on team 0 is the team 1 player's "2P" (team 0's would say "1P"), in yellow (palette 0x17,
//   made each frame by coop.cpp).
// - A player's arrow points the way his team scores (team 0 to the right, team 1 to the left): co-op's player 2 "2P>".
// - A player's character off the screen (the pitch is wider and taller than it): his marker at the screen's edge
//   nearest him, its arrow on that side (pointing at him past the edge; above or below only, the way he scores).
// "1P" has its arrow on the right ("1P>"), "2P" on the left ("<2P"); the other way, the arrow's tile is drawn mirrored
// on the other side ("<1P", "2P>"). Only a player's: the CPU's "COM" stays the game's.
#include "parts.h"

#include <algorithm>

namespace cps2recomp::csclub {

namespace {
    // The screen in the object list's places (x from 0x40, y from 16), and a marker's size (three tiles across)
    constexpr int kScreenLeft = 0x40, kScreenTop = 16, kScreenWidth = 384, kScreenHeight = 224;
    constexpr int kMarkerWidth = 48, kMarkerHeight = 16, kEdgeGap = 2;
    // (at the top, below the score's line: the flags, the clock, INSERT COIN)
    constexpr int kTopGap = 22;
    // (the marker's place from the character's, as the game's: 03C980)
    constexpr int kMarkerLeft = 0x18, kMarkerAbove = 0x44;
    // (a character's height above his feet, for the screen's bottom)
    constexpr int kCharacterHeight = 48;
    constexpr uint16_t kMirrored = 0x20, kThreeAcross = 0x200;
    // (Big heads, giants.cpp: the marker raised over the big head)
    constexpr int kBigHeadsLift = 20;

    // The game's own marker (03C952-03C9B0), raised: team 0's "1P" or "COM", team 1's "2P" or "COM", by whether a
    // player plays the team
    void GameMarker(M68K &c, uint32_t who, int x, int y) {
        const uint8_t team = Ram8(who + kChrTeam) ? 1 : 0;
        const bool played = (Ram8(kPlayersIn) & (1u << team)) != 0;
        const uint32_t table = team ? (played ? kMarkerTwo : kMarkerCom) : (played ? kMarkerOne : kMarkerComZero);
        PutPiece(c, x, y, ProgramWord(table + Ram16(kMarkerFrame)), static_cast<uint16_t>(kThreeAcross | kMarkerPalette),
                 false);
    }

    // 03C952, a controlled character's marker (A6 the character, A4 the object list; the budget taken already: 03C938)
    bool Marker(M68K &c) {
        const uint32_t who = c.a[6] & 0xFFFFFF;
        const int lift = FeatureOn("big_heads") ? kBigHeadsLift : 0;
        const auto game = [&](int x, int y) {
            if (lift == 0) {
                return false; // (the game's)
            }
            GameMarker(c, who, x, y);
            Return(c);
            return true;
        };
        const uint8_t team = Ram8(who + kChrTeam), controller = Ram8(who + kChrController);
        const bool coopTwo = CoopActive() && team == 0 && controller == 2;
        const bool player = controller != 0 && team <= 1 && (Ram8(kPlayersIn) & (1u << team)) != 0;
        // (where the game puts it, in the list's places, and where the character is on the screen)
        const int sx = static_cast<int16_t>(Ram16(who + kObjScreenX)), sy = static_cast<int16_t>(Ram16(who + kObjScreenY));
        const int x = sx - kMarkerLeft, y = 0x100 - sy - kMarkerAbove - lift;
        if (!SoccerOnly()) {
            return game(x, y);
        }
        const int across = sx - kScreenLeft, feet = 0x100 - sy - kScreenTop;
        const bool offLeft = across < 0, offRight = across >= kScreenWidth;
        const bool off = offLeft || offRight || feet < 0 || feet - kCharacterHeight >= kScreenHeight;
        // (team 0's "1P", arrow right; team 1's "2P", arrow left: 03CE22, 03CE2A, by its frame)
        const bool two = coopTwo || team == 1;
        // The arrow: on the screen, the way the player's team scores (team 0 to the right, past x 0x500: 065262; team 1
        // to the left); off it, towards him past the edge (above or below only, the way his team scores)
        const bool arrowLeft = offLeft || (!offRight && team == 1);
        if (!player || (!off && arrowLeft == two && !coopTwo)) {
            return game(x, y); // (the game's: the CPU's "COM", or a player's as it is)
        }
        const uint16_t tile = ProgramWord((two ? kMarkerTwo : kMarkerOne) + Ram16(kMarkerFrame));
        const uint16_t palette = coopTwo ? kMarkerTwoPalette : kMarkerPalette;
        if (!off && arrowLeft == two) {
            PutPiece(c, x, y, tile, static_cast<uint16_t>(kThreeAcross | palette), false);
            Return(c);
            return true;
        }
        const int left = off ? std::clamp(x - kScreenLeft, kEdgeGap, kScreenWidth - kMarkerWidth - kEdgeGap) + kScreenLeft : x;
        const int top = off ? std::clamp(y - kScreenTop, kTopGap, kScreenHeight - kMarkerHeight - kEdgeGap) + kScreenTop : y;
        uint16_t tiles[3], attributes[3] = {palette, palette, palette};
        if (two == arrowLeft) {
            tiles[0] = tile, tiles[1] = static_cast<uint16_t>(tile + 1), tiles[2] = static_cast<uint16_t>(tile + 2);
        } else if (two) {
            // ("2P>": its text, then its arrow mirrored)
            tiles[0] = static_cast<uint16_t>(tile + 1), tiles[1] = static_cast<uint16_t>(tile + 2), tiles[2] = tile;
            attributes[2] |= kMirrored;
        } else {
            // ("<1P": its arrow mirrored, then its text)
            tiles[0] = static_cast<uint16_t>(tile + 2), tiles[1] = tile, tiles[2] = static_cast<uint16_t>(tile + 1);
            attributes[0] |= kMirrored;
        }
        for (int n = 0; n < 3; n++) {
            PutPiece(c, left + n * 16, top, tiles[n], attributes[n], false);
        }
        Return(c);
        return true;
    }
} // namespace

void RegisterMarkers() {
    AddHook(HookAt(kMarker), "Marker", Marker);
}

} // namespace cps2recomp::csclub
