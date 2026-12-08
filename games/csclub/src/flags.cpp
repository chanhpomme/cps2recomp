// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Chanh Allaux
//
// Capcom Sports Club, Soccer only: Portugal's and the Netherlands' flags and names (in Russia's and Canada's places in
// the sports' list: countries.cpp). The game has them in four kinds:
//
// - The small flag (a 2 x 1 tile picture: the team select's row, the bracket, the score bar, the results) and the name
//   (a picture 3 to 5 tiles wide: the team select, the score bar): made by the port as tiles of its own where the board
//   has none (bank 0, as the CO-OP label), when the game starts. The Netherlands' flag is Russia's bands put in its order;
//   Portugal's Mexico's green and red, with a small round emblem; the names are letters cut from the game's own names
//   (P from JAPAN, D from CANADA...). The objects that would draw Russia's and Canada's draw these (FlagsObject), the
//   score bar's table points at them, and the results' list is given them (078022).
// - The big flags (the portrait's, behind it, and the VS screen's, both of tiles of one colour): Russia's rows put in the
//   Netherlands' order, in Russia's colours; Portugal's of Mexico's green and red tiles, in Mexico's colours.
//
// Portugal's emblem is on all of them, alike: on the green and red's border, mostly yellow (the armillary sphere: a gold
// ring and its band) with the red shield in it, white inside but for its blue. The small flag's drawn by hand (13 x 13);
// the big flags' drawn at their size, cut into tiles of the port's (bank 0) where it is, and those flags drawn by the
// port (FlagsObject: the game's writers put every tile in bank 1), as the game's writers place them.
// - The VS screen's name, in the yellow font: spelled.
//
// The USA's and the UK's names are spelled by the port too, "USA" and "UK" (the game's "U S A", "U K", spaced out):
// the letters cut from the game's names.
// The names the port makes are placed as the game's are (their middle at the frame's 40): the team select's start
// where the game's do.
#include "parts.h"

#include <algorithm>
#include <map>
#include <cstring>
#include <tuple>
#include <string>

namespace cps2recomp::csclub {

namespace {
    enum { kPortugalOne, kNetherlandsOne, kMadeCountries };
    constexpr uint8_t kMadeCountry[kMadeCountries] = {kPortugal, kNetherlands};
    // The names the port spells, and its tiles for each (bank 0, below the board's graphics: as many as it takes)
    struct Named {
        uint8_t country;
        const char *spelled;
        uint32_t tiles;
    };
    constexpr Named kNamed[] = {
        {kPortugal, "PORTUGAL", 0xFC10}, {kNetherlands, "NETHERLANDS", 0xFC20}, {kUsa, "USA", 0xFC30}, {kUnitedKingdom, "UK", 0xFC34},
    };
    constexpr int kNames = static_cast<int>(std::size(kNamed));
    // (each made country's small flag: two tiles)
    constexpr uint32_t kFlagTiles = 0xFC00;
    // (Portugal's big flags' tiles with the emblem: the portrait's, then the VS screen's)
    constexpr uint16_t kEmblemTiles = 0xFD00, kEmblemTilesEnd = 0xFE00;
    enum { kPortraitBig, kVsBig, kBigFlags };
    // Portugal's big flags: their frames (the port's, made by MakeFlagsData) and their tiles where the emblem is (by the
    // piece's place)
    uint32_t g_bigFrame[kBigFlags] = {};
    std::map<std::pair<int, int>, uint16_t> g_bigEmblem[kBigFlags];
    // The frames the port's are drawn for (Russia's or Canada's flags; the names' countries' own names)
    uint32_t g_flagFrame[kMadeCountries] = {};
    struct Name {
        bool ok = false;
        int tiles = 0, last = 0; // (its picture's tiles, its last column)
        uint32_t frame = 0;
    };
    Name g_names[kNames];
    // A name's place in its frame: its middle at the game's
    int NamePlace(const Name &name) {
        return (2 * kNameMiddle - name.last) / 2;
    }

