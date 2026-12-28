// NTFS MFT enumerator for Vein. Reads $MFT directly (administrator) and writes a compact
// binary tree description that scan.blood turns into the same Batch model as the Win32 walker.
// Every failure returns non-zero so the caller falls back to the directory scanner.
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <wchar.h>

#define MFT_MASK 0x0000FFFFFFFFFFFFULL
#define MAX_EXTENTS 8192
#define CHUNK_RECS 256

typedef struct { uint64_t vcn, lcn, count; } Extent;
typedef struct {
    uint64_t size;
    uint64_t ftime;
    uint64_t fn_size;
    // $STANDARD_INFORMATION FileAttributes carry the real Win32 bits (reparse point, offline, hidden...);
    // $FILE_NAME flags use a reduced set (e.g. 0x10000000 on directories, no reparse bit).
    uint32_t attrs;
    uint32_t fn_attrs;
    uint32_t parent_idx;
    uint16_t seq;
    uint8_t dir;
    uint8_t has;
    uint8_t has_si;
} RecInfo;
typedef struct {
    uint32_t base;
    uint32_t name_off;
    uint64_t parent_ref;
    uint16_t name_len;
    uint16_t pad;
} NameEnt;

static uint16_t rd16(const uint8_t *p) { uint16_t v; memcpy(&v, p, 2); return v; }
static uint32_t rd32(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }
static uint64_t rd64(const uint8_t *p) { uint64_t v; memcpy(&v, p, 8); return v; }

typedef struct {
    RecInfo *info;
    uint32_t nrec;
    NameEnt *ents;
    size_t nents, cents;
    uint16_t *names;
    size_t nnames, cnames;
    int bad;
} Parse;

static int push_ent(Parse *p, uint32_t base, uint64_t parent_ref, const uint8_t *raw, uint16_t units) {
    if (units == 0 || units > 255) return 0;
    if (p->nents == p->cents) {
        size_t cap = p->cents ? p->cents * 2 : 4096;
        NameEnt *ne = (NameEnt *)realloc(p->ents, cap * sizeof(NameEnt));
        if (!ne) { p->bad = 1; return 0; }
        p->ents = ne; p->cents = cap;
    }
    if (p->nnames + units > p->cnames) {
        size_t cap = p->cnames ? p->cnames * 2 : 65536;
        while (cap < p->nnames + units) cap *= 2;
        uint16_t *nn = (uint16_t *)realloc(p->names, cap * sizeof(uint16_t));
        if (!nn) { p->bad = 1; return 0; }
        p->names = nn; p->cnames = cap;
    }
    NameEnt *e = &p->ents[p->nents++];
    e->base = base;
    e->parent_ref = parent_ref;
    e->name_off = (uint32_t)p->nnames;
    e->name_len = units;
    e->pad = 0;
    for (uint16_t i = 0; i < units; i++) p->names[p->nnames++] = rd16(raw + i * 2);
    return 1;
}

