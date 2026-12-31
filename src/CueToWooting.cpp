// Standalone Corsair CUESDK v3.0 proxy -> Wooting RGB SDK (statically linked)
// Built for Mortal Kombat 11 (works with both MK11.exe and MK11_DX12.exe).
// Drop-in single-DLL replacement for Binaries\Retail\CUESDK.x64_2015.dll.

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <atomic>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "wooting-rgb-sdk.h"

namespace {

// -----------------------------------------------------------------------------
// Official Corsair CUESDK v3.0 ABI structures & constants
// -----------------------------------------------------------------------------
constexpr int CDT_Keyboard = 2;

constexpr int CPL_US = 1;
constexpr int CPL_UK = 2;
constexpr int CPL_JP = 4;

constexpr int CLL_US_Int = 1;
constexpr int CLL_UK = 4;
constexpr int CLL_JP = 15;

constexpr int CDC_Lighting = 0x0001;
constexpr int CE_Success = 0;

constexpr int CLK_Space = 65;
constexpr int CLKLP_Zone1 = 170;
constexpr int CLKLP_Zone10 = 179;
constexpr int CLKLP_Zone19 = 188;

struct CorsairProtocolDetails {
    const char* sdkVersion;
    const char* serverVersion;
    int sdkProtocolVersion;
    int serverProtocolVersion;
    bool breakingChanges;
};

struct CorsairChannelsInfo {
    int channelsCount;
    void* channels;
};

struct CorsairDeviceInfo {
    int type;
    const char* model;
    int physicalLayout;
    int logicalLayout;
    int capsMask;
    int ledsCount;
    CorsairChannelsInfo channels;
    char deviceId[128];
};

struct CorsairLedPosition {
    int ledId;
    double top;
    double left;
    double height;
    double width;
};

struct CorsairLedPositions {
    int numberOfLed;
    CorsairLedPosition* pLedPosition;
};

struct CorsairLedColor {
    int ledId;
    int r;
    int g;
    int b;
};

// -----------------------------------------------------------------------------
// Official CorsairLedIdEnum.h -> Wooting 6x21 Matrix mapping
// Every ID verified against CorsairOfficial/cue-sdk v3.0.464 CorsairLedIdEnum.h.
// -----------------------------------------------------------------------------
struct KeyDef {
    int ledId;
    uint8_t row;
    uint8_t col;
    double leftMm;
    double widthMm;
};

// Physical pitch ~19mm; top = row * 19.0, height = 18.0
constexpr KeyDef kKeyboardKeys[] = {
    // Row 0: Esc, F1-F12, Nav top, Wooting Two top-right media/mode keys
    {  1, 0,  0,   0.0, 18.0}, // CLK_Escape
    {  2, 0,  2,  38.0, 18.0}, // CLK_F1
    {  3, 0,  3,  57.0, 18.0}, // CLK_F2
    {  4, 0,  4,  76.0, 18.0}, // CLK_F3
    {  5, 0,  5,  95.0, 18.0}, // CLK_F4
    {  6, 0,  6, 123.5, 18.0}, // CLK_F5
    {  7, 0,  7, 142.5, 18.0}, // CLK_F6
    {  8, 0,  8, 161.5, 18.0}, // CLK_F7
    {  9, 0,  9, 180.5, 18.0}, // CLK_F8
    { 10, 0, 10, 209.0, 18.0}, // CLK_F9
    { 11, 0, 11, 228.0, 18.0}, // CLK_F10
    { 12, 0, 12, 247.0, 18.0}, // CLK_F11
    { 73, 0, 13, 266.0, 18.0}, // CLK_F12
    { 74, 0, 14, 294.5, 18.0}, // CLK_PrintScreen
    { 76, 0, 15, 313.5, 18.0}, // CLK_PauseBreak (Wooting matrix col 15)
    { 75, 0, 16, 332.5, 18.0}, // CLK_ScrollLock (Wooting matrix col 16)
    { 99, 0, 17, 361.0, 18.0}, // CLK_Stop (Wooting Two Digital/Analog)
    {100, 0, 18, 380.0, 18.0}, // CLK_ScanPreviousTrack (Wooting Two A1)
    {101, 0, 19, 399.0, 18.0}, // CLK_PlayPause (Wooting Two A2)
    {102, 0, 20, 418.0, 18.0}, // CLK_ScanNextTrack (Wooting Two A3)

    // Row 1: Number row, Nav, Numpad top
    { 13, 1,  0,   0.0, 18.0}, // CLK_GraveAccentAndTilde
    { 14, 1,  1,  19.0, 18.0}, // CLK_1
    { 15, 1,  2,  38.0, 18.0}, // CLK_2
    { 16, 1,  3,  57.0, 18.0}, // CLK_3
    { 17, 1,  4,  76.0, 18.0}, // CLK_4
    { 18, 1,  5,  95.0, 18.0}, // CLK_5
    { 19, 1,  6, 114.0, 18.0}, // CLK_6
    { 20, 1,  7, 133.0, 18.0}, // CLK_7
    { 21, 1,  8, 152.0, 18.0}, // CLK_8
    { 22, 1,  9, 171.0, 18.0}, // CLK_9
    { 23, 1, 10, 190.0, 18.0}, // CLK_0
    { 24, 1, 11, 209.0, 18.0}, // CLK_MinusAndUnderscore
    { 85, 1, 12, 228.0, 18.0}, // CLK_EqualsAndPlus
    { 87, 1, 13, 247.0, 37.0}, // CLK_Backspace
    { 77, 1, 14, 294.5, 18.0}, // CLK_Insert
    { 78, 1, 15, 313.5, 18.0}, // CLK_Home
    { 79, 1, 16, 332.5, 18.0}, // CLK_PageUp
    {103, 1, 17, 361.0, 18.0}, // CLK_NumLock
    {104, 1, 18, 380.0, 18.0}, // CLK_KeypadSlash
    {105, 1, 19, 399.0, 18.0}, // CLK_KeypadAsterisk
    {106, 1, 20, 418.0, 18.0}, // CLK_KeypadMinus

    // Row 2: QWERTY row
    { 25, 2,  0,   0.0, 27.5}, // CLK_Tab
    { 26, 2,  1,  28.5, 18.0}, // CLK_Q
    { 27, 2,  2,  47.5, 18.0}, // CLK_W
    { 28, 2,  3,  66.5, 18.0}, // CLK_E
    { 29, 2,  4,  85.5, 18.0}, // CLK_R
    { 30, 2,  5, 104.5, 18.0}, // CLK_T
    { 31, 2,  6, 123.5, 18.0}, // CLK_Y
    { 32, 2,  7, 142.5, 18.0}, // CLK_U
    { 33, 2,  8, 161.5, 18.0}, // CLK_I
    { 34, 2,  9, 180.5, 18.0}, // CLK_O
    { 35, 2, 10, 199.5, 18.0}, // CLK_P
    { 36, 2, 11, 218.5, 18.0}, // CLK_BracketLeft
    { 80, 2, 12, 237.5, 18.0}, // CLK_BracketRight
    { 81, 2, 13, 256.5, 27.5}, // CLK_Backslash
    { 88, 2, 14, 294.5, 18.0}, // CLK_Delete
    { 89, 2, 15, 313.5, 18.0}, // CLK_End
    { 90, 2, 16, 332.5, 18.0}, // CLK_PageDown
    {109, 2, 17, 361.0, 18.0}, // CLK_Keypad7
    {110, 2, 18, 380.0, 18.0}, // CLK_Keypad8
    {111, 2, 19, 399.0, 18.0}, // CLK_Keypad9
    {107, 2, 20, 418.0, 18.0}, // CLK_KeypadPlus

    // Row 3: Home row
    { 37, 3,  0,   0.0, 32.0}, // CLK_CapsLock
    { 38, 3,  1,  33.0, 18.0}, // CLK_A
    { 39, 3,  2,  52.0, 18.0}, // CLK_S
    { 40, 3,  3,  71.0, 18.0}, // CLK_D
    { 41, 3,  4,  90.0, 18.0}, // CLK_F
    { 42, 3,  5, 109.0, 18.0}, // CLK_G
    { 43, 3,  6, 128.0, 18.0}, // CLK_H
    { 44, 3,  7, 147.0, 18.0}, // CLK_J
    { 45, 3,  8, 166.0, 18.0}, // CLK_K
    { 46, 3,  9, 185.0, 18.0}, // CLK_L
    { 47, 3, 10, 204.0, 18.0}, // CLK_SemicolonAndColon
    { 48, 3, 11, 223.0, 18.0}, // CLK_ApostropheAndDoubleQuote
    { 82, 3, 12, 242.0, 18.0}, // CLK_NonUsTilde (ISO #)
    { 83, 3, 13, 242.0, 42.0}, // CLK_Enter
    {113, 3, 17, 361.0, 18.0}, // CLK_Keypad4
    {114, 3, 18, 380.0, 18.0}, // CLK_Keypad5
    {115, 3, 19, 399.0, 18.0}, // CLK_Keypad6

    // Row 4: Shift row
    { 49, 4,  0,   0.0, 42.0}, // CLK_LeftShift
    { 50, 4,  1,  24.0, 18.0}, // CLK_NonUsBackslash (ISO \)
    { 51, 4,  2,  43.0, 18.0}, // CLK_Z
    { 52, 4,  3,  62.0, 18.0}, // CLK_X
    { 53, 4,  4,  81.0, 18.0}, // CLK_C
    { 54, 4,  5, 100.0, 18.0}, // CLK_V
    { 55, 4,  6, 119.0, 18.0}, // CLK_B
    { 56, 4,  7, 138.0, 18.0}, // CLK_N
    { 57, 4,  8, 157.0, 18.0}, // CLK_M
    { 58, 4,  9, 176.0, 18.0}, // CLK_CommaAndLessThan
    { 59, 4, 10, 195.0, 18.0}, // CLK_PeriodAndBiggerThan
    { 60, 4, 11, 214.0, 18.0}, // CLK_SlashAndQuestionMark
    { 91, 4, 13, 233.0, 51.0}, // CLK_RightShift
    { 93, 4, 15, 313.5, 18.0}, // CLK_UpArrow
    {116, 4, 17, 361.0, 18.0}, // CLK_Keypad1
    {117, 4, 18, 380.0, 18.0}, // CLK_Keypad2
    {118, 4, 19, 399.0, 18.0}, // CLK_Keypad3
    {108, 4, 20, 418.0, 18.0}, // CLK_KeypadEnter

    // Row 5: Bottom row
    { 61, 5,  0,   0.0, 23.0}, // CLK_LeftCtrl
    { 62, 5,  1,  24.0, 23.0}, // CLK_LeftGui
    { 63, 5,  2,  48.0, 23.0}, // CLK_LeftAlt
    { 65, 5,  6,  72.0,118.0}, // CLK_Space
    { 68, 5, 10, 191.0, 23.0}, // CLK_RightAlt
    { 69, 5, 11, 215.0, 23.0}, // CLK_RightGui
    { 70, 5, 12, 239.0, 23.0}, // CLK_Application / Fn
    { 92, 5, 13, 263.0, 21.0}, // CLK_RightCtrl
    { 94, 5, 14, 294.5, 18.0}, // CLK_LeftArrow
    { 95, 5, 15, 313.5, 18.0}, // CLK_DownArrow
    { 96, 5, 16, 332.5, 18.0}, // CLK_RightArrow
    {119, 5, 18, 361.0, 37.0}, // CLK_Keypad0
    {120, 5, 19, 399.0, 18.0}, // CLK_KeypadPeriodAndDelete
};

constexpr int kMaxCorsairLedId = 256;
constexpr int kMaxExposedLeds = 160;
constexpr DWORD kLightbarMinIntervalMs = 33; // ~30 Hz max lightbar preview rate

// Fast O(1) lookup table from CorsairLedId -> Wooting (row, col)
struct LedMapping {
    uint8_t row;
    uint8_t col;
    bool valid;
};

struct Config {
    bool enableLightbar = true;
    bool mirrorSpacebar = true;
    bool ignoreBlackFrames = false;
    bool debugLog = false;
};

// -----------------------------------------------------------------------------
// Global State
// -----------------------------------------------------------------------------
HMODULE g_hSelf = nullptr;
Config g_Cfg;
LedMapping g_LedToMatrix[kMaxCorsairLedId] = {};

CorsairLedPosition g_LedPositions[kMaxExposedLeds] = {};
CorsairLedPositions g_LedPositionsWrap = { 0, g_LedPositions };
CorsairDeviceInfo g_DeviceInfo = {};

// Staging buffer written by MK11 on its calling thread
CRITICAL_SECTION g_FrameCs;
bool g_CsInitialized = false;
uint8_t g_StagingKeys[WOOTING_RGB_ROWS][WOOTING_RGB_COLS][3] = {};
uint8_t g_StagingBar[WOOTING_LIGHTBAR_LEDS][3] = {};
bool g_BarDirectTouched = false;
bool g_FrameDirty = false;
bool g_ResetRequested = false;

// Worker thread state (owns all USB HID communication after startup)
HANDLE g_WorkerThread = nullptr;
HANDLE g_WakeEvent = nullptr;
HANDLE g_ResetDoneEvent = nullptr;
std::atomic<bool> g_StopWorker{ false };
std::atomic<bool> g_ControlReleased{ false };
std::atomic<bool> g_Connected{ false };
std::atomic<bool> g_HasLightbar{ false };
std::atomic<bool> g_Initialized{ false };
std::atomic<bool> g_AtExitRegistered{ false };
uint8_t g_MaxRows = WOOTING_RGB_ROWS;
uint8_t g_MaxCols = WOOTING_RGB_COLS;

// -----------------------------------------------------------------------------
// Optional Debug Logging & Optional INI Config
// -----------------------------------------------------------------------------
void GetDllDirectory(char* out, size_t cap) {
    out[0] = '\0';
    if (!g_hSelf) return;
    if (GetModuleFileNameA(g_hSelf, out, static_cast<DWORD>(cap))) {
        char* slash = strrchr(out, '\\');
        if (slash) *(slash + 1) = '\0';
    }
}

void LogMsg(const char* fmt, ...) {
    if (!g_Cfg.debugLog) return;
    char path[MAX_PATH] = {};
    GetDllDirectory(path, sizeof(path));
    strcat_s(path, "wooting_mk11.log");

    FILE* f = nullptr;
    if (fopen_s(&f, path, "a") == 0 && f) {
        SYSTEMTIME st;
        GetLocalTime(&st);
        fprintf(f, "[%02u:%02u:%02u.%03u] ", st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
        va_list ap;
        va_start(ap, fmt);
        vfprintf(f, fmt, ap);
        va_end(ap);
        fprintf(f, "\n");
        fclose(f);
    }
}

void LoadOptionalConfig() {
    char ini[MAX_PATH] = {};
    GetDllDirectory(ini, sizeof(ini));
    strcat_s(ini, "wooting_mk11.ini");

    if (GetFileAttributesA(ini) != INVALID_FILE_ATTRIBUTES) {
        g_Cfg.enableLightbar    = GetPrivateProfileIntA("Settings", "Lightbar", 1, ini) != 0;
        g_Cfg.mirrorSpacebar    = GetPrivateProfileIntA("Settings", "MirrorSpacebar", 1, ini) != 0;
        g_Cfg.ignoreBlackFrames = GetPrivateProfileIntA("Settings", "IgnoreBlackFrames", 0, ini) != 0;
        g_Cfg.debugLog          = GetPrivateProfileIntA("Settings", "DebugLog", 0, ini) != 0;
    }

    // Also allow enabling debug log via environment variable without creating any file
    char envBuf[16] = {};
    if (GetEnvironmentVariableA("WOOTING_MK11_LOG", envBuf, sizeof(envBuf)) > 0 && envBuf[0] == '1') {
        g_Cfg.debugLog = true;
    }
}

uint8_t ClampColor(int v) {
    if (v <= 0) return 0;
    if (v >= 255) return 255;
    return static_cast<uint8_t>(v);
}

// -----------------------------------------------------------------------------
// Build Lookup Table & Exposed Corsair LED Geometry for Detected Wooting Board
// -----------------------------------------------------------------------------
void BuildDeviceProfile(const WOOTING_USB_META* meta) {
    memset(g_LedToMatrix, 0, sizeof(g_LedToMatrix));

    g_MaxRows = (meta && meta->max_rows > 0 && meta->max_rows <= WOOTING_RGB_ROWS)
                    ? meta->max_rows
                    : WOOTING_RGB_ROWS;
    g_MaxCols = (meta && meta->max_columns > 0 && meta->max_columns <= WOOTING_RGB_COLS)
                    ? meta->max_columns
                    : WOOTING_RGB_COLS;

    const bool hasLightbar =
        g_Cfg.enableLightbar && meta &&
        meta->device_type == DEVICE_KEYBOARD_80 &&
        meta->uses_multi_report;
    g_HasLightbar.store(hasLightbar, std::memory_order_release);

    int count = 0;

    // 1. Register all physical keys that fit on the connected Wooting keyboard
    for (const auto& k : kKeyboardKeys) {
        if (k.row < g_MaxRows && k.col < g_MaxCols && count < kMaxExposedLeds) {
            if (k.ledId > 0 && k.ledId < kMaxCorsairLedId) {
                g_LedToMatrix[k.ledId] = { k.row, k.col, true };
            }
            g_LedPositions[count++] = {
                k.ledId,
                static_cast<double>(k.row) * 19.0,
                k.leftMm,
                18.0,
                k.widthMm
            };
        }
    }

    // 2. Also alias CLK_Fn (147) to row 5 col 12 (Wooting Fn key) in case MK11 sends it
    if (5 < g_MaxRows && 12 < g_MaxCols) {
        g_LedToMatrix[147] = { 5, 12, true };
    }

    // Note: Do NOT expose CLKLP_Zone1..10 (170..179) to MK11 — MK11 zeroes out any
    // CorsairLedId outside its keyboard table, which would overwrite the 80HE lightbar
    // with black. Instead, the HID worker samples MK11's live top-row key colors onto
    // the 10-LED 80HE lightbar automatically.

    g_LedPositionsWrap.numberOfLed = count;
    g_LedPositionsWrap.pLedPosition = g_LedPositions;

    // Populate CorsairDeviceInfo
    memset(&g_DeviceInfo, 0, sizeof(g_DeviceInfo));
    g_DeviceInfo.type = CDT_Keyboard;
    g_DeviceInfo.model = "K95 RGB PLATINUM";
    g_DeviceInfo.capsMask = CDC_Lighting;
    g_DeviceInfo.ledsCount = count;

    WOOTING_DEVICE_LAYOUT layout = meta ? meta->layout : LAYOUT_ANSI;
    if (layout == LAYOUT_ISO || layout == LAYOUT_ISO_SPLIT) {
        g_DeviceInfo.physicalLayout = CPL_UK;
        g_DeviceInfo.logicalLayout = CLL_UK;
    } else if (layout == LAYOUT_JIS) {
        g_DeviceInfo.physicalLayout = CPL_JP;
        g_DeviceInfo.logicalLayout = CLL_JP;
    } else {
        g_DeviceInfo.physicalLayout = CPL_US;
        g_DeviceInfo.logicalLayout = CLL_US_Int;
    }

    const char* modelName = (meta && meta->model) ? meta->model : "Wooting Keyboard";
    strncpy_s(g_DeviceInfo.deviceId, sizeof(g_DeviceInfo.deviceId), modelName, _TRUNCATE);

    LogMsg("Device profile built: model='%s', rows=%u, cols=%u, multiReport=%d, lightbar=%d, exposedLeds=%d",
           modelName, g_MaxRows, g_MaxCols,
           meta ? static_cast<int>(meta->uses_multi_report) : 0,
           static_cast<int>(hasLightbar), count);
}

// -----------------------------------------------------------------------------
// Background USB HID Worker Thread
// Keeps all USB transfers off MK11's game/render thread.
// -----------------------------------------------------------------------------
void SampleLightbarFromMatrix(const uint8_t keys[WOOTING_RGB_ROWS][WOOTING_RGB_COLS][3],
                              uint8_t outBar[WOOTING_LIGHTBAR_LEDS][3]) {
    // Sample smoothly left-to-right across the top rows (col 0 .. g_MaxCols - 1)
    const int maxColIdx = (g_MaxCols > 1) ? (g_MaxCols - 1) : 0;
    for (int i = 0; i < WOOTING_LIGHTBAR_LEDS; ++i) {
        int col = (maxColIdx > 0)
                      ? ((i * maxColIdx + (WOOTING_LIGHTBAR_LEDS - 1) / 2) / (WOOTING_LIGHTBAR_LEDS - 1))
                      : 0;
        // Prefer row 0; fall back to row 1 then row 2 if dark (e.g. gap at col 1 or unlit F-row)
        const uint8_t* src = keys[0][col];
        if (src[0] == 0 && src[1] == 0 && src[2] == 0 && g_MaxRows > 1) {
            src = keys[1][col];
        }
        if (src[0] == 0 && src[1] == 0 && src[2] == 0 && g_MaxRows > 2) {
            src = keys[2][col];
        }
        outBar[i][0] = src[0];
        outBar[i][1] = src[1];
        outBar[i][2] = src[2];
    }
}

DWORD WINAPI HidWorkerProc(LPVOID) {
    uint8_t localKeys[WOOTING_RGB_ROWS][WOOTING_RGB_COLS][3] = {};
    uint8_t localBar[WOOTING_LIGHTBAR_LEDS][3] = {};
    uint8_t lastSentBar[WOOTING_LIGHTBAR_LEDS][3] = {};
    bool barSentOnce = false;
    ULONGLONG lastBarTick = 0;

    while (!g_StopWorker.load(std::memory_order_acquire)) {
        WaitForSingleObject(g_WakeEvent, 100);
        if (g_StopWorker.load(std::memory_order_acquire)) break;

        bool doReset = false;
        bool doFrame = false;
        bool barDirect = false;

        EnterCriticalSection(&g_FrameCs);
        if (g_ResetRequested) {
            doReset = true;
            g_ResetRequested = false;
            g_FrameDirty = false;
        } else if (g_FrameDirty) {
            memcpy(localKeys, g_StagingKeys, sizeof(localKeys));
            memcpy(localBar, g_StagingBar, sizeof(localBar));
            barDirect = g_BarDirectTouched;
            g_FrameDirty = false;
            doFrame = true;
        }
        LeaveCriticalSection(&g_FrameCs);

        if (doReset) {
            if (g_Connected.load(std::memory_order_acquire)) {
                wooting_rgb_reset_rgb();
                barSentOnce = false;
                LogMsg("Restored Wooting onboard RGB profile.");
            }
            if (g_ResetDoneEvent) SetEvent(g_ResetDoneEvent);
            continue;
        }

        if (!doFrame) continue;

        if (!g_Connected.load(std::memory_order_acquire)) {
            if (wooting_rgb_kbd_connected()) {
                g_Connected.store(true, std::memory_order_release);
            } else {
                continue;
            }
        }

        // Push full 6x21 key matrix in a single SDK update
        wooting_rgb_array_set_full(&localKeys[0][0][0]);
        if (!wooting_rgb_array_update_keyboard()) {
            g_Connected.store(false, std::memory_order_release);
            barSentOnce = false;
            LogMsg("Keyboard update failed (disconnected?).");
            continue;
        }

        // Update 80HE 10-LED lightbar if supported & enabled (rate-limited + diff-checked)
        if (g_HasLightbar.load(std::memory_order_acquire)) {
            if (!barDirect) {
                SampleLightbarFromMatrix(localKeys, localBar);
            }
            const ULONGLONG now = GetTickCount64();
            const bool changed = !barSentOnce || memcmp(localBar, lastSentBar, sizeof(localBar)) != 0;
            if (changed && (now - lastBarTick >= kLightbarMinIntervalMs || !barSentOnce)) {
                if (wooting_rgb_direct_set_lightbar_colors(&localBar[0][0])) {
                    if (!barSentOnce) {
                        LogMsg("80HE lightbar preview active (10 LEDs).");
                    }
                    memcpy(lastSentBar, localBar, sizeof(localBar));
                    barSentOnce = true;
                    lastBarTick = now;
                } else if (!barSentOnce) {
                    LogMsg("80HE lightbar preview returned false; disabling lightbar updates.");
                    g_HasLightbar.store(false, std::memory_order_release);
                }
            }
        }
    }

    // Safe shutdown: restore both keys & lightbar and close HID handles cleanly
    if (g_Connected.load(std::memory_order_acquire)) {
        wooting_rgb_close();
        g_Connected.store(false, std::memory_order_release);
        LogMsg("HID worker closed Wooting device cleanly.");
    }
    return 0;
}

void ShutdownBridge() {
    if (!g_Initialized.exchange(false, std::memory_order_acq_rel)) return;

    g_StopWorker.store(true, std::memory_order_release);
    if (g_WakeEvent) SetEvent(g_WakeEvent);

    if (g_WorkerThread) {
        WaitForSingleObject(g_WorkerThread, 1500);
        CloseHandle(g_WorkerThread);
        g_WorkerThread = nullptr;
    }
    if (g_WakeEvent) {
        CloseHandle(g_WakeEvent);
        g_WakeEvent = nullptr;
    }
    if (g_ResetDoneEvent) {
        CloseHandle(g_ResetDoneEvent);
        g_ResetDoneEvent = nullptr;
    }
}

void EnsureInitialized() {
    if (g_Initialized.load(std::memory_order_acquire)) return;

    EnterCriticalSection(&g_FrameCs);
    if (!g_Initialized.load(std::memory_order_relaxed)) {
        LoadOptionalConfig();
        LogMsg("Initializing Wooting MK11 RGB Bridge (standalone CUESDK proxy)...");

        bool connected = wooting_rgb_kbd_connected();
        g_Connected.store(connected, std::memory_order_release);

        if (connected) {
            const WOOTING_USB_META* meta = wooting_rgb_device_info();
            BuildDeviceProfile(meta);
        } else {
            LogMsg("No Wooting keyboard detected.");
            BuildDeviceProfile(nullptr);
        }

        g_StopWorker.store(false, std::memory_order_release);
        g_ControlReleased.store(false, std::memory_order_release);
        g_WakeEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        g_ResetDoneEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (g_WakeEvent) {
            g_WorkerThread = CreateThread(nullptr, 0, HidWorkerProc, nullptr, 0, nullptr);
        }

        g_Initialized.store(true, std::memory_order_release);

        if (!g_AtExitRegistered.exchange(true, std::memory_order_acq_rel)) {
            std::atexit(ShutdownBridge);
        }
    }
    LeaveCriticalSection(&g_FrameCs);
}

} // namespace

// -----------------------------------------------------------------------------
// DLL Entry Point
// -----------------------------------------------------------------------------
BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID reserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_hSelf = hModule;
        DisableThreadLibraryCalls(hModule);
        InitializeCriticalSection(&g_FrameCs);
        g_CsInitialized = true;
    } else if (reason == DLL_PROCESS_DETACH) {
        // Only perform thread join & HID cleanup on explicit FreeLibrary (reserved == nullptr).
        // On process exit (reserved != nullptr), std::atexit(ShutdownBridge) already ran safely.
        if (reserved == nullptr) {
            ShutdownBridge();
            if (g_CsInitialized) {
                DeleteCriticalSection(&g_FrameCs);
                g_CsInitialized = false;
            }
        }
    }
    return TRUE;
}