    uint32_t ProgramLong(uint32_t address) {
        return (static_cast<uint32_t>(ProgramWord(address)) << 16) | ProgramWord(address + 2);
    }
    // A country's script in one of the game's tables of them (word offsets from the table), and its first frame
    uint32_t Script(uint32_t table, uint8_t country) {
        return table + static_cast<uint32_t>(static_cast<int16_t>(ProgramWord(table + country * 2u)));
    }
    uint32_t FirstFrame(uint32_t table, uint8_t country) {
        return ProgramLong(Script(table, country)) & 0xFFFFFF;
    }

    // A one-piece picture (the type 0 frames): its tiles' pixels, W x 16
    struct Picture {
        int width = 0, last = 0; // (its tiles' width; its last column, a made name's)
        uint8_t pixels[16][128];
    };
    void ReadPicture(const uint8_t *graphics, uint32_t frame, Picture &picture) {
        const uint32_t tile = kObjectBank + ProgramWord(frame + kFramePieceTile);
        const int tiles = ((ProgramWord(frame + kFramePieceAttributes) >> 8) & 0xF) + 1;
        picture.width = tiles * 16;
        for (int t = 0; t < tiles; t++) {
            uint8_t px[16][16];
            ReadTile(graphics, tile + static_cast<uint32_t>(t), px);
            for (int row = 0; row < 16; row++) {
                memcpy(&picture.pixels[row][t * 16], px[row], 16);
            }
        }
    }
    void WritePicture(uint8_t *graphics, uint32_t tile, const Picture &picture) {
        for (int t = 0; t * 16 < picture.width; t++) {
            uint8_t px[16][16];
            for (int row = 0; row < 16; row++) {
                memcpy(px[row], &picture.pixels[row][t * 16], 16);
            }
            WriteTile(graphics, tile + static_cast<uint32_t>(t), px);
        }
    }

    // Where each letter is cut from: a country whose name has it, and its columns in that name's picture (the names'
    // letters are 7 or 8 pixels wide with their outline, 0 or 1 apart: found by looking)
    struct Source {
        char letter;
        uint8_t country;
        int from, to;
    };
    constexpr Source kSources[] = {
        {'A', 0x00, 12, 20},    {'P', 0x00, 21, 29},    {'N', 0x00, 38, 46}, // JAPAN
        {'O', kKorea, 12, 20},  {'E', kKorea, 29, 37},                        // KOREA
        {'R', kRussia, 2, 10},  {'U', kRussia, 10, 18}, {'S', kRussia, 18, 26}, // RUSSIA
        {'T', 0x0D, 11, 18},    {'L', 0x0D, 29, 36},                          // ITALY
        {'G', 0x0C, 13, 21},                                                  // GERMANY
        {'H', kChina, 13, 21},                                                // CHINA
        {'D', kCanada, 32, 40},                                               // CANADA
        {'K', kUnitedKingdom, 29, 37},                                        // U K
    };

    // The name spelled in the game's names' letters, a column apart
    bool MakeName(const uint8_t *graphics, const char *spelled, Picture &name) {
        memset(name.pixels, kClear, sizeof(name.pixels));
        int x = 0;
        for (const char *letter = spelled; *letter; letter++) {
            const Source *source = nullptr;
            for (const Source &one : kSources) {
                source = one.letter == *letter ? &one : source;
            }
            Picture from;
            if (!source || x + source->to - source->from > 128) {
                return false;
            }
            ReadPicture(graphics, FirstFrame(kNamePictures, source->country), from);
            if (source->to > from.width) {
                return false;
            }
            for (int row = 0; row < 16; row++) {
                memcpy(&name.pixels[row][x], &from.pixels[row][source->from], static_cast<size_t>(source->to - source->from));
            }
            x += source->to - source->from + 1;
        }
        name.width = (x + 15) / 16 * 16;
        name.last = x - 2;
        return true;
    }

