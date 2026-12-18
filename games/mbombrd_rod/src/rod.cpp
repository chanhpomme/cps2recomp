// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Muscle Bomber Duo x Ring of Destruction: what this game adds to Muscle Bomber Duo's program (Slam Masters' sources,
// games/slammast/src): Ring of Destruction's colours for Duo's wrestlers, and its rings and their music behind Duo's
// matches (src/stages.cpp). Ring of Destruction's set is the game's extra set (game.cfg's extra_set), loaded beside Duo's
// for its colours; its board runs as a guest for its rings (game.cfg's guests).
//
// Here, each frame:
// - Before the frame is drawn (Frame): the wrestlers' colours made ready (src/colours.cpp), the match's colours after
//   a skipped entrance (src/stages.cpp).
// - The object list the board takes (OnTheRing): Duo's wrestlers on Ring of Destruction's ring (src/stages.cpp).
// - The palette the board takes (PaletteTaken): each wrestler's colours, his outfit's (Ring of Destruction's or
//   Duo's: both games number the ten wrestlers alike and draw them with the same tiles); black while a skipped
//   entrance's steps run.
#include "family.h"
#include "duo.h"
#include "game.h"
#include "machine.h"

#include <algorithm>
#include <cstdint>

namespace cps2recomp::slammast::family {

namespace {
    // The board takes the palette: each wrestler's palette made his outfit's colours (src/colours.cpp), the
    // brightness (the top four bits, which Duo fades by) kept Duo's
    void PaletteTaken(native_video::PaletteUpload &upload) {
        if (InEntrance()) { // (Duo's entrance skipped: the few frames it still takes black, src/stages.cpp)
            for (int page = 0; page < native_video::kPages; page++) {
                if (upload.pages & (1u << page)) {
                    std::fill(std::begin(upload.colours[page]), std::end(upload.colours[page]), uint16_t{0});
                }
            }
            return;
        }
        // The wrestlers' own: palette n, while he is drawn (in play, or pinned or beaten in a match: WrestlerDrawn; else
        // palette n is the screen's), and on the continue screen (the main task's step 18), which draws the beaten
        // wrestler with it, out of play
        // (not on the screens of portraits, though a wrestler can be in play there: the select (6, after the attract's
        // demo fight), the versus screen (7), the match's result (17: the winners), the belt (20); their portraits have
        // colour sets 1-16, which a wrestler's own colours (sets 0-3) had partly covered)
        const uint16_t step = Ram16(kStepAt);
        if (!(upload.pages & 1) || step == kStepSelect || step == kStepVersus || step == kStepResult || step == kStepBelt) {
            return;
        }
        // (a wrestler's outfit: the first of him among the four slots his first, a second of him his second, and so on;
        // counted over all four, in play or not, so that it holds through the match)
        int whose[kSlots];
        for (int n = 0; n < kSlots; n++) {
            whose[n] = SlotWrestler(n);
        }
        const bool continuing = step == kStepContinue;
        for (int n = 0; n < kSlots; n++) {
            if (!WrestlerDrawn(n) && !continuing) {
                continue;
            }
            int copy = 0;
            for (int s = 0; s < n; s++) {
                copy += whose[s] >= 0 && whose[s] == whose[n];
            }
            const uint16_t *own = OutfitColours(whose[n], copy);
            if (!own) {
                continue;
            }
            uint16_t *colours = &upload.colours[0][n * 16];
            for (int c = 0; c < 15; c++) { // (pen 15 is not drawn)
                colours[c] = static_cast<uint16_t>((colours[c] & 0xF000) | (own[c] & 0x0FFF));
            }
        }
    }

    void (*g_gameFrame)(Machine &) = nullptr;
    void Frame(Machine &machine) {
        if (g_gameFrame) {
            g_gameFrame(machine);
        }
        machine.video.objectsTaken = OnTheRing; // (Duo's wrestlers on Ring of Destruction's ring: src/stages.cpp)
        if (const RomSet *rod = machine.ExtraSet()) {
            PrepareColours(machine, rod->program);
        }
        EntranceColours(machine);
        machine.video.paletteTaken = machine.nativeVideo.paletteTaken = PaletteTaken;
    }
} // namespace

void RegisterOwnSources() {
    Game &g = TheGame();
    // (Duo's music: its sound program's table of songs, as Cadillacs and Dinosaurs' (the same QSound driver): at 8006,
    // four bytes a song, 1F8 of them (the word at 8000); a song whose data starts with a 0 is music: 16, 1B, 20-3F)
    g.songTable = 0x8006;
    g.songCount = 0x1F8;
    g_gameFrame = g.frame;
    g.frame = Frame;
    RegisterStages(); // (last: it goes around the frame and the state)
}

} // namespace cps2recomp::slammast::family