// Raw volume reads see USN sequence numbers in the last 2 bytes of every sector of an MFT record;
// restore the real bytes from the update sequence array before parsing attributes.
static int apply_fixups(uint8_t *rec, uint32_t rec_size) {
    if (rec_size < 48 || memcmp(rec, "FILE", 4) != 0) return 0;
    uint16_t usa_off = rd16(rec + 4);
    uint16_t usa_count = rd16(rec + 6);
    if (usa_count < 2 || usa_off < 48 || (uint32_t)usa_off + (uint32_t)usa_count * 2u > rec_size) return 0;
    uint32_t sectors = (uint32_t)usa_count - 1u;
    if (sectors == 0 || rec_size % sectors != 0) return 0;
    uint32_t stride = rec_size / sectors;
    if (stride < 512) return 0;
    uint16_t usn = rd16(rec + usa_off);
    for (uint16_t i = 1; i < usa_count; i++) {
        uint32_t end = (uint32_t)i * stride;
        if (end > rec_size) return 0;
        uint8_t *tail = rec + end - 2;
        if (rd16(tail) != usn) return 0;
        uint16_t val = rd16(rec + usa_off + i * 2);
        tail[0] = (uint8_t)(val & 0xff);
        tail[1] = (uint8_t)(val >> 8);
    }
    return 1;
}
static void parse_record(Parse *p, uint32_t idx, const uint8_t *rec, uint32_t rec_size) {
    if (rec_size < 64 || memcmp(rec, "FILE", 4) != 0) return;
    uint16_t flags = rd16(rec + 0x16);
    if ((flags & 1u) == 0) return;
    uint64_t base_ref = rd64(rec + 0x20);
    uint64_t base_idx64 = base_ref ? (base_ref & MFT_MASK) : (uint64_t)idx;
    if (base_idx64 >= p->nrec) return;
    uint32_t base = (uint32_t)base_idx64;
    if (base_ref == 0) {
        p->info[base].seq = rd16(rec + 0x10);
        p->info[base].dir = (flags & 2u) ? 1 : 0;
        p->info[base].has = 1;
    }
    uint16_t attr_off = rd16(rec + 0x14);
    uint32_t used = rd32(rec + 0x18);
    if (used > rec_size) used = rec_size;
    uint32_t pos = attr_off;
    for (int guard = 0; guard < 4096; guard++) {
        if (pos + 8 > used) break;
        uint32_t type = rd32(rec + pos);
        if (type == 0xFFFFFFFFu) break;
        uint32_t len = rd32(rec + pos + 4);
        if (len < 16 || pos + len > used || pos + len < pos) break;
        const uint8_t *a = rec + pos;
        uint8_t nonres = a[8];
        uint8_t name_len = a[9];
        if (type == 0x10u && !nonres) {
            uint32_t vlen = rd32(a + 16);
            uint16_t voff = rd16(a + 20);
            if (vlen >= 40 && (uint32_t)voff + 40 <= len) {
                const uint8_t *v = a + voff;
                uint64_t ft = rd64(v + 8);
                uint32_t at = rd32(v + 32);
                if (p->info[base].ftime == 0) p->info[base].ftime = ft;
                p->info[base].attrs = at;
                p->info[base].has_si = 1;
            }
        } else if (type == 0x30u && !nonres) {
            uint32_t vlen = rd32(a + 16);
            uint16_t voff = rd16(a + 20);
            if (vlen >= 66 && (uint32_t)voff + vlen <= len) {
                const uint8_t *v = a + voff;
                uint8_t ns = v[65];
                uint16_t units = v[64];
                if (units > 0 && 66u + (uint32_t)units * 2u <= vlen && ns != 2) {
                    uint64_t parent = rd64(v);
                    uint64_t ft = rd64(v + 16);
                    uint64_t fsz = rd64(v + 48);
                    uint32_t fat = rd32(v + 56);
                    if (p->info[base].ftime == 0 && ft) p->info[base].ftime = ft;
                    if (fsz > p->info[base].fn_size) p->info[base].fn_size = fsz;
                    if (p->info[base].fn_attrs == 0) p->info[base].fn_attrs = fat;
                    if (p->info[base].parent_idx == 0xFFFFFFFFu) p->info[base].parent_idx = (uint32_t)(parent & MFT_MASK);
                    push_ent(p, base, parent, v + 66, units);
                }
            }
        } else if (type == 0x80u && name_len == 0) {
            if (!nonres) {
                uint32_t vlen = rd32(a + 16);
                if (vlen > p->info[base].size) p->info[base].size = vlen;
            } else if (len >= 56) {
                uint64_t real = rd64(a + 48);
                if (real > p->info[base].size) p->info[base].size = real;
            }
        }
        pos += len;
    }
}