    // Portugal's emblem's colours
    enum class Ink { None, Yellow, Gold, Red, White, Blue };
    // The small flag's, by hand (its middle on the green and red's border, column 13, row 8)
    constexpr const char *kSmallEmblem[13] = {
        "....GGGGG....", "..GGYYYYYGG..", ".GYYYYYYYYYG.", ".GYYRRRRRYYG.", "GYYYRWBWRYYYG", "GGGGRBBBRGGGG", "GYYYRWBWRYYYG",
        "GYYYRRRRRYYYG", "GYYYYRRRYYYYG", ".GYYYYYYYYYG.", ".GYYYYYYYYYG.", "..GGYYYYYGG..", "....GGGGG....",
    };
    Ink SmallInk(char c) {
        switch (c) {
        case 'Y': return Ink::Yellow;
        case 'G': return Ink::Gold;
        case 'R': return Ink::Red;
        case 'W': return Ink::White;
        case 'B': return Ink::Blue;
        }
        return Ink::None;
    }
    // A big flag's, at radius `radius`: (hx, hy) a pixel's middle from the emblem's, in half pixels
    Ink BigInk(int hx, int hy, int radius) {
        const int h = 2 * radius, d2 = hx * hx + hy * hy;
        if (d2 > h * h) {
            return Ink::None;
        }
        const int ring = std::max(2, h / 8);
        if (d2 > (h - ring) * (h - ring)) {
            return Ink::Gold;
        }
        // The shield: its sides straight, narrowing below to a rounded point; a red border, white inside, its five blue
        // quinas in a cross
        const int top = -h * 42 / 100, bottom = h * 50 / 100, narrows = h * 12 / 100, side = h * 36 / 100;
        const int border = std::max(2, h / 7);
        auto halfWidth = [&](int y, int inset) {
            const int w = side - inset;
            if (y <= narrows) {
                return w;
            }
            return w * (bottom - inset - y) / std::max(1, bottom - inset - narrows);
        };
        if (hy >= top && hy <= bottom && std::abs(hx) <= halfWidth(hy, 0)) {
            if (hy < top + border || hy > bottom - border || std::abs(hx) > halfWidth(hy, border)) {
                return Ink::Red;
            }
            const int middle = (top + bottom) / 2, apart = h * 17 / 100, size = std::max(2, h * 8 / 100);
            for (const auto &[qx, qy] : {std::pair{0, 0}, std::pair{-apart, 0}, std::pair{apart, 0}, std::pair{0, -apart},
                                         std::pair{0, apart}}) {
                if (std::abs(hx - qx) <= size && std::abs(hy - middle - qy) <= size) {
                    return Ink::Blue;
                }
            }
            return Ink::White;
        }
        // (the sphere's band across it)
        if (std::abs(hy) <= std::max(1, h / 12)) {
            return Ink::Gold;
        }
        return Ink::Yellow;
    }

    // A big flag's pieces (Russia's frame: their places, a tile each), and where Portugal's green ends and its emblem is
    struct BigLayout {
        std::vector<std::pair<int, int>> at;
        int widest = 0, lowest = 0, split = 0;
    };
    BigLayout Layout(uint32_t frame, bool type4) {
        BigLayout layout;
        const int pieces = ProgramWord(frame + (type4 ? kFramePieces : 0));
        const uint32_t places = ProgramLong(frame + kFramePlaces) & 0xFFFFFF;
        int x = 0, y = 0;
        for (int p = 0; p < pieces; p++) {
            x += static_cast<int16_t>(ProgramWord(places + p * 4u));
            y += static_cast<int16_t>(ProgramWord(places + p * 4u + 2));
            layout.at.push_back({x, y});
            layout.widest = std::max(layout.widest, x + 16);
            layout.lowest = std::max(layout.lowest, y + 16);
        }
        // (the green's end: two fifths along, by pieces as the flag's tiles are)
        layout.split = layout.widest;
        for (const auto &[px, py] : layout.at) {
            if (px * 5 >= layout.widest * 2) {
                layout.split = std::min(layout.split, px);
            }
        }
        return layout;
    }
    // Portugal's big flag's tiles where its emblem is: the flag's own green or red (pens 9 and 2 of Mexico's big flags'
    // colours) with the emblem on them, in those colours (5 yellow, 6 gold, 2 red, 0 white, 12 blue)
    void MakeBigEmblem(uint8_t *graphics, int which, uint32_t frame, bool type4, uint16_t &next) {
        static constexpr uint8_t kPens[] = {kClear, 5, 6, 2, 0, 12};
        constexpr uint8_t kGreen = 9, kRed = 2;
        const BigLayout layout = Layout(frame, type4);
        const int cx = layout.split, cy = layout.lowest / 2, radius = layout.lowest / 4;
        for (const auto &[px, py] : layout.at) {
            uint8_t pixels[16][16];
            bool any = false;
            for (int r = 0; r < 16; r++) {
                for (int k = 0; k < 16; k++) {
                    const Ink ink = BigInk(2 * (px + k) + 1 - 2 * cx, 2 * (py + r) + 1 - 2 * cy, radius);
                    any = any || ink != Ink::None;
                    pixels[r][k] = ink != Ink::None ? kPens[static_cast<int>(ink)] : px < layout.split ? kGreen : kRed;
                }
            }
            if (any && next < kEmblemTilesEnd) {
                WriteTile(graphics, next, pixels);
                g_bigEmblem[which][{px, py}] = next++;
            }
        }
    }

