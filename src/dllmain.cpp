// SanAutosave - Safe, clock-preserving autosave plugin for GTA: San Andreas v1.0 US
// Copyright (c) 2026 tambal_ban (MIT License)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>

#define GINPUT_COMPILE_SA_VERSION
#include "GInputAPI.h"

#ifdef _MSC_VER
#pragma comment(lib, "user32.lib") // GetAsyncKeyState, GetForegroundWindow
#endif

// ============================================================================
// GTA San Andreas v1.0 US Engine Addresses & Offsets
// ============================================================================
static constexpr uintptr_t ADDR_IMAGE_BASE             = 0x00400000;
static constexpr uintptr_t ADDR_VERSION_SIG            = 0x0082457C; // 0x94BF on 1.0 US
static constexpr uintptr_t ADDR_GAME_PROCESS_CALL      = 0x0053E981;
static constexpr uintptr_t ADDR_SCRIPT_INIT            = 0x004648E0;
static constexpr uintptr_t ADDR_SCRIPT_PROCESS_ONE     = 0x00469EB0;
static constexpr uintptr_t ADDR_IS_ON_MISSION          = 0x00464D50;
static constexpr uintptr_t ADDR_GET_STAT_VALUE         = 0x00558E40;
static constexpr uintptr_t ADDR_SET_HELP_MESSAGE       = 0x00588BE0;
static constexpr uintptr_t ADDR_MAKE_VALID_SAVE        = 0x005D0E90;
static constexpr uintptr_t ADDR_GET_NAME_OF_SAVED_GAME = 0x005D0F40;
static constexpr uintptr_t ADDR_GENERIC_SAVE           = 0x005D13E0;
static constexpr uintptr_t ADDR_MANUAL_SAVE_CALL       = 0x00619081; // Single 0xE8 call to GenericSave(0) in save path
static constexpr uintptr_t ADDR_VALID_SAVE_NAME        = 0x00C16DB8; // CGenericGameStorage::ms_ValidSaveName (260 bytes)
static constexpr uintptr_t ADDR_MENU_CODE_START        = 0x00570000;
static constexpr uintptr_t ADDR_MENU_CODE_END          = 0x00580000;
static constexpr uintptr_t ADDR_ACTIVE_SCRIPTS         = 0x00A8B42C;
static constexpr uintptr_t ADDR_TIMER_MS               = 0x00B7CB84;
static constexpr uintptr_t ADDR_USER_PAUSE             = 0x00B7CB49;
static constexpr uintptr_t ADDR_CODE_PAUSE             = 0x00B7CB48;
static constexpr uintptr_t ADDR_CURR_AREA              = 0x00B72914;
static constexpr uintptr_t ADDR_CUTSCENE_RUNNING       = 0x00B5F851;
static constexpr uintptr_t ADDR_CLOCK_WEEKDAY          = 0x00B7014E;
static constexpr uintptr_t ADDR_CLOCK_SECONDS          = 0x00B70150;
static constexpr uintptr_t ADDR_CLOCK_MIN              = 0x00B70152;
static constexpr uintptr_t ADDR_CLOCK_HOUR             = 0x00B70153;

// Player / Wanted / GangWars
static constexpr uintptr_t ADDR_PLAYERS_BASE           = 0x00B7CD98; // CWorld::Players[0] (sizeof = 0x190)
static constexpr uintptr_t PLAYER_OFF_PED              = 0x00;       // CPed* CPlayerInfo::m_pPed
static constexpr uintptr_t PLAYER_OFF_WANTED           = 0x04;       // CWanted* CPlayerInfo::m_pWanted
static constexpr uintptr_t PLAYER_OFF_STATE            = 0xDC;       // uint8_t: 0=play, 1=wasted, 2=busted
static constexpr uintptr_t PLAYER_OFF_MAX_HEALTH       = 0x14F;      // uint8_t: CPlayerInfo::m_nMaxHealth
static constexpr uintptr_t WANTED_OFF_LEVEL            = 0x2C;       // int32_t: CWanted::m_nWantedLevel
static constexpr uintptr_t PED_OFF_HEALTH              = 0x540;      // float: CPed::m_fHealth
static constexpr uintptr_t PED_OFF_FIRE                = 0x730;      // CFire*: CPed::m_pFire
static constexpr uintptr_t ADDR_GANGWARS_STATE         = 0x0096AB64; // int32_t: CGangWars::State
static constexpr uintptr_t ADDR_GANGWARS_STATE2        = 0x0096AB4C; // int32_t: CGangWars::State2 (2 = fighting)

// HUD indicator (1.0 US)
static constexpr uintptr_t ADDR_HUD_DRAW_CALL          = 0x0053E4FF; // CHud::Draw() call in Render2dStuff
static constexpr uintptr_t ADDR_HUD_DRAW_VITAL_STATS   = 0x00589650; // CHud::DrawVitalStats()
static constexpr uintptr_t ADDR_DRAW_RECT              = 0x00727B60; // CSprite2d::DrawRect
static constexpr uintptr_t ADDR_SPRITE_DRAW            = 0x00728350; // CSprite2d::Draw(rect, colour)
static constexpr uintptr_t ADDR_SAVE_SPRITE            = 0x00BAA2DC; // CRadar::RadarBlipSprites[35] "radar_saveGame"
static constexpr uintptr_t ADDR_RW_ENGINE              = 0x00C97B24; // RwEngineInstance
static constexpr uintptr_t ADDR_FIND_PLAYER_VEHICLE    = 0x0056E0D0; // FindPlayerVehicle(int, bool)
static constexpr uintptr_t ADDR_FIND_PLAYER_PED        = 0x0056E210;
static constexpr uintptr_t ADDR_PAD_VITAL_STATS        = 0x005408B0; // CPad::GetDisplayVitalStats (stats key)
static constexpr uintptr_t ADDR_PAD0                   = 0x00B73458; // CPad::Pads[0] (NewState at +0x00)
static constexpr uintptr_t ADDR_SCREEN_WIDTH           = 0x00C17044; // RsGlobal.maximumWidth
static constexpr uintptr_t ADDR_SCREEN_HEIGHT          = 0x00C17048; // RsGlobal.maximumHeight
static constexpr uintptr_t ADDR_MENU_HUD_ON            = 0x00BA6769; // "Display HUD" option
static constexpr uintptr_t ADDR_SCRIPT_DISPLAY_HUD     = 0x00A444A0;
static constexpr uintptr_t ADDR_CAM_WIDESCREEN         = 0x00B6F065;
static constexpr uintptr_t ADDR_TAKING_PHOTO           = 0x00C8A7C1;
static constexpr uintptr_t ADDR_REPLAY_MODE            = 0x00A43088;

// CControllerState offsets inside CPad::NewState (each int16_t)
static constexpr uintptr_t PAD_OFF_RSHOULDER1          = 0x0C;
static constexpr uintptr_t PAD_OFF_DPAD_UP             = 0x10;
static constexpr uintptr_t PAD_OFF_DPAD_DOWN           = 0x12;
static constexpr uintptr_t PAD_OFF_DPAD_LEFT           = 0x14;
static constexpr uintptr_t PAD_OFF_DPAD_RIGHT          = 0x16;

// CTagManager (alpha > 228 marks a sprayed tag)
static constexpr uintptr_t ADDR_TAG_DESC               = 0x00A9A8C0; // tTagDesc ms_tagDesc[150] (stride 8, Alpha @ +4)
static constexpr uintptr_t ADDR_TAG_NUM                = 0x00A9AD70; // int32_t CTagManager::ms_numTags
static constexpr int32_t   TAG_MAX_COUNT               = 150;
static constexpr uint8_t   TAG_ALPHA_TAGGED            = 228;

// CStats IDs
static constexpr uint16_t STAT_PROGRESS_MADE           = 0;   // float
static constexpr uint16_t STAT_PROPERTY_BUDGET         = 15;  // float
static constexpr uint16_t STAT_UNIQUE_JUMPS_DONE       = 145; // int
static constexpr uint16_t STAT_MISSIONS_PASSED         = 147; // int
static constexpr uint16_t STAT_VEHICLES_EXPORTED       = 213; // int
static constexpr uint16_t STAT_SNAPSHOTS_TAKEN         = 231; // int
static constexpr uint16_t STAT_TERRITORIES_TAKEN_OVER  = 234; // int
static constexpr uint16_t STAT_HORSESHOES_COLLECTED    = 241; // int
static constexpr uint16_t STAT_OYSTERS_COLLECTED       = 243; // int

// Weapon skill thresholds directly from data/weapon.dat (Gangster / Hitman)
struct WeaponSkillDef {
    uint16_t statId;
    float    tier1;
    float    tier2;
};