static int parse_runlist(const uint8_t *rec, uint32_t rec_size, uint32_t bpc, Extent *ext, int *next) {
    if (rec_size < 64 || memcmp(rec, "FILE", 4) != 0) return 0;
    uint16_t attr_off = rd16(rec + 0x14);
    uint32_t used = rd32(rec + 0x18);
    if (used > rec_size) used = rec_size;
    uint32_t pos = attr_off;
    for (int guard = 0; guard < 4096; guard++) {
        if (pos + 16 > used) break;
        uint32_t type = rd32(rec + pos);
        if (type == 0xFFFFFFFFu) break;
        uint32_t len = rd32(rec + pos + 4);
        if (len < 16 || pos + len > used || pos + len < pos) break;
        const uint8_t *a = rec + pos;
        if (type == 0x80u && a[9] == 0 && a[8] != 0 && len >= 48) {
            uint16_t mp = rd16(a + 32);
            if (mp < len) {
                const uint8_t *p = a + mp;
                const uint8_t *end = a + len;
                uint64_t vcn = 0;
                int64_t lcn = 0;
                int n = *next;
                while (p < end && *p != 0) {
                    uint8_t hdr = *p++;
                    int lsz = hdr & 0x0F, osz = hdr >> 4;
                    if (lsz == 0 || lsz > 8 || osz > 8 || p + lsz + osz > end) return 0;
                    uint64_t run = 0;
                    for (int i = 0; i < lsz; i++) run |= ((uint64_t)p[i]) << (8 * i);
                    p += lsz;
                    if (run == 0) return 0;
                    if (osz != 0) {
                        int64_t off = 0;
                        for (int i = 0; i < osz; i++) off |= ((int64_t)p[i]) << (8 * i);
                        if (osz < 8 && (p[osz - 1] & 0x80)) off |= ~((1LL << (8 * osz)) - 1);
                        p += osz;
                        lcn += off;
                        if (lcn < 0) return 0;
                        if (n >= MAX_EXTENTS) return 0;
                        ext[n].vcn = vcn;
                        ext[n].lcn = (uint64_t)lcn;
                        ext[n].count = run;
                        n++;
                        (void)bpc;
                    }
                    vcn += run;
                }
                *next = n;
                return n > 0;
            }
        }
        pos += len;
    }
    return 0;
}

static int under_root(const Parse *p, const NameEnt *e, uint64_t root_idx) {
    if (e->base == (uint32_t)root_idx) return 0;
    if (root_idx == 5) return 1;
    uint64_t cur = e->parent_ref & MFT_MASK;
    for (int depth = 0; depth < 512; depth++) {
        if (cur == root_idx) return 1;
        if (cur == 5 || cur >= p->nrec) return 0;
        uint32_t next = p->info[cur].parent_idx;
        if (next == 0xFFFFFFFFu || next == cur) return 0;
        cur = next;
    }
    return 0;
}

static int wr(FILE *f, const void *buf, size_t n) { return fwrite(buf, 1, n, f) == n; }
static int wr32(FILE *f, uint32_t v) { return wr(f, &v, 4); }
static int wr64(FILE *f, uint64_t v) { return wr(f, &v, 8); }

