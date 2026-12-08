// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Chanh Allaux
//
// Capcom Sports Club, Soccer only: the countries the 18-team select adds (teams.cpp) that the game has no colours for.
// The sports' list has 23 countries; soccer plays 8 (and STAR), and of the others some are grey (placeholders): China,
// and Russia and Canada, which the soccer game never plays and the port makes over as Portugal and the Netherlands.
//
// Their kits (the match's palettes) and portraits (the shared drawing's) are Spain's made over: China's red and yellow
// as Spain's, with Korea's skin and hair; Portugal's red with green (Spain's yellow made green) and dark hair; the
// Netherlands' orange (Spain's red made orange) with white, and fair hair; the UK's (grey too: its flag, name and voice
// the game's) white with navy, and brown hair. Their team types and strengths (the
// tournament's other results) are given too, and Portugal and the Netherlands, who have no voice, say "Kick Stars!".
// Their flags and names are drawn by the port (flags.cpp).
//
// All of it is written over the program ROM's data while Soccer only is on, and the game's put back when it is off.
#include "parts.h"

#include <algorithm>
#include <cstdlib>
#include <functional>
#include <vector>

namespace cps2recomp::csclub {

namespace {
    struct Kept {
        uint32_t address;
        std::vector<uint8_t> original;
    };
    std::vector<Kept> g_kept;
    bool g_made = false;

    uint16_t Colour(uint32_t address) {
        return static_cast<uint16_t>(ProgramWord(address) & 0x0FFF);
    }
    void Write(std::vector<uint8_t> &bytes, size_t at, uint16_t colour, uint16_t brightness) {
        bytes[at] = static_cast<uint8_t>((brightness | colour) >> 8);
        bytes[at + 1] = static_cast<uint8_t>(brightness | colour);
    }
    // (a colour's channels; and one made from them)
    int R(uint16_t c) {
        return (c >> 8) & 0xF;
    }
    int G(uint16_t c) {
        return (c >> 4) & 0xF;
    }
    int B(uint16_t c) {
        return c & 0xF;
    }
    uint16_t Rgb(int r, int g, int b) {
        return static_cast<uint16_t>((std::clamp(r, 0, 15) << 8) | (std::clamp(g, 0, 15) << 4) | std::clamp(b, 0, 15));
    }
    bool Yellow(uint16_t c) {
        return R(c) >= 8 && G(c) >= 6 && B(c) <= 3 && std::abs(R(c) - G(c)) <= 4;
    }
    bool Red(uint16_t c) {
        return R(c) >= 6 && R(c) - G(c) >= 3 && R(c) - B(c) >= 2;
    }

    // How each new country is made from Spain's colours
    enum class Made { China, Portugal, Netherlands, UnitedKingdom };
    uint16_t Kit(Made made, uint16_t c) {
        switch (made) {
        case Made::China: return c;
        case Made::Portugal: return Yellow(c) ? Rgb(0, G(c) - 1, B(c) / 2) : c;
        case Made::Netherlands:
            if (Red(c)) {
                return Rgb(R(c), R(c) / 2 + G(c) / 2, B(c) / 3);
            }
            return Yellow(c) ? Rgb(G(c), G(c), G(c)) : c;
        case Made::UnitedKingdom:
            // (white shirts, Spain's reds made greys; navy shorts, its yellow made navy)
            if (Red(c)) {
                return Rgb(std::min(15, R(c) + 2), std::min(15, R(c) + 2), std::min(15, R(c) + 2));
            }
            return Yellow(c) ? Rgb(G(c) / 8, G(c) / 5, G(c) / 2 + 2) : c;
        }
        return c;
    }
    // The portraits' skin and hair (Spain's, by its colours), as each new country has them
    constexpr uint16_t kSpainSkin[] = {0x853, 0xB75, 0xEA8, 0xFCB, 0xFFD};
    constexpr uint16_t kSpainHair[] = {0x842, 0xB42, 0xD63, 0xF95};
    constexpr uint16_t kHairs[4][4] = {{0x222, 0x333, 0x555, 0x776},  // China (Korea's)
                                       {0x321, 0x432, 0x543, 0x765},  // Portugal, dark
                                       {0x960, 0xCA2, 0xEC4, 0xFE8},  // the Netherlands, fair
                                       {0x531, 0x742, 0x963, 0xB85}}; // the UK, brown
    constexpr uint16_t kAsianSkin[] = {0x953, 0xB74, 0xD96, 0xFC8, 0xFEB}; // (Korea's)
    // (the portraits' shirt colours, Spain's: its reds and its yellow trim; the rest, skin and cheeks, stay)
    constexpr uint16_t kSpainShirt[] = {0x844, 0xB55, 0xF66, 0xB34, 0xF69, 0xF9C, 0xA70, 0xEE0, 0xCB0};
    uint16_t Portrait(Made made, uint16_t c) {
        for (int n = 0; n < 4; n++) {
            if (c == kSpainHair[n]) {
                return kHairs[static_cast<int>(made)][n];
            }
        }
        if (made == Made::China) {
            for (int n = 0; n < 5; n++) {
                if (c == kSpainSkin[n]) {
                    return kAsianSkin[n];
                }
            }
            return c;
        }
        return std::find(std::begin(kSpainShirt), std::end(kSpainShirt), c) != std::end(kSpainShirt) ? Kit(made, c) : c;
    }

