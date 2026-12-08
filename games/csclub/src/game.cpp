// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Chanh Allaux
//
// Capcom Sports Club: what the game's own sources add to the port (the map of the game: csclub.h, PROGRESS.md).
//
// Soccer only: Kick Stars alone, as a game of its own. The title is Kick Stars': its logo in place of Capcom Sports
// Club's, on soccer's green background, without the three characters or the "STARRING" line or its voices, and with the
// attract mode's music on its menu (a credit in), after "Kick Stars!". Start goes straight to the mode select (1P PLAY / 2P VS), which has only Kick Stars' little logo: the game
// select chooses soccer by itself and it and Kick Stars' logo screen after it are run unseen. Everything is the game's own: its backgrounds, logo and palettes, for soccer, where it would show
// Capcom Sports Club's.
#include "csclub.h"
#include "state.h"

#include <algorithm>

namespace cps2recomp {

namespace {
    using namespace csclub;

    // Kept with the state (online play runs frames again from it)
    struct Memory {
        bool skipping = false; // from the game select's start to the mode select, unseen
        bool fast = false;     // (what the window was last told)
        int32_t skipped = 0;   // frames of it so far
        int32_t musicIn = 0;   // frames until the menu's music, after its "Kick Stars!" (0: none to come)
    } g_mem;
    // (never longer than this, whatever happens: 10 seconds)
    constexpr int32_t kMostSkipped = 600;
    // ("Kick Stars!" is a second long, and gone a quarter of one after)
    constexpr int32_t kVoiceFrames = 75;

    bool SoccerOnly() {
        return FeatureOn("soccer_only");
    }

    // A sound or music into the game's sound queue, as 005F8C and its callers put them there: the sound program plays
    // it as one the game asked for. Only when the game would (the sound on: 005F78), and not when the queue is full.
    void QueueSound(uint16_t code, uint8_t place) {
        if (!Ram8(kSoundAlways) && !Ram8(kSoundDemonstrations) && !Ram8(kSoundPlaying)) {
            return;
        }
        const uint16_t write = Ram16(kSoundQueueWrite);
        const uint16_t next = static_cast<uint16_t>((write + kSoundEntry) & kSoundQueueMask);
        if (next == Ram16(kSoundQueueRead)) {
            return;
        }
        const uint32_t entry = kSoundQueue + write;
        SetRam16(entry, code);
        SetRam16(entry + 2, 0);
        SetRam16(entry + 4, 0);
        SetRam8(entry + 6, place);
        SetRam8(entry + 7, 0);
        SetRam32(entry + 8, 0);
        SetRam16(kSoundQueueWrite, next);
    }

    uint16_t ProgramWord(uint32_t address) {
        const uint8_t *p = Program(address);
        return static_cast<uint16_t>((p[0] << 8) | p[1]);
    }

    // Where the title's logo colours (8 object palettes) are taken: Kick Stars' four for the first four, the rest the
    // title's own
    uint32_t TitleLogoColour(uint32_t n) {
        return n < 4 * 16 ? kKickStarsLogoPalettes + n * 2 : kTitleLogoPalettes + n * 2;
    }
    bool TitleLogoColours(uint32_t from, uint32_t to, uint32_t palettes) {
        return from == kTitleLogoPalettes && to == kObjectPalettes && palettes == kTitleLogoPaletteCount;
    }

    // 03C552, an object about to be drawn. The title: its logo drawn as Kick Stars' (frame, place), its characters, the
    // pieces that build its own logo and the "STARRING" line passed over. The game select: its tennis and basketball
    // panels passed over. An object passed over is as one not shown (the routine's own way out at 03C5A2, an rts).
    bool DrawObject(M68K &c) {
        if (!SoccerOnly()) {
            return false;
        }
        const uint32_t obj = c.a[6] & 0xFFFFFF;
        const uint32_t frame = Ram32(obj + kObjFrame), handler = Ram32(obj + kObjHandler);
        bool hide = handler == kPanelHandler && Ram8(obj + kObjIndex) != kPlaceSoccer;
        if (handler == kSportLogoHandler && Ram8(obj + kObjKind) == kSportLogoSmall && Ram8(obj + kObjIndex) == kSmallLogoClub) {
            hide = true;
        }
        const uint32_t script = Ram32(obj + kObjScript);
        if (handler == kTitleHandler && script >= kTitleScripts && script < kTitleScriptsEnd) {
            const uint8_t index = Ram8(obj + kObjIndex);
            if (frame == kTitleStarringFrame || index != 0) {
                hide = true;
            } else {
                SetRam32(obj + kObjFrame, kKickStarsLogoFrame);
                SetRam16(obj + kObjX, static_cast<uint16_t>(kKickStarsLogoX));
                SetRam16(obj + kObjY, static_cast<uint16_t>(kKickStarsLogoY));
                SetRam8(obj + kObjPaletteAdd, 0);
            }
        }
        if (!hide) {
            return false;
        }
        Return(c);
        return true;
    }

