// Moves one path to the Windows Recycle Bin, undoable for the user.
// Uses IFileOperation so paths past MAX_PATH can be recycled too.
// Returns 0 on success, a Win32/HRESULT error code otherwise, -1 if aborted.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define UNICODE
#define _UNICODE
#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <objbase.h>
#include <string.h>
#include <wchar.h>
#include <stdlib.h>
#include <ctype.h>

// Fixed GUIDs keep the build independent of uuid.lib.
static const CLSID VEIN_CLSID_FileOperation = {
    0x3ad05575, 0x8857, 0x4850, {0x92, 0x77, 0x11, 0xb8, 0x5b, 0xdb, 0x8e, 0x09}};
static const IID VEIN_IID_IFileOperation = {
    0x947aab5f, 0x0a5c, 0x4c13, {0xb4, 0xd6, 0x4b, 0xf7, 0x83, 0x6f, 0xc9, 0xf8}};
static const IID VEIN_IID_IShellItem = {
    0x43826d1e, 0xe718, 0x42ee, {0xbc, 0x55, 0xa1, 0xe2, 0x61, 0xc3, 0x7b, 0xfe}};
static const IID VEIN_IID_IShellFolder = {
    0x000214e6, 0x0000, 0x0000, {0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};

static wchar_t *vein_long_path(const wchar_t *path) {
    size_t n = wcslen(path);
    if (n < 240) return NULL;
    if (n >= 4 && path[0] == L'\\' && path[1] == L'\\' &&
        (path[2] == L'?' || path[2] == L'.')) return NULL;
    if (n < 3 || path[1] != L':' || (path[2] != L'\\' && path[2] != L'/')) return NULL;
    wchar_t *out = (wchar_t *)malloc((n + 5) * sizeof(wchar_t));
    if (!out) return NULL;
    memcpy(out, L"\\\\?\\", 4 * sizeof(wchar_t));
    memcpy(out + 4, path, (n + 1) * sizeof(wchar_t));
    return out;
}

// Builds an IShellItem for a path longer than MAX_PATH by walking the directory chain
// one relative PIDL at a time; the Shell's parsing entry point rejects \\?\ paths.
static HRESULT vein_deep_item(const wchar_t *path, IShellItem **out) {
    *out = NULL;
    const wchar_t *p = path;
    if (wcsncmp(p, L"\\\\?\\", 4) == 0) {
        p += 4;
        if (wcsncmp(p, L"UNC\\", 4) == 0) return E_INVALIDARG;
    }
    if (!(isalpha((unsigned char)p[0]) && p[1] == L':' && (p[2] == L'\\' || p[2] == L'/'))) {
        return E_INVALIDARG;
    }
    IShellFolder *folder = NULL;
    HRESULT hr = SHGetDesktopFolder(&folder);
    if (FAILED(hr) || !folder) return FAILED(hr) ? hr : E_FAIL;
    IShellItem *result = NULL;
    const wchar_t *q = p;
    while (SUCCEEDED(hr)) {
        while (*q == L'\\' || *q == L'/') q++;
        if (!*q) break;
        const wchar_t *end = q;
        while (*end && *end != L'\\' && *end != L'/') end++;
        size_t len = (size_t)(end - q);
        if (len == 0 || len >= 260) { hr = E_INVALIDARG; break; }
        wchar_t name[300];
        for (size_t i = 0; i < len; i++) name[i] = (q[i] == L'/') ? L'\\' : q[i];
        name[len] = 0;
        ULONG eaten = 0;
        PIDLIST_RELATIVE child = NULL;
        hr = folder->lpVtbl->ParseDisplayName(folder, NULL, NULL, name, &eaten, &child, NULL);
        if (FAILED(hr) || !child) { hr = FAILED(hr) ? hr : E_FAIL; break; }
        const wchar_t *rest = end;
        while (*rest == L'\\' || *rest == L'/') rest++;
        if (*rest) {
            IShellFolder *next_folder = NULL;
            hr = folder->lpVtbl->BindToObject(folder, child, NULL, &VEIN_IID_IShellFolder, (void **)&next_folder);
            CoTaskMemFree(child);
            if (FAILED(hr) || !next_folder) {
                hr = FAILED(hr) ? hr : E_FAIL;
                break;
            }
            folder->lpVtbl->Release(folder);
            folder = next_folder;
            q = rest;
            continue;
        }
        hr = SHCreateItemWithParent(NULL, folder, child, &VEIN_IID_IShellItem, (void **)&result);
        CoTaskMemFree(child);
        break;
    }
    folder->lpVtbl->Release(folder);
    if (SUCCEEDED(hr) && !result) hr = E_FAIL;
    if (FAILED(hr)) return hr;
    *out = result;
    return S_OK;
}

static HRESULT vein_shell_item(const wchar_t *path, IShellItem **out) {
    *out = NULL;
    HRESULT hr = SHCreateItemFromParsingName(path, NULL, &VEIN_IID_IShellItem, (void **)out);
    if (SUCCEEDED(hr) && *out) return hr;
    return vein_deep_item(path, out);
}

static int vein_error_code(HRESULT hr) {
    if (hr == HRESULT_FROM_WIN32(ERROR_CANCELLED) || hr == E_ABORT) return -1;
    if (HRESULT_FACILITY(hr) == FACILITY_WIN32) return (int)HRESULT_CODE(hr);
    return (int)hr;
}

int blood_vein_recycle(const wchar_t *path) {
    if (!path || !path[0]) return -2;
    wchar_t *prefixed = vein_long_path(path);
    const wchar_t *use = prefixed ? prefixed : path;

    HRESULT init = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    BOOL did_init = SUCCEEDED(init);

    IFileOperation *op = NULL;
    IShellItem *item = NULL;
    HRESULT hr = CoCreateInstance(&VEIN_CLSID_FileOperation, NULL, CLSCTX_INPROC_SERVER,
                                  &VEIN_IID_IFileOperation, (void **)&op);
    if (SUCCEEDED(hr) && op) {
        DWORD flags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI | FOF_WANTNUKEWARNING;
        hr = op->lpVtbl->SetOperationFlags(op, flags);
        if (SUCCEEDED(hr)) {
            hr = vein_shell_item(use, &item);
        }
        if (SUCCEEDED(hr) && item) {
            hr = op->lpVtbl->DeleteItem(op, item, NULL);
            if (SUCCEEDED(hr)) hr = op->lpVtbl->PerformOperations(op);
        }
        if (SUCCEEDED(hr)) {
            BOOL aborted = FALSE;
            if (SUCCEEDED(op->lpVtbl->GetAnyOperationsAborted(op, &aborted)) && aborted) hr = E_ABORT;
        }
    } else if (SUCCEEDED(hr)) {
        hr = E_FAIL;
    }

    if (item) item->lpVtbl->Release(item);
    if (op) op->lpVtbl->Release(op);
    if (did_init) CoUninitialize();
    if (prefixed) free(prefixed);
    return SUCCEEDED(hr) ? 0 : vein_error_code(hr);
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