int blood_vein_mft_scan(const uint16_t *root_u, uint16_t *out_buf, uint32_t cap) {
    if (!root_u || !out_buf || cap < 32) return 1;
    // Normalize forward slashes and confirm a drive letter.
    size_t rl = wcslen((const wchar_t *)root_u);
    if (rl < 2 || root_u[1] != ':') return 2;
    wchar_t *rootw = (wchar_t *)malloc((rl + 1) * sizeof(wchar_t));
    if (!rootw) return 3;
    for (size_t i = 0; i <= rl; i++) rootw[i] = root_u[i] == L'/' ? L'\\' : (wchar_t)root_u[i];

    wchar_t volw[8] = { L'\\', L'\\', L'.', L'\\', (wchar_t)root_u[0], L':', 0, 0 };
    HANDLE vh = INVALID_HANDLE_VALUE;
    HANDLE rh = CreateFileW(rootw, FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    if (rh == INVALID_HANDLE_VALUE) { free(rootw); return 10; }
    FILE_ID_INFO fii;
    memset(&fii, 0, sizeof(fii));
    if (!GetFileInformationByHandleEx(rh, FileIdInfo, &fii, sizeof(fii))) { CloseHandle(rh); free(rootw); return 11; }
    CloseHandle(rh);
    free(rootw);
    uint64_t root_ref = rd64(fii.FileId.Identifier);
    uint64_t root_idx = root_ref & MFT_MASK;

    vh = CreateFileW(volw, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL, OPEN_EXISTING, 0, NULL);
    if (vh == INVALID_HANDLE_VALUE) return 12;

    NTFS_VOLUME_DATA_BUFFER vol;
    memset(&vol, 0, sizeof(vol));
    DWORD got = 0;
    int rc = 1;
    Parse ps;
    memset(&ps, 0, sizeof(ps));
    uint8_t *chunk = NULL;
    FILE *out = NULL;
    uint32_t *counts = NULL;
    uint32_t *picked = NULL;
    uint32_t *order = NULL;
    uint64_t total = 0;
    wchar_t tmpdir[MAX_PATH];
    wchar_t tmpl[MAX_PATH];
    tmpl[0] = 0;
    DWORD tdlen = GetTempPathW(MAX_PATH, tmpdir);
    if (tdlen == 0 || tdlen >= MAX_PATH) { rc = 9; goto done; }
    _snwprintf(tmpl, MAX_PATH, L"%lsvein_mft_%lu_%llu.bin", tmpdir,
        (unsigned long)GetCurrentProcessId(), (unsigned long long)GetTickCount64());
    tmpl[MAX_PATH - 1] = 0;
    if (!DeviceIoControl(vh, FSCTL_GET_NTFS_VOLUME_DATA, NULL, 0, &vol, sizeof(vol), &got, NULL)) { rc = 13; goto done; }
    uint32_t bpc = vol.BytesPerCluster;
    uint32_t bpr = vol.BytesPerFileRecordSegment ? vol.BytesPerFileRecordSegment : 1024;
    if (bpc == 0 || bpc % bpr != 0 || bpr < 64 || bpr > 4096) { rc = 14; goto done; }
    uint64_t valid = (uint64_t)vol.MftValidDataLength.QuadPart;
    if (valid == 0 || valid / bpr > 0x7FFFFFFFULL) { rc = 15; goto done; }
    uint32_t nrec = (uint32_t)(valid / bpr);
    ps.nrec = nrec;
    ps.info = (RecInfo *)calloc(nrec, sizeof(RecInfo));
    if (!ps.info) { rc = 16; goto done; }
    for (uint32_t i = 0; i < nrec; i++) ps.info[i].parent_idx = 0xFFFFFFFFu;

    // Read record 0 and decode $MFT's data runlist.
    LARGE_INTEGER off;
    off.QuadPart = vol.MftStartLcn.QuadPart * (LONGLONG)bpc;
    if (!SetFilePointerEx(vh, off, NULL, FILE_BEGIN)) { rc = 17; goto done; }
    uint8_t *rec0 = (uint8_t *)malloc(bpr);
    if (!rec0) { rc = 16; goto done; }
    DWORD r0 = 0;
    if (!ReadFile(vh, rec0, bpr, &r0, NULL) || r0 != bpr) { free(rec0); rc = 18; goto done; }
    Extent ext[MAX_EXTENTS];
    int next = 0;
    if (!apply_fixups(rec0, bpr) || !parse_runlist(rec0, bpr, bpc, ext, &next)) { free(rec0); rc = 19; goto done; }
    free(rec0);

    // Scan the MFT extents once, merging base and extension record attributes.
    chunk = (uint8_t *)malloc((size_t)CHUNK_RECS * bpr);
    if (!chunk) { rc = 16; goto done; }
    for (int e = 0; e < next; e++) {
        uint64_t vbytes = ext[e].vcn * (uint64_t)bpc;
        if (vbytes >= valid) break;
        if (vbytes % bpr != 0) { rc = 20; goto done; }
        uint64_t bytes = ext[e].count * (uint64_t)bpc;
        if (bytes > valid - vbytes) bytes = valid - vbytes;
        uint64_t first = vbytes / bpr;
        uint64_t count = bytes / bpr;
        if (count == 0) continue;
        LARGE_INTEGER eo;
        eo.QuadPart = (LONGLONG)(ext[e].lcn * (uint64_t)bpc);
        if (!SetFilePointerEx(vh, eo, NULL, FILE_BEGIN)) { rc = 21; goto done; }
        uint64_t done = 0;
        while (done < count) {
            uint32_t take = (uint32_t)((count - done) > CHUNK_RECS ? CHUNK_RECS : (count - done));
            DWORD want = take * bpr, have = 0;
            if (!ReadFile(vh, chunk, want, &have, NULL) || have != want) { rc = 22; goto done; }
            for (uint32_t r = 0; r < take; r++) {
                uint8_t *rec = chunk + (size_t)r * bpr;
                if (!apply_fixups(rec, bpr)) continue;
                parse_record(&ps, (uint32_t)(first + done + r), rec, bpr);
                if (ps.bad) { rc = 16; goto done; }
            }
            done += take;
        }
    }

    // Counting-sort under-root entries by parent MFT index so the Blood side can binary-search
    // each directory's children without an O(n log n) comparison sort.
    counts = (uint32_t *)calloc((size_t)nrec + 1, sizeof(uint32_t));
    picked = (uint32_t *)malloc((ps.nents ? ps.nents : 1) * sizeof(uint32_t));
    if (!counts || !picked) { rc = 16; goto done; }
    for (size_t i = 0; i < ps.nents; i++) {
        NameEnt *e = &ps.ents[i];
        if (e->base >= nrec || !ps.info[e->base].has) continue;
        if (!under_root(&ps, e, root_idx)) continue;
        uint64_t p = e->parent_ref & MFT_MASK;
        uint32_t bucket = p > nrec ? nrec : (uint32_t)p;
        counts[bucket]++;
        picked[total++] = (uint32_t)i;
    }
    order = (uint32_t *)malloc((total ? (size_t)total : 1) * sizeof(uint32_t));
    if (!order) { rc = 16; goto done; }
    uint64_t pos = 0;
    for (uint32_t b = 0; b <= nrec; b++) {
        uint32_t c = counts[b];
        counts[b] = (uint32_t)pos;
        pos += c;
    }
    for (uint64_t j = 0; j < total; j++) {
        NameEnt *e = &ps.ents[picked[j]];
        uint64_t p = e->parent_ref & MFT_MASK;
        uint32_t bucket = p > nrec ? nrec : (uint32_t)p;
        order[counts[bucket]++] = picked[j];
    }
    out = _wfopen(tmpl, L"wb");
    if (!out) { rc = 23; goto done; }
    static char fbuf[1 << 20];
    setvbuf(out, fbuf, _IOFBF, sizeof(fbuf));
    if (!wr32(out, 0x3146544Du) || !wr32(out, 1u) || !wr64(out, root_ref) || !wr64(out, total) || !wr64(out, 0)) { rc = 24; goto done; }
    for (uint64_t j = 0; j < total; j++) {
        NameEnt *e = &ps.ents[order[j]];
        RecInfo *ri = &ps.info[e->base];
        uint64_t size = ri->dir ? 0 : (ri->size ? ri->size : ri->fn_size);
        uint64_t ref = ((uint64_t)ri->seq << 48) | (uint64_t)e->base;
        uint32_t attrs = ri->has_si ? ri->attrs : (ri->fn_attrs ? ri->fn_attrs : (ri->dir ? 0x10u : 0x80u));
        // NTFS attribute flags do not carry the directory bit; take it from FILE record flags.
        if (ri->dir) attrs |= 0x10u; else attrs &= ~0x10u;
        if (!wr64(out, ref) || !wr64(out, e->parent_ref) || !wr64(out, size) || !wr64(out, ri->ftime) ||
            !wr32(out, attrs) || !wr(out, &e->name_len, 2) || !wr(out, &e->pad, 2) ||
            !wr(out, ps.names + e->name_off, (size_t)e->name_len * 2)) { rc = 24; goto done; }
    }
    if (!wr64(out, 0) || !wr64(out, 0) || !wr64(out, 0)) { rc = 24; goto done; }
    if (fflush(out) != 0) { rc = 24; goto done; }
    size_t tl = wcslen(tmpl);
    if (tl + 1 > cap) { rc = 25; goto done; }
    for (size_t i = 0; i <= tl; i++) out_buf[i] = (uint16_t)tmpl[i];
    rc = 0;

done:
    if (out) fclose(out);
    if (rc != 0 && tmpl[0]) DeleteFileW(tmpl);
    free(chunk);
    free(counts);
    free(picked);
    free(order);
    free(ps.info);
    free(ps.ents);
    free(ps.names);
    if (vh != INVALID_HANDLE_VALUE) CloseHandle(vh);
    return rc;
}
