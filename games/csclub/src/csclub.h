// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Chanh Allaux
//
// Capcom Sports Club (csclub, Europe 971017): what the port knows of the game's memory and code. Every address here
// was found in this set's program (games/csclub/PROGRESS.md says how, and has the rest of the map).
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

namespace cps2recomp::csclub {

// --- Work RAM (A5 = FF8000 throughout the game) ---

// The game select's cursor (word): its place on the screen, 0 Smash Stars (tennis, left), 1 Kick Stars (soccer, the
// middle, where it starts), 2 Dunk Stars (basketball, right). -0x7F48(a5).
constexpr uint32_t kSelectCursor = 0xFF00B8;
constexpr uint8_t kPlaceTennis = 0, kPlaceSoccer = 1, kPlaceBasketball = 2;
// The sports this credit has cleared (byte, 0xBA0(a5)): bit 0 soccer, bit 1 tennis, bit 2 basketball. The select
// screen marks a cleared one "CLEAR!" and its cursor goes past it (002A58, 002A7E); with one left (3, 5, 6) the cursor
// does not move (the jump table at 0029BE); 7 is all three (0319B4 and others). Cleared when a game begins (001E12,
// 001F18) and by the settings' reset (030A08).
constexpr uint32_t kCleared = 0xFF8BA0;
constexpr uint8_t kClearedSoccer = 1, kClearedTennis = 2, kClearedBasketball = 4;

// The objects: slots of 0x80 bytes from FFD03E (A6 in their code). Offsets in a slot:
constexpr uint32_t kSlots = 0xFFD03E, kSlotSize = 0x80;
constexpr uint32_t kObjActive = 0x00;  // byte: in use
constexpr uint32_t kObjVisible = 0x01; // byte: drawn (the draw lists take it only with both: 011CA0...)
constexpr uint32_t kObjIndex = 0x03;   // byte: which of its kind (the select's panels: their place, as kSelectCursor)
constexpr uint32_t kObjFrame = 0x12;   // long: the frame record drawn (ROM, below)
constexpr uint32_t kObjScript = 0x16;  // long: the animation script's next step (6 bytes a step: frame, then time)
constexpr uint32_t kObjX = 0x20, kObjY = 0x24; // words: where it is (screen x + 0x40 for objects)
constexpr uint32_t kObjHandler = 0x30; // long: its routine

// --- Code ---

// Draws one object (A6) from its frame record: the record's first word is its pieces (taken from the frame's object
// budget, 0xC70(a5)), the second chooses the writer by a jump at 03C5A4 (0 03C612, 4 03C6DE, 8 03C67A), which put the
// pieces in the object list (A4).
constexpr uint32_t kDrawObject = 0x03C552;
// The game select's and mode select's task: its step (+0x10 of its slot) chooses by the jump at 0026E4: 0 002700 the
// game select set up (its own +0x12 0 the first frame), 4 00295A the game select, 8 002B12 a sport chosen, 0xC 002B96 the
// mode select set up, 0x10 002C60 the mode select, 0x14 002D22
constexpr uint32_t kSelectSetUp = 0x002700;
// The game select's buttons (in 0029A2, after the controls are read into D7 by 002E68: bits 4-6 the buttons, which choose
// the sport under the cursor at 0029F0; bit 0 right, 1 left)
constexpr uint32_t kSelectButtons = 0x0029A6;
// The mode select (1P PLAY / 2P VS, after a sport is chosen) reads its controls here, each frame it is up
constexpr uint32_t kModeSelectControls = 0x002C7C;
// The sport backgrounds. 01243C: scroll 3's pattern and its palette (page 3, entry 0) for the sport in D0 (0 soccer, 1
// tennis, 2 basketball, 3 Capcom Sports Club's own, the title's and the game select's; 4-8 others); tilemaps from 010C38
// and palettes from 007B54 by the table at 0124B8. 0123C8: scroll 2's map palette (page 2, entry 0) for the one in D1, from
// the table at 01240E (0 007394 green ... 3 007354 blue); 0123BA chooses 3 unless FF8BDB is set, then FF8BF2's.
constexpr uint32_t kScroll3Background = 0x01243C, kScroll2MapPalette = 0x0123C8;
constexpr uint8_t kBackgroundSoccer = 0, kBackgroundClub = 3;
// The same colours as the loaders take them: the map's (soccer, Capcom Sports Club's) and the pattern's
constexpr uint32_t kSoccerMapPalette = 0x007394, kClubMapPalette = 0x007354;
constexpr uint32_t kSoccerPatternPalette = 0x007C34, kClubPatternPalette = 0x007BF4;
// A fade from white, a step (A2 the colours, A1 where they go in the palette, D5 how many palettes: the title's fade in,
// 025D9E, by its table at 0260EA, read as data: 914000 from 009814 (8, the objects'), 914100 from 006614, 914200 from
// 066CA6, 914240 from 00C814 (14), 914800 from 007354 (the map), 914C00 from 007BF4 (the pattern))
constexpr uint32_t kFadeFromWhite = 0x025DDA;
// Palettes from ROM into the palette (A0 the colours, D0 the first palette, D1 how many; each colour's brightness kept
// as video memory has it): 02639E the objects' page, 0263A8 page 1, 0263B2 scroll 2's, 0263BC scroll 3's (all at 0263C2)
constexpr uint32_t kLoadObjectPalettes = 0x02639E;
// The title logo's eight object palettes (the title loads them with 02639E at 0121E8, and fades them in from white)
constexpr uint32_t kTitleLogoPalettes = 0x009814, kTitleLogoPaletteCount = 8;
// The sport chosen (byte, 0xBF2(a5): 0 soccer, 1 tennis, 2 basketball), and whether the map is the sport's (0xBDB(a5))
constexpr uint32_t kSport = 0xFF8BF2, kMapIsSport = 0xFF8BDB;
// Set (st) after the palette in video memory is changed (the loaders at 02639E-0263E6 do)
constexpr uint32_t kPaletteChanged = 0xFF8B4E;
// The object palettes (page 0 of the palette at 914000: 16 colours of a 4-bit brightness and RGB a word, 32 bytes each)
constexpr uint32_t kObjectPalettes = 0x914000;
// The game select's left and right (in the routine at 0029A2, run every frame of the screen): the jump table at 0029BE
// comes here unless one sport is left; it moves the cursor (002A3A right, 002A64 left) past the cleared ones.
constexpr uint32_t kSelectMove = 0x0029DE;

// Sound: 006020 asks for the sound in D0 (when the demonstrations' sound is on or a game is played: FF8BE2, FF8BDE), into
// the queue (005F8C: 16-byte entries at FF9152, the write index at FF8AFA, the read index at FF8AFC); 0060AE the same with
// its fields (+4 D2, +6 D1, +7 D3, +8 D4; 006020 puts 0 at +4 and 0x10 at +6); 006040 with a place (D1), the games'
// sounds. 005E90 asks for music (D0; not while FF8C18 is set). A small routine for each sound at 0061DE-006450.
constexpr uint32_t kRequestSound = 0x006020, kRequestSoundPlaced = 0x0060AE, kRequestMusic = 0x005E90;
constexpr uint32_t kSoundQueue = 0xFF9152, kSoundQueueWrite = 0xFF8AFA, kSoundQueueRead = 0xFF8AFC;
constexpr uint16_t kSoundEntry = 0x10, kSoundQueueMask = 0x3F0;
// An entry: +0 the sound, +2 a word, +4 a word (006020: 0), +6 its place (006020 and 005E90: 0x10, the middle), +7 a byte,
// +8 a long; 005E90's are all 0 but +6
constexpr uint8_t kSoundPlaceMiddle = 0x10;
// Whether sounds are taken (005F78: any of them set; 006020 and 0060AE look at the last two), and no music (005E90)
constexpr uint32_t kSoundAlways = 0xFF8BE5, kSoundDemonstrations = 0xFF8BE2, kSoundPlaying = 0xFF8BDE;
constexpr uint32_t kMusicOff = 0xFF8C18;
// The music (by 005E90): 26 the opening (7.5 s, at the start), 1 the attract mode's (from its sport previews through the
// title), 2 after the attract mode's demonstration (the winnings); 3, 4, 7, 8, 9, A also play on (the games', not yet
// placed); 5, 6 short. The menu (the title with a credit in) has none: a coin stops the attract mode's (FFFF, 1 by 005F78).
constexpr uint16_t kMusicAttract = 0x0001;
// The title's sounds: EA and EC its logo's pieces flying in (0062B8, 0062C8), EB as its logo is made (0062D8, by
// 0060AE); its voice, 40 then 60 (006302), when a title object's countdown (+2C, 01D37C) ends: as the title is done in
// the attract mode, and as a coin brings the title back. Each about 1.7 s alone.
constexpr uint32_t kTitleVoice = 0x006302;
constexpr uint16_t kTitleLogoSound = 0xEB;
// Others: E7 "Kick Stars!", E8 tennis's, E9 basketball's name (006418, by 0063FC when a sport is chosen); E1-E4 the game
// select's cursor and choice; E0 a coin; 46/49, 67/6A, 48/4B the sport previews' (soccer, tennis, basketball: tables
// 006408 and 006410, 40/60 being Capcom Sports Club's own); 42 the mode select's.
constexpr uint16_t kVoiceKickStars = 0xE7;
// Credits (byte); FF8C21 counts coins
constexpr uint32_t kCredits = 0xFF8AE9;

// --- ROM: frame records (header word count, word writer, ..., then the pieces: tile, attributes) ---

// The title's "STARRING / BASKETBALL TENNIS & SOCCER", one record of two block objects (tile 63B0, 16x1 blocks, and 638B,
// 5x1, palette 3), held by the script step at 01D5F4 (the title's scripts from 01D53A).
constexpr uint32_t kTitleStarringFrame = 0x1FB4EE;

// The title's objects: all with the routine 01D270 and scripts from 01D53A (word offsets at 01D540). The logo (kObjIndex
// 0, frame 1FBCE6 at the end of its script, 01D552) at x 256, y 160; the three characters, indices 11-13 (frames 1F8954
// basketball, 1F8974 tennis, 1F8920 soccer); the "STARRING" line (index 0, kTitleStarringFrame). Its "PRESS START",
// "CAPCOM" and "CREDIT" are another routine's (01D5FC, palettes 13 and up).
constexpr uint32_t kTitleHandler = 0x01D270, kTitleScripts = 0x01D53A, kTitleScriptsEnd = 0x01D600;
constexpr uint32_t kTitleLogoFrame = 0x1FBCE6;
constexpr uint8_t kTitleFirstCharacter = 11, kTitleLastCharacter = 13;
// Kick Stars' logo ("KICK STARS / CAP'S MINISOCCER"), shown when soccer is chosen: the object with the routine 0036C2,
// frame 1FBF6A (87 block objects, palettes 0-3 plus its 0x2F, which it sets to 0x16), at x 256, y 144. Its four palettes
// for soccer are at 009994 (the table at 003782, read PC-relative: 0 009994 soccer, 1 009A14 tennis, 2 009914 basketball).
constexpr uint32_t kKickStarsLogoFrame = 0x1FBF6A, kKickStarsLogoPalettes = 0x009994;
constexpr int16_t kKickStarsLogoX = 0x100, kKickStarsLogoY = 0x90;
constexpr uint32_t kObjPaletteAdd = 0x2F; // byte: added to every piece's palette (03C726)
// The same routine (0036C2) draws the sports' little logos in the mode select's corners (+2, kObjKind, 1: made at 002BA2):
// index 1 Capcom Sports Club's (x 128, y 48, frame 00399C), index 0 the sport's (x 384, y 48)
constexpr uint32_t kSportLogoHandler = 0x0036C2;
constexpr uint32_t kObjKind = 0x02; // byte: which kind of its routine's objects
constexpr uint8_t kSportLogoSmall = 1, kSmallLogoClub = 1;
// The game select's panels: one object each, with this routine, its kObjIndex its place (kPlace...); each draws its
// whole panel (border, picture and logo) from one frame: 1F7DC0 tennis (88 pieces), 1F7D00 soccer (100), 1F7C30
// basketball (92). The screen's other objects: its heading (handler 00354E, frame 1F6E0C), the countdown's digits
// (0033DC, frames 0034CC and 003520, low ROM) and "INSERT COIN" / "JOIN IN!" (00354E, 003692).
constexpr uint32_t kPanelHandler = 0x002F24;

} // namespace cps2recomp::csclub
