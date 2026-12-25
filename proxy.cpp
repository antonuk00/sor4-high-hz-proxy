#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>

#include "bcrypt_stubs.inc"

static HMODULE g_realDll = nullptr;

static bool LoadRealBcryptDll() {
    wchar_t sysDir[MAX_PATH];
    UINT n = GetSystemDirectoryW(sysDir, MAX_PATH);
    if (n == 0 || n >= MAX_PATH - 16) return false;
    wcscat_s(sysDir, L"\\bcrypt.dll");
    g_realDll = LoadLibraryW(sysDir);
    if (!g_realDll) return false;
    for (int i = 0; i < kExportCount; i++) {
        g_origFuncs[i] = GetProcAddress(g_realDll, kExportNames[i]);
    }
    return true;
}

// ============================================================================
// Logging & x64 Patch Helpers
// ============================================================================
static FILE* g_logFile = nullptr;

static void LogMsg(const char* fmt, ...) {
    if (!g_logFile) return;
    va_list args;
    va_start(args, fmt);
    vfprintf(g_logFile, fmt, args);
    fprintf(g_logFile, "\n");
    fflush(g_logFile);
    va_end(args);
}

static void WriteAbsJmp(uint8_t* dst, void* target) {
    dst[0] = 0xFF; dst[1] = 0x25;
    dst[2] = 0x00; dst[3] = 0x00; dst[4] = 0x00; dst[5] = 0x00;
    uint64_t addr = (uint64_t)target;
    memcpy(dst + 6, &addr, 8);
}

