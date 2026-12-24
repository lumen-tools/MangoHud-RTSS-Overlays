#pragma once
// Hands frame times to RTSS's Overlay editor (its "PresentMon" data provider). RTSS brings a program of its own for that,
// PresentMonDataProvider.exe: the editor looks for a window with a certain name and reads the frames from shared memory
// (PMDPSharedMemory.h in RTSS's SDK). That program follows one process and needs seconds to change to another; this takes
// its place with frames counted elsewhere (LT MangoHud Windows' lt_etw), for the game or for Lossless Scaling.
//
// The same file is in Sidebar (engines/overlay/ltmh-embedded.patch) and in the MangoHud RTSS Overlays.
#include <windows.h>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

struct rtss_frame_feed {
    struct frame {                       // PMDP_FRAME_DATA
        char     application[260];
        uint32_t pid;
        uint64_t swap_chain;
        uint32_t runtime; int32_t sync_interval; uint32_t present_flags, dropped;
        double   time_s, in_present_ms, between_presents_ms;
        uint32_t allows_tearing, present_mode;
        double   until_render_complete_ms, until_displayed_ms, between_display_change_ms, until_render_start_ms;
        uint64_t qpc;
        double   since_input_ms, gpu_active_ms, gpu_video_active_ms;
        double   v2[13];                 // left 0: the editor then takes the values above
    };
    static_assert(sizeof(frame) == 488, "RTSS's layout");
    static constexpr DWORD FRAMES = 8192;
    static constexpr DWORD SIGNATURE = 0x504D4450;   // 'PMDP'
    // Tells our overlays that gpu_active_ms holds the finished frame rate: the editor's own calculation counts one frame
    // too many, so its number jumps a little.
    static constexpr uint32_t OUR_MODE = 100;
    static constexpr const wchar_t* WINDOW = L"PresentMonDataProviderConnectWnd";
    struct memory {
        DWORD signature, version, entry_size, offset, size, count, pos, status;
        frame frames[FRAMES];
    };

    HANDLE map = nullptr;
    memory* mem = nullptr;
    HWND wnd = nullptr;
    DWORD pid = 0;
    ULONGLONG last = 0;                  // when the last frame came (ms)
    int64_t stamp = 0;                   // QPC of the newest frame
    double window_ns = 0; uint32_t window_frames = 0; double fps = 0; bool fps_final = false;

    // On the thread that calls it (it needs a message loop). False: another program feeds the editor, try again later.
    bool open()
    {
        if (mem) return true;
        map = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(memory), L"PMDPSharedMemory");
        if (map) mem = (memory*)MapViewOfFile(map, FILE_MAP_ALL_ACCESS, 0, 0, 0);
        if (!mem || mem->signature == SIGNATURE) {
            if (mem) UnmapViewOfFile(mem);
            if (map) CloseHandle(map);
            mem = nullptr; map = nullptr;
            return false;
        }
        memset(mem, 0, sizeof(*mem));
        mem->version = 0x00020000;
        mem->entry_size = sizeof(frame);
        mem->offset = offsetof(memory, frames);
        mem->size = FRAMES;
        mem->signature = SIGNATURE;
        wnd = CreateWindowExW(0, L"STATIC", WINDOW, WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
        return true;
    }

    void close()
    {
        if (!mem) return;
        if (wnd) DestroyWindow(wnd);
        mem->signature = 0xDEAD;
        UnmapViewOfFile(mem);
        CloseHandle(map);
        *this = rtss_frame_feed{};
    }

    void reset()
    {
        mem->count = 0; mem->pos = 0;
        stamp = 0; window_ns = 0; window_frames = 0; fps = 0; fps_final = false;
    }

    // Frame times (ns) of a program since the last call. True if it is another program than before.
    bool push(DWORD from, const std::vector<uint64_t>& ns)
    {
        const ULONGLONG now = GetTickCount64();
        const bool other = from != pid;
        if (other) { pid = from; reset(); }
        if (ns.empty()) {
            if (mem->count && now - last > 1500) reset();   // nothing is shown: no old value stays
            return other;
        }
        last = now;
        LARGE_INTEGER qpc, freq;
        QueryPerformanceCounter(&qpc);
        QueryPerformanceFrequency(&freq);
        // The frames come in small batches at uneven moments. Their own times are exact, so they are added up; only the
        // first one (or one after a gap) is placed by the clock. The graph then moves evenly.
        const double tick = freq.QuadPart / 1e9;
        double sum = 0;
        for (uint64_t t : ns) sum += (double)t;
        const int64_t start = qpc.QuadPart - (int64_t)(sum * tick);
        if (!stamp || stamp > start + freq.QuadPart / 20 || stamp < start - freq.QuadPart / 10) stamp = start;
        for (uint64_t t : ns) {
            stamp += (int64_t)((double)t * tick);
            // As MangoHud: frames divided by their time, every 500 ms.
            window_ns += (double)t;
            window_frames++;
            if (window_ns >= 5e8) {
                fps = 1e9 * window_frames / window_ns;
                fps_final = true;
                window_ns = 0; window_frames = 0;
            } else if (!fps_final) fps = 1e9 * window_frames / window_ns;
            frame& f = mem->frames[mem->pos];
            memset(&f, 0, sizeof(f));
            f.pid = from;
            f.present_mode = OUR_MODE;
            f.between_presents_ms = f.between_display_change_ms = (double)t / 1e6;
            f.until_displayed_ms = 1;    // 0 would mean "never shown"
            f.gpu_active_ms = fps;
            f.qpc = (uint64_t)stamp;
            mem->pos = (mem->pos + 1) & (FRAMES - 1);
            mem->count++;
        }
        return other;
    }
};
