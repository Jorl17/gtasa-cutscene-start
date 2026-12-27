/* AppRecipes.CutsceneStart.asi 1.0.0: cutscenes start at their beginning, in GTA San Andreas 1.0 US.
 *
 * The game starts the clock and the sound of a cutscene, and then draws it for the first time. With our mods, that first picture
 * can take several seconds. The clock counts that time, and the sound continues, so the beginning is never shown.
 *
 * We hold the clock at 0 and start the sound only when the game draws at its usual speed. The camera and the people in a
 * cutscene follow the same clock, so everything stays in step.
 *
 * AppRecipes.CutsceneStart.log, next to the .asi, contains how long each cutscene waited. */

#include <windows.h>
#include "plugin_log.h"
#include <stdint.h>
#include <string.h>

#define CUTSCENE_UPDATE_CALL 0x53BF28u /* in CGame::Process */
#define PLAY_SOUND_CALL 0x5B1799u      /* in CCutsceneMgr::Update, after the clock is set to 0 */
#define TIMER_UPDATE ((Function)0x561B10u) /* CTimer::Update */
#define IS_RUNNING (*(const uint8_t *)0xB5F851u)
#define NAME ((const char *)0xBC3F0Cu)
#define USUAL_FRAME 0.1   /* seconds. A longer one is a pause */
#define USUAL_FRAMES 2    /* so many in a row, before we start */
#define LONGEST_WAIT 15.0 /* seconds */

typedef void(__cdecl *Function)(void);
typedef void(__fastcall *StartSound)(void *audio_engine);

static Function g_update;
static StartSound g_play_sound;
static struct { void *audio_engine; int64_t since, last; int usual; double longest; } g_wait; /* since is 0 when no cutscene waits */
static char g_log[MAX_PATH];

static void log_line(const char *format, ...) {
    va_list args;
    va_start(args, format);
    plugin_log_v(g_log, format, args);
    va_end(args);
}

#ifndef CUTSCENE_TEST
static int64_t now(void) { LARGE_INTEGER t; QueryPerformanceCounter(&t); return t.QuadPart; }
static double seconds(int64_t ticks) { LARGE_INTEGER f; QueryPerformanceFrequency(&f); return (double)ticks / (double)f.QuadPart; }
#endif

/* The game calls this instead of starting the sound. */
static void __fastcall play_sound_hook(void *audio_engine) {
    g_wait.audio_engine = audio_engine;
    g_wait.since = g_wait.last = now();
    g_wait.usual = 0;
    g_wait.longest = 0;
}

static void update_hook(void) {
    if (g_wait.since) {
        int64_t time = now();
        double frame = seconds(time - g_wait.last), waited = seconds(time - g_wait.since);
        g_wait.last = time;
        g_wait.usual = frame < USUAL_FRAME ? g_wait.usual + 1 : 0;
        if (frame > g_wait.longest) g_wait.longest = frame;
        if (!IS_RUNNING) { /* the player skipped it */
            g_wait.since = 0;
        } else {
            /* The clock counts the time between the last two calls, so after two of them nothing is left of this frame. The
             * game does the same after it has loaded a cutscene. */
            TIMER_UPDATE();
            TIMER_UPDATE();
            if (g_wait.usual >= USUAL_FRAMES || waited > LONGEST_WAIT) {
                log_line("%.8s waited %.2f s. Its longest frame took %.2f s.", NAME, waited, g_wait.longest);
                g_wait.since = 0;
                g_play_sound(g_wait.audio_engine);
            }
        }
    }
    g_update();
}

/* Replace the target of the call instruction at `at`. Return the old target, or NULL if there is no call there. */
static void *replace_call(uintptr_t at, void *target) {
    uint8_t *code = (uint8_t *)at;
    DWORD protection;
    if (code[0] != 0xE8 || !VirtualProtect(code, 5, PAGE_EXECUTE_READWRITE, &protection)) return NULL;
    int32_t *offset = (int32_t *)(code + 1);
    void *old_target = code + 5 + *offset;
    *offset = (int32_t)((uint8_t *)target - (code + 5));
    VirtualProtect(code, 5, protection, &protection);
    FlushInstructionCache(GetCurrentProcess(), code, 5);
    return old_target;
}

static int install(void) {
    if (*(const uint8_t *)CUTSCENE_UPDATE_CALL != 0xE8 || *(const uint8_t *)PLAY_SOUND_CALL != 0xE8) {
        log_line("The game code is not what we expect: off.");
        return 0;
    }
    g_update = (Function)replace_call(CUTSCENE_UPDATE_CALL, (void *)update_hook);
    g_play_sound = (StartSound)replace_call(PLAY_SOUND_CALL, (void *)play_sound_hook);
    log_line("1.0.0 on.");
    return g_update && g_play_sound;
}

#ifndef CUTSCENE_TEST
BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(self);
        DWORD n = GetModuleFileNameA(self, g_log, MAX_PATH);
        char *dot = strrchr(g_log, '.');
        if (!n || n >= MAX_PATH || !dot) return TRUE;
        strcpy(dot, ".log");
        install();
    }
    return TRUE;
}
#endif
