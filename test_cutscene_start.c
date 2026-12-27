/* Runs the real CCutsceneMgr::Update and CTimer::Update of gta_sa.exe through the first scene of the game, PROLOG1, with a first
 * picture that takes 2.87 s.   test_cutscene_start.exe <gta_sa.exe> */
#include <stdio.h>
#include <stdint.h>
#include <windows.h>
static int64_t g_time; /* in microseconds */
static int64_t now(void) { return g_time; }
static double seconds(int64_t ticks) { return (double)ticks / 1e6; }
#define CUTSCENE_TEST
#include "cutscene_start.c"

#define CLOCK (*(float *)0xBC3F08)
#define STATE (*(uint32_t *)0xBC3FE0)
#define SCENE 22.33
static uint8_t g_space[0x900000]; /* the test is at the address of the game, and this is where its code and data go */
static int g_failed;
static int64_t g_sound;
static void check(int ok, const char *what) { printf("%s  %s\n", ok ? "ok    " : "FAILED", what); g_failed += !ok; }
static uint64_t __cdecl counter(void) { return (uint64_t)g_time; }
static void __fastcall sound(void *engine) { (void)engine; g_sound = g_time; }
static void __cdecl nothing(void) {}
static void __cdecl start_real(void) { /* what 0x5B14D0 does at its end */
    TIMER_UPDATE(); TIMER_UPDATE();
    CLOCK = 0;
    *(uint8_t *)0xB5F851 = 1;
}
static int __cdecl compare(const char *a, const char *b) { return _stricmp(a, b); }
static int __cdecl truncate(void) { int r; __asm__ volatile("fisttpl %0" : "=m"(r) : : "st"); return r; }
static void jump(uint32_t at, void *to) { *(uint8_t *)at = 0xE9; *(int32_t *)(at + 1) = (int32_t)((uint32_t)to - (at + 5)); }
static LONG CALLBACK on_fault(EXCEPTION_POINTERS *e) { printf("FAILED  fault at %08lX\n", e->ContextRecord->Eip); ExitProcess(3); }

/* Return how much of the scene was shown, in seconds. `lost` is the time on the clock in the second picture. */
static double play(double first_picture, double *lost, double *sound_late, int skip) {
    typedef void(__cdecl *Call)(void);
    int32_t offset = *(int32_t *)(CUTSCENE_UPDATE_CALL + 1);
    Call update = (Call)(CUTSCENE_UPDATE_CALL + 5 + (uint32_t)offset);
    int64_t shown = 0, zero = 0;
    int started = 0;
    *(uint32_t *)0xB5F84C = 2; *(uint8_t *)0xB5F851 = 0; STATE = 1; CLOCK = 0; g_sound = 0; *lost = -1;
    for (int frame = 0; frame < 5000; frame++) {
        TIMER_UPDATE();
        update();
        if (*(uint8_t *)0xB5F851) {
            if (!started) { started = 1; shown = g_time; }
            else if (*lost < 0) *lost = CLOCK;
            if (CLOCK == 0 || CLOCK < 0.001f) zero = g_time;
            if (CLOCK >= SCENE) break;
            if (skip && frame == 6) *(uint8_t *)0xB5F851 = 0;
        }
        g_time += started && g_time == shown ? (int64_t)(first_picture * 1e6) : 20000;
    }
    *sound_late = seconds(g_sound - zero);
    return seconds(g_time - shown) - first_picture;
}

int main(int argc, char **argv) {
    static uint8_t header[0x1000];
    DWORD old;
    uint8_t *first = g_space, *last = first + sizeof g_space;
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : NULL;
    setvbuf(stdout, NULL, _IONBF, 0);
    if (!f || (uintptr_t)first > 0x4D0000 || !VirtualProtect(g_space, sizeof g_space, PAGE_EXECUTE_READWRITE, &old)) return 2;
    fread(header, 1, sizeof header, f);
    const IMAGE_NT_HEADERS32 *nt = (void *)(header + ((IMAGE_DOS_HEADER *)header)->e_lfanew);
    const IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        uint8_t *from = (uint8_t *)0x400000 + s[i].VirtualAddress, *to = from + s[i].SizeOfRawData, *start = from < first ? first : from;
        if (to > last) to = last;
        if (start >= to) continue;
        fseek(f, (long)(s[i].PointerToRawData + (uint32_t)(start - from)), SEEK_SET);
        fread(start, 1, (size_t)(to - start), f);
    }
    fclose(f);
    AddVectoredExceptionHandler(1, on_fault);
    strcpy(g_log, "test_cutscene_start.log");
    replace_call(0x5B1725, (void *)nothing); /* a call to 0x4045B0, where this test is */
    jump(0x5B14D0, (void *)start_real); jump(0x5AFAD0, (void *)nothing); jump(0x8229B6, (void *)compare);
    jump(0x506E80, (void *)nothing); jump(0x4E3EB0, (void *)nothing); jump(0x507070, (void *)sound); jump(0x821B40, (void *)truncate);
    *(void **)0xB7CB28 = (void *)counter;
    *(uint32_t *)0xB7CB2C = 1000; /* ticks in a millisecond */
    *(float *)0xB7CB64 = 1;
    *(uint32_t *)0xBC3FF0 = *(uint32_t *)0xBC3FEC = 0;
    strcpy((char *)0xBC3F0C, "PROLOG1");
    g_time = 1000000;
    for (int i = 0; i < 5; i++) { TIMER_UPDATE(); g_time += 20000; }

    double lost, late, shown = play(2.87, &lost, &late, 0);
    printf("        game:   the second picture is at %.2f s, %.2f s of the scene are shown\n", lost, shown);
    check(lost > 2.8 && shown > 19.2 && shown < 20, "without the add-on, the beginning is lost as in the logs (19.8 s)");
    check(install(), "installed");
    shown = play(2.87, &lost, &late, 0);
    printf("        add-on: the second picture is at %.2f s, %.2f s of the scene are shown, sound and picture differ by %.3f s\n", lost, shown, late);
    check(lost < 0.001 && shown > 22.3, "the whole scene is shown");
    check(late > -0.021 && late < 0.021, "the sound starts with the picture");
    shown = play(0.02, &lost, &late, 0);
    printf("        a scene that does not freeze: %.2f s\n", shown);
    check(shown > 22.3 && shown < 22.45, "a scene that does not freeze waits for two pictures only");
    play(2.87, &lost, &late, 1);
    check(!g_wait.since || !g_sound, "a skipped scene");
    printf("%d failed\n", g_failed);
    return g_failed;
}
