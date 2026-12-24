// Moves one path to the Windows Recycle Bin, undoable for the user.
// Returns 0 on success, a Win32/SHFileOperation error code otherwise, -1 if aborted.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <shellapi.h>
#include <objbase.h>
#include <string.h>
#include <wchar.h>

int blood_vein_recycle(const wchar_t *path) {
    if (!path || !path[0]) return -2;
    size_t n = wcslen(path);
    wchar_t *from = (wchar_t *)CoTaskMemAlloc((n + 2) * sizeof(wchar_t));
    if (!from) return -3;
    memcpy(from, path, n * sizeof(wchar_t));
    from[n] = L'\0';
    from[n + 1] = L'\0'; // SHFileOperation wants a double-NUL terminated list.

    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    BOOL did_init = SUCCEEDED(hr);
    SHFILEOPSTRUCTW op;
    memset(&op, 0, sizeof(op));
    op.wFunc = FO_DELETE;
    op.pFrom = from;
    op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI | FOF_WANTNUKEWARNING;
    int r = SHFileOperationW(&op);
    if (did_init) CoUninitialize();
    CoTaskMemFree(from);
    // SHFileOperation returns its own error code (0x71 cancelled, 0x78 unable to recycle, ...).
    if (r != 0) return r;
    if (op.fAnyOperationsAborted) return -1;
    return 0;
}

// Lists fixed local drives as a double-NUL terminated UTF-16 multi-string.
// Returns the number of UTF-16 units written before the final NUL.
int blood_vein_fixed_drives(wchar_t *out, int cap) {
    wchar_t all[512];
    DWORD n = GetLogicalDriveStringsW(511, all);
    if (n == 0 || n >= 511 || cap < 8) return 0;
    int w = 0;
    for (const wchar_t *p = all; *p; p += wcslen(p) + 1) {
        if (GetDriveTypeW(p) != DRIVE_FIXED) continue;
        int len = (int)wcslen(p);
        if (w + len + 2 >= cap) break;
        memcpy(out + w, p, (len + 1) * sizeof(wchar_t));
        w += len + 1;
    }
    if (w == 0) return 0;
    out[w] = 0;
    return w;
}
