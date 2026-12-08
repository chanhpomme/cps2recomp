// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Chanh Allaux
//
// Capcom Sports Club, Soccer only: from Start on the title to the mode select.
//
// The game select chooses soccer by itself and, with Kick Stars' logo screen after it, is run unseen; its tennis and
// basketball panels are not drawn should it be seen.
//
// The mode select has a third entry, 2P VS CPU: a third panel on the right, the 2P VS panel's picture and border again
// (two more of the game's panel objects, kObjIndex 2 and 3), its label "CO-OP" (the border drawn here: the plate with
// its letters covered, "CO-OP" in the game's yellow font in the label's colours), chosen with the cursor at 4. The three panels side by side fill the screen; the corner logos make room. Its colours are the 2P
// panel's in palettes of their own (0x14-0x17), bright and flashing when it is chosen, dim when not (and the 2P panel's
// dim then). Chosen, the game goes on as 1P PLAY (the tournament), with two players on the team (coop.cpp).
#include "parts.h"
#include "state.h"

namespace cps2recomp::csclub {

namespace {
    struct Memory {
        bool skipping = false; // from the game select's start to the mode select, unseen
        bool fast = false;     // (what the window was last told)
        int32_t skipped = 0;   // frames of it so far
        // The third panel's two objects, its border (index 2) and picture (index 3): their slots (0 none)
        uint32_t coopPanel[2] = {};
    } g_mem;
    // (never longer than this, whatever happens: 10 seconds)
    constexpr int32_t kMostSkipped = 600;
    // ("CO-OP", where on the third panel's label: from its place, the list's pixels; a letter's width)
    constexpr int kCoopTextX = 6, kCoopTextY = 10, kLetter = 16;

    bool IsCoopPanel(uint32_t obj) {
        return obj != 0 && (obj == g_mem.coopPanel[0] || obj == g_mem.coopPanel[1]);
    }
    bool CoopPanelUp() {
        for (uint32_t obj : g_mem.coopPanel) {
            if (obj != 0 && Ram8(obj + kObjActive) != 0 && Ram32(obj + kObjHandler) == kPanelHandlerMode) {
                return true;
            }
        }
        return false;
    }

