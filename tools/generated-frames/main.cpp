// RTSS Generated Frames: counts the frames that reach the screen, generated ones included, and hands them to RTSS's
// Overlay editor for the "(Generated frames)" overlays. Runs in the tray.
//
// RTSS counts the frames a game hands over. Lossless Scaling, NVIDIA Smooth Motion and AMD AFMF add theirs after that.
// The counting is LT MangoHud Windows' (lt_etw, PresentMon's PresentData library): Windows reports when a frame of a
// program was shown. Which game: the one RTSS itself has in front. While Lossless Scaling shows its picture, its frames
// are counted instead of the game's. Nothing is injected anywhere.
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <mmsystem.h>
#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include "lt_etw.h"
#include "rtss_frame_feed.h"

#define APP_NAME  L"RTSS Generated Frames"
#define WND_CLASS L"RTSSGeneratedFrames"
#define WM_TRAY   (WM_APP + 1)
enum { ID_STATUS = 100, ID_AUTOSTART, ID_LOG, ID_EXIT };

static HWND g_wnd;
static UINT g_taskbar_created;
static std::atomic<bool> g_quit{false};
static std::wstring g_dir;
static std::mutex g_status_mtx, g_log_mtx;
static std::wstring g_status = L"Starting";

static void log_line(const wchar_t* fmt, ...)
{
    std::lock_guard<std::mutex> lk(g_log_mtx);
    const std::wstring path = g_dir + L"\\log.txt";
    WIN32_FILE_ATTRIBUTE_DATA fad;
    if (GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &fad) && fad.nFileSizeLow > 256 * 1024) DeleteFileW(path.c_str());
    FILE* f = _wfopen(path.c_str(), L"a, ccs=UTF-8");
    if (!f) return;
    SYSTEMTIME st; GetLocalTime(&st);
    fwprintf(f, L"%04d-%02d-%02d %02d:%02d:%02d ", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    va_list ap; va_start(ap, fmt); vfwprintf(f, fmt, ap); va_end(ap);
    fputwc(L'\n', f);
    fclose(f);
}

// What lt_etw needs from its program.
void lt_reserve_crash_stack() {}
void (*lt_log_hook)(const char*) = nullptr;
static void etw_log(const char* s) { log_line(L"%hs", s); }

static std::wstring process_name(DWORD pid)
{
    std::wstring name;
    if (HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid)) {
        wchar_t path[MAX_PATH * 2]; DWORD n = MAX_PATH * 2;
        if (QueryFullProcessImageNameW(h, 0, path, &n)) {
            name = path;
            name = name.substr(name.find_last_of(L'\\') + 1);
        }
        CloseHandle(h);
    }
    return name;
}

static bool is(const std::wstring& a, const wchar_t* b) { return _wcsicmp(a.c_str(), b) == 0; }

static void tray(DWORD message)
{
    NOTIFYICONDATAW n = { sizeof(n) };
    n.hWnd = g_wnd;
    n.uID = 1;
    n.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    n.uCallbackMessage = WM_TRAY;
    n.hIcon = (HICON)LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1), IMAGE_ICON,
                                GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_SHARED);
    std::wstring tip;
    { std::lock_guard<std::mutex> lk(g_status_mtx); tip = std::wstring(APP_NAME L"\n") + g_status; }
    wcsncpy(n.szTip, tip.c_str(), ARRAYSIZE(n.szTip) - 1);
    Shell_NotifyIconW(message, &n);
}

static void set_status(const std::wstring& s)
{
    { std::lock_guard<std::mutex> lk(g_status_mtx); if (g_status == s) return; g_status = s; }
    tray(NIM_MODIFY);
}

// ---------- counting ----------