// -----------------------------------------------------------------------------
// Corsair CUESDK v3.0 Exports
// -----------------------------------------------------------------------------
extern "C" {

CorsairProtocolDetails CorsairPerformProtocolHandshake() {
    EnsureInitialized();
    LogMsg("CorsairPerformProtocolHandshake()");
    return { "3.0.217", "3.0.217", 4, 4, false };
}

int CorsairGetDeviceCount() {
    EnsureInitialized();
    return g_Connected.load(std::memory_order_acquire) ? 1 : 0;
}

CorsairDeviceInfo* CorsairGetDeviceInfo(int deviceIndex) {
    EnsureInitialized();
    if (deviceIndex != 0 || !g_Connected.load(std::memory_order_acquire)) {
        return nullptr;
    }
    return &g_DeviceInfo;
}

CorsairLedPositions* CorsairGetLedPositions() {
    EnsureInitialized();
    return &g_LedPositionsWrap;
}

CorsairLedPositions* CorsairGetLedPositionsByDeviceIndex(int deviceIndex) {
    EnsureInitialized();
    if (deviceIndex != 0 || !g_Connected.load(std::memory_order_acquire)) {
        return nullptr;
    }
    return &g_LedPositionsWrap;
}

bool CorsairSetLedsColorsBufferByDeviceIndex(int deviceIndex, int size, CorsairLedColor* ledsColors) {
    EnsureInitialized();
    if (deviceIndex != 0 || !ledsColors || size <= 0) return false;
    if (!g_Connected.load(std::memory_order_acquire)) return false;
    if (g_ControlReleased.load(std::memory_order_acquire)) return true;

    if (g_Cfg.ignoreBlackFrames) {
        bool anyLit = false;
        for (int i = 0; i < size; ++i) {
            if (ledsColors[i].r > 0 || ledsColors[i].g > 0 || ledsColors[i].b > 0) {
                anyLit = true;
                break;
            }
        }
        if (!anyLit) return true;
    }

    EnterCriticalSection(&g_FrameCs);

    bool spaceUpdated = false;
    uint8_t spaceRgb[3] = { 0, 0, 0 };
    bool barUpdated = false;

    for (int i = 0; i < size; ++i) {
        const int id = ledsColors[i].ledId;
        const uint8_t r = ClampColor(ledsColors[i].r);
        const uint8_t g = ClampColor(ledsColors[i].g);
        const uint8_t b = ClampColor(ledsColors[i].b);

        if (id >= CLKLP_Zone1 && id <= CLKLP_Zone10) {
            const int barIdx = id - CLKLP_Zone1;
            g_StagingBar[barIdx][0] = r;
            g_StagingBar[barIdx][1] = g;
            g_StagingBar[barIdx][2] = b;
            barUpdated = true;
        } else if (id > CLKLP_Zone10 && id <= CLKLP_Zone19) {
            // Map extra K95 lightbar zones (11..19) gracefully if MK11 sends 19-zone frames
            const int barIdx = ((id - CLKLP_Zone1) * (WOOTING_LIGHTBAR_LEDS - 1)) / 18;
            g_StagingBar[barIdx][0] = r;
            g_StagingBar[barIdx][1] = g;
            g_StagingBar[barIdx][2] = b;
            barUpdated = true;
        } else if (id > 0 && id < kMaxCorsairLedId && g_LedToMatrix[id].valid) {
            const uint8_t row = g_LedToMatrix[id].row;
            const uint8_t col = g_LedToMatrix[id].col;
            g_StagingKeys[row][col][0] = r;
            g_StagingKeys[row][col][1] = g;
            g_StagingKeys[row][col][2] = b;
            if (id == CLK_Space) {
                spaceUpdated = true;
                spaceRgb[0] = r;
                spaceRgb[1] = g;
                spaceRgb[2] = b;
            }
        }
    }

    // Mirror Spacebar (5,6) across split/extra spacebar LED slots (cols 3..9) if enabled
    if (spaceUpdated && g_Cfg.mirrorSpacebar && g_MaxRows > 5 && g_MaxCols > 9) {
        const uint8_t extraSpaceCols[] = { 3, 4, 5, 7, 8, 9 };
        for (uint8_t c : extraSpaceCols) {
            g_StagingKeys[5][c][0] = spaceRgb[0];
            g_StagingKeys[5][c][1] = spaceRgb[1];
            g_StagingKeys[5][c][2] = spaceRgb[2];
        }
    }

    if (barUpdated) {
        g_BarDirectTouched = true;
    }

    // Optional frame snapshot when DebugLog=1 (logs a few frames to inspect exact MK11 LED IDs)
    if (g_Cfg.debugLog) {
        static int s_frameNum = 0;
        ++s_frameNum;
        if (s_frameNum == 1 || s_frameNum == 60 || s_frameNum == 300) {
            char line[512];
            int pos = sprintf_s(line, "Frame #%d (%d leds):", s_frameNum, size);
            for (int i = 0; i < size && pos < 460; ++i) {
                pos += sprintf_s(line + pos, sizeof(line) - pos, " %d:(%d,%d,%d)",
                                 ledsColors[i].ledId, ledsColors[i].r, ledsColors[i].g, ledsColors[i].b);
                if (i >= 18) {
                    pos += sprintf_s(line + pos, sizeof(line) - pos, " ...");
                    break;
                }
            }
            LogMsg("%s", line);
            // Also log key IDs of interest (Esc, Q, W, E, A, S, D, Home, Enter)
            int watch[] = { 1, 26, 27, 28, 38, 39, 40, 78, 83 };
            const char* names[] = { "Esc", "Q", "W", "E", "A", "S", "D", "Home", "Enter" };
            pos = sprintf_s(line, "Frame #%d watch:", s_frameNum);
            for (int w = 0; w < 9; ++w) {
                for (int i = 0; i < size; ++i) {
                    if (ledsColors[i].ledId == watch[w]) {
                        pos += sprintf_s(line + pos, sizeof(line) - pos, " %s=(%d,%d,%d)",
                                         names[w], ledsColors[i].r, ledsColors[i].g, ledsColors[i].b);
                        break;
                    }
                }
            }
            LogMsg("%s", line);
        }
    }

    g_FrameDirty = true;
    LeaveCriticalSection(&g_FrameCs);
    return true;
}

bool CorsairSetLedsColorsFlushBuffer() {
    EnsureInitialized();
    if (!g_Connected.load(std::memory_order_acquire)) return false;
    if (g_WakeEvent) SetEvent(g_WakeEvent);
    return true;
}

bool CorsairSetLedsColorsFlushBufferAsync(void (*callback)(void* context, bool result, int error), void* context) {
    bool ok = CorsairSetLedsColorsFlushBuffer();
    if (callback) callback(context, ok, ok ? CE_Success : 1);
    return ok;
}

bool CorsairSetLedsColors(int size, CorsairLedColor* ledsColors) {
    return CorsairSetLedsColorsBufferByDeviceIndex(0, size, ledsColors) &&
           CorsairSetLedsColorsFlushBuffer();
}

bool CorsairSetLedsColorsAsync(int size, CorsairLedColor* ledsColors,
                               void (*callback)(void* context, bool result, int error), void* context) {
    bool ok = CorsairSetLedsColors(size, ledsColors);
    if (callback) callback(context, ok, ok ? CE_Success : 1);
    return ok;
}

bool CorsairGetLedsColorsByDeviceIndex(int deviceIndex, int size, CorsairLedColor* ledsColors) {
    EnsureInitialized();
    if (deviceIndex != 0 || !ledsColors || size <= 0) return false;

    EnterCriticalSection(&g_FrameCs);
    for (int i = 0; i < size; ++i) {
        const int id = ledsColors[i].ledId;
        if (id >= CLKLP_Zone1 && id <= CLKLP_Zone10) {
            const int barIdx = id - CLKLP_Zone1;
            ledsColors[i].r = g_StagingBar[barIdx][0];
            ledsColors[i].g = g_StagingBar[barIdx][1];
            ledsColors[i].b = g_StagingBar[barIdx][2];
        } else if (id > 0 && id < kMaxCorsairLedId && g_LedToMatrix[id].valid) {
            const uint8_t row = g_LedToMatrix[id].row;
            const uint8_t col = g_LedToMatrix[id].col;
            ledsColors[i].r = g_StagingKeys[row][col][0];
            ledsColors[i].g = g_StagingKeys[row][col][1];
            ledsColors[i].b = g_StagingKeys[row][col][2];
        } else {
            ledsColors[i].r = ledsColors[i].g = ledsColors[i].b = 0;
        }
    }
    LeaveCriticalSection(&g_FrameCs);
    return true;
}

bool CorsairGetLedsColors(int size, CorsairLedColor* ledsColors) {
    return CorsairGetLedsColorsByDeviceIndex(0, size, ledsColors);
}

int CorsairGetLedIdForKeyName(char keyName) {
    // Official CorsairLedIdEnum.h values for A-Z and 0-9
    static const int kAlphaIds[26] = {
        38, 55, 53, 40, 28, 41, 42, 43, 33, 44, 45, 46, 57,
        56, 34, 35, 26, 29, 39, 30, 32, 54, 27, 52, 31, 51
    };
    if (keyName >= 'A' && keyName <= 'Z') return kAlphaIds[keyName - 'A'];
    if (keyName >= 'a' && keyName <= 'z') return kAlphaIds[keyName - 'a'];
    if (keyName >= '1' && keyName <= '9') return 14 + (keyName - '1');
    if (keyName == '0') return 23;
    return 0;
}

bool CorsairRequestControl(int) {
    EnsureInitialized();
    g_ControlReleased.store(false, std::memory_order_release);
    LogMsg("CorsairRequestControl()");
    return g_Connected.load(std::memory_order_acquire);
}

bool CorsairReleaseControl(int) {
    LogMsg("CorsairReleaseControl()");
    g_ControlReleased.store(true, std::memory_order_release);
    if (g_Initialized.load(std::memory_order_acquire) && g_Connected.load(std::memory_order_acquire)) {
        if (g_ResetDoneEvent) ResetEvent(g_ResetDoneEvent);
        EnterCriticalSection(&g_FrameCs);
        g_ResetRequested = true;
        g_FrameDirty = false;
        LeaveCriticalSection(&g_FrameCs);
        if (g_WakeEvent) SetEvent(g_WakeEvent);
        // Wait synchronously for the worker to finish restoring keys & lightbar before MK11 exits
        if (g_ResetDoneEvent) WaitForSingleObject(g_ResetDoneEvent, 500);
    }
    return true;
}

bool CorsairSetLayerPriority(int) { return true; }
int CorsairGetLastError() { return CE_Success; }
bool CorsairGetBoolPropertyValue(int, int, bool*) { return false; }
bool CorsairGetInt32PropertyValue(int, int, int*) { return false; }
bool CorsairRegisterKeypressCallback(void*, void*) { return true; }
bool CorsairSubscribeForEvents(void*, void*) { return true; }
bool CorsairUnsubscribeFromEvents() { return true; }

} // extern "C"