    // A country's entries of a table, made from Spain's by `colour` (bytes: its entry's size)
    void MakeEntry(uint32_t table, uint32_t size, uint8_t country, const std::function<uint16_t(size_t, uint16_t)> &colour) {
        const uint32_t from = table + kSpain * size, to = table + country * size;
        std::vector<uint8_t> bytes(size);
        for (size_t n = 0; n < size; n += 2) {
            const uint16_t word = ProgramWord(from + static_cast<uint32_t>(n));
            Write(bytes, n, colour(n / 2, word & 0x0FFF), static_cast<uint16_t>(word & 0xF000));
        }
        g_kept.push_back({to, std::vector<uint8_t>(Program(to), Program(to) + size)});
        std::copy(bytes.begin(), bytes.end(), Program(to));
    }
    void MakeBytes(uint32_t address, std::initializer_list<uint8_t> bytes) {
        g_kept.push_back({address, std::vector<uint8_t>(Program(address), Program(address) + bytes.size())});
        std::copy(bytes.begin(), bytes.end(), Program(address));
    }

    void MakeCountries() {
        struct New {
            uint8_t country;
            Made made;
            uint8_t type;
            std::initializer_list<uint8_t> strength;
        };
        const New made[] = {
            {kChina, Made::China, kTypeDefensive, {0x00, 0x04, 0x00, 0x01}},
            {kPortugal, Made::Portugal, kTypeBalanced, {0x00, 0x06, 0x00, 0x03}},
            {kNetherlands, Made::Netherlands, kTypeOffensive, {0x00, 0x06, 0x00, 0x03}},
            {kUnitedKingdom, Made::UnitedKingdom, kTypeBalancedOther, {0x00, 0x05, 0x00, 0x03}},
        };
        for (const New &one : made) {
            const Made how = one.made;
            for (uint32_t kit : {kKitShirts, kKitKeepers, kKitShirtsChange, kKitKeepersChange}) {
                MakeEntry(kit, kKitSize, one.country, [how, kit](size_t n, uint16_t c) -> uint16_t {
                    // (skin and hair: China's Korea's, the others' as Spain's but the hair)
                    if (n >= kKitSkin && n < kKitSkin + 4) {
                        return how == Made::China ? Colour(kit + kKorea * kKitSize + static_cast<uint32_t>(n) * 2) : c;
                    }
                    if (n >= kKitHair && n < kKitHair + 2) {
                        const uint16_t *hair = kHairs[static_cast<int>(how)];
                        return hair[n - kKitHair + 1];
                    }
                    return n < kKitSkin ? Kit(how, c) : c;
                });
            }
            for (uint32_t portrait : {kPortraitColours, kPortraitColoursSame}) {
                MakeEntry(portrait, kPortraitSize, one.country, [how](size_t, uint16_t c) { return Portrait(how, c); });
            }
            MakeBytes(kTeamTypes + one.country, {one.type});
            MakeBytes(kTeamStrengths + one.country * 4u, one.strength);
        }
        // (Portugal's and the Netherlands' flags and names: flags.cpp)
        MakeFlagsData([](uint32_t address, const std::vector<uint8_t> &bytes) {
            g_kept.push_back({address, std::vector<uint8_t>(Program(address), Program(address) + bytes.size())});
            std::copy(bytes.begin(), bytes.end(), Program(address));
        });
    }
    void PutBack() {
        for (auto kept = g_kept.rbegin(); kept != g_kept.rend(); ++kept) {
            std::copy(kept->original.begin(), kept->original.end(), Program(kept->address));
        }
        g_kept.clear();
    }

    // 006472 and 00648C, a country's name said (D0 the country; player 1's, player 2's): Portugal and the Netherlands
    // have none, "Kick Stars!" said for them
    bool CountryVoice(M68K &c) {
        const uint8_t country = static_cast<uint8_t>(c.d[0]);
        if (!SoccerOnly() || (country != kPortugal && country != kNetherlands)) {
            return false;
        }
        QueueSound(kVoiceKickStars);
        Return(c);
        return true;
    }

    // 038F76, team 1's kit chosen (A0 its shirts' table, A4 its keepers', D1 its country, D0 team 0's): the game's change
    // kit only when both are the same team; here also when the two shirts are close in colour (Spain, Portugal, China and
    // Korea's reds...): team 1 in its change kit
    bool KitClash(M68K &c) {
        if (!SoccerOnly() || (c.a[0] & 0xFFFFFF) != kKitShirts) {
            return false;
        }
        const uint32_t one = kKitShirts + (c.d[0] & 0xFF) * kKitSize, two = kKitShirts + (c.d[1] & 0xFF) * kKitSize;
        int apart = 0;
        for (uint32_t n : {kKitShirtMain, kKitShirtOther}) {
            const uint16_t a = Colour(one + n * 2), b = Colour(two + n * 2);
            apart += std::abs(R(a) - R(b)) + std::abs(G(a) - G(b)) + std::abs(B(a) - B(b));
        }
        if (apart <= kKitsClash) {
            c.a[0] = kKitShirtsChange;
            c.a[4] = kKitKeepersChange;
        }
        return false;
    }
} // namespace

// Each frame (and as a state is put back): the new countries as Soccer only has them, or the game's
void CountriesBeforeFrame() {
    if (SoccerOnly() != g_made) {
        g_made = SoccerOnly();
        if (g_made) {
            MakeCountries();
        } else {
            PutBack();
        }
    }
}

void RegisterCountries() {
    AddHook(HookAt(kCountryVoiceOne), "CountryVoice", CountryVoice);
    AddHook(HookAt(kCountryVoiceTwo), "CountryVoice", CountryVoice);
    AddHook(HookAt(kTeamTwoKit), "KitClash", KitClash);
}

} // namespace cps2recomp::csclub