    // 0060AE, a sound asked for with its place and volume: the title's "Capcom Sports Club!" as its logo is made (EB,
    // 0062D8) is not said
    bool TitleLogoSound(M68K &c) {
        if (!SoccerOnly() || (c.d[0] & 0xFFFF) != kTitleLogoSound) {
            return false;
        }
        Return(c);
        return true;
    }

    // 006302, the title's voice (40 then 60, "Capcom Sports Club!"), said as the title is done and as a coin brings it
    // back: in the attract mode not said (its music is still playing); on the menu (a credit in, which has no music of
    // its own) Kick Stars' "Kick Stars!" (E7), and as it ends the attract mode's music (1, by Frame)
    bool TitleVoice(M68K &c) {
        if (!SoccerOnly()) {
            return false;
        }
        if (Ram8(kCredits) != 0) {
            QueueSound(kVoiceKickStars, kSoundPlaceMiddle);
            g_mem.musicIn = kVoiceFrames;
        }
        c.cycles += 200;
        Return(c);
        return true;
    }

    // 01243C and 0123C8: Capcom Sports Club's own background (the title's, the game select's) is soccer's
    bool Scroll3Background(M68K &c) {
        if (SoccerOnly() && (c.d[0] & 0xFFFF) == kBackgroundClub) {
            c.d[0] = (c.d[0] & 0xFFFF0000u) | kBackgroundSoccer;
        }
        return false;
    }
    bool Scroll2MapPalette(M68K &c) {
        if (SoccerOnly() && (c.d[1] & 0xFFFF) == kBackgroundClub) {
            c.d[1] = (c.d[1] & 0xFFFF0000u) | kBackgroundSoccer;
        }
        return false;
    }

    // 02639E, palettes into the objects' page (A0 the colours, D0 the first, D1 how many; each colour under the brightness
    // video memory has, 0263C2): the title's logo colours are Kick Stars' (the routine done here, as the game does it)
    bool LoadObjectPalettes(M68K &c) {
        const uint32_t from = c.a[0] & 0xFFFFFF;
        const uint32_t first = c.d[0] & 0xFFFF, palettes = c.d[1] & 0xFFFF;
        if (!SoccerOnly() || first != 0 || !TitleLogoColours(from, kObjectPalettes, palettes)) {
            return false;
        }
        for (uint32_t n = 0; n < palettes * 16; n++) {
            const uint32_t to = kObjectPalettes + n * 2;
            SetRam16(to, static_cast<uint16_t>((Ram16(to) & 0xF000) | (ProgramWord(TitleLogoColour(n)) & 0x0FFF)));
        }
        SetRam8(kPaletteChanged, 0xFF);
        c.a[0] = from + palettes * 32;
        c.a[1] = kObjectPalettes + palettes * 32;
        c.cycles += palettes * 8 * 40;
        Return(c);
        return true;
    }