static constexpr WeaponSkillDef kWeaponSkills[] = {
    { 69,  40.0f, 999.0f }, // Pistol
    { 70, 500.0f, 999.0f }, // Silenced Pistol
    { 71, 200.0f, 999.0f }, // Desert Eagle
    { 72, 200.0f, 999.0f }, // Shotgun
    { 73, 200.0f, 999.0f }, // Sawn-off Shotgun
    { 74, 200.0f, 999.0f }, // Combat Shotgun
    { 75,  50.0f, 999.0f }, // Machine Pistol (Micro Uzi / Tec-9)
    { 76, 250.0f, 999.0f }, // SMG (MP5)
    { 77, 200.0f, 999.0f }, // AK-47
    { 78, 200.0f, 999.0f }, // M4
    { 79, 300.0f, 999.0f }, // Rifle (Country / Sniper)
};
static constexpr size_t kNumWeaponSkills = sizeof(kWeaponSkills) / sizeof(kWeaponSkills[0]);

// Girlfriend progress stats (int 0..100)
static constexpr uint16_t kGirlfriendStats[] = { 252, 253, 254, 255, 256, 257 };
static constexpr size_t   kNumGirlfriends    = sizeof(kGirlfriendStats) / sizeof(kGirlfriendStats[0]);

// Buffers & fault caps
static char s_DebugBuf[256]      = {};
static char s_SlotLabelBufA[128] = {};
static char s_SlotLabelBufB[128] = {};
static volatile LONG g_FaultCount = 0;
static constexpr LONG kMaxFaults  = 8;

// ============================================================================
// Binary Verification
// ============================================================================
static bool IsGtaSa10Us() {
    if (GetModuleHandleA(nullptr) != reinterpret_cast<HMODULE>(ADDR_IMAGE_BASE))
        return false;
    MEMORY_BASIC_INFORMATION mbi = {};
    if (VirtualQuery(reinterpret_cast<LPCVOID>(ADDR_VERSION_SIG), &mbi, sizeof(mbi)) == 0)
        return false;
    if (mbi.State != MEM_COMMIT || (mbi.Protect & PAGE_NOACCESS) || (mbi.Protect & PAGE_GUARD))
        return false;
    return (*reinterpret_cast<const uint16_t*>(ADDR_VERSION_SIG) == 0x94BF);
}

// ============================================================================
// Native Engine Wrappers
// ============================================================================
static uint32_t GetTimeMs()        { return *reinterpret_cast<uint32_t*>(ADDR_TIMER_MS); }
static bool IsPaused()             { return (*reinterpret_cast<uint8_t*>(ADDR_USER_PAUSE) != 0) || (*reinterpret_cast<uint8_t*>(ADDR_CODE_PAUSE) != 0); }
static bool IsInInterior()         { return *reinterpret_cast<uint8_t*>(ADDR_CURR_AREA) != 0; }
static bool IsCutsceneRunning()    { return *reinterpret_cast<uint8_t*>(ADDR_CUTSCENE_RUNNING) != 0; }
static bool IsOnMission()          { return reinterpret_cast<bool(__cdecl*)()>(ADDR_IS_ON_MISSION)(); }

static const uint8_t* GetPlayerPedPtr() {
    return *reinterpret_cast<const uint8_t* const*>(ADDR_PLAYERS_BASE + PLAYER_OFF_PED);
}

static uint8_t GetPlayerState() {
    return *reinterpret_cast<const uint8_t*>(ADDR_PLAYERS_BASE + PLAYER_OFF_STATE);
}

static int32_t GetPlayerWantedLevel() {
    const uint8_t* wanted = *reinterpret_cast<const uint8_t* const*>(ADDR_PLAYERS_BASE + PLAYER_OFF_WANTED);
    if (wanted == nullptr)
        return 0;
    return *reinterpret_cast<const int32_t*>(wanted + WANTED_OFF_LEVEL);
}

static bool IsGangWarActive() {
    int32_t state  = *reinterpret_cast<const int32_t*>(ADDR_GANGWARS_STATE);
    int32_t state2 = *reinterpret_cast<const int32_t*>(ADDR_GANGWARS_STATE2);
    return (state != 0) || (state2 == 2);
}

static bool IsPlayerOnFire() {
    const uint8_t* ped = GetPlayerPedPtr();
    if (ped == nullptr)
        return false;
    return *reinterpret_cast<const void* const*>(ped + PED_OFF_FIRE) != nullptr;
}

static bool IsPlayerLowHealth() {
    const uint8_t* ped = GetPlayerPedPtr();
    if (ped == nullptr)
        return false;
    float hp = *reinterpret_cast<const float*>(ped + PED_OFF_HEALTH);
    uint8_t maxHpByte = *reinterpret_cast<const uint8_t*>(ADDR_PLAYERS_BASE + PLAYER_OFF_MAX_HEALTH);
    float maxHp = (maxHpByte > 0) ? static_cast<float>(maxHpByte) : 100.0f;
    return (hp > 0.0f) && (hp < maxHp * 0.15f);
}

static float GetStatFloat(uint16_t statId) {
    return reinterpret_cast<float(__cdecl*)(uint16_t)>(ADDR_GET_STAT_VALUE)(statId);
}

static int32_t GetStatInt(uint16_t statId) {
    return static_cast<int32_t>(GetStatFloat(statId) + 0.5f);
}

static int32_t GetMissionsPassed() {
    return GetStatInt(STAT_MISSIONS_PASSED);
}

static int32_t GetTagsSprayedCount() {
    int32_t numTags = *reinterpret_cast<const int32_t*>(ADDR_TAG_NUM);
    if (numTags <= 0)
        return 0;
    if (numTags > TAG_MAX_COUNT)
        numTags = TAG_MAX_COUNT;

    const uint8_t* desc = reinterpret_cast<const uint8_t*>(ADDR_TAG_DESC);
    int32_t count = 0;
    for (int32_t i = 0; i < numTags; ++i) {
        if (desc[i * 8 + 4] > TAG_ALPHA_TAGGED)
            ++count;
    }
    return count;
}

static int GetWeaponTier(size_t idx, float val) {
    if (val >= kWeaponSkills[idx].tier2) return 2;
    if (val >= kWeaponSkills[idx].tier1) return 1;
    return 0;
}

static int GetGirlfriendTier(int32_t progress) {
    if (progress >= 100) return 4;
    if (progress >= 50)  return 3;
    if (progress >= 35)  return 2; // Reward/progression threshold
    if (progress >= 1)   return 1;
    return 0;
}

static void SetHelpText(const char* text) {
    reinterpret_cast<void(__cdecl*)(const char*, bool, bool, bool)>(ADDR_SET_HELP_MESSAGE)(text, true, false, false);
}

static void ReadScriptName(const uint8_t* node, char out[9]) {
    std::memcpy(out, node + 0x08, 8); // m_szName[8]
    out[8] = '\0';
    for (int i = 0; i < 8 && out[i] != '\0'; ++i) {
        if (static_cast<unsigned char>(out[i]) < 0x20 || static_cast<unsigned char>(out[i]) > 0x7E)
            out[i] = '?';
    }
    if (out[0] == '\0')
        std::strcpy(out, "empty");
}

static void FormatActiveExternalScripts(char* out, size_t outSize) {
    const uint8_t* node = *reinterpret_cast<const uint8_t* const*>(ADDR_ACTIVE_SCRIPTS);
    size_t pos = 0;
    int count = 0;
    int guard = 0;

    out[0] = '\0';
    while (node != nullptr && guard++ < 256) {
        uint8_t isActive   = node[0xC4]; // m_bIsActive
        uint8_t isExternal = node[0xC7]; // m_bIsExternal
        if (isActive != 0 && isExternal != 0) {
            char name[9] = {};
            ReadScriptName(node, name);
            uint8_t extType = node[0xC9]; // m_nExternalType

            if (pos + 20 < outSize) {
                int written = std::snprintf(out + pos, outSize - pos, "%s%s(%u)",
                                            (count > 0) ? " " : "", name, static_cast<unsigned>(extType));
                if (written > 0)
                    pos += static_cast<size_t>(written);
            }
            ++count;
        }
        node = *reinterpret_cast<const uint8_t* const*>(node + 0x00); // m_pNext
    }

    if (count == 0)
        std::snprintf(out, outSize, "NONE");
}

