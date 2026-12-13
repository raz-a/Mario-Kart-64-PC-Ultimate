#ifndef GRAND_PRIX_MODES_H
#define GRAND_PRIX_MODES_H
#ifdef __cplusplus
extern "C" {
#endif

#define CVAR_TWO_PLAYER_SIDE_BY_SIDE "gMultiplayer.TwoPlayerSideBySide"
#define CVAR_GRAND_PRIX_ALL_CUPS "gGrandPrix.AllCups"
#define CVAR_GRAND_PRIX_CHALLENGE "gGrandPrix.Challenge"

// Number of original cups and races used by the All Cups Grand Prix.
#define ALL_CUPS_CUP_COUNT 4

int MultiplayerOptions_TwoPlayerScreenMode(void);
int GrandPrix_AllCupsEnabled(void);
int GrandPrix_ChallengeEnabled(void);

// Native cup-select "All Cups" entry, consumed when the expanded GP session starts.
int GrandPrix_NativeAllCupsSelected(void);
void GrandPrix_SetNativeAllCupsSelected(int selected);
int GrandPrix_ConsumeNativeAllCups(void);

#ifdef __cplusplus
}
#endif
#endif
