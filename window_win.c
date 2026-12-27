/// Windows chrome for Vein: branded DWM caption colors and app icon, and GUI-subsystem linkage.
/// The window shell (pkg/ui/win/shell_win.c) only applies the generic immersive dark caption; this
/// runs right after the window opens so the title bar matches the warm Vein palette.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#include <windows.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <stdint.h>
#include <wchar.h>

#if defined(_MSC_VER)
#pragma comment(linker, "/subsystem:windows")
#pragma comment(linker, "/entry:mainCRTStartup")
#endif

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif
#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE_BEFORE_20H1
#define DWMWA_USE_IMMERSIVE_DARK_MODE_BEFORE_20H1 19
#endif
#ifndef DWMWA_BORDER_COLOR
#define DWMWA_BORDER_COLOR 34
#endif
#ifndef DWMWA_CAPTION_COLOR
#define DWMWA_CAPTION_COLOR 35
#endif
#ifndef DWMWA_TEXT_COLOR
#define DWMWA_TEXT_COLOR 36
#endif

#define VEIN_CAPTION_R 0x0b
#define VEIN_CAPTION_G 0x08
#define VEIN_CAPTION_B 0x09
#define VEIN_TEXT_R 0xf4
#define VEIN_TEXT_G 0xea
#define VEIN_TEXT_B 0xe4
#define VEIN_BORDER_R 0x2a
#define VEIN_BORDER_G 0x21
#define VEIN_BORDER_B 0x23

static BOOL CALLBACK vein_find_window(HWND hwnd, LPARAM lp) {
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid != GetCurrentProcessId()) return TRUE;
    wchar_t cls[64];
    if (GetClassNameW(hwnd, cls, (int)(sizeof(cls) / sizeof(cls[0]))) > 0 &&
        wcscmp(cls, L"BloodUiWindowClass") == 0) {
        *(HWND *)lp = hwnd;
        return FALSE;
    }
    return TRUE;
}

/// True when the current process token is elevated, so $MFT can be read directly.
int blood_vein_is_elevated(void) {
    HANDLE token = NULL;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) return 0;
    TOKEN_ELEVATION elev;
    DWORD size = 0;
    int out = 0;
    if (GetTokenInformation(token, TokenElevation, &elev, (DWORD)sizeof(elev), &size)) {
        out = elev.TokenIsElevated ? 1 : 0;
    }
    CloseHandle(token);
    return out;
}

/// The app's top-level window, or NULL before it exists.
HWND blood_vein_main_window(void) {
    HWND hwnd = NULL;
    EnumWindows(vein_find_window, (LPARAM)&hwnd);
    return hwnd;
}

static void vein_set_icon(HWND hwnd) {
    wchar_t dir[MAX_PATH * 4];
    DWORD n = GetModuleFileNameW(NULL, dir, (DWORD)(sizeof(dir) / sizeof(dir[0])));
    if (n == 0 || n >= (DWORD)(sizeof(dir) / sizeof(dir[0]))) return;
    wchar_t *slash = wcsrchr(dir, L'\\');
    if (!slash) return;
    *(slash + 1) = 0;

    static const wchar_t *const candidates[] = { L"vein.ico", L"installer\\assets\\vein.ico" };
    wchar_t path[MAX_PATH * 4];
    for (int i = 0; i < 2; i++) {
        if (wcslen(dir) + wcslen(candidates[i]) + 1 >= sizeof(path) / sizeof(path[0])) continue;
        wcscpy_s(path, sizeof(path) / sizeof(path[0]), dir);
        wcscat_s(path, sizeof(path) / sizeof(path[0]), candidates[i]);
        if (GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES) continue;

        HICON big_icon = (HICON)LoadImageW(NULL, path, IMAGE_ICON,
            GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_LOADFROMFILE);
        HICON small_icon = (HICON)LoadImageW(NULL, path, IMAGE_ICON,
            GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_LOADFROMFILE);
        if (big_icon) SendMessageW(hwnd, WM_SETICON, (WPARAM)ICON_BIG, (LPARAM)big_icon);
        if (small_icon) SendMessageW(hwnd, WM_SETICON, (WPARAM)ICON_SMALL, (LPARAM)small_icon);
        if (big_icon || small_icon) return;
    }
}