// The game RTSS has in front (RTSS's shared memory: its exclusions count, and a game in the background stays).
// False: RTSS does not run.
static bool rtss_game(DWORD& pid)
{
    pid = 0;
    HANDLE map = OpenFileMappingW(FILE_MAP_READ, FALSE, L"RTSSSharedMemoryV2");
    if (!map) return false;
    bool there = false;
    if (auto* m = (const volatile DWORD*)MapViewOfFile(map, FILE_MAP_READ, 0, 0, 0)) {
        there = m[0] == 0x52545353 && m[1] >= 0x00020000;          // 'RTSS'
        if (there && m[1] >= 0x00020010) pid = m[17];              // dwLastForegroundAppProcessID
        UnmapViewOfFile((const void*)m);
    }
    CloseHandle(map);
    return there;
}

// The window Lossless Scaling shows a game in: visible, on top, over a whole monitor.
static BOOL CALLBACK find_lossless(HWND w, LPARAM result)
{
    if (!IsWindowVisible(w) || !(GetWindowLongW(w, GWL_EXSTYLE) & WS_EX_TOPMOST)) return TRUE;
    RECT r; MONITORINFO mi = { sizeof(mi) };
    if (!GetWindowRect(w, &r) || !GetMonitorInfoW(MonitorFromRect(&r, MONITOR_DEFAULTTONEAREST), &mi)) return TRUE;
    const RECT& m = mi.rcMonitor;
    if (r.left > m.left || r.top > m.top || r.right < m.right || r.bottom < m.bottom) return TRUE;
    DWORD pid = 0;
    GetWindowThreadProcessId(w, &pid);
    if (!is(process_name(pid), L"LosslessScaling.exe")) return TRUE;
    *(DWORD*)result = pid;
    return FALSE;
}

enum class others { none, wait };

// Another program that feeds the Overlay editor: RTSS's own makes room, Sidebar's comes first.
static others check_others(HWND ours)
{
    others found = others::none;
    for (HWND w = nullptr; (w = FindWindowExW(nullptr, w, nullptr, rtss_frame_feed::WINDOW)) != nullptr; ) {
        if (w == ours) continue;
        DWORD pid = 0;
        GetWindowThreadProcessId(w, &pid);
        if (pid == GetCurrentProcessId()) continue;
        if (is(process_name(pid), L"PresentMonDataProvider.exe")) {
            log_line(L"RTSS's own PresentMonDataProvider asked to end");
            PostMessageW(w, WM_QUIT, 0, 0);                        // as its own switch "-u" does
        }
        found = others::wait;
    }
    return found;
}

static void count_frames()
{
    MSG msg;
    PeekMessageW(&msg, nullptr, 0, 0, PM_NOREMOVE);
    // RTSS's own program starts only if this does not exist yet, so it stays away while we run.
    HANDLE instead = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READONLY, 0, 32, L"PresentMonDataProvider");
    rtss_frame_feed feed;
    bool etw = false, etw_failed = false, waited = false;
    DWORD game = 0, lossless = 0;
    ULONGLONG checked = 0, told = 0, drained = 0;
    timeBeginPeriod(1);                                            // for the graph, see rtss_graph.h
    while (!g_quit) {
        // RTSS ends its own program with WM_QUIT when it closes, and finds our window instead: not meant for us.
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
            if (msg.message != WM_QUIT) DispatchMessageW(&msg);

        const ULONGLONG now = GetTickCount64();
        if (now - checked >= 250) {
            checked = now;
            const bool rtss = rtss_game(game);
            if (!rtss || etw_failed) {
                feed.close();
                if (etw) { lt_etw::stop(); etw = false; log_line(L"RTSS has ended: waiting"); }
                set_status(etw_failed ? L"Windows does not allow the frame counting" : L"Waiting for RTSS");
                for (int i = 0; i < 10 && !g_quit; i++) Sleep(100);
                checked = 0;
                if (!rtss) etw_failed = false;
                continue;
            }
            if (check_others(feed.wnd) == others::wait) {
                feed.close();
                if (!waited) { waited = true; log_line(L"another program feeds RTSS's overlay: waiting"); }
                set_status(L"Another program does this right now");
                Sleep(500);
                continue;
            }
            waited = false;
            if (!etw) {
                const auto r = lt_etw::start();
                etw = r == lt_etw::start_result::ok;
                etw_failed = !etw;
                log_line(L"RTSS runs, frame counting %ls", etw ? L"on" : r == lt_etw::start_result::access_denied ? L"denied" : L"failed");
                if (!etw) continue;
            }
            if (!feed.open()) { Sleep(100); continue; }
            lossless = 0;
            if (game) EnumWindows(find_lossless, (LPARAM)&lossless);
        }
        if (!feed.mem) { Sleep(100); continue; }

        const DWORD from = lossless ? lossless : game;
        if (now - drained >= 10 || from != feed.pid) {
            drained = now;
            if (feed.push(from, from ? lt_etw::drain(from) : std::vector<uint64_t>()) && from)
                log_line(L"counting %ls (pid %lu)", process_name(from).c_str(), (unsigned long)from);
        }
        feed.graph.run(game);
        if (now - told >= 1000) {
            told = now;
            if (feed.mem->count && feed.fps_final) {
                wchar_t b[96];
                swprintf(b, 96, L"%.40ls: %.0f FPS", process_name(from).c_str(), feed.fps);
                set_status(b);
            } else set_status(L"No game");
        }
        Sleep(feed.graph.slot && game ? 2 : 15);
    }
    timeEndPeriod(1);
    feed.close();
    if (etw) lt_etw::stop();
    if (instead) CloseHandle(instead);
}

