#pragma once
// The frame-time graph of the "(Generated frames)" overlays, drawn into RTSS's overlay by us. The Overlay editor could do
// it, but it renews its overlay by its own clock (every 16 ms at best), out of step with the game: the graph moved by one,
// two, four frames in turn, and with 1024 values on 150 pixels the line twitched. So the overlay only says where the
// graph is (the tag <OBJ=20000>, a place in the editor's data area that the editor itself never reaches), and the graph
// is written here: one value per pixel, moved right after each picture of the game, ready for the next one.
// RTSS's shared memory: RTSSSharedMemory.h in its SDK.
#include <windows.h>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "frame_pacer.h"

struct rtss_graph {
    static constexpr DWORD OBJECT = 0x20000, MAX_VALUES = 512;
    static constexpr const char* TAG = "<OBJ=20000>";
    static constexpr int64_t DELAY = 100000000;      // ns; longer than Windows takes to report a frame

    HANDLE map = nullptr;
    BYTE* mem = nullptr;
    SIZE_T bytes = 0;
    DWORD slot = 0, app = 0, values = 0;             // offsets in the memory (0: none), values in the graph
    DWORD game = 0, picture = 0;
    ULONGLONG looked = 0, moved = 0;
    frame_pacer pacer;
    graph_stepper stepper;
    std::vector<float> line = std::vector<float>(MAX_VALUES, 0.f);

    static int64_t clock_ns()
    {
        LARGE_INTEGER c, f;
        QueryPerformanceCounter(&c);
        QueryPerformanceFrequency(&f);
        return (int64_t)((double)c.QuadPart * 1e9 / f.QuadPart);
    }

    DWORD& at(DWORD offset) const { return *(DWORD*)(mem + offset); }

    void close()
    {
        if (mem) UnmapViewOfFile(mem);
        if (map) CloseHandle(map);
        mem = nullptr; map = nullptr; slot = app = 0;
    }

    void clear()                                     // another program is counted
    {
        pacer.clear();
        stepper.clear();
        std::fill(line.begin(), line.end(), 0.f);
    }

    // Looks for the overlay and the game four times a second: another overlay, another game, RTSS started again.
    void look(DWORD game_pid)
    {
        const ULONGLONG now = GetTickCount64();
        if (now - looked < 250 && game_pid == game) return;
        looked = now;
        game = game_pid;
        close();                                     // never kept: RTSS makes a new memory when it starts again
        map = OpenFileMappingW(FILE_MAP_READ | FILE_MAP_WRITE, FALSE, L"RTSSSharedMemoryV2");
        if (map) mem = (BYTE*)MapViewOfFile(map, FILE_MAP_READ | FILE_MAP_WRITE, 0, 0, 0);
        MEMORY_BASIC_INFORMATION info = {};
        if (!mem || !VirtualQuery(mem, &info, sizeof(info))) { close(); return; }
        bytes = info.RegionSize;
        if (at(0) != 0x52545353 || at(4) < 0x0002000e) { close(); return; }
        const DWORD app_size = at(8), app_at = at(12), apps = at(16), osd_size = at(20), osd_at = at(24), osds = at(28);
        if ((ULONGLONG)app_at + (ULONGLONG)app_size * apps > bytes || (ULONGLONG)osd_at + (ULONGLONG)osd_size * osds > bytes) { close(); return; }
        if (game_pid && app_size >= 5024)
            for (DWORD i = 0; i < apps && !app; i++)
                if (at(app_at + i * app_size) == game_pid) app = app_at + i * app_size;
        if (osd_size < 4608 + 262144) return;
        const bool large = at(4) >= 0x00020014 && osd_size >= 266752 + 32768;
        for (DWORD i = 1; i < osds && !slot; i++) {
            const DWORD o = osd_at + i * osd_size;
            const char* text = (const char*)mem + o + (large ? 266752 : 512);
            const size_t size = strnlen(text, large ? 32768 : 4096);
            const char* end = text + size;
            const char* tag = std::search(text, end, TAG, TAG + strlen(TAG));
            if (tag == end) continue;
            slot = o;
            // The layer's width in pixels: <E=157,...> before the tag. One value for each.
            values = 157;
            for (const char* p = tag; p > text + 2; p--)
                if (p[-3] == '<' && p[-2] == 'E' && p[-1] == '=') {
                    const int w = atoi(p);
                    if (w >= 32) values = std::min<DWORD>(w, MAX_VALUES);
                    break;
                }
        }
    }

    // As often as possible (every 2 ms). game_pid: the game the overlay is in.
    void run(DWORD game_pid)
    {
        look(game_pid);
        if (!slot) { if (pacer.waiting.size() > 500) pacer.clear(); return; }
        const size_t due = pacer.due(clock_ns() - DELAY);
        const ULONGLONG now = GetTickCount64();
        size_t n = 0;
        const DWORD drawn = app ? at(app + 5020) ^ (at(app + 280) << 10) : 0;   // position in RTSS's ring of frame times, last frame time
        if (app && drawn != picture) {               // the game has just handed over a picture
            picture = drawn;
            moved = now;
            n = stepper.step(due);
        } else if (now - moved > 150) n = due;       // no pictures to go by: as the frames come
        if (!n) return;
        const auto next = pacer.take(n);
        if (next.empty()) return;
        const size_t k = std::min(next.size(), line.size());
        line.erase(line.begin(), line.begin() + k);
        for (size_t i = next.size() - k; i < next.size(); i++) line.push_back((float)(next[i] / 1e6));
        write();
    }

    void write()
    {
        volatile LONG* busy = (volatile LONG*)(mem + 36);
        const ULONGLONG since = GetTickCount64();
        while (InterlockedBitTestAndSet(busy, 0)) {   // RTSS or another program is at it
            if (GetTickCount64() - since > 20) return;   // this move is seen with the next one
            YieldProcessor();
        }
        BYTE* o = mem + slot + 4608 + OBJECT;        // RTSS_EMBEDDED_OBJECT_GRAPH
        DWORD* head = (DWORD*)o;
        float* range = (float*)o;
        head[0] = 0x47523030;                        // 'GR00'
        head[1] = 36 + values * 4;
        head[2] = 0; head[3] = 0; head[4] = 1;       // the whole layer, 1 pixel margin
        head[5] = 0;
        range[6] = 0.f; range[7] = 50.f;             // ms, as MangoHud
        head[8] = values;
        memcpy(o + 36, line.data() + line.size() - values, values * 4);
        InterlockedExchange(busy, 0);
        InterlockedIncrement((volatile LONG*)(mem + 32));   // dwOSDFrame: draw anew
    }
};
