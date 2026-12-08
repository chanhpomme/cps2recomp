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
// - The VS screen's name, in the yellow font: spelled.
#include "parts.h"

#include <algorithm>
#include <cstring>
#include <tuple>
#include <string>

namespace cps2recomp::csclub {

namespace {
    enum { kPortugalOne, kNetherlandsOne, kMadeCountries };
    constexpr uint8_t kMadeCountry[kMadeCountries] = {kPortugal, kNetherlands};
    constexpr const char *kMadeName[kMadeCountries] = {"PORTUGAL", "NETHERLANDS"};

    // The port's tiles (bank 0, below the board's graphics): each flag two, each name as many as it takes (a row of 16)
    constexpr uint32_t kFlagTiles = 0xFC00, kNameTiles[kMadeCountries] = {0xFC10, 0xFC20};
    struct Made {
        bool ok = false;
        int nameTiles = 0, nameWidth = 0;
        uint32_t flagFrame = 0, nameFrame = 0; // (Russia's or Canada's, which the port's are drawn for)
    };
    Made g_made[kMadeCountries];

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
        int width = 0;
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
        return true;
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
        Picture portugal = mexico;
        const uint8_t green = mexico.pixels[0][0], mexicoRed = mexico.pixels[0][mexico.width - 1];
        const uint8_t mexicoWhite = mexico.pixels[0][mexico.width / 2];
        // (the eagle's commonest colour, not the flag's own: its gold)
        int counts[16] = {};
        for (int row = 4; row < 12; row++) {
            for (int x = 11; x < 22; x++) {
                counts[mexico.pixels[row][x]]++;
            }
        }
        uint8_t gold = mexicoWhite;
        for (int v = 0; v < 16; v++) {
            if (v != green && v != mexicoRed && v != mexicoWhite && v != kClear && counts[v] > counts[gold == mexicoWhite ? 0 : gold]) {
                gold = static_cast<uint8_t>(v);
            }
        }
        constexpr int kSplit = 13;
        for (int row = 0; row < 16; row++) {
            for (int x = 0; x < portugal.width; x++) {
                portugal.pixels[row][x] = x < kSplit ? green : mexicoRed;
                // (the emblem: a gold ring, white inside, a red heart)
                const int dx = 2 * x + 1 - 2 * kSplit, dy = 2 * row + 1 - 16, d2 = dx * dx + dy * dy;
                if (d2 <= 7 * 7) {
                    portugal.pixels[row][x] = d2 >= 4 * 4 ? gold : d2 >= 2 * 2 ? mexicoWhite : mexicoRed;
                }
            }
        }
        WritePicture(graphics, kFlagTiles, portugal);
        WritePicture(graphics, kFlagTiles + 2, netherlands);
    }

    // The port's tile for a made country's flag or name, drawn for Russia's or Canada's (an object, its frame one of
    // theirs): as the game's writer (03C612) puts a one-piece frame, from bank 0
    Drawn DrawMade(M68K &c, uint32_t obj, uint32_t frame, uint32_t tile, int tiles) {
        uint16_t attributes = ProgramWord(frame + kFramePieceAttributes);
        const uint8_t own = Ram8(obj + kObjOwnPalette);
        if (own & 0x80) {
            attributes = static_cast<uint16_t>((attributes & 0xFFE0) | (own & 0x1F));
        }
        attributes = static_cast<uint16_t>(attributes + static_cast<int8_t>(Ram8(obj + kObjPaletteAdd)));
        attributes = static_cast<uint16_t>((attributes & 0xF0FF) | ((tiles - 1) << 8));
        const uint32_t place = ProgramLong(frame + kFramePiecePlace) & 0xFFFFFF;
        const int x = static_cast<int16_t>(Ram16(obj + kObjScreenX)) + static_cast<int16_t>(ProgramWord(place));
        const int y = 0x100 - static_cast<int16_t>(Ram16(obj + kObjScreenY)) + static_cast<int16_t>(ProgramWord(place + 2));
        PutPiece(c, x, y, static_cast<uint16_t>(tile), attributes, true, 0);
        return Drawn::Hidden;
    }