// ---------- start with Windows: a scheduled task, as only that starts a program with administrator rights unasked ----------

static DWORD run_hidden(std::wstring cmd)
{
    STARTUPINFOW si = { sizeof(si) };
    PROCESS_INFORMATION pi = {};
    if (!CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) return (DWORD)-1;
    DWORD code = (DWORD)-1;
    if (WaitForSingleObject(pi.hProcess, 10000) == WAIT_OBJECT_0) GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return code;
}

static std::wstring schtasks()
{
    wchar_t sys[MAX_PATH];
    GetSystemDirectoryW(sys, MAX_PATH);
    return L"\"" + std::wstring(sys) + L"\\schtasks.exe\" ";
}

static bool autostart() { return run_hidden(schtasks() + L"/Query /TN \"" APP_NAME L"\"") == 0; }

static std::wstring xml_text(const std::wstring& s)
{
    std::wstring r;
    for (wchar_t c : s) r += c == L'&' ? L"&amp;" : c == L'<' ? L"&lt;" : c == L'>' ? L"&gt;" : std::wstring(1, c);
    return r;
}

static bool set_autostart(bool on)
{
    if (!on) return run_hidden(schtasks() + L"/Delete /F /TN \"" APP_NAME L"\"") == 0;
    wchar_t exe[MAX_PATH], domain[128] = {}, user[128] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    GetEnvironmentVariableW(L"USERDOMAIN", domain, 128);
    GetEnvironmentVariableW(L"USERNAME", user, 128);
    const std::wstring id = xml_text(std::wstring(domain) + L"\\" + user);
    // Written out, as a task made with switches alone would not start on battery.
    const std::wstring xml = L"\xFEFF<?xml version=\"1.0\" encoding=\"UTF-16\"?>\r\n"
        L"<Task version=\"1.2\" xmlns=\"http://schemas.microsoft.com/windows/2004/02/mit/task\">"
        L"<Triggers><LogonTrigger><UserId>" + id + L"</UserId></LogonTrigger></Triggers>"
        L"<Principals><Principal id=\"Author\"><UserId>" + id + L"</UserId><LogonType>InteractiveToken</LogonType>"
        L"<RunLevel>HighestAvailable</RunLevel></Principal></Principals>"
        L"<Settings><MultipleInstancesPolicy>IgnoreNew</MultipleInstancesPolicy>"
        L"<DisallowStartIfOnBatteries>false</DisallowStartIfOnBatteries><StopIfGoingOnBatteries>false</StopIfGoingOnBatteries>"
        L"<ExecutionTimeLimit>PT0S</ExecutionTimeLimit></Settings>"
        L"<Actions Context=\"Author\"><Exec><Command>" + xml_text(exe) + L"</Command></Exec></Actions></Task>";
    const std::wstring file = g_dir + L"\\task.xml";
    HANDLE h = CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD w = 0;
    const BOOL ok = WriteFile(h, xml.data(), (DWORD)(xml.size() * sizeof(wchar_t)), &w, nullptr);
    CloseHandle(h);
    const bool made = ok && run_hidden(schtasks() + L"/Create /F /TN \"" APP_NAME L"\" /XML \"" + file + L"\"") == 0;
    DeleteFileW(file.c_str());
    return made;
}

