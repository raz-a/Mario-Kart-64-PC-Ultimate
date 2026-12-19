#include "GrandPrixModes.h"
#include "LocalMultiplayer.h"
#include <libultraship.h>
#include <nlohmann/json.hpp>
#include <array>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include "engine/World.h"
#include "engine/Cup.h"
#include "port/Game.h"

extern "C" {
#include "defines.h"
#include "main.h"
#include "menus.h"
#include "menu_items.h"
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

namespace {
struct ChallengeRecordSet {
    std::array<int, CHALLENGE_RECORD_COURSES> wipeouts{};
    int completed = 0;
    int totalRuns = 0;
};

std::map<std::string, ChallengeRecordSet> challengeRecords;
bool challengeRecordsLoaded = false;
bool haveLastChallengeRun = false;
ChallengeRecordView lastChallengeRun{};

const char* const kChallengeCourseNames[CHALLENGE_RECORD_COURSES] = {
    "LUIGI RACEWAY",  "MOO MOO FARM",    "KOOPA BEACH",    "KALIMARI DESERT",
    "TOAD'S TURNPIKE", "FRAPPE SNOWLAND", "CHOCO MOUNTAIN", "MARIO RACEWAY",
    "WARIO STADIUM",  "SHERBET LAND",    "ROYAL RACEWAY",  "BOWSER'S CASTLE",
    "D.K.'S JUNGLE",  "YOSHI VALLEY",    "BANSHEE BOARDWALK", "RAINBOW ROAD",
};

std::string ChallengeRecordsPath() {
    return Ship::Context::GetPathRelativeToAppDirectory("challenge_records.json");
}

std::string ChallengeRecordKey(int humans, int racers, int engineClass, int allCups) {
    static const char* const classes[] = { "50cc", "100cc", "150cc", "mirror" };
    const char* engine = engineClass >= 0 && engineClass < 4 ? classes[engineClass] : "unknown";
    return std::string(allCups ? "all-cups" : "single-cup") + "/" + std::to_string(humans) + "p/" +
           std::to_string(racers) + "-racers/" + engine;
}

void LoadChallengeRecords() {
    if (challengeRecordsLoaded) return;
    challengeRecordsLoaded = true;
    std::ifstream file(ChallengeRecordsPath());
    if (!file) return;
    try {
        const auto root = nlohmann::json::parse(file);
        if (!root.contains("records") || !root["records"].is_object()) return;
        for (const auto& [key, value] : root["records"].items()) {
            ChallengeRecordSet set;
            if (value.contains("courses") && value["courses"].is_array()) {
                for (size_t i = 0; i < set.wipeouts.size() && i < value["courses"].size(); ++i)
                    set.wipeouts[i] = value["courses"][i].get<int>();
            }
            set.completed = value.value("completed", 0);
            set.totalRuns = value.value("totalRuns", 0);
            challengeRecords[key] = set;
        }
    } catch (const std::exception& error) {
        SPDLOG_ERROR("Could not read challenge records: {}", error.what());
    }
}

void SaveChallengeRecords() {
    nlohmann::json records = nlohmann::json::object();
    for (const auto& [key, set] : challengeRecords) {
        records[key] = { { "courses", set.wipeouts }, { "completed", set.completed }, { "totalRuns", set.totalRuns } };
    }
    const std::string path = ChallengeRecordsPath();
    const std::string temporary = path + ".tmp";
    {
        std::ofstream file(temporary, std::ios::trunc);
        if (!file) {
            SPDLOG_ERROR("Could not write challenge records to {}", temporary);
            return;
        }
        file << nlohmann::json{ { "version", 1 }, { "records", records } }.dump(2);
    }
    std::error_code error;
    std::filesystem::rename(temporary, path, error);
    if (error) SPDLOG_ERROR("Could not save challenge records: {}", error.message());
}
}

extern "C" void ChallengeRecords_RecordRun(int humans, int racers, int engineClass, int allCups, int cup,
                                           int position, int completed) {
    LoadChallengeRecords();
    auto& set = challengeRecords[ChallengeRecordKey(humans, racers, engineClass, allCups)];
    const int course = cup >= 0 && cup < 4 && position >= 0 && position < 4 ? cup * 4 + position : -1;
    ++set.totalRuns;
    if (completed) ++set.completed;
    else if (course >= 0) ++set.wipeouts[course];
    SaveChallengeRecords();

    for (int i = 0; i < CHALLENGE_RECORD_COURSES; ++i) lastChallengeRun.wipeouts[i] = set.wipeouts[i];
    lastChallengeRun.completed = set.completed;
    lastChallengeRun.totalRuns = set.totalRuns;
    lastChallengeRun.highlightCourse = completed ? -1 : course;
    lastChallengeRun.humans = humans;
    lastChallengeRun.racers = racers;
    lastChallengeRun.engineClass = engineClass;
    lastChallengeRun.allCups = allCups != 0;
    haveLastChallengeRun = true;
    SPDLOG_INFO("Challenge record: {} {} (course {})", ChallengeRecordKey(humans, racers, engineClass, allCups),
                completed ? "completed" : "wiped out", course);
}

extern "C" int ChallengeRecords_Last(ChallengeRecordView* view) {
    if (!haveLastChallengeRun) return 0;
    *view = lastChallengeRun;
    return 1;
}

extern "C" const char* ChallengeRecords_CourseName(int course) {
    return course >= 0 && course < CHALLENGE_RECORD_COURSES ? kChallengeCourseNames[course] : "";
}

extern "C" void GrandPrix_RecordVanillaChallengeRun(int completed) {
    if (!GrandPrix_VanillaChallenge()) return;
    ChallengeRecords_RecordRun(gPlayerCount, NUM_PLAYERS, gCCSelection, GrandPrix_VanillaAllCups(),
                               static_cast<int>(GetWorld()->GetCupIndex()),
                               static_cast<int>(GetWorld()->GetCurrentCup()->CursorPosition), completed);
}
