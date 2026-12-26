// Moves one path to the Windows Recycle Bin, undoable for the user.
// Uses IFileOperation so paths past MAX_PATH can be recycled too.
// Returns 0 on success, a Win32/HRESULT error code otherwise; -1 when the user
// cancelled, -2 when the path changed or vanished, -3 when the Shell aborted
// without saying why (usually a protected file inside the folder).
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
#include <stdint.h>
#include <ctype.h>
#include <winreg.h>

// The window helper owns the top-level HWND; it is linked from window_win.c.
extern HWND blood_vein_main_window(void);

// Fixed GUIDs keep the build independent of uuid.lib.
static const CLSID VEIN_CLSID_FileOperation = {
    0x3ad05575, 0x8857, 0x4850, {0x92, 0x77, 0x11, 0xb8, 0x5b, 0xdb, 0x8e, 0x09}};
static const IID VEIN_IID_IFileOperation = {
    0x947aab5f, 0x0a5c, 0x4c13, {0xb4, 0xd6, 0x4b, 0xf7, 0x83, 0x6f, 0xc9, 0xf8}};
static const IID VEIN_IID_IShellItem = {
    0x43826d1e, 0xe718, 0x42ee, {0xbc, 0x55, 0xa1, 0xe2, 0x61, 0xc3, 0x7b, 0xfe}};
static const IID VEIN_IID_IShellFolder = {
    0x000214e6, 0x0000, 0x0000, {0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};
static const CLSID VEIN_CLSID_FileOpenDialog = {
    0xdc1c5a9c, 0xe88a, 0x4dde, {0xa5, 0xa1, 0x60, 0xf8, 0x2a, 0x20, 0xae, 0xf7}};
static const IID VEIN_IID_IFileOpenDialog = {
    0xd57c7288, 0xd4ad, 0x4768, {0xbe, 0x02, 0x9d, 0x96, 0x95, 0x32, 0xd9, 0x60}};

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
    if (hr == HRESULT_FROM_WIN32(ERROR_CANCELLED)) return -1;
    if (hr == E_ABORT) return -3;
    if (HRESULT_FACILITY(hr) == FACILITY_WIN32) return (int)HRESULT_CODE(hr);
    return (int)hr;
}

// Asks Windows whether this user may delete the path itself, the same check
// Explorer makes before moving it to the Recycle Bin. Without it, IFileOperation
// silently aborts a protected folder and the UI can only guess why. Returns 0
// when the path looks deletable or the check is inconclusive.
static int vein_delete_check(const wchar_t *path) {
    DWORD attrs = GetFileAttributesW(path);
    if (attrs == INVALID_FILE_ATTRIBUTES) {
        DWORD err = GetLastError();
        return (err == ERROR_FILE_NOT_FOUND || err == ERROR_PATH_NOT_FOUND) ? -2 : 0;
    }
    // Links are removed as links, so let the Shell check their own parent.
    if ((attrs & FILE_ATTRIBUTE_REPARSE_POINT) != 0) return 0;
    HANDLE h = CreateFileW(path, DELETE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        DWORD err = GetLastError();
        if (err == ERROR_ACCESS_DENIED) return ERROR_ACCESS_DENIED;
        if (err == ERROR_SHARING_VIOLATION) return ERROR_SHARING_VIOLATION;
        if (err == ERROR_FILE_NOT_FOUND || err == ERROR_PATH_NOT_FOUND) return -2;
        return 0;
    }
    CloseHandle(h);
    return 0;
}

