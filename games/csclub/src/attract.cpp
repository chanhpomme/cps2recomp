// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Chanh Allaux
//
// Capcom Sports Club, Soccer only: the attract mode shows soccer alone. Its previews are soccer's (its name, then Kick
// Stars' logo with its character, which stays as basketball's did, the title next); every loop's demonstration and
// ranking are soccer's; the winnings of all three sports are not shown. All by the attract mode's own routines.
#include "parts.h"

namespace cps2recomp::csclub {

namespace {

    // Kick Stars' logo as the last of the previews (as basketball's is): its character told so, a little longer, and
    // it stays at the end
    bool LogoCharacters(M68K &c) {
        if (SoccerOnly() && Ram8(kSport) == 0 && (c.d[4] & 0xFF) == 0) {
            c.d[3] = (c.d[3] & 0xFFFFFF00u) | 1;
            SetRam16(kLogoFramesLeft, static_cast<uint16_t>(Ram16(kLogoFramesLeft) + kLogoLastExtra));
        }
        return false;
    }
    bool LogoFrames(M68K &c) {
        if (!SoccerOnly() || Ram8(kSport) != 0 || Ram16(kLogoFramesLeft) != 0) {
            return false;
        }
        SetRam16(kLogoFramesLeft, 0xFFFF);
        Return(c);
        return true;
    }

    // Going on elsewhere: after the soccer preview, to where the previews end (the title); for tennis's and basketball's
    // demonstration and ranking, to soccer's
    template <uint32_t kTo>
    bool Soccer(M68K &c) {
        if (!SoccerOnly()) {
            return false;
        }
        c.pc = kTo;
        return true;
    }

    // The winnings of all three sports: not shown
    bool Winnings(M68K &c) {
        if (!SoccerOnly()) {
            return false;
        }
        Return(c);
        return true;
    }
} // namespace

void RegisterAttract() {
    AddHook(HookAt(kOtherPreviews1), "OtherPreviews1", Soccer<kPreviewsDone1>);
    AddHook(HookAt(kOtherPreviews2), "OtherPreviews2", Soccer<kPreviewsDone2>);
    AddHook(HookAt(kOtherPreviews3), "OtherPreviews3", Soccer<kPreviewsDone3>);
    AddHook(HookAt(kLogoCharacters), "LogoCharacters", LogoCharacters);
    AddHook(HookAt(kLogoFrames), "LogoFrames", LogoFrames);
    AddHook(HookAt(kDemoTennis), "DemoTennis", Soccer<kDemoSoccer>);
    AddHook(HookAt(kDemoBasketball), "DemoBasketball", Soccer<kDemoSoccer>);
    AddHook(HookAt(kRankingTennis), "RankingTennis", Soccer<kRankingSoccer>);
    AddHook(HookAt(kRankingBasketball), "RankingBasketball", Soccer<kRankingSoccer>);
    AddHook(HookAt(kWinnings), "Winnings", Winnings);
}

} // namespace cps2recomp::csclub