/// Applies Vein's caption colors (Windows 11) and dark caption fallback (Windows 10), plus the
/// droplet window icon. Returns 1 when the app window was found and styled, 0 otherwise.
int32_t blood_vein_brand_window(void) {
    HWND hwnd = NULL;
    EnumWindows(vein_find_window, (LPARAM)&hwnd);
    if (!hwnd) return 0;

    BOOL dark = TRUE;
    (void)DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof(dark));
    (void)DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE_BEFORE_20H1, &dark, sizeof(dark));

    COLORREF caption = RGB(VEIN_CAPTION_R, VEIN_CAPTION_G, VEIN_CAPTION_B);
    COLORREF text = RGB(VEIN_TEXT_R, VEIN_TEXT_G, VEIN_TEXT_B);
    COLORREF border = RGB(VEIN_BORDER_R, VEIN_BORDER_G, VEIN_BORDER_B);
    (void)DwmSetWindowAttribute(hwnd, DWMWA_CAPTION_COLOR, &caption, sizeof(caption));
    (void)DwmSetWindowAttribute(hwnd, DWMWA_TEXT_COLOR, &text, sizeof(text));
    (void)DwmSetWindowAttribute(hwnd, DWMWA_BORDER_COLOR, &border, sizeof(border));

    vein_set_icon(hwnd);
    SetWindowPos(hwnd, NULL, 0, 0, 0, 0,
        SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    return 1;
}

static WNDPROC vein_old_proc = NULL;
static wchar_t vein_drop_path[32768];
static volatile LONG vein_drop_ready = 0;

static LRESULT CALLBACK vein_drop_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_DROPFILES) {
        HDROP drop = (HDROP)wParam;
        UINT count = DragQueryFileW(drop, 0xFFFFFFFFu, NULL, 0);
        if (count > 0) {
            UINT len = DragQueryFileW(drop, 0, vein_drop_path,
                (UINT)(sizeof(vein_drop_path) / sizeof(vein_drop_path[0])));
            if (len > 0 && len < (UINT)(sizeof(vein_drop_path) / sizeof(vein_drop_path[0]))) {
                InterlockedExchange(&vein_drop_ready, 1);
            }
        }
        DragFinish(drop);
        return 0;
    }
    return CallWindowProcW(vein_old_proc, hwnd, msg, wParam, lParam);
}

/// Lets the user drop a folder onto the window. Must run after the window is open.
int32_t blood_vein_enable_drops(void) {
    HWND hwnd = blood_vein_main_window();
    if (!hwnd) return 0;
    DragAcceptFiles(hwnd, TRUE);
#ifndef WM_COPYGLOBALDATA
#define WM_COPYGLOBALDATA 0x0049
#endif
#ifndef MSGFLT_ALLOW
#define MSGFLT_ALLOW 1
#endif
    (void)ChangeWindowMessageFilterEx(hwnd, WM_DROPFILES, MSGFLT_ALLOW, NULL);
    (void)ChangeWindowMessageFilterEx(hwnd, WM_COPYGLOBALDATA, MSGFLT_ALLOW, NULL);
    if (!vein_old_proc) {
        vein_old_proc = (WNDPROC)SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)vein_drop_proc);
    }
    return vein_old_proc ? 1 : 0;
}

int32_t blood_vein_has_drop(void) {
    return InterlockedCompareExchange(&vein_drop_ready, 0, 0) != 0 ? 1 : 0;
}

/// Copies the most recently dropped folder path into `out` and clears it.
/// Returns the length written, or 0 when no drop is waiting.
int32_t blood_vein_take_drop(wchar_t *out, int cap) {
    if (!out || cap <= 1) return 0;
    if (InterlockedCompareExchange(&vein_drop_ready, 0, 0) == 0) return 0;
    size_t len = wcslen(vein_drop_path);
    if (len >= (size_t)cap) len = (size_t)cap - 1;
    memcpy(out, vein_drop_path, len * sizeof(wchar_t));
    out[len] = 0;
    InterlockedExchange(&vein_drop_ready, 0);
    return (int32_t)len;
}