int blood_vein_recycle(const wchar_t *path) {
    if (!path || !path[0]) return -2;
    wchar_t *prefixed = vein_long_path(path);
    const wchar_t *use = prefixed ? prefixed : path;

    int denied = vein_delete_check(use);
    if (denied != 0) {
        if (prefixed) free(prefixed);
        return denied;
    }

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

// Opens another Vein window on `root` with administrator rights so a folder
// protected by Program Files ACLs can be moved to the Recycle Bin. Returns 0
// once the elevated window was started, or the Win32 error (1223 when the user
// dismissed the UAC prompt).
int blood_vein_elevate_reopen(const wchar_t *root) {
    if (!root || !root[0]) return ERROR_INVALID_PARAMETER;
    wchar_t exe[MAX_PATH];
    DWORD n = GetModuleFileNameW(NULL, exe, MAX_PATH);
    if (n == 0) return (int)GetLastError();
    if (n >= MAX_PATH) return ERROR_FILENAME_EXCED_RANGE;

    // Quote the path for CommandLineToArgvW; backslashes before the closing
    // quote must be doubled, or a root like D:\ would escape the quote.
    size_t len = wcslen(root);
    size_t trailing = 0;
    while (trailing < len && root[len - 1 - trailing] == L'\\') trailing++;
    wchar_t *params = (wchar_t *)malloc((len + 2 * trailing + 4) * sizeof(wchar_t));
    if (!params) return ERROR_NOT_ENOUGH_MEMORY;
    params[0] = L'"';
    memcpy(params + 1, root, len * sizeof(wchar_t));
    for (size_t i = 0; i < 2 * trailing + 1; i++) params[1 + len + i] = L'\\';
    params[1 + len + 2 * trailing + 1] = L'"';
    params[1 + len + 2 * trailing + 2] = 0;

    SHELLEXECUTEINFOW sei;
    ZeroMemory(&sei, sizeof(sei));
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI;
    sei.lpVerb = L"runas";
    sei.lpFile = exe;
    sei.lpParameters = params;
    sei.nShow = SW_SHOWNORMAL;
    int code = 0;
    if (!ShellExecuteExW(&sei)) {
        DWORD err = GetLastError();
        code = err ? (int)err : 1;
    }
    free(params);
    return code;
}

// Lists local fixed, removable and RAM drives as a double-NUL terminated UTF-16 multi-string.
// Returns the number of UTF-16 units written before the final NUL.
int blood_vein_fixed_drives(wchar_t *out, int cap) {
    wchar_t all[512];
    DWORD n = GetLogicalDriveStringsW(511, all);
    if (n == 0 || n >= 511 || cap < 8) return 0;
    int w = 0;
    for (const wchar_t *p = all; *p; p += wcslen(p) + 1) {
        DWORD kind = GetDriveTypeW(p);
        if (kind != DRIVE_FIXED && kind != DRIVE_REMOVABLE && kind != DRIVE_RAMDISK) continue;
        int len = (int)wcslen(p);
        if (w + len + 2 >= cap) break;
        memcpy(out + w, p, (len + 1) * sizeof(wchar_t));
        w += len + 1;
    }
    if (w == 0) return 0;
    out[w] = 0;
    return w;
}

// Returns the current Recycle Bin contents in bytes and items; 0 on success, an HRESULT otherwise.
int blood_vein_recycle_bin_info(uint64_t *bytes, uint64_t *items) {
    if (!bytes || !items) return E_INVALIDARG;
    SHQUERYRBINFO info;
    ZeroMemory(&info, sizeof(info));
    info.cbSize = sizeof(info);
    HRESULT hr = SHQueryRecycleBinW(NULL, &info);
    if (SUCCEEDED(hr)) {
        *bytes = info.i64Size > 0 ? (uint64_t)info.i64Size : 0;
        *items = info.i64NumItems > 0 ? (uint64_t)info.i64NumItems : 0;
    }
    return (int)hr;
}

// Empties every drive's Recycle Bin without asking again: the window already confirmed.
// Returns S_OK (0) or an HRESULT error.
int blood_vein_empty_recycle_bin(void) {
    HRESULT init = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    int uninit = SUCCEEDED(init);
    if (FAILED(init) && init != RPC_E_CHANGED_MODE) return (int)init;
    HRESULT hr = SHEmptyRecycleBinW(NULL, NULL, SHERB_NOCONFIRMATION | SHERB_NOPROGRESSUI | SHERB_NOSOUND);
    if (uninit) CoUninitialize();
    return (int)hr;
}

// Opens the Recycle Bin in Explorer. Returns 0 on success.
int blood_vein_open_recycle_bin(void) {
    INT_PTR r = (INT_PTR)ShellExecuteW(NULL, L"open", L"shell:RecycleBinFolder", NULL, NULL, SW_SHOWNORMAL);
    return r > 32 ? 0 : (r != 0 ? (int)r : 1);
}

// Shows the modern folder picker. Writes a NUL-terminated path and returns 0, -1 on cancel,
// or an HRESULT/Win32 error code. `cap` is the output buffer in UTF-16 units.
int blood_vein_pick_folder(wchar_t *out, int cap) {
    if (!out || cap <= 0) return ERROR_INVALID_PARAMETER;
    out[0] = 0;
    HRESULT init = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    int uninit = SUCCEEDED(init);
    if (FAILED(init) && init != RPC_E_CHANGED_MODE) return (int)init;

    IFileOpenDialog *dialog = NULL;
    HRESULT hr = CoCreateInstance(&VEIN_CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER,
        &VEIN_IID_IFileOpenDialog, (void **)&dialog);
    if (FAILED(hr) || !dialog) {
        if (uninit) CoUninitialize();
        return FAILED(hr) ? (int)hr : E_FAIL;
    }

    DWORD options = 0;
    if (SUCCEEDED(dialog->lpVtbl->GetOptions(dialog, &options))) {
        options |= FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST;
        (void)dialog->lpVtbl->SetOptions(dialog, options);
    }
    (void)dialog->lpVtbl->SetTitle(dialog, L"选择文件夹 / Choose folder");

    int result = 0;
    hr = dialog->lpVtbl->Show(dialog, blood_vein_main_window());
    if (hr == HRESULT_FROM_WIN32(ERROR_CANCELLED)) {
        result = -1;
    } else if (FAILED(hr)) {
        result = (int)hr;
    } else {
        IShellItem *item = NULL;
        hr = dialog->lpVtbl->GetResult(dialog, &item);
        if (SUCCEEDED(hr) && item) {
            PWSTR path = NULL;
            hr = item->lpVtbl->GetDisplayName(item, SIGDN_FILESYSPATH, &path);
            if (SUCCEEDED(hr) && path) {
                size_t len = wcslen(path);
                if (len == 0 || len >= (size_t)cap) result = ERROR_BUFFER_OVERFLOW;
                else memcpy(out, path, (len + 1) * sizeof(wchar_t));
                CoTaskMemFree(path);
            } else {
                result = FAILED(hr) ? (int)hr : E_FAIL;
            }
            item->lpVtbl->Release(item);
        } else {
            result = FAILED(hr) ? (int)hr : E_FAIL;
        }
    }
    dialog->lpVtbl->Release(dialog);
    if (uninit) CoUninitialize();
    return result;
}

// Adds or removes "Open with Vein" for folders and folder backgrounds in the current user's
// Explorer context menu. Returns 0 or a Win32 error code.
int blood_vein_context_menu(int install) {
    static const wchar_t *keys[] = {
        L"Software\\Classes\\Directory\\shell\\Vein",
        L"Software\\Classes\\Directory\\Background\\shell\\Vein"
    };
    if (!install) {
        int first = 0;
        for (int i = 0; i < 2; i++) {
            LONG r = RegDeleteTreeW(HKEY_CURRENT_USER, keys[i]);
            if (r != ERROR_SUCCESS && r != ERROR_FILE_NOT_FOUND && r != ERROR_PATH_NOT_FOUND && first == 0) first = (int)r;
        }
        return first;
    }
    wchar_t exe[MAX_PATH * 4];
    DWORD n = GetModuleFileNameW(NULL, exe, (DWORD)(sizeof(exe) / sizeof(exe[0])));
    if (n == 0) return (int)GetLastError();
    if (n >= (DWORD)(sizeof(exe) / sizeof(exe[0]))) return ERROR_INSUFFICIENT_BUFFER;
    wchar_t icon[MAX_PATH * 4 + 16];
    wchar_t folder_cmd[MAX_PATH * 4 + 32];
    wchar_t back_cmd[MAX_PATH * 4 + 32];
    if (swprintf(icon, sizeof(icon) / sizeof(icon[0]), L"\"%ls\",0", exe) < 0) return ERROR_BUFFER_OVERFLOW;
    if (swprintf(folder_cmd, sizeof(folder_cmd) / sizeof(folder_cmd[0]), L"\"%ls\" \"%%1\"", exe) < 0) return ERROR_BUFFER_OVERFLOW;
    if (swprintf(back_cmd, sizeof(back_cmd) / sizeof(back_cmd[0]), L"\"%ls\" \"%%V\"", exe) < 0) return ERROR_BUFFER_OVERFLOW;
    const wchar_t *title = L"Open with Vein";
    const wchar_t *commands[2] = {folder_cmd, back_cmd};
    int first = 0;
    for (int i = 0; i < 2; i++) {
        LONG r = RegSetKeyValueW(HKEY_CURRENT_USER, keys[i], NULL, REG_SZ, title,
            (DWORD)((wcslen(title) + 1) * sizeof(wchar_t)));
        if (r == ERROR_SUCCESS) {
            r = RegSetKeyValueW(HKEY_CURRENT_USER, keys[i], L"Icon", REG_SZ, icon,
                (DWORD)((wcslen(icon) + 1) * sizeof(wchar_t)));
        }
        wchar_t cmdkey[256];
        if (r == ERROR_SUCCESS) {
            if (swprintf(cmdkey, sizeof(cmdkey) / sizeof(cmdkey[0]), L"%ls\\command", keys[i]) < 0) {
                r = ERROR_BUFFER_OVERFLOW;
            } else {
                r = RegSetKeyValueW(HKEY_CURRENT_USER, cmdkey, NULL, REG_SZ, commands[i],
                    (DWORD)((wcslen(commands[i]) + 1) * sizeof(wchar_t)));
            }
        }
        if (r != ERROR_SUCCESS && first == 0) first = (int)r;
    }
    return first;
}