    // 078022, a country's small flag into a list (A3; the results': D7 the country, its x and y written already; the
    // flag's tile from 13234, then 0x114 or 0x115): a made country's the port's, from bank 0
    bool ResultsFlag(M68K &c) {
        const uint8_t country = static_cast<uint8_t>(c.d[7]);
        for (int n = 0; n < kMadeCountries; n++) {
            if (!SoccerOnly() || country != kMadeCountry[n] || !g_made[n].ok) {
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
        Picture name;
        Made &made = g_made[n];
        made.flagFrame = FirstFrame(kSmallFlags, kMadeCountry[n]);
        made.nameFrame = FirstFrame(kNamePictures, kMadeCountry[n]);
        if (!MakeName(graphics, kMadeName[n], name)) {
            continue;
        }
        WritePicture(graphics, kNameTiles[n], name);
        made.nameTiles = name.width / 16;
        made.nameWidth = name.width;
        made.ok = true;
    }
}

Drawn FlagsObject(M68K &c, uint32_t obj) {
    if (!SoccerOnly()) {
        return Drawn::AsIs;
    }
    const uint32_t frame = Ram32(obj + kObjFrame) & 0xFFFFFF;
    for (int n = 0; n < kMadeCountries; n++) {
        const Made &made = g_made[n];
        if (made.flagFrame && frame == made.flagFrame) {
            return DrawMade(c, obj, frame, kFlagTiles + 2 * static_cast<uint32_t>(n), 2);
        }
        if (made.ok && frame == made.nameFrame) {
            return DrawMade(c, obj, frame, kNameTiles[n], made.nameTiles);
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
    for (int n = 0; n < kMadeCountries; n++) {
        const uint8_t country = kMadeCountry[n];
        const bool portugal = n == kPortugalOne;
        // The VS screen's name, in the yellow font (as Russia's frame, the game's places a letter apart: 0791CC)
        {
            const std::string spelled = kMadeName[n];
            std::vector<uint8_t> frame;
            word(frame, static_cast<uint32_t>(spelled.size()));
            word(frame, 4);
            word(frame, 0x2000);
            word(frame, static_cast<uint32_t>(spelled.size()));
            longword(frame, ProgramLong(russiaVsName + kFramePlaces));
            for (char letter : spelled) {
                word(frame, kFontYellow + 10u + static_cast<uint32_t>(letter - 'A'));
                word(frame, ProgramWord(russiaVsName + kFrameFirst + 2));
            }
            frameFor(kVsNames, country, frame);
            write(kVsNameIndents + country * 2u, {0, static_cast<uint8_t>((11 - spelled.size()) * 8)});
        }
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
            frameFor(table, country, frame);
        }
        // The score bar's name and flag (12D5A: x, y, tile, attributes, each; the y's bank bits 0 for the port's tiles)
        const Made &made = g_made[n];
        if (made.ok) {
            std::vector<uint8_t> bar;
            word(bar, static_cast<uint32_t>(-made.nameTiles * 8) & 0xFFFF);
            word(bar, 0xFFF8 - 0x2000);
            word(bar, kNameTiles[n]);
            word(bar, static_cast<uint32_t>(((made.nameTiles - 1) << 8) | kScoreBarNamePalette));
            word(bar, static_cast<uint32_t>(-16) & 0xFFFF);
            word(bar, 0xFFF8 - 0x2000);
            word(bar, kFlagTiles + 2u * static_cast<uint32_t>(n));
            word(bar, portugal ? 0x115 : 0x114);
            write(kScoreBar + country * 16u, bar);
            // (the team select's name, its indent: centred as the game's are)
            write(kNameIndents + country * 2u, {0, static_cast<uint8_t>(std::max(0, kNameCentre - made.nameWidth / 2))});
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
