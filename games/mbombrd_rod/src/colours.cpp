// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Muscle Bomber Duo x Ring of Destruction: each wrestler's four outfits (decided 2026-12-17). A wrestler wears his first
// unless he is on the screen more than once: then the second of him wears his second, and so on (src/rod.cpp). The
// first two are Ring of Destruction's player 1's and player 2's colours (ten sets a wrestler at 17CE0A in its program,
// the first two his own; the rest its flashes as he is hurt or powered); the third and fourth two of Duo's four for him,
// chosen for each wrestler to go with those (Duo's loader, 009AD0: a bank of 400 hex for each of its players, the
// pointers at 182850 + 4 * (player + 2), a wrestler's row of 32 bytes in it from the table at 9B1A).
#include "family.h"
#include "duo.h"
#include "game.h"
#include "machine.h"

#include <algorithm>
#include <cstdint>

namespace cps2recomp::slammast::family {

namespace {
    constexpr uint32_t kDuoBanks = 0x182850, kDuoRows = 0x9B1A;
    // A wrestler's row in the banks: the byte of the table at 9B1A that his icon's number in Duo's other table (9BA0)
    // names (the icon, kDuoIcon, by wrestler)
    constexpr uint8_t kDuoTable[kWrestlers] = {1, 2, 8, 3, 4, 5, 6, 7, 0, 9};
    constexpr uint8_t kDuoIcon[kWrestlers] = {0, 1, 3, 4, 5, 6, 7, 2, 8, 9};
    constexpr uint32_t kRodColours = 0x17CE0A;
    constexpr int kRodSets = 10;

    // The third and fourth outfits: which of Duo's players' colours (0-3) each wrestler has
    constexpr uint8_t kDuoChosen[kWrestlers][2] = {
        {1, 3}, // Biff: Duo's player 2's and 4's
        {0, 2}, // Gunloc
        {1, 2}, // Oni
        {2, 3}, // Titan
        {2, 3}, // Stingray
        {0, 1}, // Haggar
        {1, 3}, // Grater
        {0, 1}, // Rasta
        {1, 3}, // Jumbo
        {0, 3}, // Scorpion
    };

    bool g_ready = false;
    constexpr int kOutfits = 4;
    uint16_t g_colours[kWrestlers][kOutfits][16];
} // namespace

void PrepareColours(Machine &m, const std::vector<uint8_t> &rod) {
    if (g_ready || rod.empty()) {
        return;
    }
    for (int who = 0; who < kWrestlers; who++) {
        for (int set = 0; set < 2; set++) {
            const uint32_t at = kRodColours + static_cast<uint32_t>((who * kRodSets + set) * 32);
            for (int k = 0; k < 16; k++) {
                g_colours[who][set][k] =
                    at + 32 <= rod.size() ? static_cast<uint16_t>(rod[at + k * 2] << 8 | rod[at + k * 2 + 1]) : 0;
            }
        }
        const uint8_t entry = kDuoTable[kDuoIcon[who]];
        const uint16_t row = static_cast<uint16_t>(m.Read16(kDuoRows + (entry & ~1u)) >> ((entry & 1) ? 0 : 8) & 0xFF);
        for (int n = 0; n < 2; n++) {
            const uint32_t player = kDuoChosen[who][n];
            const uint32_t bank = static_cast<uint32_t>(m.Read16(kDuoBanks + 4 * (player + 2))) << 16 |
                                  m.Read16(kDuoBanks + 4 * (player + 2) + 2);
            for (int k = 0; k < 16; k++) {
                g_colours[who][2 + n][k] = m.Read16(bank + 32u * row + 2u * static_cast<uint32_t>(k));
            }
        }
    }
    g_ready = true;
}

const uint16_t *OutfitColours(int who, int outfit) {
    return g_ready && who >= 0 && who < kWrestlers ? g_colours[who][std::clamp(outfit, 0, kOutfits - 1)] : nullptr;
}

} // namespace cps2recomp::slammast::family
