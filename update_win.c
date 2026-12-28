// Self-update for Vein: looks up the latest GitHub release, downloads the installer and
// SHA256SUMS.txt, verifies SHA-256, and starts the verified silent installer.
// No Authenticode signature is claimed: integrity comes from the pinned HTTPS release.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define UNICODE
#define _UNICODE
#define _WIN32_WINNT 0x0602
#include <windows.h>
#include <winver.h>
#include <winhttp.h>
#include <bcrypt.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#ifndef WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY
#define WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY 4
#endif
#define VEIN_DOWNLOAD_ROOT L"/TryWorld2026/vein/releases/download/"

static wchar_t g_installer[1024];
static unsigned char g_expected[32];
static int g_prepared = 0;

static int vein_validate_tag(const wchar_t *tag, wchar_t *version, size_t cap) {
    if (!tag || !tag[0]) return -1;
    const wchar_t *p = tag;
    if (*p == L'v' || *p == L'V') p++;
    size_t n = 0;
    int digits = 0, dots = 0;
    while (*p) {
        if (*p >= L'0' && *p <= L'9') digits++;
        else if (*p == L'.') dots++;
        else return -1;
        if (n + 1 >= cap) return -1;
        version[n++] = *p++;
    }
    version[n] = 0;
    if (digits == 0 || dots == 0 || dots > 3) return -1;
    return 0;
}

// Reads the running executable's fixed file version. The release build stamps it.
int32_t blood_vein_self_version(wchar_t *out, int32_t cap) {
    if (!out || cap <= 1) return -1;
    wchar_t path[1024];
    DWORD n = GetModuleFileNameW(NULL, path, (DWORD)(sizeof(path) / sizeof(path[0])));
    if (n == 0 || n >= (DWORD)(sizeof(path) / sizeof(path[0]))) return -2;
    DWORD ignored = 0;
    DWORD size = GetFileVersionInfoSizeW(path, &ignored);
    if (size == 0) return -3;
    void *block = malloc(size);
    if (!block) return -4;
    int rc = -5;
    if (GetFileVersionInfoW(path, 0, size, block)) {
        VS_FIXEDFILEINFO *info = NULL;
        UINT info_len = 0;
        if (VerQueryValueW(block, L"\\", (void **)&info, &info_len) && info && info_len >= sizeof(VS_FIXEDFILEINFO) &&
            info->dwSignature == 0xFEEF04BD) {
            unsigned major = HIWORD(info->dwProductVersionMS);
            unsigned minor = LOWORD(info->dwProductVersionMS);
            unsigned patch = HIWORD(info->dwProductVersionLS);
            unsigned build = LOWORD(info->dwProductVersionLS);
            if (build != 0) swprintf(out, (size_t)cap, L"%u.%u.%u.%u", major, minor, patch, build);
            else swprintf(out, (size_t)cap, L"%u.%u.%u", major, minor, patch);
            rc = 0;
        }
    }
    free(block);
    return rc;
}