    // 025DDA, a step of a fade from white (A2 the colours, A1 where they go, D5 how many palettes, D7 how white: added
    // to each of red, green and blue, as far as 15). The title's (its table at 0260EA): its map and pattern colours
    // soccer's, its logo's Kick Stars' (the step done here, as the game does it)
    bool FadeFromWhite(M68K &c) {
        if (!SoccerOnly()) {
            return false;
        }
        const uint32_t from = c.a[2] & 0xFFFFFF, to = c.a[1] & 0xFFFFFF, palettes = c.d[5] & 0xFFFF;
        if (from == kClubMapPalette) {
            c.a[2] = kSoccerMapPalette;
        } else if (from == kClubPatternPalette) {
            c.a[2] = kSoccerPatternPalette;
        }
        if (!TitleLogoColours(from, to, palettes)) {
            return false;
        }
        const uint16_t white = static_cast<uint16_t>(c.d[7]);
        for (uint32_t n = 0; n < palettes * 16; n++) {
            const uint16_t colour = ProgramWord(TitleLogoColour(n));
            uint16_t channels = 0;
            for (int shift = 8; shift >= 0; shift -= 4) {
                const uint32_t value = ((colour >> shift) & 0xF) + white;
                channels = static_cast<uint16_t>(channels | (std::min<uint32_t>(value, 0xF) << shift));
            }
            SetRam16(to + n * 2, static_cast<uint16_t>(0xF000 | channels));
        }
        c.a[1] = to + palettes * 32;
        c.a[2] = from + palettes * 32;
        c.d[4] = (c.d[4] & 0xFFFF0000u) | 0xFFFF;
        c.d[5] = (c.d[5] & 0xFFFF0000u) | 0xFFFF;
        c.cycles += palettes * 16 * 110;
        Return(c);
        return true;
    }

    // 0029A6, the game select's controls read: soccer chosen at once (a button, the cursor on it)
    bool SelectButtons(M68K &c) {
        if (!SoccerOnly()) {
            return false;
        }
        SetRam16(kSelectCursor, kPlaceSoccer);
        c.d[7] |= 0x10;
        return false;
    }

    // 002700, the game select being set up (Start pressed on the title): unseen from here to the mode select
    bool SelectSetUp(M68K &) {
        if (SoccerOnly() && !g_mem.skipping) {
            g_mem.skipping = true;
            g_mem.skipped = 0;
        }
        return false;
    }

    // 0029DE, the select's left and right: none (the routine's rts at 0029EE)
    bool SelectMove(M68K &c) {
        if (!SoccerOnly()) {
            return false;
        }
        SetRam16(kSelectCursor, kPlaceSoccer);
        Return(c);
        return true;
    }

    // 002C7C, the mode select up: seen again
    bool ModeSelect(M68K &) {
        g_mem.skipping = false;
        return false;
    }

    void Frame(Machine &) {
        // (the menu's music after its voice, unless a game began meanwhile: its own music comes with it)
        if (g_mem.musicIn > 0 && --g_mem.musicIn == 0 && SoccerOnly() && Ram8(kCredits) != 0 && !g_mem.skipping &&
            !Ram8(kMusicOff)) {
            QueueSound(kMusicAttract, kSoundPlaceMiddle);
        }
        if (g_mem.skipping && (!SoccerOnly() || ++g_mem.skipped > kMostSkipped)) {
            g_mem.skipping = false;
        }
        if (g_mem.skipping != g_mem.fast) {
            g_mem.fast = g_mem.skipping;
            SetFastForward(g_mem.fast);
        }
    }

    void State(Archive &ar) {
        ar.Mark(0x43534342); // CSCB
        ar.Pod(g_mem);
    }
} // namespace

void RegisterGame() {
    Game &game = TheGame();
    game.features.push_back({"soccer_only", "Game", "Soccer only",
                             "Kick Stars alone: the title is Kick Stars' (its logo, on the green background), and Start goes "
                             "straight to the mode select, with no game select. Off: all three sports, as the board has them.",
                             kFeatureEnhanced});
    AddHook(HookAt(kDrawObject), "DrawObject", DrawObject);
    AddHook(HookAt(kRequestSoundPlaced), "TitleLogoSound", TitleLogoSound);
    AddHook(HookAt(kTitleVoice), "TitleVoice", TitleVoice);
    AddHook(HookAt(kScroll3Background), "Scroll3Background", Scroll3Background);
    AddHook(HookAt(kScroll2MapPalette), "Scroll2MapPalette", Scroll2MapPalette);
    AddHook(HookAt(kLoadObjectPalettes), "LoadObjectPalettes", LoadObjectPalettes);
    AddHook(HookAt(kFadeFromWhite), "FadeFromWhite", FadeFromWhite);
    AddHook(HookAt(kSelectSetUp), "SelectSetUp", SelectSetUp);
    AddHook(HookAt(kSelectButtons), "SelectButtons", SelectButtons);
    AddHook(HookAt(kSelectMove), "SelectMove", SelectMove);
    AddHook(HookAt(kModeSelectControls), "ModeSelect", ModeSelect);
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