static uint8_t* AllocNear(uint8_t* base) {
    const uintptr_t step = 0x10000;
    for (uintptr_t off = 0x02000000; off < 0x70000000; off += step) {
        void* p = VirtualAlloc(base + off, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        if (p) return (uint8_t*)p;
        if ((uintptr_t)base > off + 0x10000000) {
            p = VirtualAlloc(base - off, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
            if (p) return (uint8_t*)p;
        }
    }
    return nullptr;
}

static void* InstallDetour(uint8_t* target, void* detour, size_t stealLen, const uint8_t* expectedPrefix, size_t prefixLen) {
    if (memcmp(target, expectedPrefix, prefixLen) != 0) {
        LogMsg("[ERROR] Prologue mismatch at %p! Got %02X %02X %02X %02X %02X %02X",
            target, target[0], target[1], target[2], target[3], target[4], target[5]);
        return nullptr;
    }

    uint8_t* tramp = (uint8_t*)VirtualAlloc(nullptr, stealLen + 14, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!tramp) return nullptr;

    memcpy(tramp, target, stealLen);
    WriteAbsJmp(tramp + stealLen, target + stealLen);
    FlushInstructionCache(GetCurrentProcess(), tramp, stealLen + 14);

    DWORD oldProt = 0;
    if (!VirtualProtect(target, stealLen, PAGE_EXECUTE_READWRITE, &oldProt)) {
        VirtualFree(tramp, 0, MEM_RELEASE);
        return nullptr;
    }

    WriteAbsJmp(target, detour);
    for (size_t i = 14; i < stealLen; i++) target[i] = 0x90;

    DWORD dummy = 0;
    VirtualProtect(target, stealLen, oldProt, &dummy);
    FlushInstructionCache(GetCurrentProcess(), target, stealLen);
    return tramp;
}

// ============================================================================
// Shared State (100% GC-Safe: zero C++ frames ever sit on CoreRT's call stack)
// ============================================================================
struct PacerShared {
    uint64_t addrDoTick;            // +0x00: base + 0x00578924
    uint64_t addrSpinLoop;          // +0x08: base + 0x005788FA
    uint64_t addrEpilogue;          // +0x10: base + 0x00578A98
    volatile uint64_t simTickCount; // +0x18
    volatile uint64_t skipCount;    // +0x20
    volatile uint8_t  unlockNow;    // +0x28
};

static PacerShared* g_pacer         = nullptr;
static uint8_t*     g_timingStruct  = nullptr; // SOR4.exe + 0x014D6688 (.data)
static int64_t      g_qpcFreq       = 10000000;

static volatile bool     g_enabled           = true;
static volatile bool     g_camInterpOn       = true;
static volatile bool     g_spriteInterpOn    = true;
static volatile bool     g_stopThread        = false;
static volatile int64_t  g_lastCamQpc        = 0;
static volatile uint64_t g_renderFrames      = 0;
static volatile uint64_t g_spriteDraws       = 0;
static volatile uint64_t g_blobShadowDraws   = 0;
static volatile uint64_t g_blobShadowMatched = 0;

static float    g_frameAlpha = 1.0f;
static uint64_t g_frameTick  = 0;
static bool     g_frameReady = false;

static uint64_t g_lastCamTick = 0;
static bool     g_camValid    = false;
static float    g_prevCam[3]  = { 0, 0, 0 };
static float    g_currCam[3]  = { 0, 0, 0 };

// Separate XZ vs Y latches so pass=1 (floor shadow projection) never clears jump height
struct SpriteTrack {
    uintptr_t ptr;
    uint64_t  lastTickXZ;
    uint64_t  lastTickY;
    float     prevX, currX;
    float     prevY, currY;
    float     prevZ, currZ;
};

static const uint32_t kSpriteTableSize = 512;
static const uint32_t kSpriteTableMask = kSpriteTableSize - 1;
static SpriteTrack    g_spriteTable[kSpriteTableSize];
static volatile bool  g_clearSpriteTable = false;

extern "C" {
    void* g_trampBeginCam       = nullptr;
    void* g_trampAnimSpriteDraw = nullptr;
    void* g_trampBlobShadowDraw = nullptr;
}

// ============================================================================
// 1. Camera Interpolation (GameDrawer.begin_cam @ 0x003B71B0)
// ============================================================================
extern "C" void __fastcall OnBeginCam_MutateInPlace(float* camPos) {
    g_renderFrames = g_renderFrames + 1;

    LARGE_INTEGER nowLi;
    QueryPerformanceCounter(&nowLi);
    int64_t now = nowLi.QuadPart;
    g_lastCamQpc = now;

    if (g_clearSpriteTable) {
        memset(g_spriteTable, 0, sizeof(g_spriteTable));
        g_clearSpriteTable = false;
    }

    if (g_pacer) {
        g_pacer->unlockNow = g_enabled ? 1 : 0;
    }

    if (!g_pacer || !g_timingStruct) {
        g_frameAlpha = 1.0f;
        g_frameReady = false;
        return;
    }

    uint64_t tick = g_pacer->simTickCount;
    g_frameTick = tick;

    if (!g_enabled) {
        g_frameAlpha = 1.0f;
        g_frameReady = false;
        g_camValid = false;
        return;
    }

    int64_t stepTicks = *(int64_t*)(g_timingStruct + 0x00);
    int64_t lastQpc   = *(int64_t*)(g_timingStruct + 0x08);
    int64_t accum     = *(int64_t*)(g_timingStruct + 0x10);

    double alpha = 1.0;
    if (stepTicks > 0) {
        int64_t extra = (lastQpc > 0 && now > lastQpc) ? (now - lastQpc) : 0;
        if (extra > stepTicks) extra = stepTicks;
        alpha = (double)(accum + extra) / (double)stepTicks;
        if (alpha < 0.0) alpha = 0.0;
        if (alpha > 1.0) alpha = 1.0;
    }
    g_frameAlpha = (float)alpha;
    g_frameReady = true;

    if (!camPos || !g_camInterpOn) {
        g_camValid = false;
        return;
    }

    if (!g_camValid) {
        g_prevCam[0] = g_currCam[0] = camPos[0];
        g_prevCam[1] = g_currCam[1] = camPos[1];
        g_prevCam[2] = g_currCam[2] = camPos[2];
        g_lastCamTick = tick;
        g_camValid = true;
    } else if (tick != g_lastCamTick) {
        float dx = camPos[0] - g_currCam[0];
        float dy = camPos[1] - g_currCam[1];
        float dz = camPos[2] - g_currCam[2];
        float distSq = dx * dx + dy * dy + dz * dz;

        if (distSq > 25.0f) {
            g_prevCam[0] = g_currCam[0] = camPos[0];
            g_prevCam[1] = g_currCam[1] = camPos[1];
            g_prevCam[2] = g_currCam[2] = camPos[2];
        } else {
            g_prevCam[0] = g_currCam[0];
            g_prevCam[1] = g_currCam[1];
            g_prevCam[2] = g_currCam[2];
            g_currCam[0] = camPos[0];
            g_currCam[1] = camPos[1];
            g_currCam[2] = camPos[2];
        }
        g_lastCamTick = tick;
    }

    float a = g_frameAlpha;
    camPos[0] = g_prevCam[0] + (g_currCam[0] - g_prevCam[0]) * a;
    camPos[1] = g_prevCam[1] + (g_currCam[1] - g_prevCam[1]) * a;
    camPos[2] = g_prevCam[2] + (g_currCam[2] - g_prevCam[2]) * a;
}

extern "C" void Stub_BeginCam();
__asm__(
    ".text\n"
    ".globl Stub_BeginCam\n"
    "Stub_BeginCam:\n"
    "subq $0x88, %rsp\n"
    "movq %rcx, 0x20(%rsp)\n"
    "movq %rdx, 0x28(%rsp)\n"
    "movq %r8,  0x30(%rsp)\n"
    "movq %r9,  0x38(%rsp)\n"
    "movaps %xmm0, 0x40(%rsp)\n"
    "movaps %xmm1, 0x50(%rsp)\n"
    "movaps %xmm2, 0x60(%rsp)\n"
    "movaps %xmm3, 0x70(%rsp)\n"
    "movq %rdx, %rcx\n"
    "call OnBeginCam_MutateInPlace\n"
    "movaps 0x70(%rsp), %xmm3\n"
    "movaps 0x60(%rsp), %xmm2\n"
    "movaps 0x50(%rsp), %xmm1\n"
    "movaps 0x40(%rsp), %xmm0\n"
    "movq 0x38(%rsp), %r9\n"
    "movq 0x30(%rsp), %r8\n"
    "movq 0x28(%rsp), %rdx\n"
    "movq 0x20(%rsp), %rcx\n"
    "addq $0x88, %rsp\n"
    "jmp *g_trampBeginCam(%rip)\n"
);

// ============================================================================
// 2. Character, Enemy, Weapon & Object Interpolation (AnimatedSprite.draw @ 0x00123A30)
// ============================================================================
extern "C" void __fastcall OnAnimSpriteDraw(void* sprite, float* offset, int passType) {
    g_spriteDraws = g_spriteDraws + 1;
    if (!sprite || !offset || !g_enabled || !g_spriteInterpOn || !g_frameReady) {
        return;
    }

    const int32_t* fpos = (const int32_t*)((const uint8_t*)sprite + 0x40);
    constexpr float kInv65536 = 1.0f / 65536.0f;
    float cx = (float)fpos[0] * kInv65536;
    float cy = (float)fpos[1] * kInv65536;
    float cz = (float)fpos[2] * kInv65536;

    uintptr_t key = (uintptr_t)sprite;
    uint32_t idx = (uint32_t)(((key >> 4) ^ (key >> 13)) & kSpriteTableMask);
    uint64_t tick = g_frameTick;

    SpriteTrack* slot = nullptr;
    SpriteTrack* freeSlot = nullptr;

    for (uint32_t probe = 0; probe < 32; probe++) {
        SpriteTrack* s = &g_spriteTable[(idx + probe) & kSpriteTableMask];
        if (s->ptr == key) {
            slot = s;
            break;
        }
        if (s->ptr == 0 || (tick > s->lastTickXZ + 30)) {
            if (!freeSlot) freeSlot = s;
            if (s->ptr == 0) break;
        }
    }

    if (!slot) {
        if (!freeSlot) return;
        freeSlot->ptr        = key;
        freeSlot->lastTickXZ = tick;
        freeSlot->lastTickY  = (passType != 1) ? tick : 0;
        freeSlot->prevX      = freeSlot->currX = cx;
        freeSlot->prevY      = freeSlot->currY = (passType != 1) ? cy : 0.0f;
        freeSlot->prevZ      = freeSlot->currZ = cz;
        return;
    }

    if (slot->lastTickXZ != tick) {
        float dx = cx - slot->currX;
        float dz = cz - slot->currZ;
        if ((tick > slot->lastTickXZ + 2) || (dx * dx + dz * dz > 9.0f)) {
            slot->prevX = slot->currX = cx;
            slot->prevZ = slot->currZ = cz;
        } else {
            slot->prevX = slot->currX;
            slot->currX = cx;
            slot->prevZ = slot->currZ;
            slot->currZ = cz;
        }
        slot->lastTickXZ = tick;
    }

    if (passType != 1 && slot->lastTickY != tick) {
        float dy = cy - slot->currY;
        if (slot->lastTickY == 0 || (tick > slot->lastTickY + 2) || (dy * dy > 9.0f)) {
            slot->prevY = slot->currY = cy;
        } else {
            slot->prevY = slot->currY;
            slot->currY = cy;
        }
        slot->lastTickY = tick;
    }

    float invA = 1.0f - g_frameAlpha;
    offset[0] += (slot->prevX - slot->currX) * invA;
    if (passType != 1) {
        offset[1] += (slot->prevY - slot->currY) * invA;
    }
    offset[2] += (slot->prevZ - slot->currZ) * invA;
}

extern "C" void Stub_AnimSpriteDraw();
__asm__(
    ".text\n"
    ".globl Stub_AnimSpriteDraw\n"
    "Stub_AnimSpriteDraw:\n"
    "subq $0x88, %rsp\n"
    "movq %rcx, 0x20(%rsp)\n"
    "movq %rdx, 0x28(%rsp)\n"
    "movq %r8,  0x30(%rsp)\n"
    "movq %r9,  0x38(%rsp)\n"
    "movaps %xmm0, 0x40(%rsp)\n"
    "movaps %xmm1, 0x50(%rsp)\n"
    "movaps %xmm2, 0x60(%rsp)\n"
    "movaps %xmm3, 0x70(%rsp)\n"
    "call OnAnimSpriteDraw\n"
    "movaps 0x70(%rsp), %xmm3\n"
    "movaps 0x60(%rsp), %xmm2\n"
    "movaps 0x50(%rsp), %xmm1\n"
    "movaps 0x40(%rsp), %xmm0\n"
    "movq 0x38(%rsp), %r9\n"
    "movq 0x30(%rsp), %r8\n"
    "movq 0x28(%rsp), %rdx\n"
    "movq 0x20(%rsp), %rcx\n"
    "addq $0x88, %rsp\n"
    "jmp *g_trampAnimSpriteDraw(%rip)\n"
);

// ============================================================================
// 3. Ground Blob Shadow Interpolation (0x00127250)
// Matches each shared shadow draw to its parent sprite's XZ trajectory
// ============================================================================
extern "C" void __fastcall OnBlobShadowDraw(float* worldPos) {
    g_blobShadowDraws = g_blobShadowDraws + 1;
    if (!worldPos || !g_enabled || !g_spriteInterpOn || !g_frameReady) {
        return;
    }

    float px = worldPos[0];
    float pz = worldPos[2];
    uint64_t tick = g_frameTick;
    float invA = 1.0f - g_frameAlpha;

    // Pass 1: exact match against sprites already latched for this tick (sub-frames 1..N)
    const SpriteTrack* bestPrev = nullptr;
    float bestPredDistSq = 0.25f; // max 0.5 world units/tick

    for (uint32_t i = 0; i < kSpriteTableSize; i++) {
        const SpriteTrack* s = &g_spriteTable[i];
        if (s->ptr == 0) continue;

        if (s->lastTickXZ == tick) {
            if (fabsf(s->currX - px) < 0.002f && fabsf(s->currZ - pz) < 0.002f) {
                worldPos[0] += (s->prevX - s->currX) * invA;
                worldPos[2] += (s->prevZ - s->currZ) * invA;
                g_blobShadowMatched = g_blobShadowMatched + 1;
                return;
            }
        } else if (s->lastTickXZ + 1 == tick) {
            // Sub-frame 0 (shadow draws right before AnimatedSprite.draw latches tick):
            // Match via velocity-predicted position for exact lock even when characters overlap
            float dx = px - s->currX;
            float dz = pz - s->currZ;
            if (dx * dx + dz * dz < 0.36f) {
                float predX = s->currX + (s->currX - s->prevX);
                float predZ = s->currZ + (s->currZ - s->prevZ);
                float pdx = px - predX;
                float pdz = pz - predZ;
                float pDistSq = pdx * pdx + pdz * pdz;
                if (pDistSq < bestPredDistSq) {
                    bestPredDistSq = pDistSq;
                    bestPrev = s;
                }
            }
        }
    }

    if (bestPrev) {
        worldPos[0] += (bestPrev->currX - px) * invA;
        worldPos[2] += (bestPrev->currZ - pz) * invA;
        g_blobShadowMatched = g_blobShadowMatched + 1;
    }
}

extern "C" void Stub_BlobShadowDraw();
__asm__(
    ".text\n"
    ".globl Stub_BlobShadowDraw\n"
    "Stub_BlobShadowDraw:\n"
    "subq $0x88, %rsp\n"
    "movq %rcx, 0x20(%rsp)\n"
    "movq %rdx, 0x28(%rsp)\n"
    "movq %r8,  0x30(%rsp)\n"
    "movq %r9,  0x38(%rsp)\n"
    "movaps %xmm0, 0x40(%rsp)\n"
    "movaps %xmm1, 0x50(%rsp)\n"
    "movaps %xmm2, 0x60(%rsp)\n"
    "movaps %xmm3, 0x70(%rsp)\n"
    "movq %rdx, %rcx\n"
    "call OnBlobShadowDraw\n"
    "movaps 0x70(%rsp), %xmm3\n"
    "movaps 0x60(%rsp), %xmm2\n"
    "movaps 0x50(%rsp), %xmm1\n"
    "movaps 0x40(%rsp), %xmm0\n"
    "movq 0x38(%rsp), %r9\n"
    "movq 0x30(%rsp), %r8\n"
    "movq 0x28(%rsp), %rdx\n"
    "movq 0x20(%rsp), %rcx\n"
    "addq $0x88, %rsp\n"
    "jmp *g_trampBlobShadowDraw(%rip)\n"
);

// ============================================================================
// 4. GC-Safe Inline Patch for FramePacer (0x005788ED)
// ============================================================================
static bool InstallInlinePacerPatch(uint8_t* base) {
    uint8_t* site = base + 0x005788ED;
    const uint8_t kExpected[8] = { 0x48, 0x8B, 0x03, 0x48, 0x3B, 0xC1, 0x7E, 0x2F };
    if (memcmp(site, kExpected, sizeof(kExpected)) != 0) {
        LogMsg("[ERROR] Pacer patch bytes mismatch at %p!", site);
        return false;
    }

    uint8_t* page = AllocNear(base);
    if (!page) return false;

    PacerShared* sh = (PacerShared*)(page + 0x100);
    sh->addrDoTick   = (uint64_t)(base + 0x00578924);
    sh->addrSpinLoop = (uint64_t)(base + 0x005788FA);
    sh->addrEpilogue = (uint64_t)(base + 0x00578A98);
    sh->simTickCount = 0;
    sh->skipCount    = 0;
    sh->unlockNow    = 0;
    g_pacer = sh;

    uint8_t* c = page;
    auto emitRipDisp = [&](uint8_t* targetField) {
        int32_t disp = (int32_t)(targetField - (c + 4));
        memcpy(c, &disp, 4);
        c += 4;
    };

    *c++ = 0x48; *c++ = 0x8B; *c++ = 0x03;
    *c++ = 0x48; *c++ = 0x3B; *c++ = 0xC1;
    *c++ = 0x7E; uint8_t* jleDisp = c++;

    *c++ = 0x80; *c++ = 0x3D;
    {
        int32_t disp = (int32_t)((uint8_t*)&sh->unlockNow - (c + 5));
        memcpy(c, &disp, 4); c += 4;
    }
    *c++ = 0x00;

    *c++ = 0x74; uint8_t* jeSpinDisp = c++;

    *c++ = 0x48; *c++ = 0xFF; *c++ = 0x05;
    emitRipDisp((uint8_t*)&sh->skipCount);

    *c++ = 0xFF; *c++ = 0x25;
    emitRipDisp((uint8_t*)&sh->addrEpilogue);

    *jeSpinDisp = (uint8_t)(c - (jeSpinDisp + 1));
    *c++ = 0xFF; *c++ = 0x25;
    emitRipDisp((uint8_t*)&sh->addrSpinLoop);

    *jleDisp = (uint8_t)(c - (jleDisp + 1));
    *c++ = 0x48; *c++ = 0xFF; *c++ = 0x05;
    emitRipDisp((uint8_t*)&sh->simTickCount);

    *c++ = 0xFF; *c++ = 0x25;
    emitRipDisp((uint8_t*)&sh->addrDoTick);

    FlushInstructionCache(GetCurrentProcess(), page, 0x200);

    int64_t rel = (int64_t)page - (int64_t)(site + 5);
    if (rel < INT32_MIN || rel > INT32_MAX) return false;

    DWORD oldProt = 0;
    if (!VirtualProtect(site, 8, PAGE_EXECUTE_READWRITE, &oldProt)) return false;
    site[0] = 0xE9;
    int32_t rel32 = (int32_t)rel;
    memcpy(site + 1, &rel32, 4);
    site[5] = 0x90; site[6] = 0x90; site[7] = 0x90;
    DWORD dummy = 0;
    VirtualProtect(site, 8, oldProt, &dummy);
    FlushInstructionCache(GetCurrentProcess(), site, 8);

    LogMsg("[HOOK] Inline GC-Safe FramePacer (0x005788ED -> %p) -> OK", page);
    return true;
}

// ============================================================================
// Init & Hotkey / State Watchdog Thread
// ============================================================================
typedef SHORT (WINAPI *FnGetAsyncKeyState)(int vKey);

static DWORD WINAPI WorkerThread(LPVOID) {
    wchar_t exePath[MAX_PATH] = { 0 };
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    wchar_t logPath[MAX_PATH] = { 0 };
    wcscpy_s(logPath, exePath);
    wchar_t* slash = wcsrchr(logPath, L'\\');
    if (slash) wcscpy_s(slash + 1, MAX_PATH - (size_t)(slash + 1 - logPath), L"SOR4_240Hz.log");
    g_logFile = _wfopen(logPath, L"w");

    LARGE_INTEGER freq;
    QueryPerformanceFrequency(&freq);
    g_qpcFreq = freq.QuadPart;

    uint8_t* base = (uint8_t*)GetModuleHandleW(nullptr);
    g_timingStruct = base + 0x014D6688;

    LogMsg("=== SOR4 High-Hz Proxy (Phase 5: Camera + Sprites + Ground Shadows) ===");
    LogMsg("[INIT] SOR4.exe ImageBase=%p TimingStruct=%p", base, g_timingStruct);

    for (int i = 0; i < 600 && !g_stopThread; i++) {
        if (GetModuleHandleW(L"SDL2.dll") != nullptr) break;
        Sleep(50);
    }
    if (!GetModuleHandleW(L"SDL2.dll")) {
        LogMsg("[ERROR] Timed out waiting for SDL2.dll");
        return 1;
    }

    InstallInlinePacerPatch(base);

    const uint8_t kBeginCamPrefix[19] = {
        0x55, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x57,
        0x56, 0x53, 0x48, 0x81, 0xEC, 0xF8, 0x01, 0x00, 0x00
    };
    g_trampBeginCam = InstallDetour(
        base + 0x003B71B0, (void*)&Stub_BeginCam, 19, kBeginCamPrefix, sizeof(kBeginCamPrefix));
    LogMsg("[HOOK] GameDrawer.begin_cam (0x003B71B0) -> %s", g_trampBeginCam ? "OK" : "FAILED");

    const uint8_t kAnimDrawPrefix[19] = {
        0x55, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x57,
        0x56, 0x53, 0x48, 0x81, 0xEC, 0xD8, 0x04, 0x00, 0x00
    };
    g_trampAnimSpriteDraw = InstallDetour(
        base + 0x00123A30, (void*)&Stub_AnimSpriteDraw, 19, kAnimDrawPrefix, sizeof(kAnimDrawPrefix));
    LogMsg("[HOOK] AnimatedSprite.draw (0x00123A30) -> %s", g_trampAnimSpriteDraw ? "OK" : "FAILED");

    const uint8_t kBlobShadowPrefix[19] = {
        0x55, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x57,
        0x56, 0x53, 0x48, 0x81, 0xEC, 0x88, 0x01, 0x00, 0x00
    };
    g_trampBlobShadowDraw = InstallDetour(
        base + 0x00127250, (void*)&Stub_BlobShadowDraw, 19, kBlobShadowPrefix, sizeof(kBlobShadowPrefix));
    LogMsg("[HOOK] GroundBlobShadow (0x00127250) -> %s", g_trampBlobShadowDraw ? "OK" : "FAILED");

    LogMsg("[READY] Hotkeys: F9=High-Hz/60Hz, F10=CameraInterp, F7=Sprite+ShadowInterp");

    HMODULE hUser32 = GetModuleHandleW(L"user32.dll");
    if (!hUser32) hUser32 = LoadLibraryW(L"user32.dll");
    FnGetAsyncKeyState fnKey = hUser32 ? (FnGetAsyncKeyState)GetProcAddress(hUser32, "GetAsyncKeyState") : nullptr;

    bool f7Was = false, f9Was = false, f10Was = false;
    bool wasInGameplay = false;

    while (!g_stopThread) {
        Sleep(25);
        LARGE_INTEGER nowLi;
        QueryPerformanceCounter(&nowLi);
        int64_t now = nowLi.QuadPart;

        bool inGameplay = (g_lastCamQpc != 0) && ((now - g_lastCamQpc) < (g_qpcFreq / 4));
        if (inGameplay != wasInGameplay) {
            wasInGameplay = inGameplay;
            g_clearSpriteTable = true;
            LogMsg("[STATE] %s (simTicks=%llu skips=%llu rf=%llu)",
                inGameplay ? "ENTERED GAMEPLAY -> High-Hz ACTIVE" : "LEFT GAMEPLAY -> Menus 60Hz",
                g_pacer ? (unsigned long long)g_pacer->simTickCount : 0ULL,
                g_pacer ? (unsigned long long)g_pacer->skipCount : 0ULL,
                (unsigned long long)g_renderFrames);
        }

        if (g_pacer) {
            g_pacer->unlockNow = (g_enabled && inGameplay) ? 1 : 0;
        }

        if (fnKey) {
            bool f7 = (fnKey(VK_F7) & 0x8000) != 0;
            if (f7 && !f7Was) {
                g_spriteInterpOn = !g_spriteInterpOn;
                g_clearSpriteTable = true;
                LogMsg("[HOTKEY] F7 -> Sprite + Shadow Interp: %s", g_spriteInterpOn ? "ON" : "OFF");
                Beep(g_spriteInterpOn ? 1320 : 660, 60);
            }
            f7Was = f7;

            bool f9 = (fnKey(VK_F9) & 0x8000) != 0;
            if (f9 && !f9Was) {
                g_enabled = !g_enabled;
                g_camValid = false;
                g_clearSpriteTable = true;
                LogMsg("[HOTKEY] F9 -> High-Hz Unlock: %s", g_enabled ? "ON" : "OFF (Stock 60Hz)");
                Beep(g_enabled ? 880 : 440, 60);
            }
            f9Was = f9;

            bool f10 = (fnKey(VK_F10) & 0x8000) != 0;
            if (f10 && !f10Was) {
                g_camInterpOn = !g_camInterpOn;
                LogMsg("[HOTKEY] F10 -> Camera Interp: %s", g_camInterpOn ? "ON" : "OFF");
                Beep(g_camInterpOn ? 1100 : 550, 60);
            }
            f10Was = f10;
        }
    }
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE hInst, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hInst);
        LoadRealBcryptDll();
        HANDLE hThread = CreateThread(nullptr, 0, WorkerThread, nullptr, 0, nullptr);
        if (hThread) CloseHandle(hThread);
    } else if (reason == DLL_PROCESS_DETACH) {
        g_stopThread = true;
        if (g_logFile) {
            LogMsg("[EXIT] simTicks=%llu skips=%llu rf=%llu sprDraws=%llu blobShadows=%llu/%llu",
                g_pacer ? (unsigned long long)g_pacer->simTickCount : 0ULL,
                g_pacer ? (unsigned long long)g_pacer->skipCount : 0ULL,
                (unsigned long long)g_renderFrames,
                (unsigned long long)g_spriteDraws,
                (unsigned long long)g_blobShadowMatched,
                (unsigned long long)g_blobShadowDraws);
            fclose(g_logFile);
            g_logFile = nullptr;
        }
        if (g_realDll) FreeLibrary(g_realDll);
    }
    return TRUE;
}