// ---------- tray ----------

static void menu()
{
    HMENU m = CreatePopupMenu();
    std::wstring status;
    { std::lock_guard<std::mutex> lk(g_status_mtx); status = g_status; }
    const bool on = autostart();
    AppendMenuW(m, MF_STRING | MF_GRAYED, ID_STATUS, status.c_str());
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING | (on ? MF_CHECKED : 0), ID_AUTOSTART, L"Start with Windows");
    AppendMenuW(m, MF_STRING, ID_LOG, L"Open log");
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING, ID_EXIT, L"Exit");
    POINT p; GetCursorPos(&p);
    SetForegroundWindow(g_wnd);
    const int id = TrackPopupMenu(m, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON, p.x, p.y, 0, g_wnd, nullptr);
    PostMessageW(g_wnd, WM_NULL, 0, 0);
    DestroyMenu(m);
    if (id == ID_AUTOSTART && !set_autostart(!on)) {
        log_line(L"start with Windows could not be changed");
        MessageBoxW(g_wnd, L"\"Start with Windows\" could not be changed.", APP_NAME, MB_ICONWARNING);
    }
    else if (id == ID_LOG) ShellExecuteW(nullptr, L"open", L"notepad.exe", (L"\"" + g_dir + L"\\log.txt\"").c_str(), nullptr, SW_SHOWNORMAL);
    else if (id == ID_EXIT) DestroyWindow(g_wnd);
}

static LRESULT CALLBACK proc(HWND w, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == g_taskbar_created && msg) { tray(NIM_ADD); return 0; }
    switch (msg) {
    case WM_TRAY:
        if (lp == WM_RBUTTONUP || lp == WM_LBUTTONUP) menu();
        return 0;
    case WM_DESTROY:
        tray(NIM_DELETE);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);   // WM_CLOSE (Sidebar, --quit) ends it
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR cmd, int)
{
    CreateMutexW(nullptr, TRUE, L"Local\\RTSSGeneratedFrames");
    const bool second = GetLastError() == ERROR_ALREADY_EXISTS;
    if (cmd && wcsstr(cmd, L"--quit")) {
        if (HWND other = FindWindowW(WND_CLASS, nullptr)) PostMessageW(other, WM_CLOSE, 0, 0);
        return 0;
    }
    if (second) {
        MessageBoxW(nullptr, L"RTSS Generated Frames is already running, see its icon in the tray.", APP_NAME, MB_ICONINFORMATION);
        return 0;
    }
    PWSTR local = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local))) g_dir = local;
    CoTaskMemFree(local);
    g_dir += L"\\RTSS Generated Frames";
    CreateDirectoryW(g_dir.c_str(), nullptr);
    log_line(L"start");
    lt_log_hook = etw_log;

    WNDCLASSEXW wc = { sizeof(wc) };
    wc.lpfnWndProc = proc;
    wc.hInstance = inst;
    wc.lpszClassName = WND_CLASS;
    RegisterClassExW(&wc);
    g_taskbar_created = RegisterWindowMessageW(L"TaskbarCreated");
    g_wnd = CreateWindowExW(0, WND_CLASS, APP_NAME, 0, 0, 0, 0, 0, nullptr, nullptr, inst, nullptr);
    if (!g_wnd) return 1;
    ChangeWindowMessageFilterEx(g_wnd, g_taskbar_created, MSGFLT_ALLOW, nullptr);   // Explorer runs without our rights
    tray(NIM_ADD);

    // The program was moved: the task follows it.
    std::thread([] { if (autostart()) set_autostart(true); }).detach();
    std::thread counter(count_frames);
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
    g_quit = true;
    counter.join();
    log_line(L"end");
    return 0;
}