static HINTERNET vein_session(void) {
    HINTERNET session = WinHttpOpen(L"Vein-Updater/1.0", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                    WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) {
        session = WinHttpOpen(L"Vein-Updater/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                              WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    }
    if (session) WinHttpSetTimeouts(session, 10000, 10000, 20000, 30000);
    return session;
}

static HINTERNET vein_open(HINTERNET session, const wchar_t *path) {
    HINTERNET connect = WinHttpConnect(session, L"github.com", INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!connect) return NULL;
    HINTERNET request = WinHttpOpenRequest(connect, L"GET", path, NULL, WINHTTP_NO_REFERER,
                                           WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    if (!request) { WinHttpCloseHandle(connect); return NULL; }
    // Keep no secret headers here; redirects are followed without credentials.
    WinHttpAddRequestHeaders(request, L"User-Agent: Vein-Updater\r\nAccept: */*\r\nCache-Control: no-cache\r\n",
                             (DWORD)-1, WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE);
    if (!WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
        !WinHttpReceiveResponse(request, NULL)) {
        WinHttpCloseHandle(request);
        WinHttpCloseHandle(connect);
        return NULL;
    }
    return request;
}

static int vein_status(HINTERNET request) {
    DWORD status = 0;
    DWORD len = sizeof(status);
    if (!WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX, &status, &len, WINHTTP_NO_HEADER_INDEX)) {
        return -1;
    }
    return (int)status;
}

static LONG vein_nt(NTSTATUS status) { return (LONG)status; }

// Release signing key (ECDSA P-256). The matching private key exists only in the
// release workflow's VEIN_SIGNING_KEY secret; SHA256SUMS.txt.sig must verify with it.
static const unsigned char VEIN_SUMS_X[32] = {
    0xab,0xa0,0x97,0xe0,0x67,0xd2,0x36,0x33,0x70,0x30,0x03,0x34,0x3c,0x32,0x13,0xad,
    0x35,0x5b,0x8a,0x4e,0xb8,0x43,0x52,0x0a,0x50,0xba,0xa0,0xe9,0x2c,0x63,0x7b,0x5b
};
static const unsigned char VEIN_SUMS_Y[32] = {
    0xf7,0x5d,0x82,0xab,0xfc,0xbc,0x31,0x67,0x6d,0x15,0x29,0x46,0x0d,0xc1,0x5d,0x1f,
    0xa2,0x4b,0x24,0x6a,0x88,0xc9,0x49,0x5b,0xd2,0x06,0xa9,0x8d,0xad,0xc4,0xfb,0x1d
};

static int vein_sha256_mem(const unsigned char *data, size_t len, unsigned char out[32]) {
    BCRYPT_ALG_HANDLE alg = NULL;
    BCRYPT_HASH_HANDLE hash = NULL;
    int rc = -1;
    if (vein_nt(BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, NULL, 0)) < 0) return -1;
    if (vein_nt(BCryptCreateHash(alg, &hash, NULL, 0, NULL, 0, 0)) >= 0) {
        size_t done = 0;
        int ok = 1;
        while (done < len) {
            ULONG part = (ULONG)((len - done) > 0x10000000u ? 0x10000000u : (len - done));
            if (vein_nt(BCryptHashData(hash, (PUCHAR)(data + done), part, 0)) < 0) { ok = 0; break; }
            done += part;
        }
        if (ok && vein_nt(BCryptFinishHash(hash, out, 32, 0)) >= 0) rc = 0;
    }
    if (hash) BCryptDestroyHash(hash);
    BCryptCloseAlgorithmProvider(alg, 0);
    return rc;
}

// OpenSSL emits an ECDSA signature as DER SEQUENCE { INTEGER r, INTEGER s }; CNG
// verifies fixed-width r || s for P-256.
static int vein_der_to_raw(const unsigned char *sig, size_t len, unsigned char out[64]) {
    if (len < 8 || sig[0] != 0x30 || (sig[1] & 0x80)) return -1;
    size_t seq = sig[1];
    if (seq + 2 > len) return -1;
    size_t pos = 2;
    const unsigned char *parts[2] = { NULL, NULL };
    size_t sizes[2] = { 0, 0 };
    for (int i = 0; i < 2; i++) {
        if (pos + 2 > 2 + seq || sig[pos] != 0x02) return -1;
        size_t n = sig[pos + 1];
        pos += 2;
        if (n == 0 || pos + n > 2 + seq) return -1;
        const unsigned char *p = sig + pos;
        while (n > 0 && *p == 0) { p++; n--; }
        if (n == 0 || n > 32) return -1;
        parts[i] = p;
        sizes[i] = n;
        pos = (size_t)(p - sig) + n;
    }
    memset(out, 0, 64);
    memcpy(out + 32 - sizes[0], parts[0], sizes[0]);
    memcpy(out + 64 - sizes[1], parts[1], sizes[1]);
    return 0;
}

static int vein_verify_sums_signature(const char *data, size_t len, const unsigned char *sig, size_t sig_len) {
    unsigned char hash[32];
    unsigned char raw[64];
    if (vein_sha256_mem((const unsigned char *)data, len, hash) != 0) return -1;
    if (vein_der_to_raw(sig, sig_len, raw) != 0) return -1;
    BCRYPT_ALG_HANDLE alg = NULL;
    BCRYPT_KEY_HANDLE key = NULL;
    unsigned char blob[8 + 64];
    DWORD magic = BCRYPT_ECDSA_PUBLIC_P256_MAGIC, cb = 32;
    memcpy(blob, &magic, 4);
    memcpy(blob + 4, &cb, 4);
    memcpy(blob + 8, VEIN_SUMS_X, 32);
    memcpy(blob + 40, VEIN_SUMS_Y, 32);
    int ok = 0;
    if (vein_nt(BCryptOpenAlgorithmProvider(&alg, BCRYPT_ECDSA_P256_ALGORITHM, NULL, 0)) >= 0 &&
        vein_nt(BCryptImportKeyPair(alg, NULL, BCRYPT_ECCPUBLIC_BLOB, &key, blob, (ULONG)sizeof(blob), 0)) >= 0 &&
        vein_nt(BCryptVerifySignature(key, NULL, hash, 32, raw, 64, 0)) >= 0) {
        ok = 1;
    }
    if (key) BCryptDestroyKey(key);
    if (alg) BCryptCloseAlgorithmProvider(alg, 0);
    return ok ? 0 : -1;
}

static int vein_sha256_file(const wchar_t *path, unsigned char out[32]) {
    BCRYPT_ALG_HANDLE alg = NULL;
    BCRYPT_HASH_HANDLE hash = NULL;
    HANDLE file = INVALID_HANDLE_VALUE;
    int rc = -1;
    if (vein_nt(BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, NULL, 0)) < 0) return -1;
    if (vein_nt(BCryptCreateHash(alg, &hash, NULL, 0, NULL, 0, 0)) < 0) goto done;
    file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (file == INVALID_HANDLE_VALUE) goto done;
    unsigned char buf[65536];
    for (;;) {
        DWORD got = 0;
        if (!ReadFile(file, buf, (DWORD)sizeof(buf), &got, NULL)) goto done;
        if (got == 0) break;
        if (vein_nt(BCryptHashData(hash, buf, got, 0)) < 0) goto done;
    }
    if (vein_nt(BCryptFinishHash(hash, out, 32, 0)) < 0) goto done;
    rc = 0;
done:
    if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
    if (hash) BCryptDestroyHash(hash);
    if (alg) BCryptCloseAlgorithmProvider(alg, 0);
    return rc;
}

