// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Chanh Allaux
//
// Capcom Sports Club: cheats (optional features: the launcher's Features page and the in-game menu switch them).
//
// Debug radar (Kick Stars): the developers' map of the pitch, left in the game behind a debug switch.
//
// Idle CPU team (Kick Stars): the field players of the team no human plays (the opponents of a one-player game or of
// 2P VS CPU) stand still once play begins: no runs, passes, shots or tackles. Their keeper plays as usual, and so do
// their kickoffs (the kick is forced by the game, 03EDAC, the wait before play) and every set up before them.
#include "parts.h"

namespace cps2recomp::csclub {

namespace {
    // A character (A6) the cheat stills: a field player of a team no human plays, in play
    bool Idle(const M68K &c) {
        if (!FeatureOn("idle_cpu") || Ram16(kMatchMode) != kModePlay) {
            return false;
        }
        const uint32_t who = c.a[6] & 0xFFFFFF;
        if (who < kTeam0 || who >= kTeam1 + kTeamSize * kCharSize || Ram8(who + kChrRole) == 0) {
            return false;
        }
        const uint8_t team = Ram8(who + kChrTeam);
        return team <= 1 && (Ram8(kPlayersIn) & (1u << team)) == 0;
    }

    // 04FF94, where an AI character runs: nowhere (it stands)
    bool AiHeading(M68K &c) {
        if (!Idle(c)) {
            return false;
        }
        SetRam8((c.a[6] & 0xFFFFFF) + kChrHeading, 0xFF);
        Return(c);
        return true;
    }

    // 0502AA, an AI team's next move: none
    bool AiScript(M68K &c) {
        if (!Idle(c)) {
            return false;
        }
        Return(c);
        return true;
    }

    // 03C14A, the match's objects about to be drawn: the debug switches' bit 4 (FF8B37, from 8040B0 each frame: 001522)
    // set, for the developers' radar (03C164 keeps the objects' list for it, 03CCFE draws it: a map of the pitch, a dot
    // for each player, the ball's, the pass's target marked)
    bool RadarSwitch(M68K &) {
        if (FeatureOn("debug_radar")) {
            SetRam8(kDebugSwitches, static_cast<uint8_t>(Ram8(kDebugSwitches) | kDebugRadar));
        }
        return false;
    }
} // namespace

void RegisterCheats() {
    AddHook(HookAt(kAiHeading), "AiHeading", AiHeading);
    AddHook(HookAt(kAiScript), "AiScript", AiScript);
    AddHook(HookAt(kMatchObjectsDrawn), "RadarSwitch", RadarSwitch);
    TheGame().features.push_back({"idle_cpu", "Cheats", "Idle CPU team",
                                  "Kick Stars: the CPU team's field players stand still once play begins (no runs, passes, "
                                  "shots or tackles). Its keeper and its kickoffs play as usual."});
    TheGame().features.push_back({"debug_radar", "Cheats", "Debug radar",
                                  "Kick Stars: the developers' radar, a map of the pitch with a dot for each player and the "
                                  "ball, the pass's target marked."});
}

} // namespace cps2recomp::csclub