// Walks CTheScripts::pActiveScripts and blocks saving while any object-attached
// external script.img brain (extType == 1: basketball, vending machines, etc.) is active.
static bool HasRiskyExternalScript(char* outName = nullptr, size_t outSize = 0) {
    const uint8_t* node = *reinterpret_cast<const uint8_t* const*>(ADDR_ACTIVE_SCRIPTS);
    int guard = 0;
    while (node != nullptr && guard++ < 256) {
        uint8_t isActive   = node[0xC4]; // m_bIsActive
        uint8_t isExternal = node[0xC7]; // m_bIsExternal
        uint8_t extType    = node[0xC9]; // m_nExternalType (1 = object brain)
        if (isActive != 0 && isExternal != 0 && extType == 1) {
            if (outName && outSize > 0) {
                char name[9] = {};
                ReadScriptName(node, name);
                std::snprintf(outName, outSize, "%s", name);
            }
            return true;
        }
        node = *reinterpret_cast<const uint8_t* const*>(node + 0x00); // m_pNext
    }
    return false;
}

// ============================================================================
// Minimal Stack-Allocated CRunningScript Invoker
// ============================================================================
struct alignas(4) MiniScript {
    uint8_t raw[0xE0] = {};

    void Reset(uint8_t* ip) {
        reinterpret_cast<void(__thiscall*)(void*)>(ADDR_SCRIPT_INIT)(this);
        *reinterpret_cast<uint8_t**>(raw + 0x10) = ip;
        *reinterpret_cast<uint8_t**>(raw + 0x14) = ip;
    }

    bool RunOne() {
        reinterpret_cast<int8_t(__thiscall*)(void*)>(ADDR_SCRIPT_PROCESS_ONE)(this);
        return raw[0xC5] != 0;
    }

    int32_t GetInt(uint16_t idx) const { return *reinterpret_cast<const int32_t*>(raw + 0x3C + idx * 4); }
};

struct ScmBuf {
    uint8_t data[64] = {};
    size_t  len = 0;

    void Begin(uint16_t opcode) {
        std::memset(data, 0, sizeof(data));
        std::memcpy(data, &opcode, 2);
        len = 2;
    }
    void Int(int32_t v) {
        data[len++] = 0x01;
        std::memcpy(data + len, &v, 4);
        len += 4;
    }
    void OutVar(uint16_t idx) {
        data[len++] = 0x03;
        std::memcpy(data + len, &idx, 2);
        len += 2;
    }
    bool Exec(MiniScript& s) {
        s.Reset(data);
        return s.RunOne();
    }
};

// Vanilla GTA SA opcode wrappers
static bool ScmIsPlayerPlaying() {
    MiniScript s; ScmBuf b; b.Begin(0x0256); b.Int(0); return b.Exec(s);
}
static bool ScmIsPlayerControlOn() {
    MiniScript s; ScmBuf b; b.Begin(0x03EE); b.Int(0); return b.Exec(s);
}
static int32_t ScmGetPlayerPed() {
    MiniScript s; ScmBuf b; b.Begin(0x01F5); b.Int(0); b.OutVar(0); b.Exec(s); return s.GetInt(0);
}
static bool ScmIsFading() {
    MiniScript s; ScmBuf b; b.Begin(0x016B); return b.Exec(s);
}
static bool ScmIsCharDead(int ped) {
    MiniScript s; ScmBuf b; b.Begin(0x0118); b.Int(ped); return b.Exec(s);
}
static bool ScmIsCharInAnyCar(int ped) {
    MiniScript s; ScmBuf b; b.Begin(0x00DF); b.Int(ped); return b.Exec(s);
}
static bool ScmIsCharInWater(int ped) {
    MiniScript s; ScmBuf b; b.Begin(0x04AD); b.Int(ped); return b.Exec(s);
}
static bool ScmIsCharInAir(int ped) {
    MiniScript s; ScmBuf b; b.Begin(0x0818); b.Int(ped); return b.Exec(s);
}

// ============================================================================
// Configuration
// ============================================================================
struct Config {
    int      saveSlot             = 7;      // 0-based (7 = Slot 8 in Load Game)
    int      backupSlot           = 6;      // 0-based (6 = Slot 7, -1 = single-slot mode)
    uint32_t settleDelayMs        = 1000;   // Continuous safe free-roam before writing
    uint32_t cooldownMs           = 20000;  // Minimum gap between autosaves
    bool     blockDuringGangWar   = true;
    bool     blockWhenWanted      = false;
    bool     blockOnLowHealth     = true;

    bool     saveOnMission        = true;
    bool     saveOnSideProgress   = true;
    bool     saveOnCollectibles   = true;
    bool     saveOnProperty       = true;
    bool     saveOnExport         = true;
    bool     saveOnTerritory      = true;
    bool     saveOnSkillMilestone = true;
    uint32_t timedSaveMs          = 600000; // 10 minutes (0 = off)

    bool     showIcon             = true;
    int      iconHoldMs           = 400;    // Hold duration for controller peek (0..2000)
    int      iconSize             = 20;     // All icon units are 1/448 of screen height
    int      iconOffsetX          = 29;     // From right edge
    int      iconOffsetY          = 114;    // From bottom edge (clears vehicle/zone names)
    int      previewKey           = 0;      // Hidden developer option (0 = disabled by default)
    bool     debug                = false;  // Hidden developer option (false = disabled by default)
} g_Cfg;

static int ClampInt(int v, int lo, int hi) {
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}

static void WriteDefaultIniIfMissing(const char* path) {
    if (GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES)
        return;

    FILE* fp = std::fopen(path, "w");
    if (!fp)
        return;

    static const char* kDefaultIni =
        "; SanAutosave configuration (GTA: San Andreas v1.0 US)\n"
        "; Every trigger uses the same safe free-roam checks, clock restore, and cooldown.\n"
        "\n"
        "[Settings]\n"
        "; ---------------------------------------------------------------------\n"
        "; Save Slots\n"
        "; ---------------------------------------------------------------------\n"
        "; Primary and rotating backup save slots (1-8).\n"
        "; Set BackupSlot=0 to use a single slot only.\n"
        "; In dual-slot mode, the newer save highlights AUTOSAVE in yellow.\n"
        "SaveSlot=8\n"
        "BackupSlot=7\n"
        "\n"
        "; Continuous seconds of safe free-roam required before writing (1-15).\n"
        "SettleDelaySeconds=1\n"
        "\n"
        "; Minimum seconds between any two saves (0-300).\n"
        "CooldownSeconds=20\n"
        "\n"
        "; ---------------------------------------------------------------------\n"
        "; Safety Guards (1 = wait until clear, 0 = allow)\n"
        "; ---------------------------------------------------------------------\n"
        "BlockDuringGangWar=1\n"
        "BlockWhenWanted=0\n"
        "BlockOnLowHealth=1\n"
        "\n"
        "; ---------------------------------------------------------------------\n"
        "; Triggers (1 = enabled, 0 = disabled)\n"
        "; ---------------------------------------------------------------------\n"
        "; Story missions passed\n"
        "SaveOnMission=1\n"
        "; 100% completion progress increases (odd-jobs, schools, races, assets)\n"
        "SaveOnSideProgress=1\n"
        "; Individual tags, snapshots, horseshoes, oysters, and unique stunt jumps\n"
        "SaveOnCollectibles=1\n"
        "; Safehouse and property purchases\n"
        "SaveOnProperty=1\n"
        "; Each exported vehicle\n"
        "SaveOnExport=1\n"
        "; Gang territories captured (written after the war ends)\n"
        "SaveOnTerritory=1\n"
        "; Weapon skill tier-ups and girlfriend milestones\n"
        "SaveOnSkillMilestone=1\n"
        "\n"
        "; Calm free-roam fallback timer in minutes (0 = off, max 120).\n"
        "; Resets whenever any autosave or manual save succeeds.\n"
        "TimedSaveMinutes=10\n"
        "\n"
        "; ---------------------------------------------------------------------\n"
        "; HUD Indicator\n"
        "; ---------------------------------------------------------------------\n"
        "ShowIcon=1\n"
        "; Controller hold time in ms to peek at the save icon (0-2000).\n"
        ";   In vehicle (GInput ControlsSet=2): hold D-Pad Down\n"
        ";   In vehicle (GInput ControlsSet=1): hold D-Pad Left\n"
        ";   On foot: hold the vital stats button\n"
        "IconHoldMs=400\n"
        "; Icon dimensions and bottom-right offsets (in 1/448 screen-height units).\n"
        "IconSize=20\n"
        "IconOffsetX=29\n"
        "IconOffsetY=114\n";

    std::fputs(kDefaultIni, fp);
    std::fclose(fp);
}