    // The small flags: the Netherlands' Russia's bands in its order (red, white, blue: Russia's white, blue and red);
    // Portugal's Mexico's green and red (two fifths green), with a small round emblem in the eagle's gold
    void MakeFlags(uint8_t *graphics) {
        Picture russia, mexico;
        ReadPicture(graphics, FirstFrame(kSmallFlags, kRussia), russia);
        ReadPicture(graphics, FirstFrame(kSmallFlags, kMexico), mexico);
        Picture netherlands = russia;
        const uint8_t white = russia.pixels[0][16], blue = russia.pixels[8][16], red = russia.pixels[15][16];
        for (int row = 0; row < 16; row++) {
            for (int x = 0; x < russia.width; x++) {
                const uint8_t v = russia.pixels[row][x];
                netherlands.pixels[row][x] = v == white ? red : v == blue ? white : v == red ? blue : v;
            }
        }
        // Portugal's: Mexico's green and red (two fifths green), its emblem by hand in Mexico's small flags' colours
        // (palette 0x1C: A yellow, 7 gold, 3 red, 0 white, 5 blue)
        static constexpr uint8_t kSmallPens[] = {kClear, 0xA, 0x7, 0x3, 0x0, 0x5};
        Picture portugal = mexico;
        const uint8_t green = mexico.pixels[0][0], mexicoRed = mexico.pixels[0][mexico.width - 1];
        constexpr int kSplit = 13, kMiddleRow = 8, kHalf = 6;
        for (int row = 0; row < 16; row++) {
            for (int x = 0; x < portugal.width; x++) {
                portugal.pixels[row][x] = x < kSplit ? green : mexicoRed;
                const int er = row - kMiddleRow + kHalf, ec = x - kSplit + kHalf;
                if (er >= 0 && er <= 2 * kHalf && ec >= 0 && ec <= 2 * kHalf) {
                    const Ink ink = SmallInk(kSmallEmblem[er][ec]);
                    if (ink != Ink::None) {
                        portugal.pixels[row][x] = kSmallPens[static_cast<int>(ink)];
                    }
                }
            }
        }
        WritePicture(graphics, kFlagTiles, portugal);
        WritePicture(graphics, kFlagTiles + 2, netherlands);
    }

