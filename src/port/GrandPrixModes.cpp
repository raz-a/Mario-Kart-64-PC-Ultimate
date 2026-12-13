#include "GrandPrixModes.h"
#include <libultraship.h>

extern "C" {
#include "defines.h"
}

extern "C" int MultiplayerOptions_TwoPlayerScreenMode(void) {
    return CVarGetInteger(CVAR_TWO_PLAYER_SIDE_BY_SIDE, 0) ? SCREEN_MODE_2P_SPLITSCREEN_VERTICAL
                                                           : SCREEN_MODE_2P_SPLITSCREEN_HORIZONTAL;
}
