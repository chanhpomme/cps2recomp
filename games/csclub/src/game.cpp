// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Chanh Allaux
//
// Capcom Sports Club: what the game's own sources add to the port (the map of the game: csclub.h, PROGRESS.md; the
// parts: parts.h).
//
// Soccer only: Kick Stars alone, as a game of its own (title.cpp, attract.cpp, select.cpp), with a third way to play,
// two players on one team against the CPU (coop.cpp).
#include "parts.h"
#include "machine.h"
#include "state.h"

namespace cps2recomp {

namespace csclub {

bool SoccerOnly() {
    return FeatureOn("soccer_only");
}

uint16_t ProgramWord(uint32_t address) {
    const uint8_t *p = Program(address);
    return static_cast<uint16_t>((p[0] << 8) | p[1]);
}

void PutPiece(M68K &c, int x, int y, uint16_t tile, uint16_t attributes, bool budget, uint16_t bank) {
    if (budget) {
        const uint16_t left = Ram16(kObjBudget);
        if (left == 0) {
            return;
        }
        SetRam16(kObjBudget, static_cast<uint16_t>(left - 1));
    }
    // (the object list is the object memory, 700000-70FFFF: through the bus, as the game's writers do)
    const uint32_t to = c.a[4] & 0xFFFFFF;
    c.Write(to, 1, static_cast<uint16_t>((x & 0x3FF) | Ram16(kObjListBank)));
    c.Write(to + 2, 1, static_cast<uint16_t>((y & 0x3FF) | bank));
    c.Write(to + 4, 1, tile);
    c.Write(to + 6, 1, attributes);
    c.a[4] += 8;
}

namespace {
    // 03C552, an object about to be drawn: each part says what it makes of it. One not drawn leaves by the routine's
    // own way out for an object not shown (03C5A2, an rts).
    bool DrawObject(M68K &c) {
        if (!SoccerOnly()) {
            return false;
        }
        const uint32_t obj = c.a[6] & 0xFFFFFF;
        for (Drawn (*part)(M68K &, uint32_t) : {TitleObject, SelectObject, CoopObject}) {
            if (part(c, obj) == Drawn::Hidden) {
                Return(c);
                return true;
            }
        }
        return false;
    }

    // 02639E, palettes into the objects' page: a part may load them itself
    bool LoadObjectPalettes(M68K &c) {
        return TitlePalettes(c) || SelectPalettes(c);
    }

    void BeforeFrame(Machine &machine) {
        CoopBeforeFrame(machine.players);
    }

    void Frame(Machine &) {
        TitleFrame();
        SelectFrame();
        CoopFrame();
    }

    void State(Archive &ar) {
        ar.Mark(0x43534342); // CSCB
        TitleState(ar);
        SelectState(ar);
        CoopState(ar);
    }
} // namespace

} // namespace csclub

void RegisterGame() {
    using namespace csclub;
    Game &game = TheGame();
    game.features.push_back({"soccer_only", "Game", "Soccer only",
                             "Kick Stars alone: the title is Kick Stars' (its logo, on the green background), the attract "
                             "mode shows soccer only, Start goes straight to the mode select, which adds 2P VS CPU (two "
                             "players on one team). Off: all three sports, as the board has them.",
                             kFeatureEnhanced});
    AddHook(HookAt(kDrawObject), "DrawObject", DrawObject);
    AddHook(HookAt(kLoadObjectPalettes), "LoadObjectPalettes", LoadObjectPalettes);
    RegisterTitle();
    RegisterAttract();
    RegisterSelect();
    RegisterCoop();
    RegisterCheats();
    RegisterMarkers();
    game.beforeFrame = BeforeFrame;
    game.frame = Frame;
    game.state = State;
    game.graphics = MakeCoopLabel;
}

} // namespace cps2recomp