static int vein_hex(const wchar_t *text, unsigned char out[32]) {
    for (int i = 0; i < 32; i++) {
        wchar_t a = text[i * 2], b = text[i * 2 + 1];
        int hi = (a >= L'0' && a <= L'9') ? a - L'0' : (a >= L'a' && a <= L'f') ? a - L'a' + 10 : (a >= L'A' && a <= L'F') ? a - L'A' + 10 : -1;
        int lo = (b >= L'0' && b <= L'9') ? b - L'0' : (b >= L'a' && b <= L'f') ? b - L'a' + 10 : (b >= L'A' && b <= L'F') ? b - L'A' + 10 : -1;
        if (hi < 0 || lo < 0) return -1;
        out[i] = (unsigned char)((hi << 4) | lo);
    }
    return 0;
}

// Finds the expected SHA-256 for `name` in a SHA256SUMS.txt body.
static int vein_find_checksum(const char *data, size_t len, const char *name, unsigned char out[32]) {
    size_t name_len = strlen(name);
    size_t at = 0;
    while (at < len) {
        size_t end = at;
        while (end < len && data[end] != '\n' && data[end] != '\r') end++;
        size_t line = end - at;
        if (line >= 64 + 1 + name_len) {
            wchar_t hex[65];
            for (int i = 0; i < 64; i++) hex[i] = (wchar_t)(unsigned char)data[at + (size_t)i];
            hex[64] = 0;
            size_t p = 64;
            while (p < line && (data[at + p] == ' ' || data[at + p] == '\t')) p++;
            if (p < line && data[at + p] == '*') p++;
            if (p + name_len <= line && memcmp(data + at + p, name, name_len) == 0 &&
                (p + name_len == line || data[at + p + name_len] == ' ' || data[at + p + name_len] == '\t')) {
                return vein_hex(hex, out);
            }
        }
        at = end;
        while (at < len && (data[at] == '\r' || data[at] == '\n')) at++;
    }
    return -1;
}

