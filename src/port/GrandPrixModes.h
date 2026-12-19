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

// Rules for an 8-racer native Grand Prix played through the vanilla race and results flow.
void GrandPrix_BeginVanillaSession(void);
void GrandPrix_EndVanillaSession(void);
int GrandPrix_VanillaAllCups(void);
int GrandPrix_VanillaChallenge(void);
int GrandPrix_VanillaChallengeMet(void);
// Moves an All Cups GP to the next cup after its fourth race; returns 0 after the last cup.
int GrandPrix_AdvanceVanillaAllCups(void);
// Rewinds a challenge GP to its first race with cleared points; returns 0 when not in one.
int GrandPrix_RestartVanillaChallenge(void);

#define CHALLENGE_RECORD_COURSES 16

// Per-mode challenge records, saved to challenge_records.json next to the executable.
// Each human count, racer count, engine class (Extra = mirror) and All Cups/single cup
// combination keeps its own wipe-out counts per course, completions and total runs.
typedef struct {
    int wipeouts[CHALLENGE_RECORD_COURSES];
    int completed;
    int totalRuns;
    int highlightCourse; // Course whose count the last run changed, or -1.
    int humans;
    int racers;
    int engineClass;
    int allCups;
} ChallengeRecordView;

// Records a finished challenge run. A wipe-out (completed == 0) counts against the course
// at cup/position when it is one of the 16 original courses.
void ChallengeRecords_RecordRun(int humans, int racers, int engineClass, int allCups, int cup, int position,
                                int completed);
// The record set changed by the most recent run; returns 0 before any run is recorded.
int ChallengeRecords_Last(ChallengeRecordView* view);
const char* ChallengeRecords_CourseName(int course);
// Vanilla GP hooks: record the current challenge session's wipe-out or completion.
void GrandPrix_RecordVanillaChallengeRun(int completed);

#ifdef __cplusplus
}
#endif
#endif
