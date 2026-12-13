#include "GrandPrixModes.h"
#include <libultraship.h>

extern "C" {
#include "defines.h"
#include "main.h"
}

namespace {
bool nativeAllCupsSelected = false;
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
