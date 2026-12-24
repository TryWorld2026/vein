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
    op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
    int r = SHFileOperationW(&op);
    DWORD err = GetLastError();
    if (did_init) CoUninitialize();
    CoTaskMemFree(from);
    if (r != 0) return err ? (int)err : r;
    if (op.fAnyOperationsAborted) return -1;
    return 0;
}