    // The port's tile for a made country's flag or name, drawn for Russia's or Canada's (an object, its frame one of
    // theirs): as the game's writer (03C612) puts a one-piece frame, from bank 0
    // (`placeX`: its own place across, a name's; else the frame's)
    Drawn DrawMade(M68K &c, uint32_t obj, uint32_t frame, uint32_t tile, int tiles, const int *placeX = nullptr) {
        uint16_t attributes = ProgramWord(frame + kFramePieceAttributes);
        const uint8_t own = Ram8(obj + kObjOwnPalette);
        if (own & 0x80) {
            attributes = static_cast<uint16_t>((attributes & 0xFFE0) | (own & 0x1F));
        }
        attributes = static_cast<uint16_t>(attributes + static_cast<int8_t>(Ram8(obj + kObjPaletteAdd)));
        attributes = static_cast<uint16_t>((attributes & 0xF0FF) | ((tiles - 1) << 8));
        const uint32_t place = ProgramLong(frame + kFramePiecePlace) & 0xFFFFFF;
        const int x = static_cast<int16_t>(Ram16(obj + kObjScreenX)) + (placeX ? *placeX : static_cast<int16_t>(ProgramWord(place)));
        const int y = 0x100 - static_cast<int16_t>(Ram16(obj + kObjScreenY)) + static_cast<int16_t>(ProgramWord(place + 2));
        PutPiece(c, x, y, static_cast<uint16_t>(tile), attributes, true, 0);
        return Drawn::Hidden;
    }

    // Portugal's big flag (the port's frame, its emblem's tiles in bank 0), drawn as the game's writers do: type 4 by
    // 03C6DE, type 0xC by 03C67A (its y with FF06EC): each piece at +34 and +36 and its place (the places added up),
    // its palette +6's if negative, +2F added; the frame's tiles charged to the budget first (03C564)
    Drawn DrawBig(M68K &c, uint32_t obj, uint32_t frame) {
        const uint16_t type = ProgramWord(frame + 2);
        const bool type4 = type == kFrameFour;
        const int pieces = ProgramWord(frame + (type4 ? kFramePieces : 0));
        if (Ram16(kObjNoBudget) == 0) {
            const uint16_t left = Ram16(kObjBudget), need = ProgramWord(frame);
            if (left < need) {
                return Drawn::Hidden;
            }
            SetRam16(kObjBudget, static_cast<uint16_t>(left - need));
        }
        const int8_t own = static_cast<int8_t>(Ram8(obj + kObjOwnPalette)), add = static_cast<int8_t>(Ram8(obj + kObjPaletteAdd));
        const int8_t bankOwn = static_cast<int8_t>(Ram8(obj + kObjBankOwn));
        const uint16_t bank = bankOwn < 0 ? static_cast<uint16_t>((bankOwn & 7) << 13) : Ram16(kObjListBank);
        const uint32_t places = ProgramLong(frame + kFramePlaces) & 0xFFFFFF;
        int x = static_cast<int16_t>(Ram16(obj + kObjScreenX));
        int y = 0x100 - static_cast<int16_t>(Ram16(obj + kObjScreenY)) + (type4 ? 0 : static_cast<int16_t>(Ram16(kObjListCameraY)));
        for (int p = 0; p < pieces; p++) {
            x += static_cast<int16_t>(ProgramWord(places + p * 4u));
            y += static_cast<int16_t>(ProgramWord(places + p * 4u + 2));
            const uint16_t tile = ProgramWord(frame + kFrameFirst + static_cast<uint32_t>(p * (type4 ? 4 : 2)));
            uint16_t attributes = type4 ? ProgramWord(frame + kFrameFirst + p * 4u + 2) : ProgramWord(frame + kFramePieces);
            if (own < 0) {
                attributes = static_cast<uint16_t>((attributes & 0xFFE0) | (own & 0x1F));
            }
            attributes = static_cast<uint16_t>(attributes + add);
            const bool ours = tile >= kEmblemTiles && tile < kEmblemTilesEnd;
            const uint32_t to = c.a[4] & 0xFFFFFF;
            c.Write(to, 1, static_cast<uint16_t>((x & 0x3FF) | bank));
            c.Write(to + 2, 1, static_cast<uint16_t>((y & 0x3FF) | (ours ? 0 : kObjectBankBits)));
            c.Write(to + 4, 1, tile);
            c.Write(to + 6, 1, attributes);
            c.a[4] += 8;
        }
        return Drawn::Hidden;
    }

