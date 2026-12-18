// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Muscle Bomber Duo x Ring of Destruction: Muscle Bomber Duo's places that the game's own sources share.
#pragma once

#include "game.h"
#include "machine.h"

#include <cstdint>

namespace cps2recomp::slammast::family {

// The wrestlers' records: four, +00 bit 7 set while he is in play, the wrestler at +03 (Biff 0, Gunloc 1, Oni 2, Titan
// 3, Stingray 4, Haggar 5, Grater 6, Rasta 7, Jumbo 8, Scorpion 9: Ring of Destruction numbers them alike)
inline constexpr uint32_t kRecord = 0xFF8FFE, kRecordSize = 0x200;
inline constexpr int kSlots = 4, kWrestlers = 10;

// The main task's step (a word), and the steps the sources look for
inline constexpr uint32_t kStepAt = 0xFFCAD4;
inline constexpr uint16_t kStepSelect = 6, kStepVersus = 7, kStepResult = 17, kStepContinue = 18, kStepBelt = 20;

inline uint32_t Record(int slot) {
    return kRecord + static_cast<uint32_t>(slot) * kRecordSize;
}
// Slot n's wrestler (0-9; -1 none). Player n plays slot n (a record's +01)
inline int SlotWrestler(int slot) {
    const int who = Ram8(Record(slot) + 3);
    return who < kWrestlers ? who : -1;
}
// A wrestler of the slot is on the screen: his record in play (+00 bit 7), or a match on (the main task's steps 12-16:
// one pinned, or beaten at its end, has his record out of play but is drawn still)
inline bool WrestlerDrawn(int slot) {
    const uint16_t step = Ram16(kStepAt);
    return (Ram8(Record(slot)) & 0x80) || (step >= 12 && step <= 16);
}

} // namespace cps2recomp::slammast::family