static void LoadConfig(HMODULE hMod) {
    char path[MAX_PATH] = {};
    if (GetModuleFileNameA(hMod, path, MAX_PATH) == 0)
        return;
    char* dot = std::strrchr(path, '.');
    if (dot) std::strcpy(dot, ".ini");
    else     std::strcat(path, ".ini");

    WriteDefaultIniIfMissing(path);

    auto readClamped = [&path](const char* key, int def, int lo, int hi) {
        int v = static_cast<int>(GetPrivateProfileIntA("Settings", key, def, path));
        return ClampInt(v, lo, hi);
    };

    int slot = readClamped("SaveSlot", 8, 1, 8);
    g_Cfg.saveSlot = slot - 1;

    int backup = readClamped("BackupSlot", 7, 0, 8);
    g_Cfg.backupSlot = (backup == 0 || (backup - 1) == g_Cfg.saveSlot) ? -1 : (backup - 1);

    g_Cfg.settleDelayMs        = static_cast<uint32_t>(readClamped("SettleDelaySeconds", 1, 1, 15)) * 1000u;
    g_Cfg.cooldownMs           = static_cast<uint32_t>(readClamped("CooldownSeconds", 20, 0, 300)) * 1000u;
    g_Cfg.blockDuringGangWar   = GetPrivateProfileIntA("Settings", "BlockDuringGangWar", 1, path) != 0;
    g_Cfg.blockWhenWanted      = GetPrivateProfileIntA("Settings", "BlockWhenWanted", 0, path) != 0;
    g_Cfg.blockOnLowHealth     = GetPrivateProfileIntA("Settings", "BlockOnLowHealth", 1, path) != 0;

    g_Cfg.saveOnMission        = GetPrivateProfileIntA("Settings", "SaveOnMission", 1, path) != 0;
    g_Cfg.saveOnSideProgress   = GetPrivateProfileIntA("Settings", "SaveOnSideProgress", 1, path) != 0;
    g_Cfg.saveOnCollectibles   = GetPrivateProfileIntA("Settings", "SaveOnCollectibles", 1, path) != 0;
    g_Cfg.saveOnProperty       = GetPrivateProfileIntA("Settings", "SaveOnProperty", 1, path) != 0;
    g_Cfg.saveOnExport         = GetPrivateProfileIntA("Settings", "SaveOnExport", 1, path) != 0;
    g_Cfg.saveOnTerritory      = GetPrivateProfileIntA("Settings", "SaveOnTerritory", 1, path) != 0;
    g_Cfg.saveOnSkillMilestone = GetPrivateProfileIntA("Settings", "SaveOnSkillMilestone", 1, path) != 0;
    g_Cfg.timedSaveMs          = static_cast<uint32_t>(readClamped("TimedSaveMinutes", 10, 0, 120)) * 60000u;

    g_Cfg.showIcon             = GetPrivateProfileIntA("Settings", "ShowIcon", 1, path) != 0;
    g_Cfg.iconHoldMs           = readClamped("IconHoldMs", 400, 0, 2000);
    g_Cfg.iconSize             = readClamped("IconSize", 20, 8, 64);
    g_Cfg.iconOffsetX          = readClamped("IconOffsetX", 29, 0, 400);
    g_Cfg.iconOffsetY          = readClamped("IconOffsetY", 114, 0, 400);
    g_Cfg.previewKey           = readClamped("PreviewKey", 0, 0, 254);
    g_Cfg.debug                = GetPrivateProfileIntA("Settings", "Debug", 0, path) != 0;
}

// ============================================================================
// Save Slot Timestamp & Rotation Helpers
// ============================================================================
struct SlotMeta {
    bool      existsA       = false;
    bool      existsB       = false;
    FILETIME  timeA         = {};
    FILETIME  timeB         = {};
    ULONGLONG lastRefreshMs = 0;
    bool      dirty         = true;
} g_SlotMeta;

static bool IsDualSlotEnabled() {
    return g_Cfg.backupSlot >= 0 && g_Cfg.backupSlot != g_Cfg.saveSlot;
}

