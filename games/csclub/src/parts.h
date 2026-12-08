// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Chanh Allaux
//
// Capcom Sports Club: what the parts of the game's own sources share. The map of the game is csclub.h (and
// PROGRESS.md); each part keeps its own state, saved with the machine's (online play runs frames again from it).
//
//   game.cpp    the "Soccer only" feature, the draw routine's hook (each part says what it makes of an object), and
//               the frame and the state, which go through every part
//   sound.cpp   sounds and music written into the game's sound queue
//   title.cpp   the title as Kick Stars': logo, background, palettes, its voices and the menu's music
//   attract.cpp the attract mode, soccer alone
//   select.cpp  the game select run unseen, and the mode select (its third entry, 2P VS CPU)
//   coop.cpp    2P VS CPU: two players on one team against the CPU
//   cheats.cpp  cheats (the CPU team idle)
//   markers.cpp the markers over the players' characters: co-op's yellow 2P, and at the screen's edge when off it
#pragma once

#include "csclub.h"

namespace cps2recomp {
class Archive;
}

namespace cps2recomp::csclub {

bool SoccerOnly();
uint16_t ProgramWord(uint32_t address);

// One piece into the object list (A4, on), as the game's writers put them (03C6DE, 03C928): X and Y the list's (an
// object's +34 plus its offset; 0x100 - its +36 plus its offset), a tile, its attributes (sizes, palette). Not when
// the frame's budget of pieces is spent (budget: false where the game has taken it already). `bank`: the y word's bank
// bits (the game's 0x2000; 0 for the port's own tiles, kCoopLabel).
void PutPiece(M68K &c, int x, int y, uint16_t tile, uint16_t attributes, bool budget = true,
              uint16_t bank = kObjectBankBits);

// What a part makes of an object the draw routine (03C552) is about to draw
enum class Drawn {
    AsIs,   // drawn as it is (perhaps after the part changed it)
    Hidden, // not drawn, as an object not shown
};

// sound.cpp: a sound or music into the game's sound queue, as the game's own requests are (only when the game takes
// sounds, and not when the queue is full)
void QueueSound(uint16_t code, uint8_t place = kSoundPlaceMiddle);

// Palettes into the objects' page (02639E: A0 the colours, D0 the first, D1 how many): a part that loads them itself
// returns true (the routine is done)
bool TitlePalettes(M68K &c);
bool SelectPalettes(M68K &c);

// title.cpp
void RegisterTitle();
Drawn TitleObject(M68K &c, uint32_t obj);
void TitleFrame();
void TitleState(Archive &ar);

// attract.cpp
void RegisterAttract();

// select.cpp
void RegisterSelect();
Drawn SelectObject(M68K &c, uint32_t obj);
void SelectFrame();
void SelectState(Archive &ar);
// From Start on the title to the mode select, run unseen
bool SelectSkipping();
// The graphics as loaded (Game::graphics): the third panel's label, "CO-OP", made where the board has no graphics
void MakeCoopLabel(uint8_t *graphics, size_t size);

// cheats.cpp
void RegisterCheats();

// coop.cpp
void RegisterCoop();
Drawn CoopObject(M68K &c, uint32_t obj);
void CoopBeforeFrame(const uint16_t *players);
void CoopFrame();
void CoopState(Archive &ar);
// The mode select's third entry was chosen: the next games are 2P VS CPU
void CoopChosen(bool on);
// 2P VS CPU being played (a match of it on)
bool CoopActive();

// markers.cpp
void RegisterMarkers();

} // namespace cps2recomp::csclub