int32_t blood_vein_update_latest(wchar_t *out, int32_t cap) {
    if (!out || cap <= 1) return -4;
    HINTERNET session = vein_session();
    if (!session) return -1;
    DWORD policy = WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
    WinHttpSetOption(session, WINHTTP_OPTION_REDIRECT_POLICY, &policy, sizeof(policy));
    int rc = -1;
    HINTERNET request = vein_open(session, L"/TryWorld2026/vein/releases/latest");
    if (!request) { WinHttpCloseHandle(session); return -1; }
    int status = vein_status(request);
    if (status >= 300 && status < 400) {
        wchar_t location[1024];
        DWORD len = (DWORD)(sizeof(location) / sizeof(location[0]));
        if (WinHttpQueryHeaders(request, WINHTTP_QUERY_LOCATION, WINHTTP_HEADER_NAME_BY_INDEX,
                                location, &len, WINHTTP_NO_HEADER_INDEX)) {
            const wchar_t *marker = wcsstr(location, L"/releases/tag/");
            if (marker) {
                marker += wcslen(L"/releases/tag/");
                size_t n = 0;
                while (marker[n] && marker[n] != L'/' && marker[n] != L'?' && marker[n] != L'#' && n + 1 < (size_t)cap) {
                    out[n] = marker[n];
                    n++;
                }
                out[n] = 0;
                if (n > 0) rc = 0; else rc = -3;
            } else rc = -3;
        } else rc = -3;
    } else if (status == 200) {
        // A future GitHub response without a redirect still has a Location-like canonical URL.
        wchar_t url[1024];
        DWORD len = (DWORD)(sizeof(url) / sizeof(url[0]));
        if (WinHttpQueryOption(request, WINHTTP_OPTION_URL, url, &len)) {
            const wchar_t *marker = wcsstr(url, L"/releases/tag/");
            if (marker) {
                marker += wcslen(L"/releases/tag/");
                size_t n = 0;
                while (marker[n] && marker[n] != L'/' && marker[n] != L'?' && marker[n] != L'#' && n + 1 < (size_t)cap) {
                    out[n] = marker[n];
                    n++;
                }
                out[n] = 0;
                if (n > 0) rc = 0;
            }
        }
        if (rc != 0) rc = -3;
    } else if (status == 404) {
        rc = -3;
    } else {
        rc = -2;
    }
    WinHttpCloseHandle(request);
    WinHttpCloseHandle(session);
    return rc;
}

static int vein_http_memory(HINTERNET session, const wchar_t *path, char **data, size_t *len, int *status) {
    *data = NULL;
    *len = 0;
    *status = 0;
    HINTERNET request = vein_open(session, path);
    if (!request) return -1;
    int rc = -1;
    int code = vein_status(request);
    *status = code;
    if (code < 200 || code >= 300) { rc = -2; goto done; }
    size_t cap = 4096;
    size_t used = 0;
    char *buf = (char *)malloc(cap + 1);
    if (!buf) goto done;
    for (;;) {
        DWORD avail = 0;
        if (!WinHttpQueryDataAvailable(request, &avail)) { free(buf); goto done; }
        if (avail == 0) break;
        if (used + avail > 2 * 1024 * 1024) { free(buf); rc = -3; goto done; }
        if (used + avail + 1 > cap) {
            while (cap < used + avail + 1) cap *= 2;
            char *grown = (char *)realloc(buf, cap + 1);
            if (!grown) { free(buf); goto done; }
            buf = grown;
        }
        DWORD got = 0;
        if (!WinHttpReadData(request, buf + used, avail, &got) || got == 0) { free(buf); goto done; }
        used += got;
    }
    buf[used] = 0;
    *data = buf;
    *len = used;
    rc = 0;
done:
    WinHttpCloseHandle(request);
    return rc;
}