    // One colour into the palette, as the game's loader does (02639E: the colour under the brightness there now)
    void PutColour(uint32_t to, uint16_t colour) {
        SetRam16(to, static_cast<uint16_t>((Ram16(to) & 0xF000) | (colour & 0x0FFF)));
    }
    void PutPalette(uint8_t palette, uint32_t from) {
        for (uint32_t n = 0; n < 16; n++) {
            PutColour(kObjectPalettes + palette * 32u + n * 2, ProgramWord(from + n * 2));
        }
    }
    // The 2P panel's dim colours, for its palette 4-7
    uint32_t VersusDim(uint8_t palette) {
        return palette == kVersusBorderPalette ? kVersusBorderDim : kVersusPictureDim + (palette - kVersusPicturePalette) * 32u;
    }
    bool VersusPalette(uint8_t palette) {
        return palette >= kVersusPicturePalette && palette <= kVersusBorderPalette;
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

    // 002700, the game select being set up (Start pressed on the title): a new game, unseen from here to the mode select
    bool SelectSetUp(M68K &) {
        if (SoccerOnly() && !g_mem.skipping) {
            g_mem.skipping = true;
            g_mem.skipped = 0;
            CoopChosen(false);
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

    // 002C48, the mode select's objects made: the third panel's two, as the game makes its panels (002BC8), and their
    // palettes, dim
    bool ModeSetUpDone(M68K &c) {
        g_mem.coopPanel[0] = g_mem.coopPanel[1] = 0;
        if (!SoccerOnly()) {
            return false;
        }
        for (int n = 0; n < 2; n++) {
            if (Ram16(kFreeObjects) == 0) {
                break;
            }
            Call(c, kTakeObject);
            const uint32_t obj = c.a[0] & 0xFFFFFF;
            for (uint32_t at = 0; at < kSlotSize; at += 4) {
                SetRam32(obj + at, 0);
            }
            SetRam16(obj + kObjActive, 0x0101);
            SetRam8(obj + kObjIndex, static_cast<uint8_t>(2 + n));
            SetRam32(obj + kObjHandler, kPanelHandlerMode);
            g_mem.coopPanel[n] = obj;
        }
        for (uint8_t palette = kVersusPicturePalette; palette <= kVersusBorderPalette; palette++) {
            // (under the brightness the 2P panel's have: the screen fades in)
            const uint8_t to = static_cast<uint8_t>(palette + kCoopPaletteAdd);
            for (uint32_t n = 0; n < 16; n++) {
                SetRam16(kObjectPalettes + to * 32u + n * 2, Ram16(kObjectPalettes + palette * 32u + n * 2));
            }
            PutPalette(to, VersusDim(palette));
        }
        SetRam8(kPaletteChanged, 0xFF);
        return false;
    }

    // 003152, whether a panel is the one chosen (its index & 2 is the cursor): the third panel's when the cursor is 4
    bool PanelChooses(M68K &c) {
        if (!SoccerOnly() || !IsCoopPanel(c.a[6] & 0xFFFFFF)) {
            return false;
        }
        c.pc = Ram16(kModeCursor) == kModeCoop ? kPanelChosen : kPanelNotChosen;
        return true;
    }

    // 002CAA and 002CBA, the cursor moved right or left (an eori #2): through the three, round, then the panels'
    // palettes again (002F06) and on to the sound, as the game does
    void MoveCursor(M68K &c, bool right, uint32_t on) {
        const uint16_t was = Ram16(kModeCursor);
        static constexpr uint16_t kRight[] = {kModeVersus, kModeCoop, kModeOnePlayer};
        static constexpr uint16_t kLeft[] = {kModeCoop, kModeOnePlayer, kModeVersus};
        const int at = was == kModeCoop ? 2 : was == kModeVersus ? 1 : 0;
        SetRam16(kModeCursor, right ? kRight[at] : kLeft[at]);
        Call(c, kModePalettes);
        c.pc = on;
    }
    bool ModeRight(M68K &c) {
        if (!SoccerOnly()) {
            return false;
        }
        MoveCursor(c, true, kModeRightOn);
        return true;
    }
    bool ModeLeft(M68K &c) {
        if (!SoccerOnly()) {
            return false;
        }
        MoveCursor(c, false, kModeLeftOn);
        return true;
    }

    // 002D96, the mode chosen: the third (4) is played as 1P PLAY (the tournament, the game's own), with the second player
    // on the team
    bool ModeChosen(M68K &) {
        if (SoccerOnly() && Ram16(kModeCursor) == kModeCoop) {
            CoopChosen(true);
            SetRam16(kModeCursor, kModeOnePlayer);
        }
        return false;
    }

    // The third panel's border, drawn here as the game's writer (03C6DE) draws the 2P border; on its label's plate, the
    // letters covered (the plate's purple, in 16-pixel squares of the plate's top row) and "CO-OP" written
    void DrawCoopLabel(M68K &c, int x, int y) {
        // (the plate's inside, from the label's place: x 2-91, y 9-26; the squares: tile 58D2, its rows 5-15 opaque,
        // all its colours the plate's)
        static constexpr int kSquareX[] = {2, 18, 34, 50, 66, 76}, kSquareY[] = {4, 11};
        const uint32_t border = kObjectPalettes + (kVersusBorderPalette + kCoopPaletteAdd) * 32u;
        const uint16_t fill = Ram16(border + kLabelFill * 2);
        for (uint32_t n = 0; n < 15; n++) { // (15 is the clear colour)
            SetRam16(kObjectPalettes + kCoopLabelPalette * 32u + n * 2, fill);
        }
        for (int sy : kSquareY) {
            for (int sx : kSquareX) {
                PutPiece(c, x + sx, y + sy, kLabelSquare, kCoopLabelPalette);
            }
        }
        // (the yellow font's colours as the labels' letters have theirs, from the border's palette, so dim, bright and
        // shining with the other labels: their letters are drawn in stripes of its colours 0-3, which flash in turn when
        // the panel is chosen (002CCA), so the stripes run. The font's letters are in rows of its colours (0 the outline,
        // 1 to D from the top, E the shadow): each row the next of 0-3, so it shines in stripes too, and each letter a
        // step on from the one before (a palette of its own, kCoopTextPalettes), so they run across it)
        for (uint32_t phase = 0; phase < kStripes; phase++) {
            const uint32_t to = kObjectPalettes + kCoopTextPalettes[phase] * 32u;
            SetRam16(to, Ram16(border + kLabelOutline * 2));
            for (uint32_t n = 1; n < 14; n++) {
                SetRam16(to + n * 2, Ram16(border + ((n + phase) % kStripes) * 2));
            }
            SetRam16(to + 14 * 2, Ram16(border + kLabelShadow * 2));
        }
        static constexpr uint16_t kCoop[] = {kFontYellow + 10 + ('C' - 'A'), kFontYellow + 10 + ('O' - 'A'), kFontDash,
                                             kFontYellow + 10 + ('O' - 'A'), kFontYellow + 10 + ('P' - 'A')};
        int n = 0;
        for (uint16_t tile : kCoop) {
            PutPiece(c, x + kCoopTextX + n * kLetter, y + kCoopTextY, tile, kCoopTextPalettes[n % kStripes]);
            n++;
        }
        SetRam8(kPaletteChanged, 0xFF);
    }
    void DrawCoopBorder(M68K &c, uint32_t obj) {
        const uint32_t frame = Ram32(obj + kObjFrame) & 0xFFFFFF;
        const uint32_t places = (static_cast<uint32_t>(ProgramWord(frame + kFramePlaces)) << 16) |
                                ProgramWord(frame + kFramePlaces + 2);
        const int pieces = ProgramWord(frame + kFramePieces);
        int x = static_cast<int16_t>(Ram16(obj + kObjScreenX)), y = 0x100 - static_cast<int16_t>(Ram16(obj + kObjScreenY));
        for (int n = 0; n < pieces; n++) {
            x += static_cast<int16_t>(ProgramWord(places + n * 4));
            y += static_cast<int16_t>(ProgramWord(places + n * 4 + 2));
            const uint16_t tile = ProgramWord(frame + kFrameFirst + n * 4);
            const uint16_t attributes = ProgramWord(frame + kFrameFirst + n * 4 + 2);
            PutPiece(c, x, y, tile, static_cast<uint16_t>(attributes + static_cast<int8_t>(Ram8(obj + kObjPaletteAdd))));
            if (tile == kVersusLabel) {
                DrawCoopLabel(c, x, y);
            }
        }
    }
} // namespace

bool SelectSkipping() {
    return g_mem.skipping;
}

// 02639E on the mode select: the 2P panel's palettes (4-7) loaded by the game (002F06 as the cursor moves, 002CCA its
// border's flashing) go to the third panel's when it is the one chosen, the 2P panel's own dim then; when it is not,
// its palettes are dim. Done here, as the game's loader does it.
bool SelectPalettes(M68K &c) {
    if (!SoccerOnly() || !CoopPanelUp()) {
        return false;
    }
    const uint32_t from = c.a[0] & 0xFFFFFF;
    const uint32_t first = c.d[0] & 0xFFFF, palettes = c.d[1] & 0xFFFF;
    bool versus = false;
    for (uint32_t n = 0; n < palettes; n++) {
        versus = versus || VersusPalette(static_cast<uint8_t>(first + n));
    }
    if (!versus || first + palettes > 0x20) {
        return false;
    }
    const bool coop = Ram16(kModeCursor) == kModeCoop;
    for (uint32_t n = 0; n < palettes; n++) {
        const uint8_t palette = static_cast<uint8_t>(first + n);
        const uint32_t colours = from + n * 32;
        if (!VersusPalette(palette)) {
            PutPalette(palette, colours);
        } else if (coop) {
            PutPalette(static_cast<uint8_t>(palette + kCoopPaletteAdd), colours);
            PutPalette(palette, VersusDim(palette));
        } else {
            PutPalette(palette, colours);
            PutPalette(static_cast<uint8_t>(palette + kCoopPaletteAdd), VersusDim(palette));
        }
    }
    SetRam8(kPaletteChanged, 0xFF);
    c.a[0] = from + palettes * 32;
    c.a[1] = kObjectPalettes + (first + palettes) * 32;
    c.cycles += palettes * 8 * 40;
    Return(c);
    return true;
}

// The game select's tennis and basketball panels, and the mode select's corner logos: not drawn. The mode select's
// panels: three side by side, the third with its own palettes and its border drawn here, "CO-OP" on its label.
Drawn SelectObject(M68K &c, uint32_t obj) {
    const uint32_t handler = Ram32(obj + kObjHandler);
    if (handler == kPanelHandler && Ram8(obj + kObjIndex) != kPlaceSoccer) {
        return Drawn::Hidden;
    }
    if (handler == kPanelHandlerMode) {
        const uint8_t index = Ram8(obj + kObjIndex);
        if (IsCoopPanel(obj)) {
            SetRam16(obj + kPanelSettledX, static_cast<uint16_t>(kPanelRightX));
            SetRam8(obj + kObjPaletteAdd, static_cast<uint8_t>((index == 2 ? kVersusBorderPalette : kVersusPicturePalette) +
                                                               kCoopPaletteAdd));
            if (index == 2 && (Ram32(obj + kObjFrame) & 0xFFFFFF) == kVersusBorderFrame && !(Ram8(obj + kObjOwnPalette) & 0x80) &&
                Ram8(obj + kObjMirrored) == 0) {
                DrawCoopBorder(c, obj);
                return Drawn::Hidden;
            }
        } else if (g_mem.coopPanel[0] != 0) {
            SetRam16(obj + kPanelSettledX, static_cast<uint16_t>(index < 2 ? kPanelLeftX : kPanelMiddleX));
        }
        return Drawn::AsIs;
    }
    if (handler == kSportLogoHandler && Ram8(obj + kObjKind) == kSportLogoSmall) {
        return Drawn::Hidden;
    }
    return Drawn::AsIs;
}

void SelectFrame() {
    if (g_mem.skipping && (!SoccerOnly() || ++g_mem.skipped > kMostSkipped)) {
        g_mem.skipping = false;
    }
    if (g_mem.skipping != g_mem.fast) {
        g_mem.fast = g_mem.skipping;
        SetFastForward(g_mem.fast);
    }
    // (the third panel's slots, let go once the game has freed them)
    for (uint32_t &obj : g_mem.coopPanel) {
        if (obj != 0 && (Ram8(obj + kObjActive) == 0 || Ram32(obj + kObjHandler) != kPanelHandlerMode)) {
            obj = 0;
        }
    }
}

void SelectState(Archive &ar) {
    ar.Mark(0x43535345); // CSSE
    ar.Pod(g_mem);
}

void RegisterSelect() {
    AddHook(HookAt(kSelectSetUp), "SelectSetUp", SelectSetUp);
    AddHook(HookAt(kSelectButtons), "SelectButtons", SelectButtons);
    AddHook(HookAt(kSelectMove), "SelectMove", SelectMove);
    AddHook(HookAt(kModeSelectControls), "ModeSelect", ModeSelect);
    AddHook(HookAt(kModeSetUpDone), "ModeSetUpDone", ModeSetUpDone);
    AddHook(HookAt(kPanelChooses), "PanelChooses", PanelChooses);
    AddHook(HookAt(kModeRight), "ModeRight", ModeRight);
    AddHook(HookAt(kModeLeft), "ModeLeft", ModeLeft);
    AddHook(HookAt(kModeChosen), "ModeChosen", ModeChosen);
}

} // namespace cps2recomp::csclub