    // 078022, a country's small flag into a list (A3; the results': D7 the country, its x and y written already; the
    // flag's tile from 13234, then 0x114 or 0x115): a made country's the port's, from bank 0
    bool ResultsFlag(M68K &c) {
        const uint8_t country = static_cast<uint8_t>(c.d[7]);
        for (int n = 0; n < kMadeCountries; n++) {
            if (!SoccerOnly() || country != kMadeCountry[n]) {
                continue;
            }
            const uint32_t list = c.a[3] & 0xFFFFFF;
            c.Write(list - 2, 1, static_cast<uint16_t>(c.Read(list - 2, 1) & ~0x6000u));
            c.Write(list, 1, static_cast<uint16_t>(kFlagTiles + 2 * n));
            c.Write(list + 2, 1, static_cast<uint16_t>(Ram8(c.a[4] + 4) ? 0x115 : 0x114));
            c.a[3] += 4;
            Return(c);
            return true;
        }
        return false;
    }
} // namespace

// The graphics as loaded: the made countries' small flags and names
void MakeCountryTiles(uint8_t *graphics, size_t size) {
    if (size < kObjectBank * 128u) {
        return;
    }
    MakeFlags(graphics);
    for (int n = 0; n < kMadeCountries; n++) {
        g_flagFrame[n] = FirstFrame(kSmallFlags, kMadeCountry[n]);
    }
    uint16_t next = kEmblemTiles;
    MakeBigEmblem(graphics, kPortraitBig, FirstFrame(kPortraitFlags, kRussia), false, next);
    MakeBigEmblem(graphics, kVsBig, FirstFrame(kVsFlags, kRussia), true, next);
    // (every name spelled before any is written: the UK's K is cut from its own name)
    Picture names[kNames];
    for (int n = 0; n < kNames; n++) {
        g_names[n].frame = FirstFrame(kNamePictures, kNamed[n].country);
        g_names[n].ok = MakeName(graphics, kNamed[n].spelled, names[n]);
    }
    for (int n = 0; n < kNames; n++) {
        if (g_names[n].ok) {
            WritePicture(graphics, kNamed[n].tiles, names[n]);
            g_names[n].tiles = names[n].width / 16;
            g_names[n].last = names[n].last;
        }
    }
}

Drawn FlagsObject(M68K &c, uint32_t obj) {
    if (!SoccerOnly()) {
        return Drawn::AsIs;
    }
    const uint32_t frame = Ram32(obj + kObjFrame) & 0xFFFFFF;
    for (int n = 0; n < kBigFlags; n++) {
        if (g_bigFrame[n] && frame == g_bigFrame[n]) {
            return DrawBig(c, obj, frame);
        }
    }
    for (int n = 0; n < kMadeCountries; n++) {
        if (g_flagFrame[n] && frame == g_flagFrame[n]) {
            return DrawMade(c, obj, frame, kFlagTiles + 2 * static_cast<uint32_t>(n), 2);
        }
    }
    for (int n = 0; n < kNames; n++) {
        if (g_names[n].ok && frame == g_names[n].frame) {
            // (the team select's: placed where the game's start, player 1's, or end, player 2's; elsewhere its middle
            // at the frame's, as the game's)
            int place = NamePlace(g_names[n]);
            if ((Ram32(obj + kObjHandler) & 0xFFFFFF) == kTeamNameHandler) {
                const int x = static_cast<int16_t>(Ram16(obj + kObjScreenX));
                place = x < kNamesMiddle ? kNameLeft - x : kNameRight - g_names[n].last - x;
            }
            return DrawMade(c, obj, frame, kNamed[n].tiles, g_names[n].tiles, &place);
        }
    }
    return Drawn::AsIs;
}

void MakeFlagsData(const std::function<void(uint32_t address, const std::vector<uint8_t> &bytes)> &write) {
    auto word = [](std::vector<uint8_t> &bytes, uint32_t value) {
        bytes.push_back(static_cast<uint8_t>(value >> 8));
        bytes.push_back(static_cast<uint8_t>(value));
    };
    auto longword = [&word](std::vector<uint8_t> &bytes, uint32_t value) {
        word(bytes, value >> 16);
        word(bytes, value & 0xFFFF);
    };
    // (the game's, read before any is written over)
    const uint8_t mexicoFlagColours = Program(kSmallFlagColours + kMexico)[0];
    const uint8_t mexicoBigColours = Program(kBigFlagColours + kMexico)[0], russiaBigColours = Program(kBigFlagColours + kRussia)[0];
    const uint32_t russiaVsName = FirstFrame(kVsNames, kRussia);
    const uint32_t russiaPortraitFlag = FirstFrame(kPortraitFlags, kRussia), russiaVsFlag = FirstFrame(kVsFlags, kRussia);
    uint32_t to = kMadeFrames;
    auto frameFor = [&](uint32_t table, uint8_t country, const std::vector<uint8_t> &frame) {
        write(to, frame);
        std::vector<uint8_t> script;
        longword(script, to);
        write(Script(table, country), script);
        to += (static_cast<uint32_t>(frame.size()) + 15) & ~15u;
    };
    for (int n = 0; n < kNames; n++) {
        const uint8_t country = kNamed[n].country;
        const std::string spelled = kNamed[n].spelled;
        // The VS screen's name, in the yellow font, as Russia's frame (its letters 16 apart: 0791CC), centred on 11
        // letters' width as the game's are ((11 - letters) x 8)
        {
            const uint32_t russiaPlaces = ProgramLong(russiaVsName + kFramePlaces) & 0xFFFFFF;
            const int firstX = static_cast<int16_t>(ProgramWord(russiaPlaces)), firstY = static_cast<int16_t>(ProgramWord(russiaPlaces + 2));
            std::vector<uint8_t> places, frame;
            int cursor = 0, last = 0;
            word(frame, static_cast<uint32_t>(spelled.size()));
            word(frame, 4);
            word(frame, 0x2000);
            word(frame, static_cast<uint32_t>(spelled.size()));
            for (size_t k = 0; k < spelled.size(); k++) {
                const int x = cursor;
                word(places, static_cast<uint32_t>(k == 0 ? firstX + x : x - last) & 0xFFFF);
                word(places, static_cast<uint32_t>(k == 0 ? firstY : 0) & 0xFFFF);
                last = x;
                cursor += 16;
            }
            write(to, places);
            longword(frame, to);
            to += (static_cast<uint32_t>(places.size()) + 15) & ~15u;
            for (char letter : spelled) {
                word(frame, kFontYellow + 10u + static_cast<uint32_t>(letter - 'A'));
                word(frame, ProgramWord(russiaVsName + kFrameFirst + 2));
            }
            frameFor(kVsNames, country, frame);
            std::vector<uint8_t> indent;
            word(indent, static_cast<uint32_t>((11 * 16 - cursor) / 2));
            write(kVsNameIndents + country * 2u, indent);
        }
        // The score bar's name (12D5A: its first entry; the y's bank bits 0 for the port's tiles), and the team select's
        // indent: the name starting where the game's do
        const Name &made = g_names[n];
        if (made.ok) {
            std::vector<uint8_t> bar;
            word(bar, static_cast<uint32_t>(-made.tiles * 8) & 0xFFFF);
            word(bar, 0xFFF8 - 0x2000);
            word(bar, kNamed[n].tiles);
            word(bar, static_cast<uint32_t>(((made.tiles - 1) << 8) | kScoreBarNamePalette));
            write(kScoreBar + country * 16u, bar);
            std::vector<uint8_t> indent;
            // (a byte's worth: 045D4A loads the slot into the word's low byte; the name placed by FlagsObject anyway)
            word(indent, static_cast<uint32_t>(std::clamp(kNamePlayerOne + NamePlace(made) - kNameLeft, 0, 0xFF)));
            write(kNameIndents + country * 2u, indent);
        }
    }
    for (int n = 0; n < kMadeCountries; n++) {
        const uint8_t country = kMadeCountry[n];
        const bool portugal = n == kPortugalOne;
        // The big flags: Russia's frames, their tiles by rows: the Netherlands' rows red, white, blue (Russia's last
        // two, first two, middle two); Portugal's Mexico's green, then red, two fifths along
        for (const auto [table, from, type4] : {std::tuple{kPortraitFlags, russiaPortraitFlag, false}, std::tuple{kVsFlags, russiaVsFlag, true}}) {
            // (a type 4 frame's pieces at +6; a type C's (one palette for all, a tile word each) at +0)
            const int pieces = ProgramWord(from + (type4 ? kFramePieces : 0));
            const uint32_t places = ProgramLong(from + kFramePlaces) & 0xFFFFFF;
            const int step = type4 ? 4 : 2;
            int x = 0, y = 0, widest = 0, lowest = 0;
            std::vector<std::pair<int, int>> at;
            for (int p = 0; p < pieces; p++) {
                x += static_cast<int16_t>(ProgramWord(places + p * 4u));
                y += static_cast<int16_t>(ProgramWord(places + p * 4u + 2));
                at.push_back({x, y});
                widest = std::max(widest, x + 16);
                lowest = std::max(lowest, y + 16);
            }
            auto pieceAt = [&](int px, int py) {
                for (int p = 0; p < pieces; p++) {
                    if (at[p].first == px && at[p].second == py) {
                        return p;
                    }
                }
                return -1;
            };
            std::vector<uint8_t> frame(Program(from), Program(from) + kFrameFirst);
            for (int p = 0; p < pieces; p++) {
                const auto [px, py] = at[p];
                uint32_t piece = from + kFrameFirst + static_cast<uint32_t>(p * step);
                uint16_t tile = ProgramWord(piece), attributes = type4 ? ProgramWord(piece + 2) : 0;
                if (portugal) {
                    const bool edge = type4 && (px == 0 || px + 16 >= widest);
                    tile = px * 5 < widest * 2 ? (edge ? kMexicoGreenEdge : kMexicoGreen) : (edge ? kMexicoRedEdge : kMexicoRed);
                    attributes = static_cast<uint16_t>(attributes & 0x1F);
                    // (where the emblem is, the port's tile: the port draws this frame, FlagsObject)
                    const auto emblem = g_bigEmblem[table == kPortraitFlags ? kPortraitBig : kVsBig].find({px, py});
                    if (emblem != g_bigEmblem[table == kPortraitFlags ? kPortraitBig : kVsBig].end()) {
                        tile = emblem->second;
                    }
                } else {
                    // (row thirds: 0 white, 1 blue, 2 red; the Netherlands' 0 from Russia's 2, 1 from 0, 2 from 1)
                    const int third = py * 3 / lowest, from3 = (third + 2) % 3;
                    const int source = pieceAt(px, py + (from3 - third) * lowest / 3);
                    if (source >= 0) {
                        const uint32_t s = from + kFrameFirst + static_cast<uint32_t>(source * step);
                        tile = ProgramWord(s);
                        attributes = type4 ? ProgramWord(s + 2) : 0;
                    }
                }
                word(frame, tile);
                if (type4) {
                    word(frame, attributes);
                }
            }
            if (portugal) {
                g_bigFrame[table == kPortraitFlags ? kPortraitBig : kVsBig] = to;
            }
            frameFor(table, country, frame);
        }
        // The score bar's flag (12D5A: its second entry, x, y, tile, attributes; the y's bank bits 0 for the port's tiles)
        {
            std::vector<uint8_t> bar;
            word(bar, static_cast<uint32_t>(-16) & 0xFFFF);
            word(bar, 0xFFF8 - 0x2000);
            word(bar, kFlagTiles + 2u * static_cast<uint32_t>(n));
            word(bar, portugal ? 0x115 : 0x114);
            write(kScoreBar + country * 16u + 8, bar);
        }
        // (colours: the small flag's and the big flags' palettes Mexico's for Portugal, Russia's for the Netherlands)
        write(kSmallFlagColours + country, {portugal ? mexicoFlagColours : Program(kSmallFlagColours + kRussia)[0]});
        write(kBigFlagColours + country, {portugal ? mexicoBigColours : russiaBigColours});
    }
}

void RegisterFlags() {
    AddHook(HookAt(kResultsFlag), "ResultsFlag", ResultsFlag);
}

} // namespace cps2recomp::csclub