static int vein_http_file(HINTERNET session, const wchar_t *path, const wchar_t *file, int *status) {
    *status = 0;
    HINTERNET request = vein_open(session, path);
    if (!request) return -1;
    int rc = -1;
    int code = vein_status(request);
    *status = code;
    if (code < 200 || code >= 300) { rc = -2; goto done; }
    HANDLE out = CreateFileW(file, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (out == INVALID_HANDLE_VALUE) { rc = -4; goto done; }
    unsigned char buf[65536];
    for (;;) {
        DWORD avail = 0;
        if (!WinHttpQueryDataAvailable(request, &avail)) { CloseHandle(out); DeleteFileW(file); goto done; }
        if (avail == 0) break;
        while (avail > 0) {
            DWORD want = avail < (DWORD)sizeof(buf) ? avail : (DWORD)sizeof(buf);
            DWORD got = 0;
            if (!WinHttpReadData(request, buf, want, &got) || got == 0) {
                CloseHandle(out); DeleteFileW(file); goto done;
            }
            DWORD wrote = 0;
            if (!WriteFile(out, buf, got, &wrote, NULL) || wrote != got) {
                CloseHandle(out); DeleteFileW(file); goto done;
            }
            avail -= got;
        }
    }
    CloseHandle(out);
    rc = 0;
done:
    WinHttpCloseHandle(request);
    return rc;
}

static int vein_prepare_paths(const wchar_t *tag, wchar_t *dir, size_t dir_cap,
                              wchar_t *installer, size_t inst_cap, wchar_t *checksums, size_t sum_cap,
                              const wchar_t *version) {
    wchar_t base[1024];
    DWORD n = GetTempPathW((DWORD)(sizeof(base) / sizeof(base[0])), base);
    if (n == 0 || n >= sizeof(base) / sizeof(base[0])) return -1;
    if (swprintf(dir, dir_cap, L"%lsvein-update-%ls", base, tag) < 0) return -1;
    if (!CreateDirectoryW(dir, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) return -1;
    if (swprintf(installer, inst_cap, L"%ls\\Vein-Setup-%ls.exe", dir, version) < 0) return -1;
    if (swprintf(checksums, sum_cap, L"%ls\\SHA256SUMS.txt", dir) < 0) return -1;
    return 0;
}

// Downloads installers/<tag>/Vein-Setup-<version>.exe and checks its SHA-256.
int32_t blood_vein_update_prepare(const wchar_t *tag) {
    wchar_t version[64];
    if (vein_validate_tag(tag, version, sizeof(version) / sizeof(version[0])) != 0) return -4;
    wchar_t dir[1024], installer[1024], sums_path[1024];
    if (vein_prepare_paths(tag, dir, sizeof(dir) / sizeof(dir[0]),
                           installer, sizeof(installer) / sizeof(installer[0]),
                           sums_path, sizeof(sums_path) / sizeof(sums_path[0]), version) != 0) return -10;
    wchar_t sums_url[512], sig_url[512], exe_url[512];
    if (swprintf(sums_url, sizeof(sums_url) / sizeof(sums_url[0]), L"%ls%ls/SHA256SUMS.txt", VEIN_DOWNLOAD_ROOT, tag) < 0) return -4;
    if (swprintf(sig_url, sizeof(sig_url) / sizeof(sig_url[0]), L"%ls%ls/SHA256SUMS.txt.sig", VEIN_DOWNLOAD_ROOT, tag) < 0) return -4;
    if (swprintf(exe_url, sizeof(exe_url) / sizeof(exe_url[0]), L"%ls%ls/Vein-Setup-%ls.exe", VEIN_DOWNLOAD_ROOT, tag, version) < 0) return -4;

    HINTERNET session = vein_session();
    if (!session) return -1;
    DWORD policy = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
    WinHttpSetOption(session, WINHTTP_OPTION_REDIRECT_POLICY, &policy, sizeof(policy));
    int rc = -1;
    char *sums = NULL;
    size_t sums_len = 0;
    int status = 0;
    if (vein_http_memory(session, sums_url, &sums, &sums_len, &status) != 0) {
        rc = status == 404 ? -6 : -2;
        WinHttpCloseHandle(session);
        return rc;
    }
    char *sig = NULL;
    size_t sig_len = 0;
    if (vein_http_memory(session, sig_url, &sig, &sig_len, &status) != 0) {
        free(sums);
        WinHttpCloseHandle(session);
        return status == 404 ? -11 : -2;
    }
    if (vein_verify_sums_signature(sums, sums_len, (const unsigned char *)sig, sig_len) != 0) {
        free(sig);
        free(sums);
        WinHttpCloseHandle(session);
        return -12;
    }
    free(sig);
    char exe_name[128];
    // The filename is ASCII; build it without depending on narrow/wide printf behavior.
    size_t en = 0;
    exe_name[en++] = 'V'; exe_name[en++] = 'e'; exe_name[en++] = 'i'; exe_name[en++] = 'n';
    exe_name[en++] = '-'; exe_name[en++] = 'S'; exe_name[en++] = 'e'; exe_name[en++] = 't';
    exe_name[en++] = 'u'; exe_name[en++] = 'p'; exe_name[en++] = '-';
    for (size_t i = 0; version[i] && en + 5 < sizeof(exe_name); i++) exe_name[en++] = (char)version[i];
    exe_name[en++] = '.'; exe_name[en++] = 'e'; exe_name[en++] = 'x'; exe_name[en++] = 'e'; exe_name[en] = 0;

    unsigned char expected[32];
    if (vein_find_checksum(sums, sums_len, exe_name, expected) != 0) {
        free(sums);
        rc = -6;
        goto done;
    }
    free(sums);
    sums = NULL;

    wchar_t part[1024];
    if (swprintf(part, sizeof(part) / sizeof(part[0]), L"%ls.part", installer) < 0) { rc = -10; goto done; }
    if (vein_http_file(session, exe_url, part, &status) != 0) {
        rc = status == 404 ? -5 : -7;
        DeleteFileW(part);
        goto done;
    }
    unsigned char actual[32];
    if (vein_sha256_file(part, actual) != 0) { DeleteFileW(part); rc = -10; goto done; }
    int same = 1;
    for (int i = 0; i < 32; i++) if (actual[i] != expected[i]) same = 0;
    if (!same) {
        DeleteFileW(part);
        rc = -8;
        goto done;
    }
    if (!MoveFileExW(part, installer, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(part);
        rc = -10;
        goto done;
    }
    wcscpy_s(g_installer, sizeof(g_installer) / sizeof(g_installer[0]), installer);
    memcpy(g_expected, expected, 32);
    g_prepared = 1;
    rc = 0;
done:
    if (sums) free(sums);
    WinHttpCloseHandle(session);
    return rc;
}

int32_t blood_vein_update_install(const wchar_t *tag) {
    wchar_t version[64];
    if (vein_validate_tag(tag, version, sizeof(version) / sizeof(version[0])) != 0) return -4;
    (void)version;
    if (!g_prepared || !g_installer[0]) return -9;
    if (GetFileAttributesW(g_installer) == INVALID_FILE_ATTRIBUTES) return -9;
    unsigned char actual[32];
    if (vein_sha256_file(g_installer, actual) != 0) return -10;
    for (int i = 0; i < 32; i++) if (actual[i] != g_expected[i]) return -8;
    wchar_t cmd[2048];
    if (swprintf(cmd, sizeof(cmd) / sizeof(cmd[0]),
                 L"\"%ls\" /VERYSILENT /SUPPRESSMSGBOXES /NORESTART /CLOSEAPPLICATIONS /AUTOSTART=1", g_installer) < 0) return -9;
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    memset(&pi, 0, sizeof(pi));
    BOOL ok = CreateProcessW(g_installer, cmd, NULL, NULL, FALSE,
                             CREATE_NEW_PROCESS_GROUP | DETACHED_PROCESS, NULL, NULL, &si, &pi);
    if (!ok) return -9;
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return 0;
}
