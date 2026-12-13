#include "GrandPrixModes.h"
#include "LocalMultiplayer.h"
#include <libultraship.h>
#include "engine/World.h"
#include "engine/Cup.h"
#include "port/Game.h"

extern "C" {
#include "defines.h"
#include "main.h"
#include "menus.h"
#include "menu_items.h"
#include "kart_dma.h"
}

namespace {
bool nativeAllCupsSelected = false;
bool vanillaAllCups = false;
bool vanillaChallenge = false;
int vanillaFirstCup = 0;

bool VanillaGrandPrix() {
    return gModeSelection == GRAND_PRIX && !LocalMP_IsActive();
}

void SetVanillaCup(int index) {
    auto* world = GetWorld();
    auto* cup = world->Cups.at(index);
    world->SetCupIndex(index);
    world->SetCurrentCup(cup);
    cup->CursorPosition = 0;
    gCupSelection = index;
    gCourseIndexInCup = 0;
    D_800DC540 = index;
}
}

extern "C" int MultiplayerOptions_TwoPlayerScreenMode(void) {
    return CVarGetInteger(CVAR_TWO_PLAYER_SIDE_BY_SIDE, 0) ? SCREEN_MODE_2P_SPLITSCREEN_VERTICAL
                                                           : SCREEN_MODE_2P_SPLITSCREEN_HORIZONTAL;
}

extern "C" int GrandPrix_AllCupsEnabled(void) {
    return CVarGetInteger(CVAR_GRAND_PRIX_ALL_CUPS, 0) != 0;
}

extern "C" int GrandPrix_ChallengeEnabled(void) {
    return CVarGetInteger(CVAR_GRAND_PRIX_CHALLENGE, 0) != 0;
}

extern "C" int GrandPrix_NativeAllCupsSelected(void) {
    return nativeAllCupsSelected && GrandPrix_AllCupsEnabled() && gModeSelection == GRAND_PRIX;
}

extern "C" void GrandPrix_SetNativeAllCupsSelected(int selected) {
    nativeAllCupsSelected = selected != 0;
}

extern "C" int GrandPrix_ConsumeNativeAllCups(void) {
    const int selected = GrandPrix_NativeAllCupsSelected();
    nativeAllCupsSelected = false;
    return selected;
}

extern "C" void GrandPrix_BeginVanillaSession(void) {
    vanillaAllCups = GrandPrix_NativeAllCupsSelected();
    vanillaChallenge = GrandPrix_ChallengeEnabled();
    vanillaFirstCup = static_cast<int>(GetWorld()->GetCupIndex());
}

extern "C" void GrandPrix_EndVanillaSession(void) {
    vanillaAllCups = vanillaChallenge = false;
    poopcam_set_active(0);
}

extern "C" int GrandPrix_VanillaAllCups(void) {
    return vanillaAllCups && VanillaGrandPrix();
}

extern "C" int GrandPrix_VanillaChallenge(void) {
    return vanillaChallenge && VanillaGrandPrix();
}

extern "C" int GrandPrix_VanillaChallengeMet(void) {
    for (int player = 0; player < gPlayerCount; ++player) {
        if (gPlayers[player].currentRank >= gPlayerCount) return 0;
    }
    return 1;
}

extern "C" int GrandPrix_AdvanceVanillaAllCups(void) {
    const int cup = static_cast<int>(GetWorld()->GetCupIndex());
    if (!GrandPrix_VanillaAllCups() || cup >= ALL_CUPS_CUP_COUNT - 1) return 0;
    SetVanillaCup(cup + 1);
    return 1;
}

extern "C" int GrandPrix_RestartVanillaChallenge(void) {
    if (!GrandPrix_VanillaChallenge()) return 0;
    SetVanillaCup(vanillaFirstCup);
    for (auto& points : gGPPointsByCharacterId) points = 0;
    D_800DC544 = 0;
    D_80150120 = 0;
    return 1;
}