// Calls CGenericGameStorage::MakeValidSaveName(slot) while preserving ms_ValidSaveName
// so it supports redirected save directories without disturbing active menu dialogs.
static bool GetSaveSlotTimestamp(int slot, FILETIME* outFt) {
    outFt->dwLowDateTime = 0;
    outFt->dwHighDateTime = 0;
    if (slot < 0 || slot > 7)
        return false;

    char* validBuf = reinterpret_cast<char*>(ADDR_VALID_SAVE_NAME);
    char savedBuf[MAX_PATH] = {};
    char resolvedPath[MAX_PATH] = {};
    bool ok = false;

    __try {
        std::memcpy(savedBuf, validBuf, MAX_PATH);
        __try {
            reinterpret_cast<void(__cdecl*)(int)>(ADDR_MAKE_VALID_SAVE)(slot);
            std::memcpy(resolvedPath, validBuf, MAX_PATH - 1);
            resolvedPath[MAX_PATH - 1] = '\0';
            ok = (resolvedPath[0] != '\0');
        } __finally {
            std::memcpy(validBuf, savedBuf, MAX_PATH);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }

    if (!ok)
        return false;

    WIN32_FILE_ATTRIBUTE_DATA fad = {};
    if (!GetFileAttributesExA(resolvedPath, GetFileExInfoStandard, &fad))
        return false;

    *outFt = fad.ftLastWriteTime;
    return true;
}

static void RefreshSlotMeta(bool force) {
    ULONGLONG nowReal = GetTickCount64();
    if (!force && !g_SlotMeta.dirty && (nowReal - g_SlotMeta.lastRefreshMs) < 1000)
        return;

    g_SlotMeta.existsA = GetSaveSlotTimestamp(g_Cfg.saveSlot, &g_SlotMeta.timeA);
    if (IsDualSlotEnabled())
        g_SlotMeta.existsB = GetSaveSlotTimestamp(g_Cfg.backupSlot, &g_SlotMeta.timeB);
    else {
        g_SlotMeta.existsB = false;
        g_SlotMeta.timeB.dwLowDateTime = 0;
        g_SlotMeta.timeB.dwHighDateTime = 0;
    }
    g_SlotMeta.lastRefreshMs = nowReal;
    g_SlotMeta.dirty = false;
}

static int GetLatestAutosaveSlot(int lastSavedSlotMem) {
    if (!IsDualSlotEnabled())
        return g_Cfg.saveSlot;

    RefreshSlotMeta(false);
    if (g_SlotMeta.existsA && !g_SlotMeta.existsB) return g_Cfg.saveSlot;
    if (!g_SlotMeta.existsA && g_SlotMeta.existsB) return g_Cfg.backupSlot;
    if (!g_SlotMeta.existsA && !g_SlotMeta.existsB) return -1;

    LONG cmp = CompareFileTime(&g_SlotMeta.timeA, &g_SlotMeta.timeB);
    if (cmp > 0) return g_Cfg.saveSlot;
    if (cmp < 0) return g_Cfg.backupSlot;
    return (lastSavedSlotMem == g_Cfg.backupSlot) ? g_Cfg.backupSlot : g_Cfg.saveSlot;
}

static int PickNextWriteSlot(int lastSavedSlotMem) {
    if (!IsDualSlotEnabled())
        return g_Cfg.saveSlot;

    RefreshSlotMeta(true);
    if (!g_SlotMeta.existsA) return g_Cfg.saveSlot;
    if (!g_SlotMeta.existsB) return g_Cfg.backupSlot;

    LONG cmp = CompareFileTime(&g_SlotMeta.timeA, &g_SlotMeta.timeB);
    if (cmp < 0) return g_Cfg.saveSlot;   // SaveSlot is older -> overwrite it
    if (cmp > 0) return g_Cfg.backupSlot; // BackupSlot is older -> overwrite it
    // Identical timestamps: alternate away from the last slot written in memory
    return (lastSavedSlotMem == g_Cfg.saveSlot) ? g_Cfg.backupSlot : g_Cfg.saveSlot;
}

// ============================================================================
// Autosave State Machine
// ============================================================================
struct TrackedStats {
    int32_t missionsPassed     = 0;
    float   progressMade       = 0.0f;
    float   propertyBudget     = 0.0f;
    int32_t tagsSprayed        = 0;
    int32_t snapshotsTaken     = 0;
    int32_t horseshoes         = 0;
    int32_t oysters            = 0;
    int32_t uniqueJumpsDone    = 0;
    int32_t vehiclesExported   = 0;
    int32_t territoriesTaken   = 0;
    int     weaponTier[kNumWeaponSkills] = {};
    int     girlfriendTier[kNumGirlfriends] = {};
};

struct AutosaveState {
    bool         baselineReady      = false;
    TrackedStats last               = {};
    int32_t      lastPedHandle      = 0;
    int          lastSavedSlot      = -1;
    uint32_t     lastTickMs         = 0;
    uint32_t     lastDebugMs        = 0;
    uint32_t     debugPauseUntil    = 0;
    uint32_t     postLoadGraceUntil = 0;
    uint32_t     safeSinceMs        = 0;
    uint32_t     lastSaveMs         = 0; // For event cooldown (0 = none since load)
    uint32_t     timedAnchorMs      = 0; // For timed fallback reset on every save/load
    bool         pendingSave        = false;
    int          retryCount         = 0;
    bool         saveFailed         = false; // Indicator only
    uint32_t     savedAtMs          = 0;     // Indicator only, 0 = no animation
    const char*  lastReason         = "NONE";
} g_Auto;

static TrackedStats ReadCurrentStats() {
    TrackedStats cur = {};
    cur.missionsPassed   = GetMissionsPassed();
    cur.progressMade     = GetStatFloat(STAT_PROGRESS_MADE);
    cur.propertyBudget   = GetStatFloat(STAT_PROPERTY_BUDGET);
    cur.tagsSprayed      = GetTagsSprayedCount();
    cur.snapshotsTaken   = GetStatInt(STAT_SNAPSHOTS_TAKEN);
    cur.horseshoes       = GetStatInt(STAT_HORSESHOES_COLLECTED);
    cur.oysters          = GetStatInt(STAT_OYSTERS_COLLECTED);
    cur.uniqueJumpsDone  = GetStatInt(STAT_UNIQUE_JUMPS_DONE);
    cur.vehiclesExported = GetStatInt(STAT_VEHICLES_EXPORTED);
    cur.territoriesTaken = GetStatInt(STAT_TERRITORIES_TAKEN_OVER);
    for (size_t i = 0; i < kNumWeaponSkills; ++i)
        cur.weaponTier[i] = GetWeaponTier(i, GetStatFloat(kWeaponSkills[i].statId));
    for (size_t i = 0; i < kNumGirlfriends; ++i)
        cur.girlfriendTier[i] = GetGirlfriendTier(GetStatInt(kGirlfriendStats[i]));
    return cur;
}

static void ResetOnReload(uint32_t now) {
    g_Auto.baselineReady      = false;
    g_Auto.pendingSave        = false;
    g_Auto.safeSinceMs        = 0;
    g_Auto.lastSaveMs         = 0;
    g_Auto.timedAnchorMs      = now ? now : 1;
    g_Auto.retryCount         = 0;
    g_Auto.saveFailed         = false;
    g_Auto.savedAtMs          = 0;
    g_Auto.debugPauseUntil    = 0;
    g_Auto.lastReason         = "NONE";
    g_Auto.postLoadGraceUntil = now + 2000;
    g_SlotMeta.dirty          = true;
}

static const char* EvaluateTriggers(const TrackedStats& cur, const TrackedStats& prev) {
    if (g_Cfg.saveOnMission && cur.missionsPassed > prev.missionsPassed)
        return "MISSION";
    if (g_Cfg.saveOnSideProgress && cur.progressMade > prev.progressMade + 0.01f)
        return "PROGRESS";
    if (g_Cfg.saveOnCollectibles) {
        if (cur.tagsSprayed > prev.tagsSprayed)         return "TAG";
        if (cur.snapshotsTaken > prev.snapshotsTaken)   return "SNAPSHOT";
        if (cur.horseshoes > prev.horseshoes)           return "HORSESHOE";
        if (cur.oysters > prev.oysters)                 return "OYSTER";
        if (cur.uniqueJumpsDone > prev.uniqueJumpsDone) return "USJ";
    }
    if (g_Cfg.saveOnProperty && cur.propertyBudget > prev.propertyBudget + 0.5f)
        return "PROPERTY";
    if (g_Cfg.saveOnExport && cur.vehiclesExported > prev.vehiclesExported)
        return "EXPORT";
    if (g_Cfg.saveOnTerritory && cur.territoriesTaken > prev.territoriesTaken)
        return "TERRITORY";
    if (g_Cfg.saveOnSkillMilestone) {
        for (size_t i = 0; i < kNumWeaponSkills; ++i) {
            if (cur.weaponTier[i] > prev.weaponTier[i])
                return "WEAPON_SKILL";
        }
        for (size_t i = 0; i < kNumGirlfriends; ++i) {
            if (cur.girlfriendTier[i] > prev.girlfriendTier[i])
                return "GF_MILESTONE";
        }
    }
    return nullptr;
}

static bool IsPlayerWastedOrBusted(int32_t ped) {
    uint8_t state = GetPlayerState();
    return (state == 1) || (state == 2) || ScmIsCharDead(ped);
}

static const char* GetSaveBlocker(int32_t ped, char* scriptBuf, size_t scriptBufSize) {
    if (IsOnMission())                                   return "MISSION";
    if (IsCutsceneRunning())                             return "CUTSCENE";
    if (g_Cfg.blockDuringGangWar && IsGangWarActive())   return "GANG_WAR";
    if (IsInInterior())                                  return "INTERIOR";
    if (ScmIsFading())                                   return "FADING";
    if (!ScmIsPlayerControlOn())                         return "NO_CTRL";
    if (IsPlayerWastedOrBusted(ped))                     return "DEAD";
    if (g_Cfg.blockWhenWanted && GetPlayerWantedLevel() > 0) return "WANTED";
    if (g_Cfg.blockOnLowHealth && IsPlayerOnFire())      return "ON_FIRE";
    if (g_Cfg.blockOnLowHealth && IsPlayerLowHealth())   return "LOW_HP";
    if (ScmIsCharInAnyCar(ped))                          return "IN_CAR";
    if (ScmIsCharInWater(ped))                           return "WATER";
    if (ScmIsCharInAir(ped))                             return "IN_AIR";
    if (HasRiskyExternalScript(scriptBuf, scriptBufSize)) return scriptBuf;
    return nullptr;
}

static bool g_InAutoSave = false;

static bool PerformSilentSave(int targetSlot) {
    uint8_t  savedDay  = *reinterpret_cast<uint8_t*>(ADDR_CLOCK_WEEKDAY);
    uint8_t  savedHour = *reinterpret_cast<uint8_t*>(ADDR_CLOCK_HOUR);
    uint8_t  savedMin  = *reinterpret_cast<uint8_t*>(ADDR_CLOCK_MIN);
    uint16_t savedSec  = *reinterpret_cast<uint16_t*>(ADDR_CLOCK_SECONDS);

    bool ok = false;
    g_InAutoSave = true;
    __try {
        reinterpret_cast<void(__cdecl*)(int)>(ADDR_MAKE_VALID_SAVE)(targetSlot);
        ok = reinterpret_cast<bool(__cdecl*)(int)>(ADDR_GENERIC_SAVE)(0);
    } __finally {
        g_InAutoSave = false;
    }

    *reinterpret_cast<uint8_t*>(ADDR_CLOCK_WEEKDAY)  = savedDay;
    *reinterpret_cast<uint8_t*>(ADDR_CLOCK_HOUR)     = savedHour;
    *reinterpret_cast<uint8_t*>(ADDR_CLOCK_MIN)      = savedMin;
    *reinterpret_cast<uint16_t*>(ADDR_CLOCK_SECONDS) = savedSec;

    return ok;
}

static void Autosave_Tick() {
    if (IsPaused())
        return;

    uint32_t now = GetTimeMs();

    if (g_Auto.lastTickMs != 0 && (now < g_Auto.lastTickMs || (now - g_Auto.lastTickMs) > 5000))
        ResetOnReload(now);
    g_Auto.lastTickMs = now;

    if (!ScmIsPlayerPlaying())
        return;

    int32_t ped = ScmGetPlayerPed();
    if (ped <= 0)
        return;

    if (g_Auto.lastPedHandle != 0 && ped != g_Auto.lastPedHandle)
        ResetOnReload(now);
    g_Auto.lastPedHandle = ped;

    TrackedStats cur = ReadCurrentStats();

    // Hold off during post-load grace window and snapshot clean baselines
    if (!g_Auto.baselineReady ||
        static_cast<int32_t>(now - g_Auto.postLoadGraceUntil) < 0 ||
        cur.missionsPassed < g_Auto.last.missionsPassed ||
        cur.progressMade < g_Auto.last.progressMade - 0.01f) {
        g_Auto.last = cur;
        if (static_cast<int32_t>(now - g_Auto.postLoadGraceUntil) >= 0) {
            g_Auto.baselineReady = true;
            if (g_Auto.timedAnchorMs == 0)
                g_Auto.timedAnchorMs = now ? now : 1;
        }
        return;
    }

    // Cancel any waiting autosave immediately on Wasted or Busted so we never save
    // outside a hospital/police station after losing weapons and cash.
    if (IsPlayerWastedOrBusted(ped)) {
        if (g_Auto.pendingSave) {
            g_Auto.pendingSave = false;
            g_Auto.safeSinceMs = 0;
            g_Auto.retryCount  = 0;
            g_Auto.lastReason  = "CANCEL_WB";
            if (g_Cfg.debug) {
                g_Auto.debugPauseUntil = now + 2500;
                SetHelpText("AS: CANCELLED (WASTED/BUSTED)");
            }
        }
        // Avoid firing a fallback timed save the moment the player exits hospital/police
        if (g_Cfg.timedSaveMs > 0 && g_Auto.timedAnchorMs != 0 &&
            (now - g_Auto.timedAnchorMs) >= g_Cfg.timedSaveMs) {
            g_Auto.timedAnchorMs = now ? now : 1;
        }
        g_Auto.last = cur;
        return;
    }

    // Check discrete event triggers and always keep baselines synced forward
    const char* trigger = EvaluateTriggers(cur, g_Auto.last);
    g_Auto.last = cur;

    if (trigger != nullptr) {
        g_Auto.pendingSave = true;
        g_Auto.safeSinceMs = 0;
        g_Auto.retryCount  = 0;
        g_Auto.lastReason  = trigger;
    }

    char scriptName[16] = {};
    const char* blocker = GetSaveBlocker(ped, scriptName, sizeof(scriptName));

    // Check timed fallback only when calm & free (avoids nagging grey icon while driving)
    if (!g_Auto.pendingSave &&
        g_Cfg.timedSaveMs > 0 &&
        g_Auto.timedAnchorMs != 0 &&
        blocker == nullptr &&
        (now - g_Auto.timedAnchorMs) >= g_Cfg.timedSaveMs) {
        g_Auto.pendingSave = true;
        g_Auto.safeSinceMs = 0;
        g_Auto.retryCount  = 0;
        g_Auto.lastReason  = "TIMER";
    }

    bool coolingDown = (g_Cfg.cooldownMs > 0 && g_Auto.lastSaveMs != 0 && (now - g_Auto.lastSaveMs) < g_Cfg.cooldownMs);

    if (g_Cfg.debug && now >= g_Auto.debugPauseUntil && (now - g_Auto.lastDebugMs) >= 350) {
        g_Auto.lastDebugMs = now;
        char extList[128] = {};
        FormatActiveExternalScripts(extList, sizeof(extList));
        uint32_t cdRem = coolingDown ? ((g_Cfg.cooldownMs - (now - g_Auto.lastSaveMs) + 999) / 1000) : 0;
        std::snprintf(s_DebugBuf, sizeof(s_DebugBuf),
                      "AS M:%d PR:%.0f P:%d(%s) CD:%u %s~n~EXT: %s",
                      cur.missionsPassed, cur.progressMade,
                      g_Auto.pendingSave ? 1 : 0, g_Auto.lastReason, cdRem,
                      blocker ? blocker : "SAFE", extList);
        SetHelpText(s_DebugBuf);
    }

    if (!g_Auto.pendingSave)
        return;

    // Wait out cooldown and temporary blockers without dropping pendingSave
    if (blocker != nullptr || coolingDown) {
        g_Auto.safeSinceMs = 0;
        return;
    }

    if (g_Auto.safeSinceMs == 0) {
        g_Auto.safeSinceMs = now;
        return;
    }

    if ((now - g_Auto.safeSinceMs) < g_Cfg.settleDelayMs)
        return;

    int targetSlot = PickNextWriteSlot(g_Auto.lastSavedSlot);
    if (PerformSilentSave(targetSlot)) {
        uint32_t stamp = now ? now : 1;
        g_Auto.lastSavedSlot   = targetSlot;
        g_Auto.lastSaveMs      = stamp;
        g_Auto.timedAnchorMs   = stamp; // Reset fallback timer on every autosave
        g_Auto.pendingSave     = false;
        g_Auto.safeSinceMs     = 0;
        g_Auto.debugPauseUntil = now + 3500;
        g_Auto.saveFailed      = false;
        g_Auto.savedAtMs       = stamp;
        g_SlotMeta.dirty       = true;
    } else {
        g_Auto.safeSinceMs = 0;
        if (++g_Auto.retryCount >= 3) {
            uint32_t stamp = now ? now : 1;
            g_Auto.pendingSave     = false;
            g_Auto.saveFailed      = true;
            g_Auto.timedAnchorMs   = stamp; // Prevent tight retry loops on timer
            g_Auto.debugPauseUntil = now + 3500;
            if (g_Cfg.debug)
                SetHelpText("AS: SAVE_FAILED");
        }
    }
}

// ============================================================================
// Frame & Menu Overlay Hook Installation
// ============================================================================
using VoidFn        = void(__cdecl*)();
using GetNameFn     = char*(__cdecl*)(int);
using GenericSaveFn = uint8_t(__cdecl*)(int);
static VoidFn        oGameProcess      = nullptr;
static GetNameFn     oGetNameSavedGame = nullptr;
static GenericSaveFn oManualSave       = nullptr;

static void OnManualSaveSucceeded() {
    __try {
        uint32_t now = GetTimeMs();
        uint32_t stamp = now ? now : 1;
        g_Auto.pendingSave = false;
        g_Auto.safeSinceMs = 0;
        g_Auto.retryCount  = 0;
        g_Auto.saveFailed  = false;
        g_Auto.savedAtMs   = 0;
        g_Auto.lastSaveMs  = stamp;
        g_Auto.timedAnchorMs = stamp;
        g_Auto.lastReason  = "MANUAL_SAVE";
        g_SlotMeta.dirty   = true;
        if (g_Cfg.debug) {
            g_Auto.debugPauseUntil = now + 2500;
            SetHelpText("AS: MANUAL SAVE (PENDING CLEARED)");
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        InterlockedIncrement(&g_FaultCount);
    }
}

static uint8_t __cdecl HookManualGenericSave(int saveType) {
    GenericSaveFn fn = oManualSave
        ? oManualSave
        : reinterpret_cast<GenericSaveFn>(ADDR_GENERIC_SAVE);
    uint8_t ok = fn(saveType);
    if (ok != 0 && !g_InAutoSave && g_FaultCount < kMaxFaults)
        OnManualSaveSucceeded();
    return ok;
}

static void InstallManualSaveHook() {
    uint8_t* callSite = reinterpret_cast<uint8_t*>(ADDR_MANUAL_SAVE_CALL);
    if (callSite[0] != 0xE8)
        return;

    DWORD oldProt = 0;
    if (VirtualProtect(callSite, 5, PAGE_EXECUTE_READWRITE, &oldProt)) {
        int32_t rel = *reinterpret_cast<int32_t*>(callSite + 1);
        oManualSave = reinterpret_cast<GenericSaveFn>(ADDR_MANUAL_SAVE_CALL + 5 + static_cast<uintptr_t>(static_cast<intptr_t>(rel)));
        int32_t newRel = static_cast<int32_t>(reinterpret_cast<uintptr_t>(&HookManualGenericSave) - (ADDR_MANUAL_SAVE_CALL + 5));
        *reinterpret_cast<int32_t*>(callSite + 1) = newRel;
        VirtualProtect(callSite, 5, oldProt, &oldProt);
        FlushInstructionCache(GetCurrentProcess(), callSite, 5);
    }
}

static void Autosave_TickSafe() {
    if (g_FaultCount >= kMaxFaults)
        return;
    __try {
        Autosave_Tick();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        InterlockedIncrement(&g_FaultCount);
    }
}

static void __cdecl HookGameProcess() {
    if (oGameProcess)
        oGameProcess();
    Autosave_TickSafe();
}

static char* __cdecl HookGetNameOfSavedGame(int slot) {
    GetNameFn fn = oGetNameSavedGame
        ? oGetNameSavedGame
        : reinterpret_cast<GetNameFn>(ADDR_GET_NAME_OF_SAVED_GAME);
    char* name = fn(slot);
    if (name == nullptr || name[0] == '\0')
        return name;

    bool isPrimary = (slot == g_Cfg.saveSlot);
    bool isBackup  = IsDualSlotEnabled() && (slot == g_Cfg.backupSlot);
    if (!isPrimary && !isBackup)
        return name;

    static constexpr const char* kPrefixLatest = "~y~AUTOSAVE~s~ - ";
    static constexpr const char* kPrefixBackup = "AUTOSAVE - ";

    if (std::strncmp(name, kPrefixLatest, std::strlen(kPrefixLatest)) == 0 ||
        std::strncmp(name, kPrefixBackup, std::strlen(kPrefixBackup)) == 0)
        return name;

    const char* prefix = kPrefixLatest;
    if (IsDualSlotEnabled()) {
        int latest = GetLatestAutosaveSlot(g_Auto.lastSavedSlot);
        if (latest != slot)
            prefix = kPrefixBackup;
    }

    char* dst = isPrimary ? s_SlotLabelBufA : s_SlotLabelBufB;
    size_t dstSize = isPrimary ? sizeof(s_SlotLabelBufA) : sizeof(s_SlotLabelBufB);
    std::snprintf(dst, dstSize, "%s%s", prefix, name);
    return dst;
}

static void InstallHook() {
    uint8_t* callSite = reinterpret_cast<uint8_t*>(ADDR_GAME_PROCESS_CALL);
    if (callSite[0] != 0xE8)
        return;

    DWORD oldProt = 0;
    if (VirtualProtect(callSite, 5, PAGE_EXECUTE_READWRITE, &oldProt)) {
        int32_t rel = *reinterpret_cast<int32_t*>(callSite + 1);
        oGameProcess = reinterpret_cast<VoidFn>(ADDR_GAME_PROCESS_CALL + 5 + static_cast<uintptr_t>(static_cast<intptr_t>(rel)));
        int32_t newRel = static_cast<int32_t>(reinterpret_cast<uintptr_t>(&HookGameProcess) - (ADDR_GAME_PROCESS_CALL + 5));
        *reinterpret_cast<int32_t*>(callSite + 1) = newRel;
        VirtualProtect(callSite, 5, oldProt, &oldProt);
        FlushInstructionCache(GetCurrentProcess(), callSite, 5);
    }
}

// ============================================================================
// HUD Save Indicator
// ============================================================================
enum class Icon { Grey, Colour, Red };

struct Rgba { uint8_t r, g, b, a; };
struct Rect { float x1, y1, x2, y2; };

using DrawRectFn = void(__cdecl*)(const Rect*, const Rgba*);

static VoidFn        oHudDraw                   = nullptr;
static DrawRectFn    oVitalStatsDrawRect        = nullptr;
static bool          g_VitalStatsHooked         = false;
static bool          g_VitalStatsDrawnThisFrame = false;
static volatile LONG g_HudFaults                = 0; // Separate so a drawing fault never stops saving
static int           g_Preview                  = 0; // 0 off, 1 pending, 2 saved animation, 3 failed
static bool          g_KeyWasDown               = false;

// Controller hold-to-peek state (real time, FPS-independent)
static bool          g_PeekHolding              = false;
static bool          g_PeekLastInVehicle        = false;
static ULONGLONG     g_PeekHoldStartMs          = 0;

// GInput Runtime Integration
static IGInputPad*   g_GInputPad                = nullptr;
static bool          g_GInputInitDone           = false;
static uint8_t       g_GInputControlsSet        = 1; // 1 = Classic, 2 = GTA IV (radio Left/Right)

static void RefreshGInputSettings() {
    if (g_GInputPad == nullptr)
        return;
    GINPUT_PAD_SETTINGS padCfg = {};
    padCfg.cbSize = sizeof(GINPUT_PAD_SETTINGS);
    g_GInputPad->SendConstEvent(GINPUT_EVENT_FETCH_PAD_SETTINGS, &padCfg);
    if (padCfg.ControlsSet != 0)
        g_GInputControlsSet = padCfg.ControlsSet;
}

static void EnsureGInputInitialized() {
    if (g_GInputInitDone)
        return;
    g_GInputInitDone = true;
    if (GInput_Load(&g_GInputPad) && g_GInputPad != nullptr) {
        RefreshGInputSettings();
        g_GInputPad->SendEvent(
            GINPUT_EVENT_REGISTER_SETTINGS_RELOAD_CALLBACK,
            reinterpret_cast<void*>(&RefreshGInputSettings));
    }
}

static constexpr uint32_t kBlinkOnMs  = 250;
static constexpr uint32_t kBlinkOffMs = 200;
static constexpr uint32_t kBlinkMs    = 3 * (kBlinkOnMs + kBlinkOffMs);
static constexpr uint32_t kHoldMs     = 2000;
static constexpr uint32_t kFadeMs     = 800;
static constexpr uint32_t kAnimMs     = kBlinkMs + kHoldMs + kFadeMs;

static uint8_t SavedAlpha(uint32_t age) {
    if (age < kBlinkMs)
        return (age % (kBlinkOnMs + kBlinkOffMs)) < kBlinkOnMs ? 255 : 0;
    if (age < kBlinkMs + kHoldMs)
        return 255;
    if (age < kAnimMs)
        return static_cast<uint8_t>((kAnimMs - age) * 255 / kFadeMs);
    return 0;
}

static void DrawBox(float x1, float y1, float x2, float y2, Rgba c) {
    Rect r = { x1, y1, x2, y2 };
    reinterpret_cast<DrawRectFn>(ADDR_DRAW_RECT)(&r, &c);
}

static void* SwapRenderState(int state, void* value) {
    uint8_t* rw = *reinterpret_cast<uint8_t**>(ADDR_RW_ENGINE);
    void* old = nullptr;
    reinterpret_cast<int(__cdecl*)(int, void*)>(*reinterpret_cast<void**>(rw + 0x24))(state, &old);
    reinterpret_cast<int(__cdecl*)(int, void*)>(*reinterpret_cast<void**>(rw + 0x20))(state, value);
    return old;
}

static bool DrawSaveSprite(const Rect& rect, Rgba colour) {
    void* const* sprite = reinterpret_cast<void* const*>(ADDR_SAVE_SPRITE); // { RwTexture* }
    if (*sprite == nullptr)
        return false;

    static constexpr int kStates[5][2] = { {2, 3}, {9, 2}, {10, 5}, {11, 6}, {12, 1} };
    void* old[5] = {};
    for (int i = 0; i < 5; ++i)
        old[i] = SwapRenderState(kStates[i][0], reinterpret_cast<void*>(static_cast<intptr_t>(kStates[i][1])));

    reinterpret_cast<void(__thiscall*)(const void*, const Rect*, const Rgba*)>(ADDR_SPRITE_DRAW)(sprite, &rect, &colour);

    for (int i = 4; i >= 0; --i)
        SwapRenderState(kStates[i][0], old[i]);
    return true;
}

static void DrawFloppy(Icon icon, uint8_t alpha, bool previewFrame) {
    if (alpha == 0)
        return;
    int screenW = *reinterpret_cast<int*>(ADDR_SCREEN_WIDTH);
    int screenH = *reinterpret_cast<int*>(ADDR_SCREEN_HEIGHT);
    if (screenW <= 0 || screenH <= 0)
        return;

    float unit = screenH / 448.0f;
    int size = static_cast<int>(g_Cfg.iconSize * unit + 0.5f);
    int x = screenW - static_cast<int>(g_Cfg.iconOffsetX * unit + 0.5f) - size;
    int y = screenH - static_cast<int>(g_Cfg.iconOffsetY * unit + 0.5f) - size;
    if (x > screenW - size) x = screenW - size;
    if (y > screenH - size) y = screenH - size;
    if (x < 0) x = 0;
    if (y < 0) y = 0;

    float left = static_cast<float>(x);
    float top  = static_cast<float>(y);
    float cell = size / 32.0f;

    auto box = [&](int x1, int y1, int x2, int y2, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
        DrawBox(left + x1 * cell, top + y1 * cell, left + x2 * cell, top + y2 * cell, Rgba{ r, g, b, a });
    };

    Rgba tint = { 255, 255, 255, alpha };
    if (icon == Icon::Grey)
        tint = { 110, 110, 110, static_cast<uint8_t>(alpha * 3 / 4) };
    else if (icon == Icon::Red)
        tint = { 255, 70, 70, alpha };

    if (!DrawSaveSprite(Rect{ left, top, left + size, top + size }, tint)) {
        box(2, 2, 30, 30, tint.r, tint.g, tint.b, tint.a);
        box(8, 18, 24, 30, 0, 0, 0, tint.a);
    }

    if (icon == Icon::Red) {
        box(20, 20, 34, 34, 0, 0, 0, alpha);
        box(22, 22, 32, 32, 230, 30, 30, alpha);
    }

    if (previewFrame) {
        box(-4, -4, 36, -2, 255, 210, 0, alpha);
        box(-4, 34, 36, 36, 255, 210, 0, alpha);
        box(-4, -2, -2, 34, 255, 210, 0, alpha);
        box(34, -2, 36, 34, 255, 210, 0, alpha);
    }
}

static bool IsGameFocused() {
    DWORD pid = 0;
    HWND wnd = GetForegroundWindow();
    if (wnd == nullptr)
        return false;
    GetWindowThreadProcessId(wnd, &pid);
    return pid == GetCurrentProcessId();
}

static void PollPreviewKey() {
    if (g_Cfg.previewKey == 0)
        return;
    bool down = IsGameFocused() && (GetAsyncKeyState(g_Cfg.previewKey) & 0x8000) != 0;
    if (down && !g_KeyWasDown)
        g_Preview = (g_Preview + 1) % 4;
    g_KeyWasDown = down;
}

static bool IsHudHidden() {
    return IsPaused() || IsCutsceneRunning() ||
           *reinterpret_cast<uint8_t*>(ADDR_CAM_WIDESCREEN) != 0 ||
           *reinterpret_cast<uint8_t*>(ADDR_MENU_HUD_ON) == 0 ||
           *reinterpret_cast<uint8_t*>(ADDR_SCRIPT_DISPLAY_HUD) == 0 ||
           *reinterpret_cast<uint8_t*>(ADDR_TAKING_PHOTO) != 0 ||
           *reinterpret_cast<int32_t*>(ADDR_REPLAY_MODE) == 1;
}

static bool IsStatsKeyHeld() {
    void* ped = reinterpret_cast<void*(__cdecl*)(int)>(ADDR_FIND_PLAYER_PED)(-1);
    if (ped == nullptr)
        return false;
    return reinterpret_cast<int16_t(__thiscall*)(void*, void*)>(ADDR_PAD_VITAL_STATS)(
        reinterpret_cast<void*>(ADDR_PAD0), ped) != 0;
}

static bool IsPlayerInVehicle() {
    return reinterpret_cast<void*(__cdecl*)(int, bool)>(ADDR_FIND_PLAYER_VEHICLE)(-1, false) != nullptr;
}

static int16_t ReadPadState(uintptr_t offset) {
    return *reinterpret_cast<const int16_t*>(ADDR_PAD0 + offset);
}

static bool ShouldShowIndicatorOnDemand() {
    EnsureGInputInitialized();

    // Keyboard (or GInput not installed): keep original behaviour untouched
    if (g_GInputPad == nullptr || !g_GInputPad->HasPadInHands()) {
        g_PeekHolding = false;
        return IsStatsKeyHeld();
    }

    bool inVehicle = IsPlayerInVehicle();
    bool rawHeld = false;

    if (inVehicle) {
        // Dedicated single-button hold to avoid accidental flashes on taps
        if (g_GInputControlsSet == 2) {
            rawHeld = (ReadPadState(PAD_OFF_DPAD_DOWN) != 0); // ControlsSet 2: radio uses Left/Right
        } else {
            rawHeld = (ReadPadState(PAD_OFF_DPAD_LEFT) != 0); // ControlsSet 1: radio uses Up/Down
        }
    } else if (g_VitalStatsHooked) {
        rawHeld = g_VitalStatsDrawnThisFrame && IsStatsKeyHeld();
    } else {
        rawHeld = IsStatsKeyHeld() && (ReadPadState(PAD_OFF_RSHOULDER1) == 0);
    }

    if (!rawHeld || !IsGameFocused() || inVehicle != g_PeekLastInVehicle) {
        g_PeekLastInVehicle = inVehicle;
        g_PeekHolding = false;
        return false;
    }

    if (g_Cfg.iconHoldMs <= 0)
        return true;

    ULONGLONG nowReal = GetTickCount64();
    if (!g_PeekHolding) {
        g_PeekHolding = true;
        g_PeekHoldStartMs = nowReal;
        return false;
    }
    return (nowReal - g_PeekHoldStartMs) >= static_cast<ULONGLONG>(g_Cfg.iconHoldMs);
}

static void Indicator_Draw() {
    PollPreviewKey();

    if (g_Preview != 0) {
        if (g_Preview == 1)
            DrawFloppy(Icon::Grey, 255, true);
        else if (g_Preview == 2)
            DrawFloppy(Icon::Colour, SavedAlpha(GetTickCount() % (kAnimMs + 700)), true);
        else
            DrawFloppy(Icon::Red, 255, true);
        return;
    }

    if (!g_Cfg.showIcon || IsHudHidden()) {
        g_PeekHolding = false;
        return;
    }

    if (g_FaultCount >= kMaxFaults) {
        DrawFloppy(Icon::Red, 255, false);
        return;
    }
    if (g_Auto.pendingSave) {
        DrawFloppy(Icon::Grey, 255, false);
        return;
    }
    if (g_Auto.saveFailed) {
        DrawFloppy(Icon::Red, 255, false);
        return;
    }
    if (g_Auto.savedAtMs != 0) {
        uint32_t age = GetTimeMs() - g_Auto.savedAtMs;
        if (age < kAnimMs) {
            DrawFloppy(Icon::Colour, SavedAlpha(age), false);
            return;
        }
        g_Auto.savedAtMs = 0;
    }
    if (ShouldShowIndicatorOnDemand())
        DrawFloppy(Icon::Colour, 255, false);
}

static void __cdecl HookVitalStatsDrawRect(const Rect* r, const Rgba* c) {
    g_VitalStatsDrawnThisFrame = true;
    if (oVitalStatsDrawRect)
        oVitalStatsDrawRect(r, c);
}

static void __cdecl HookHudDraw() {
    g_VitalStatsDrawnThisFrame = false;
    if (oHudDraw)
        oHudDraw();
    if (g_HudFaults >= kMaxFaults)
        return;
    __try {
        Indicator_Draw();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        InterlockedIncrement(&g_HudFaults);
    }
}

static void InstallHudHook() {
    uint8_t* callSite = reinterpret_cast<uint8_t*>(ADDR_HUD_DRAW_CALL);
    if (callSite[0] != 0xE8)
        return;

    DWORD oldProt = 0;
    if (VirtualProtect(callSite, 5, PAGE_EXECUTE_READWRITE, &oldProt)) {
        int32_t rel = *reinterpret_cast<int32_t*>(callSite + 1);
        oHudDraw = reinterpret_cast<VoidFn>(ADDR_HUD_DRAW_CALL + 5 + static_cast<uintptr_t>(static_cast<intptr_t>(rel)));
        int32_t newRel = static_cast<int32_t>(reinterpret_cast<uintptr_t>(&HookHudDraw) - (ADDR_HUD_DRAW_CALL + 5));
        *reinterpret_cast<int32_t*>(callSite + 1) = newRel;
        VirtualProtect(callSite, 5, oldProt, &oldProt);
        FlushInstructionCache(GetCurrentProcess(), callSite, 5);
    }
}

static void InstallVitalStatsHook() {
    HANDLE hProc = GetCurrentProcess();
    constexpr uintptr_t kScanEnd = ADDR_HUD_DRAW_VITAL_STATS + 0x600;
    for (uintptr_t addr = ADDR_HUD_DRAW_VITAL_STATS; addr + 5 <= kScanEnd; ++addr) {
        uint8_t* p = reinterpret_cast<uint8_t*>(addr);
        if (p[0] == 0xCC && p[1] == 0xCC)
            break;
        if (p[0] != 0xE8)
            continue;

        int32_t rel = *reinterpret_cast<int32_t*>(p + 1);
        uintptr_t target = addr + 5 + static_cast<uintptr_t>(static_cast<intptr_t>(rel));
        if (target != ADDR_DRAW_RECT)
            continue;

        DWORD oldProt = 0;
        if (VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &oldProt)) {
            oVitalStatsDrawRect = reinterpret_cast<DrawRectFn>(target);
            int32_t newRel = static_cast<int32_t>(reinterpret_cast<uintptr_t>(&HookVitalStatsDrawRect) - (addr + 5));
            *reinterpret_cast<int32_t*>(p + 1) = newRel;
            VirtualProtect(p, 5, oldProt, &oldProt);
            FlushInstructionCache(hProc, p, 5);
            g_VitalStatsHooked = true;
        }
        break;
    }
}

static void InstallSlotLabelHooks() {
    HANDLE hProc = GetCurrentProcess();
    for (uintptr_t addr = ADDR_MENU_CODE_START; addr + 5 <= ADDR_MENU_CODE_END; ++addr) {
        uint8_t* p = reinterpret_cast<uint8_t*>(addr);
        if (p[0] != 0xE8)
            continue;

        int32_t rel = *reinterpret_cast<int32_t*>(p + 1);
        uintptr_t target = addr + 5 + static_cast<uintptr_t>(static_cast<intptr_t>(rel));
        if (target != ADDR_GET_NAME_OF_SAVED_GAME)
            continue;

        DWORD oldProt = 0;
        if (VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &oldProt)) {
            if (!oGetNameSavedGame) {
                oGetNameSavedGame = reinterpret_cast<GetNameFn>(target);
            }
            int32_t newRel = static_cast<int32_t>(reinterpret_cast<uintptr_t>(&HookGetNameOfSavedGame) - (addr + 5));
            *reinterpret_cast<int32_t*>(p + 1) = newRel;
            VirtualProtect(p, 5, oldProt, &oldProt);
            FlushInstructionCache(hProc, p, 5);
        }
        addr += 4;
    }
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID lpReserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        if (!IsGtaSa10Us())
            return TRUE;
        LoadConfig(hModule);
        InstallHook();
        InstallManualSaveHook();
        InstallSlotLabelHooks();
        InstallVitalStatsHook();
        InstallHudHook();
    } else if (reason == DLL_PROCESS_DETACH && lpReserved == nullptr) {
        GInput_Release();
    }
    return TRUE;
}
