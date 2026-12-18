// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Muscle Bomber Duo x Ring of Destruction: widescreen, 64 columns more on each side in a match in Ring of Destruction's
// rings (its board, the guest, draws them as wide: fight/guest_stages.cpp). Only what is shown changes: the wrestlers
// and the camera keep the board's bounds. Not in Duo's own rings (the Stage page's), whose floor Duo paints only as far
// as its 4:3 picture, nor on its other screens, drawn for 4:3.
//
// Not offered yet (src/rod.cpp does not call it; decided 2026-12-18): Ring of Destruction puts its mat's objects only
// over its own 384 columns (a window of a wider mat that follows its camera, 25 columns of 16), so the wide picture's
// bottom corners show the arena's floor below the mat (PROGRESS.md, "Widescreen").
#include "family.h"
#include "duo.h"
#include "game.h"
#include "machine.h"

namespace cps2recomp::slammast::family {

namespace {
    constexpr int kSide = Video::kWideSide;
} // namespace

void WideFrame(Machine &machine) {
    auto &wide = machine.video.wide;
    wide.side = FeatureOn("widescreen") && InMatch() && !FeatureOn("duo_rings") ? kSide : 0;
    wide.signedCps1X = wide.side != 0;
}

void RegisterWide() {
    Game &g = TheGame();
    g.features.push_back({"widescreen", "Display", "Widescreen",
                          "Matches in Ring of Destruction's rings are shown in 16:9, with more of the ring and the "
                          "crowd on each side.",
                          kFeatureFirstPage});
    g.widestPicture = [] { return Video::kWidth + (FeatureOn("widescreen") ? 2 * kSide : 0); };
}

} // namespace cps2recomp::slammast::family
