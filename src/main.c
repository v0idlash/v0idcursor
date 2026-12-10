/* v0idcursor - custom Windows cursors for every cursor state.
 * Native Win32 / TinyCC. No external runtime dependencies.
 * Registry policy: read first, show a confirmation with source+new values,
 * back up originals, and restore them when the app exits.
 */
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#ifndef CP_UTF8
#define CP_UTF8 65001
#endif
#ifndef CP_ACP
#define CP_ACP 0
#endif
/* TinyCC's winapi headers do not pull in winnls.h. */
int WINAPI MultiByteToWideChar(UINT CodePage, DWORD dwFlags, const char *lpMultiByteStr,
                               int cbMultiByte, wchar_t *lpWideCharStr, int cchWideChar);
int WINAPI WideCharToMultiByte(UINT CodePage, DWORD dwFlags, const wchar_t *lpWideCharStr,
                               int cchWideChar, char *lpMultiByteStr, int cbMultiByte,
                               const char *lpDefaultChar, BOOL *lpUsedDefaultChar);
#ifndef SPI_SETCURSORS
#define SPI_SETCURSORS 0x0057
#endif
#ifndef SPIF_UPDATEINIFILE
#define SPIF_UPDATEINIFILE 0x0001
#define SPIF_SENDCHANGE    0x0002
#endif
#ifndef NIF_MESSAGE
#define NIF_MESSAGE 0x00000001
#define NIF_ICON    0x00000002
#define NIF_TIP     0x00000004
#endif
#ifndef NIM_ADD
#define NIM_ADD    0x00000000
#define NIM_MODIFY 0x00000001
#define NIM_DELETE 0x00000002
#endif
#ifndef WM_APP
#define WM_APP 0x8000
#endif
#ifndef LR_DEFAULTCOLOR
#define LR_DEFAULTCOLOR 0x00000000
#endif
#ifndef LR_LOADFROMFILE
#define LR_LOADFROMFILE 0x00000010
#endif
#ifndef IMAGE_ICON
#define IMAGE_ICON 1
#endif
#ifndef IMAGE_CURSOR
#define IMAGE_CURSOR 2
#endif
#ifndef DI_NORMAL
#define DI_NORMAL 0x0003
#endif
#ifndef TPM_RIGHTBUTTON
#define TPM_RIGHTBUTTON 0x0002
#define TPM_BOTTOMALIGN 0x0020
#define TPM_LEFTALIGN  0x0000
#endif
#ifndef OFN_FILEMUSTEXIST
#define OFN_FILEMUSTEXIST 0x00001000
#define OFN_PATHMUSTEXIST 0x00000800
#define OFN_EXPLORER      0x00080000
#define OFN_HIDEREADONLY  0x00000004
#endif
#ifndef BIF_RETURNONLYFSDIRS
#define BIF_RETURNONLYFSDIRS 0x00000001
#define BIF_EDITBOX          0x00000010
#define BIF_NEWDIALOGSTYLE   0x00000040
#endif
#ifndef GA_ROOT
#define GA_ROOT 2
#endif
#ifndef WS_EX_TOOLWINDOW
#define WS_EX_TOOLWINDOW 0x00000080L
#endif

#define APP_NAME    L"v0idcursor"
#define APP_CLASS   L"V0idcursorNative"
#define TRAY_ID     101
#define WM_TRAY     (WM_APP + 1)
#define ID_TRAY_SHOW 2101
#define ID_TRAY_APPLY 2102
#define ID_TRAY_RESTORE 2103
#define ID_TRAY_EXIT 2104
#define TIMER_ANIM  1
#define TIMER_CLOCK 2

#define NROLES 17
#define MAXPATHW 520
#define MAXFRAMES 512

static const wchar_t *ROLE_KEYS[NROLES] = {
    L"Arrow", L"Help", L"AppStarting", L"Wait", L"Crosshair", L"IBeam",
    L"NWPen", L"No", L"SizeNS", L"SizeWE", L"SizeNWSE", L"SizeNESW",
    L"SizeAll", L"UpArrow", L"Hand", L"Pin", L"Person"
};
static const wchar_t *ROLE_LABELS[NROLES] = {
    L"Normal Select", L"Help Select", L"Working in Background", L"Busy",
    L"Precision Select", L"Text Select", L"Handwriting", L"Unavailable",
    L"Vertical Resize", L"Horizontal Resize", L"Diagonal Resize 1",
    L"Diagonal Resize 2", L"Move", L"Alternate Select", L"Link Select",
    L"Location Select", L"Person Select"
};
/* Name hints used when importing a loose folder (no INF). */
static const wchar_t *ROLE_HINTS[NROLES] = {
    L"normal", L"help", L"working|background", L"busy", L"precision",
    L"text", L"handwriting", L"unavailable", L"vertical", L"horizontal",
    L"diagonal resize 1|dgn1", L"diagonal resize 2|dgn2", L"move",
    L"alternate", L"link", L"location", L"person"
};
static const COLORREF C_BG      = RGB(11,13,18);
static const COLORREF C_PANEL   = RGB(19,23,32);
static const COLORREF C_PANEL2  = RGB(26,32,45);
static const COLORREF C_LINE    = RGB(38,47,64);
static const COLORREF C_TEXT    = RGB(231,238,249);
static const COLORREF C_MUTED   = RGB(139,151,171);
static const COLORREF C_ACCENT  = RGB(79,179,255);
static const COLORREF C_SAPPH   = RGB(47,107,255);
static const COLORREF C_OK      = RGB(88,214,141);
static const COLORREF C_WARN    = RGB(255,196,84);

/* ------------------------------------------------------------------ */
/* basic helpers                                                      */
/* ------------------------------------------------------------------ */

static int g_dpi = 96;
static HWND g_hwnd = NULL;
static wchar_t g_exeDir[MAXPATHW];
static int S(int v) { return MulDiv(v, g_dpi, 96); }

static void str_copy(wchar_t *dst, int cap, const wchar_t *src) {
    if (cap <= 0) return;
    if (!src) { dst[0] = 0; return; }
    lstrcpynW(dst, src, cap);
    dst[cap-1] = 0;
}

static void get_exe_path(wchar_t *out, int cap) {
    out[0] = 0;
    GetModuleFileNameW(NULL, out, cap);
}

static void get_exe_dir(wchar_t *out, int cap) {
    get_exe_path(out, cap);
    wchar_t *p = wcsrchr(out, L'\\');
    if (p) *p = 0; else out[0] = 0;
}

static void path_join(wchar_t *out, int cap, const wchar_t *a, const wchar_t *b) {
    if (!b || !b[0]) { str_copy(out, cap, a); return; }
    if (b[0] && b[1] == L':') { str_copy(out, cap, b); return; }
    if (b[0] == L'\\') { str_copy(out, cap, b); return; }
    _snwprintf(out, cap, L"%s\\%s", a, b);
    out[cap-1] = 0;
}

static BOOL file_exists(const wchar_t *p) {
    DWORD a = GetFileAttributesW(p);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

static BOOL dir_exists(const wchar_t *p) {
    DWORD a = GetFileAttributesW(p);
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}

static const wchar_t *file_ext(const wchar_t *p) {
    const wchar_t *d = wcsrchr(p, L'\\');
    const wchar_t *s = d ? d + 1 : p;
    const wchar_t *e = wcsrchr(s, L'.');
    return e ? e : L"";
}

static const wchar_t *file_name(const wchar_t *p) {
    const wchar_t *d = wcsrchr(p, L'\\');
    return d ? d + 1 : p;
}

static void to_lower(wchar_t *s) {
    for (; *s; s++) if (*s >= L'A' && *s <= L'Z') *s = (wchar_t)(*s - L'A' + L'a');
}

static BOOL ext_is(const wchar_t *path, const wchar_t *want) {
    wchar_t a[16], b[16];
    str_copy(a, 16, file_ext(path)); to_lower(a);
    str_copy(b, 16, want); to_lower(b);
    return lstrcmpW(a, b) == 0;
}

static int read_file_all(const wchar_t *path, unsigned char **out, DWORD *outLen) {
    *out = NULL; *outLen = 0;
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                           NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return 0;
    DWORD sz = GetFileSize(f, NULL);
    if (sz == INVALID_FILE_SIZE || sz > 64u*1024u*1024u) { CloseHandle(f); return 0; }
    unsigned char *buf = (unsigned char*)malloc(sz ? sz : 1);
    if (!buf) { CloseHandle(f); return 0; }
    DWORD rd = 0, total = 0;
    while (total < sz) {
        if (!ReadFile(f, buf + total, sz - total, &rd, NULL) || rd == 0) break;
        total += rd;
    }
    CloseHandle(f);
    if (total != sz) { free(buf); return 0; }
    *out = buf; *outLen = sz;
    return 1;
}

static int write_file_all(const wchar_t *path, const void *data, DWORD len) {
    HANDLE f = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return 0;
    DWORD wr = 0, total = 0;
    while (total < len) {
        if (!WriteFile(f, (const unsigned char*)data + total, len - total, &wr, NULL) || wr == 0) break;
        total += wr;
    }
    CloseHandle(f);
    return total == len;
}

static void make_dirs(const wchar_t *path) {
    wchar_t tmp[MAXPATHW];
    str_copy(tmp, MAXPATHW, path);
    for (wchar_t *p = tmp + 1; *p; p++) {
        if (*p == L'\\' || *p == L'/') {
            wchar_t c = *p; *p = 0;
            if (tmp[0]) CreateDirectoryW(tmp, NULL);
            *p = c;
        }
    }
    CreateDirectoryW(tmp, NULL);
}

static void mkdir_parent(const wchar_t *filePath) {
    wchar_t d[MAXPATHW];
    str_copy(d, MAXPATHW, filePath);
    wchar_t *p = wcsrchr(d, L'\\');
    if (p) { *p = 0; make_dirs(d); }
}

static void slugify(const wchar_t *in, wchar_t *out, int cap) {
    int o = 0;
    for (int i = 0; in[i] && o < cap - 1; i++) {
        wchar_t c = in[i];
        if (c >= L'A' && c <= L'Z') c = (wchar_t)(c - L'A' + L'a');
        if ((c >= L'a' && c <= L'z') || (c >= L'0' && c <= L'9')) out[o++] = c;
        else if (o > 0 && out[o-1] != L'-') out[o++] = L'-';
    }
    while (o > 0 && out[o-1] == L'-') o--;
    out[o] = 0;
    if (!o) { str_copy(out, cap, L"pack"); }
}

static void rel_path(const wchar_t *base, const wchar_t *full, wchar_t *out, int cap) {
    size_t n = wcslen(base);
    if (_wcsnicmp(base, full, n) == 0 && full[n] == L'\\') {
        str_copy(out, cap, full + n + 1);
    } else {
        str_copy(out, cap, full);
    }
}

/* Windows INI API, but pack files are always created with a UTF-16 BOM. */
static void ini_ensure_unicode(const wchar_t *path) {
    if (file_exists(path)) return;
    HANDLE f = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return;
    unsigned char bom[2] = {0xFF, 0xFE};
    DWORD wr = 0;
    WriteFile(f, bom, 2, &wr, NULL);
    CloseHandle(f);
}

static void ini_get(const wchar_t *path, const wchar_t *sec, const wchar_t *key,
                    const wchar_t *def, wchar_t *out, int cap) {
    out[0] = 0;
    GetPrivateProfileStringW(sec, key, def ? def : L"", out, cap, path);
    out[cap-1] = 0;
}

static void ini_set(const wchar_t *path, const wchar_t *sec, const wchar_t *key, const wchar_t *val) {
    WritePrivateProfileStringW(sec, key, val ? val : L"", path);
}

static int ini_get_int(const wchar_t *path, const wchar_t *sec, const wchar_t *key, int def) {
    return (int)GetPrivateProfileIntW(sec, key, def, path);
}

static void ini_set_int(const wchar_t *path, const wchar_t *sec, const wchar_t *key, int val) {
    wchar_t b[32];
    _snwprintf(b, 32, L"%d", val);
    b[31] = 0;
    ini_set(path, sec, key, b);
}

/* ------------------------------------------------------------------ */
/* pack model                                                         */
/* ------------------------------------------------------------------ */

typedef struct {
    wchar_t file[MAXPATHW];   /* absolute path */
    wchar_t rel[MAXPATHW];    /* path as stored in pack.ini */
    wchar_t source[MAXPATHW]; /* original png/gif/spritesheet (if any) */
    wchar_t sourceRel[MAXPATHW];
    int isSheet;
    int hx, hy, hsize;
    int kind;                 /* 0 empty, 1 .cur, 2 .ani */
} RoleEntry;

typedef struct {
    wchar_t name[160];
    wchar_t dir[MAXPATHW];
    wchar_t ini[MAXPATHW];
    RoleEntry roles[NROLES];
} Pack;

static Pack g_pack;

static int role_index_for_key(const wchar_t *key) {
    for (int i = 0; i < NROLES; i++) if (lstrcmpiW(ROLE_KEYS[i], key) == 0) return i;
    return -1;
}

static void pack_resolve(Pack *p) {
    for (int i = 0; i < NROLES; i++) {
        RoleEntry *r = &p->roles[i];
        if (!r->rel[0]) { r->file[0] = 0; r->kind = 0; continue; }
        if (r->rel[0] && r->rel[1] == L':') str_copy(r->file, MAXPATHW, r->rel);
        else path_join(r->file, MAXPATHW, p->dir, r->rel);
        if (!file_exists(r->file)) { r->kind = 0; continue; }
        if (ext_is(r->file, L".ani")) r->kind = 2;
        else if (ext_is(r->file, L".cur")) r->kind = 1;
        else if (ext_is(r->file, L".png") || ext_is(r->file, L".gif") ||
                 ext_is(r->file, L".jpg") || ext_is(r->file, L".jpeg") ||
                 ext_is(r->file, L".bmp")) r->kind = 3;
        else r->kind = 0;
    }
}

static int pack_load_dir(Pack *p, const wchar_t *dir) {
    ZeroMemory(p, sizeof(*p));
    str_copy(p->dir, MAXPATHW, dir);
    path_join(p->ini, MAXPATHW, dir, L"pack.ini");
    if (!file_exists(p->ini)) return 0;
    ini_get(p->ini, L"pack", L"name", L"Untitled pack", p->name, 160);
    for (int i = 0; i < NROLES; i++) {
        RoleEntry *r = &p->roles[i];
        ini_get(p->ini, ROLE_KEYS[i], L"file", L"", r->rel, MAXPATHW);
        ini_get(p->ini, ROLE_KEYS[i], L"source", L"", r->sourceRel, MAXPATHW);
        r->isSheet = ini_get_int(p->ini, ROLE_KEYS[i], L"sheet", 0);
        r->hx = ini_get_int(p->ini, ROLE_KEYS[i], L"hotspot_x", 0);
        r->hy = ini_get_int(p->ini, ROLE_KEYS[i], L"hotspot_y", 0);
        r->hsize = ini_get_int(p->ini, ROLE_KEYS[i], L"hotspot_size", 32);
        if (r->hsize <= 0) r->hsize = 32;
    }
    pack_resolve(p);
    for (int i = 0; i < NROLES; i++) {
        RoleEntry *r = &p->roles[i];
        if (r->sourceRel[0]) {
            if (r->sourceRel[0] && r->sourceRel[1] == L':') str_copy(r->source, MAXPATHW, r->sourceRel);
            else path_join(r->source, MAXPATHW, p->dir, r->sourceRel);
            if (!file_exists(r->source)) r->source[0] = 0;
        }
    }
    return 1;
}

static int pack_save(Pack *p) {
    ini_ensure_unicode(p->ini);
    ini_set(p->ini, L"pack", L"name", p->name);
    for (int i = 0; i < NROLES; i++) {
        RoleEntry *r = &p->roles[i];
        ini_set(p->ini, ROLE_KEYS[i], L"file", r->file[0] ? r->rel : L"");
        ini_set(p->ini, ROLE_KEYS[i], L"source", r->source[0] ? r->sourceRel : L"");
        ini_set_int(p->ini, ROLE_KEYS[i], L"sheet", r->isSheet);
        if (r->file[0]) {
            ini_set_int(p->ini, ROLE_KEYS[i], L"hotspot_x", r->hx);
            ini_set_int(p->ini, ROLE_KEYS[i], L"hotspot_y", r->hy);
            ini_set_int(p->ini, ROLE_KEYS[i], L"hotspot_size", r->hsize);
        }
    }
    return 1;
}

static void pack_set_role_file(Pack *p, int idx, const wchar_t *absPath) {
    if (idx < 0 || idx >= NROLES) return;
    RoleEntry *r = &p->roles[idx];
    str_copy(r->file, MAXPATHW, absPath);
    rel_path(p->dir, absPath, r->rel, MAXPATHW);
    if (ext_is(absPath, L".ani")) r->kind = 2;
    else if (ext_is(absPath, L".cur")) r->kind = 1;
    else r->kind = 0;
}

static void pack_dir_for_name(const wchar_t *exeDir, const wchar_t *name, wchar_t *out, int cap) {
    wchar_t slug[128];
    slugify(name, slug, 128);
    _snwprintf(out, cap, L"%s\\packs\\%s", exeDir, slug);
    out[cap-1] = 0;
}

/* ------------------------------------------------------------------ */
/* cursor / ani readers (for preview + hotspot extraction)            */
/* ------------------------------------------------------------------ */

typedef struct {
    HICON icons[MAXFRAMES];
    int nframes;
    int seq[MAXFRAMES];
    int steps;
    int delay[MAXFRAMES];   /* ms per step */
    int hx, hy, size;
    int kind;               /* 1 static, 2 animated */
} Anim;

static HICON icon_from_cur_image(const unsigned char *data, DWORD len, int *hx, int *hy) {
    if (!data || len < 6) return NULL;
    const unsigned char *img = data;
    DWORD imgLen = len;
    /* If the chunk starts with an ICONDIR, jump to its first image. */
    WORD reserved = (WORD)(data[0] | (data[1] << 8));
    WORD type = (WORD)(data[2] | (data[3] << 8));
    if (reserved == 0 && (type == 1 || type == 2) && len >= 22) {
        WORD count = (WORD)(data[4] | (data[5] << 8));
        if (count > 0) {
            const unsigned char *e = data + 6;
            WORD hotx = (WORD)(e[4] | (e[5] << 8));
            WORD hoty = (WORD)(e[6] | (e[7] << 8));
            DWORD bytes = (DWORD)(e[8] | (e[9] << 8) | (e[10] << 16) | (e[11] << 24));
            DWORD off = (DWORD)(e[12] | (e[13] << 8) | (e[14] << 16) | (e[15] << 24));
            if (hx) *hx = hotx;
            if (hy) *hy = hoty;
            if (off + bytes <= len && bytes > 0) { img = data + off; imgLen = bytes; }
        }
    }
    HICON ic = (HICON)CreateIconFromResourceEx((PBYTE)img, imgLen, FALSE, 0x00030000,
                                               0, 0, LR_DEFAULTCOLOR);
    if (!ic) ic = (HICON)CreateIconFromResourceEx((PBYTE)img, imgLen, TRUE, 0x00030000,
                                                  0, 0, LR_DEFAULTCOLOR);
    return ic;
}

static void anim_free(Anim *a) {
    for (int i = 0; i < a->nframes; i++) if (a->icons[i]) DestroyIcon(a->icons[i]);
    ZeroMemory(a, sizeof(*a));
}

static DWORD rd32(const unsigned char *p) {
    return (DWORD)p[0] | ((DWORD)p[1] << 8) | ((DWORD)p[2] << 16) | ((DWORD)p[3] << 24);
}
static WORD rd16(const unsigned char *p) { return (WORD)(p[0] | (p[1] << 8)); }

/* .ani stores frame durations as "jiffies" (1/60 s). */

static int jif_to_ms(int j) {
    if (j <= 0) return 100;
    int ms = (j * 1000 + 30) / 60;
    return ms > 0 ? ms : 100;
}
static DWORD ms_to_jif(int ms) {
    if (ms <= 0) return 1;
    int j = (ms * 60 + 500) / 1000;
    return (DWORD)(j < 1 ? 1 : j);
}

static int anim_load_cur(Anim *a, const unsigned char *buf, DWORD len) {
    if (len < 6) return 0;
    if (rd16(buf) != 0 || rd16(buf + 2) != 2) return 0;
    int count = rd16(buf + 4);
    if (count <= 0 || len < (DWORD)(6 + count * 16)) return 0;
    int best = -1, bestSize = -1;
    for (int i = 0; i < count; i++) {
        const unsigned char *e = buf + 6 + i * 16;
        int w = e[0] ? e[0] : 256;
        if (w > bestSize) { bestSize = w; best = i; }
    }
    if (best < 0) return 0;
    const unsigned char *e = buf + 6 + best * 16;
    int w = e[0] ? e[0] : 256;
    a->hx = rd16(e + 4);
    a->hy = rd16(e + 6);
    a->size = w;
    DWORD bytes = rd32(e + 8), off = rd32(e + 12);
    if (off + bytes > len) return 0;
    int hx = a->hx, hy = a->hy;
    HICON ic = icon_from_cur_image(buf + 6 + best * 16, 22, &hx, &hy);
    if (!ic) ic = icon_from_cur_image(buf + off, bytes, &hx, &hy);
    if (!ic) return 0;
    a->icons[0] = ic;
    a->nframes = 1;
    a->steps = 1;
    a->seq[0] = 0;
    a->delay[0] = 1000;
    a->kind = 1;
    return 1;
}

static int anim_load_ani(Anim *a, const unsigned char *buf, DWORD len, int maxIcons) {
    if (len < 12 || memcmp(buf, "RIFF", 4) != 0 || memcmp(buf + 8, "ACON", 4) != 0) return 0;
    DWORD anihOff = 0, anihLen = 0;
    DWORD frameOff[MAXFRAMES], frameLen[MAXFRAMES];
    int nf = 0, nsteps = 0, jif = 100;
    int rateVals[MAXFRAMES], seqVals[MAXFRAMES];
    int nrate = 0, nseq = 0;

    DWORD pos = 12;
    while (pos + 8 <= len) {
        const unsigned char *ch = buf + pos;
        DWORD clen = rd32(ch + 4);
        DWORD cdata = pos + 8;
        if (cdata + clen > len) break;
        if (memcmp(ch, "LIST", 4) == 0 && clen >= 4) {
            if (memcmp(buf + cdata, "fram", 4) == 0) {
                DWORD ip = cdata + 4;
                while (ip + 8 <= cdata + clen) {
                    const unsigned char *ic = buf + ip;
                    DWORD ilen = rd32(ic + 4);
                    DWORD idata = ip + 8;
                    if (idata + ilen > len) break;
                    if (memcmp(ic, "icon", 4) == 0 && nf < MAXFRAMES) {
                        frameOff[nf] = idata; frameLen[nf] = ilen; nf++;
                    }
                    ip = idata + ilen + (ilen & 1);
                }
            }
        } else if (memcmp(ch, "anih", 4) == 0 && clen >= 36) {
            anihOff = cdata; anihLen = clen;
        } else if (memcmp(ch, "rate", 4) == 0) {
            int n = (int)(clen / 4); if (n > MAXFRAMES) n = MAXFRAMES;
            for (int i = 0; i < n; i++) rateVals[i] = (int)rd32(buf + cdata + i * 4);
            nrate = n;
        } else if (memcmp(ch, "seq ", 4) == 0) {
            int n = (int)(clen / 4); if (n > MAXFRAMES) n = MAXFRAMES;
            for (int i = 0; i < n; i++) seqVals[i] = (int)rd32(buf + cdata + i * 4);
            nseq = n;
        }
        pos = cdata + clen + (clen & 1);
    }
    if (!anihOff || !nf) return 0;
    const unsigned char *ah = buf + anihOff;
    int frames = (int)rd32(ah + 4);
    int steps = (int)rd32(ah + 8);
    int cx = (int)rd32(ah + 12);
    int cy = (int)rd32(ah + 16);
    if (frames <= 0 || frames > MAXFRAMES) frames = nf;
    if (nf < frames) frames = nf;
    if (steps <= 0 || steps > MAXFRAMES) steps = nseq > 0 ? nseq : frames;
    if (!nseq) { for (int i = 0; i < steps; i++) seqVals[i] = i % frames; nseq = steps; }
    if (steps > nseq) steps = nseq;
    if (!nrate) { jif = (int)rd32(ah + 28); if (jif <= 0) jif = 100; }

    int firstHx = 0, firstHy = 0;
    for (int i = 0; i < frames && a->nframes < maxIcons; i++) {
        int hx = 0, hy = 0;
        HICON ic = icon_from_cur_image(buf + frameOff[i], frameLen[i], &hx, &hy);
        if (!ic) continue;
        if (!firstHx && !firstHy && i == 0) { firstHx = hx; firstHy = hy; }
        a->icons[a->nframes] = ic;
        if (i == 0) { a->hx = hx; a->hy = hy; }
        a->nframes++;
    }
    if (!a->nframes) return 0;
    a->steps = steps;
    for (int i = 0; i < steps; i++) {
        int s = seqVals[i];
        a->seq[i] = (s >= 0 && s < a->nframes) ? s : 0;
        int d = (i < nrate) ? rateVals[i] : jif;
        a->delay[i] = jif_to_ms(d);
    }
    a->size = cx > 0 ? cx : 32;
    a->kind = 2;
    return 1;
}

static int anim_load_file_ex(Anim *a, const wchar_t *path, int maxIcons) {
    ZeroMemory(a, sizeof(*a));
    unsigned char *buf = NULL;
    DWORD len = 0;
    if (!read_file_all(path, &buf, &len)) return 0;
    int ok = 0;
    if (len >= 12 && memcmp(buf, "RIFF", 4) == 0) ok = anim_load_ani(a, buf, len, maxIcons);
    else ok = anim_load_cur(a, buf, len);
    if (!ok) {
        /* fallback: let Windows load it as a static cursor */
        HICON ic = (HICON)LoadImageW(NULL, path, IMAGE_CURSOR, 0, 0,
                                     LR_LOADFROMFILE | LR_DEFAULTCOLOR);
        if (ic) {
            a->icons[0] = ic;
            a->nframes = 1;
            a->steps = 1;
            a->seq[0] = 0;
            a->delay[0] = 1000;
            a->size = 32;
            a->kind = 1;
            ok = 1;
        }
    }
    free(buf);
    if (!ok) anim_free(a);
    return ok;
}

static int anim_load_file(Anim *a, const wchar_t *path) {
    return anim_load_file_ex(a, path, MAXFRAMES);
}

/* ------------------------------------------------------------------ */
/* tiny UTF-8 <-> UTF-16 helpers (for diagnostics / README)            */
/* ------------------------------------------------------------------ */

static void utf8_to_utf16(const char *in, wchar_t *out, int cap) {
    if (!in) { out[0] = 0; return; }
    MultiByteToWideChar(CP_UTF8, 0, in, -1, out, cap);
    out[cap-1] = 0;
}

static void utf16_to_utf8(const wchar_t *in, char *out, int cap) {
    if (!in) { out[0] = 0; return; }
    WideCharToMultiByte(CP_UTF8, 0, in, -1, out, cap, NULL, NULL);
    out[cap-1] = 0;
}

/* ------------------------------------------------------------------ */
/* images (straight BGRA, top-down)                                   */
/* ------------------------------------------------------------------ */

typedef struct {
    unsigned char *px;
    int w, h;
} Image;

static void image_free(Image *im) {
    if (im->px) free(im->px);
    im->px = NULL; im->w = im->h = 0;
}

static int image_alloc(Image *im, int w, int h) {
    im->px = (unsigned char*)calloc((size_t)w * h * 4 + 4, 1);
    im->w = w; im->h = h;
    return im->px != NULL;
}

static void image_unpremultiply(Image *im) {
    int n = im->w * im->h;
    for (int i = 0; i < n; i++) {
        unsigned char *p = im->px + i * 4;
        unsigned a = p[3];
        if (a == 0) { p[0] = p[1] = p[2] = 0; continue; }
        if (a == 255) continue;
        for (int c = 0; c < 3; c++) {
            unsigned v = (p[c] * 255u + a / 2) / a;
            p[c] = (unsigned char)(v > 255 ? 255 : v);
        }
    }
}

static void image_resize(const Image *src, Image *dst, int dw, int dh) {
    if (!image_alloc(dst, dw, dh)) return;
    if (dw <= 0 || dh <= 0 || src->w <= 0 || src->h <= 0) return;
    double sx = (double)src->w / dw;
    double sy = (double)src->h / dh;
    for (int y = 0; y < dh; y++) {
        int y0 = (int)(y * sy);
        int y1 = (int)((y + 1) * sy); if (y1 <= y0) y1 = y0 + 1;
        if (y1 > src->h) y1 = src->h;
        for (int x = 0; x < dw; x++) {
            int x0 = (int)(x * sx);
            int x1 = (int)((x + 1) * sx); if (x1 <= x0) x1 = x0 + 1;
            if (x1 > src->w) x1 = src->w;
            unsigned long long ar = 0, ag = 0, ab = 0, aa = 0, cnt = 0;
            for (int yy = y0; yy < y1; yy++) {
                const unsigned char *row = src->px + ((size_t)yy * src->w + x0) * 4;
                for (int xx = x0; xx < x1; xx++, row += 4) {
                    unsigned a = row[3];
                    /* accumulate premultiplied to avoid dark fringes */
                    ar += (unsigned long long)row[2] * a;
                    ag += (unsigned long long)row[1] * a;
                    ab += (unsigned long long)row[0] * a;
                    aa += a;
                    cnt++;
                }
            }
            unsigned char *d = dst->px + ((size_t)y * dw + x) * 4;
            if (aa) {
                d[0] = (unsigned char)((ab + aa / 2) / aa);
                d[1] = (unsigned char)((ag + aa / 2) / aa);
                d[2] = (unsigned char)((ar + aa / 2) / aa);
                d[3] = (unsigned char)((aa + cnt / 2) / cnt);
                if (d[3] == 0) { d[0] = d[1] = d[2] = 0; }
            }
        }
    }
}

/* Convert an HICON to a straight-alpha BGRA Image (for re-styling imported
 * .cur/.ani files that have no editable source image). */
static int icon_to_image(HICON ic, Image *out) {
    if (!ic || !out) return 0;
    ICONINFO ii;
    ZeroMemory(&ii, sizeof(ii));
    if (!GetIconInfo(ic, &ii)) return 0;
    BITMAP bm;
    ZeroMemory(&bm, sizeof(bm));
    if (!ii.hbmColor || !GetObject(ii.hbmColor, sizeof(bm), &bm)) {
        if (ii.hbmColor) DeleteObject(ii.hbmColor);
        if (ii.hbmMask) DeleteObject(ii.hbmMask);
        return 0;
    }
    int w = bm.bmWidth, h = bm.bmHeight;
    if (w <= 0 || h <= 0 || !image_alloc(out, w, h)) {
        DeleteObject(ii.hbmColor);
        if (ii.hbmMask) DeleteObject(ii.hbmMask);
        return 0;
    }
    BITMAPINFO bi;
    ZeroMemory(&bi, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    HDC dc = GetDC(NULL);
    int ok = GetDIBits(dc, ii.hbmColor, 0, (UINT)h, out->px, &bi, DIB_RGB_COLORS) != 0;
    if (ok) {
        int anyAlpha = 0;
        for (int i = 0; i < w * h; i++) if (out->px[i * 4 + 3]) { anyAlpha = 1; break; }
        if (!anyAlpha && ii.hbmMask) {
            /* 1bpp AND mask: 1 = transparent, 0 = opaque */
            int stride = ((w + 31) / 32) * 4;
            unsigned char *mask = (unsigned char*)calloc((size_t)stride * h, 1);
            BITMAPINFO mbi;
            ZeroMemory(&mbi, sizeof(mbi));
            mbi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            mbi.bmiHeader.biWidth = w;
            mbi.bmiHeader.biHeight = -h;
            mbi.bmiHeader.biPlanes = 1;
            mbi.bmiHeader.biBitCount = 1;
            if (mask && GetDIBits(dc, ii.hbmMask, 0, (UINT)h, mask, &mbi, DIB_RGB_COLORS)) {
                for (int y = 0; y < h; y++) {
                    for (int x = 0; x < w; x++) {
                        int bit = (mask[y * stride + x / 8] >> (7 - (x & 7))) & 1;
                        out->px[(y * w + x) * 4 + 3] = bit ? 0 : 255;
                    }
                }
            }
            free(mask);
        }
        for (int i = 0; i < w * h; i++)
            if (!out->px[i * 4 + 3]) out->px[i * 4] = out->px[i * 4 + 1] = out->px[i * 4 + 2] = 0;
    }
    ReleaseDC(NULL, dc);
    DeleteObject(ii.hbmColor);
    if (ii.hbmMask) DeleteObject(ii.hbmMask);
    if (!ok) image_free(out);
    return ok;
}

/* ------------------------------------------------------------------ */
/* GDI+ (dynamically loaded; GIF/PNG/JPG/BMP decode)                  */
/* ------------------------------------------------------------------ */

#define PIXFMT_32BPP_PARGB 0x000E200B
#define GDIP_COMP_SOURCECOPY 1
#define GDIP_INTERP_HQBICUBIC 7
#define PROP_TAG_FRAME_DELAY 0x5100

typedef struct {
    UINT32 GdiplusVersion;
    void *DebugEventCallback;
    BOOL SuppressBackgroundThread;
    BOOL SuppressExternalCodecs;
} GdiplusStartupInputV0;

typedef struct {
    ULONG id;
    ULONG length;
    WORD type;
    void *value;
} PropItemV0;

typedef LONG (WINAPI *PFN_GP_STARTUP)(ULONG_PTR*, const GdiplusStartupInputV0*, void*);
typedef void (WINAPI *PFN_GP_SHUTDOWN)(ULONG_PTR);
typedef LONG (WINAPI *PFN_GP_BMPFROMFILE)(const WCHAR*, void**);
typedef LONG (WINAPI *PFN_GP_BMPFROMSCAN0)(INT, INT, INT, INT, BYTE*, void**);
typedef LONG (WINAPI *PFN_GP_GETGRAPHICS)(void*, void**);
typedef LONG (WINAPI *PFN_GP_SETCOMP)(void*, INT);
typedef LONG (WINAPI *PFN_GP_SETINTERP)(void*, INT);
typedef LONG (WINAPI *PFN_GP_DRAWIMAGE)(void*, void*, INT, INT, INT, INT);
typedef LONG (WINAPI *PFN_GP_DISPOSEIMAGE)(void*);
typedef LONG (WINAPI *PFN_GP_DELETEGRAPHICS)(void*);
typedef LONG (WINAPI *PFN_GP_GETWIDTH)(void*, UINT*);
typedef LONG (WINAPI *PFN_GP_GETHEIGHT)(void*, UINT*);
typedef LONG (WINAPI *PFN_GP_DIMCOUNT)(void*, UINT*);
typedef LONG (WINAPI *PFN_GP_DIMLIST)(void*, GUID*, UINT);
typedef LONG (WINAPI *PFN_GP_FRAMECOUNT)(void*, const GUID*, UINT*);
typedef LONG (WINAPI *PFN_GP_SELECTFRAME)(void*, const GUID*, UINT);
typedef LONG (WINAPI *PFN_GP_PROPSIZE)(void*, ULONG, UINT*);
typedef LONG (WINAPI *PFN_GP_GETPROP)(void*, ULONG, UINT, PropItemV0*);

typedef struct {
    HMODULE mod;
    ULONG_PTR token;
    PFN_GP_STARTUP Startup;
    PFN_GP_SHUTDOWN Shutdown;
    PFN_GP_BMPFROMFILE BitmapFromFile;
    PFN_GP_BMPFROMSCAN0 BitmapFromScan0;
    PFN_GP_GETGRAPHICS GetGraphics;
    PFN_GP_SETCOMP SetComp;
    PFN_GP_SETINTERP SetInterp;
    PFN_GP_DRAWIMAGE DrawImage;
    PFN_GP_DISPOSEIMAGE DisposeImage;
    PFN_GP_DELETEGRAPHICS DeleteGraphics;
    PFN_GP_GETWIDTH GetWidth;
    PFN_GP_GETHEIGHT GetHeight;
    PFN_GP_DIMCOUNT DimCount;
    PFN_GP_DIMLIST DimList;
    PFN_GP_FRAMECOUNT FrameCount;
    PFN_GP_SELECTFRAME SelectFrame;
    PFN_GP_PROPSIZE PropSize;
    PFN_GP_GETPROP GetProp;
    int ready;
    int tried;
} GdiPlusApi;

static GdiPlusApi g_gp;
static const GUID GUID_FRAME_TIME = {0x6AEDBD6D,0x3FB5,0x418A,{0x83,0xA6,0x7F,0x45,0x22,0x9D,0xC8,0x72}};

static void *gp_sym(const char *name) { return (void*)GetProcAddress(g_gp.mod, name); }

static int gdiplus_init(void) {
    if (g_gp.ready) return 1;
    if (g_gp.tried) return 0;
    g_gp.tried = 1;
    g_gp.mod = LoadLibraryW(L"gdiplus.dll");
    if (!g_gp.mod) return 0;
    g_gp.Startup = (PFN_GP_STARTUP)gp_sym("GdiplusStartup");
    g_gp.Shutdown = (PFN_GP_SHUTDOWN)gp_sym("GdiplusShutdown");
    g_gp.BitmapFromFile = (PFN_GP_BMPFROMFILE)gp_sym("GdipCreateBitmapFromFile");
    g_gp.BitmapFromScan0 = (PFN_GP_BMPFROMSCAN0)gp_sym("GdipCreateBitmapFromScan0");
    g_gp.GetGraphics = (PFN_GP_GETGRAPHICS)gp_sym("GdipGetImageGraphicsContext");
    g_gp.SetComp = (PFN_GP_SETCOMP)gp_sym("GdipSetCompositingMode");
    g_gp.SetInterp = (PFN_GP_SETINTERP)gp_sym("GdipSetInterpolationMode");
    g_gp.DrawImage = (PFN_GP_DRAWIMAGE)gp_sym("GdipDrawImageRectI");
    g_gp.DisposeImage = (PFN_GP_DISPOSEIMAGE)gp_sym("GdipDisposeImage");
    g_gp.DeleteGraphics = (PFN_GP_DELETEGRAPHICS)gp_sym("GdipDeleteGraphics");
    g_gp.GetWidth = (PFN_GP_GETWIDTH)gp_sym("GdipGetImageWidth");
    g_gp.GetHeight = (PFN_GP_GETHEIGHT)gp_sym("GdipGetImageHeight");
    g_gp.DimCount = (PFN_GP_DIMCOUNT)gp_sym("GdipImageGetFrameDimensionsCount");
    g_gp.DimList = (PFN_GP_DIMLIST)gp_sym("GdipImageGetFrameDimensionsList");
    g_gp.FrameCount = (PFN_GP_FRAMECOUNT)gp_sym("GdipImageGetFrameCount");
    g_gp.SelectFrame = (PFN_GP_SELECTFRAME)gp_sym("GdipImageSelectActiveFrame");
    g_gp.PropSize = (PFN_GP_PROPSIZE)gp_sym("GdipGetPropertyItemSize");
    g_gp.GetProp = (PFN_GP_GETPROP)gp_sym("GdipGetPropertyItem");
    if (!g_gp.Startup || !g_gp.BitmapFromFile || !g_gp.BitmapFromScan0 ||
        !g_gp.GetGraphics || !g_gp.DrawImage || !g_gp.DisposeImage) return 0;
    GdiplusStartupInputV0 in;
    ZeroMemory(&in, sizeof(in));
    in.GdiplusVersion = 1;
    if (g_gp.Startup(&g_gp.token, &in, NULL) != 0) return 0;
    g_gp.ready = 1;
    return 1;
}

static int gp_draw_to_image(void *srcBmp, int w, int h, Image *out) {
    if (!image_alloc(out, w, h)) return 0;
    void *dstBmp = NULL;
    if (g_gp.BitmapFromScan0(w, h, w * 4, PIXFMT_32BPP_PARGB, out->px, &dstBmp) != 0) {
        image_free(out);
        return 0;
    }
    void *g = NULL;
    if (g_gp.GetGraphics(dstBmp, &g) != 0 || !g) {
        g_gp.DisposeImage(dstBmp);
        image_free(out);
        return 0;
    }
    if (g_gp.SetComp) g_gp.SetComp(g, GDIP_COMP_SOURCECOPY);
    if (g_gp.SetInterp) g_gp.SetInterp(g, GDIP_INTERP_HQBICUBIC);
    g_gp.DrawImage(g, srcBmp, 0, 0, w, h);
    g_gp.DeleteGraphics(g);
    g_gp.DisposeImage(dstBmp);
    image_unpremultiply(out);
    return 1;
}

/* Load all frames from a GIF/PNG/JPG/BMP. For static formats, one frame. */
static int image_load_frames(const wchar_t *path, Image **frames, int *nframes,
                             int *delays, int maxFrames) {
    *frames = NULL; *nframes = 0;
    if (!gdiplus_init()) return 0;
    void *bmp = NULL;
    if (g_gp.BitmapFromFile(path, &bmp) != 0 || !bmp) return 0;
    UINT w = 0, h = 0;
    if (g_gp.GetWidth) g_gp.GetWidth(bmp, &w);
    if (g_gp.GetHeight) g_gp.GetHeight(bmp, &h);
    if (!w || !h || w > 8192 || h > 8192) { g_gp.DisposeImage(bmp); return 0; }

    UINT count = 0;
    GUID dim = GUID_FRAME_TIME;
    int haveTime = 0;
    if (g_gp.DimCount && g_gp.DimList && g_gp.FrameCount) {
        UINT nd = 0;
        if (g_gp.DimCount(bmp, &nd) == 0 && nd > 0) {
            GUID dims[8];
            if (g_gp.DimList(bmp, dims, nd) == 0) {
                dim = dims[0];
                haveTime = (memcmp(&dim, &GUID_FRAME_TIME, sizeof(GUID)) == 0);
                if (g_gp.FrameCount(bmp, &dim, &count) != 0) count = 0;
            }
        }
    }
    if (!count) count = 1;
    if ((int)count > maxFrames) count = (UINT)maxFrames;

    /* per-frame delays (milliseconds) */
    int *dly = (int*)calloc(count, sizeof(int));
    for (UINT i = 0; i < count; i++) dly[i] = 100;
    if (haveTime && g_gp.PropSize && g_gp.GetProp) {
        UINT sz = 0;
        if (g_gp.PropSize(bmp, PROP_TAG_FRAME_DELAY, &sz) == 0 && sz >= 4) {
            PropItemV0 *pi = (PropItemV0*)malloc(sz);
            if (pi) {
                if (g_gp.GetProp(bmp, PROP_TAG_FRAME_DELAY, sz, pi) == 0 && pi->value) {
                    UINT n = pi->length / 4;
                    for (UINT i = 0; i < count && i < n; i++) {
                        int d = ((int*)pi->value)[i];
                        /* GIF frame delay is in hundredths of a second. */
                        if (d > 0) dly[i] = d * 10;
                        else dly[i] = 100;
                    }
                }
                free(pi);
            }
        }
    }

    Image *arr = (Image*)calloc(count, sizeof(Image));
    int made = 0;
    for (UINT i = 0; i < count; i++) {
        if (haveTime && g_gp.SelectFrame) g_gp.SelectFrame(bmp, &dim, i);
        if (!gp_draw_to_image(bmp, (int)w, (int)h, &arr[made])) break;
        if (delays) delays[made] = dly[i];
        made++;
    }
    free(dly);
    g_gp.DisposeImage(bmp);
    if (!made) { free(arr); return 0; }
    *frames = arr; *nframes = made;
    return 1;
}

/* split a horizontally packed spritesheet into square frames */
static int image_split_sheet(Image *sheet, Image **frames, int *nframes, int maxFrames) {
    *frames = NULL; *nframes = 0;
    if (!sheet->px || sheet->h <= 0) return 0;
    int n = sheet->w / sheet->h;
    if (n < 1) n = 1;
    if (n > maxFrames) n = maxFrames;
    Image *arr = (Image*)calloc(n, sizeof(Image));
    for (int i = 0; i < n; i++) {
        image_alloc(&arr[i], sheet->h, sheet->h);
        for (int y = 0; y < sheet->h; y++) {
            memcpy(arr[i].px + (size_t)y * sheet->h * 4,
                   sheet->px + ((size_t)y * sheet->w + (size_t)i * sheet->h) * 4,
                   (size_t)sheet->h * 4);
        }
    }
    *frames = arr; *nframes = n;
    return 1;
}

/* ------------------------------------------------------------------ */
/* .cur / .ani writers                                                */
/* ------------------------------------------------------------------ */

typedef struct {
    unsigned char *d;
    DWORD len, cap;
} Buf;

static void buf_init(Buf *b) { b->d = NULL; b->len = b->cap = 0; }
static void buf_free(Buf *b) { if (b->d) free(b->d); b->d = NULL; b->len = b->cap = 0; }
static int buf_need(Buf *b, DWORD add) {
    if (b->len + add <= b->cap) return 1;
    DWORD nc = b->cap ? b->cap : 256;
    while (nc < b->len + add) nc *= 2;
    unsigned char *nd = (unsigned char*)realloc(b->d, nc);
    if (!nd) return 0;
    b->d = nd; b->cap = nc;
    return 1;
}
static void buf_put(Buf *b, const void *p, DWORD n) {
    if (!buf_need(b, n)) return;
    if (n) memcpy(b->d + b->len, p, n);
    b->len += n;
}
static void buf_u32(Buf *b, DWORD v) { buf_put(b, &v, 4); }
static void buf_u16(Buf *b, WORD v) { buf_put(b, &v, 2); }
static void buf_byte(Buf *b, unsigned char v) { buf_put(&*b, &v, 1); }
static DWORD buf_begin(Buf *b, const char *id) {
    buf_put(b, id, 4);
    DWORD off = b->len;
    buf_u32(b, 0);
    return off;
}
static void buf_end(Buf *b, DWORD sizeOff) {
    DWORD sz = b->len - sizeOff - 4;
    b->d[sizeOff] = (unsigned char)(sz & 0xFF);
    b->d[sizeOff+1] = (unsigned char)((sz >> 8) & 0xFF);
    b->d[sizeOff+2] = (unsigned char)((sz >> 16) & 0xFF);
    b->d[sizeOff+3] = (unsigned char)((sz >> 24) & 0xFF);
    if (sz & 1) { unsigned char z = 0; buf_put(b, &z, 1); }
}

static int img_square(const Image *img) {
    return img->w > 0 && img->w == img->h;
}

/* One DIB (BITMAPINFOHEADER + 32bpp XOR + 1bpp AND). */
static void build_dib(Buf *b, const Image *img) {
    int w = img->w, h = img->h;
    int maskStride = ((w + 31) / 32) * 4;
    DWORD maskBytes = (DWORD)maskStride * h;
    DWORD xorBytes = (DWORD)w * h * 4;

    buf_u32(b, 40);            /* biSize */
    buf_u32(b, (DWORD)w);      /* biWidth */
    buf_u32(b, (DWORD)(h * 2));/* biHeight (xor + and) */
    buf_u16(b, 1);             /* biPlanes */
    buf_u16(b, 32);            /* biBitCount */
    buf_u32(b, 0);             /* BI_RGB */
    buf_u32(b, xorBytes + maskBytes);
    buf_u32(b, 0); buf_u32(b, 0);
    buf_u32(b, 0); buf_u32(b, 0);

    for (int y = h - 1; y >= 0; y--) {
        buf_put(b, img->px + (size_t)y * w * 4, (DWORD)w * 4);
    }
    /* AND mask: zero = opaque wherever alpha is used; Windows blends 32bpp. */
    if (buf_need(b, maskBytes)) {
        memset(b->d + b->len, 0, maskBytes);
        b->len += maskBytes;
    }
}

/* Full single-entry .cur file blob. */
static Buf build_cur_blob(const Image *img, int hx, int hy) {
    Buf b; buf_init(&b);
    buf_u16(&b, 0); buf_u16(&b, 2); buf_u16(&b, 1);
    buf_byte(&b, (unsigned char)(img->w >= 256 ? 0 : img->w));
    buf_byte(&b, (unsigned char)(img->h >= 256 ? 0 : img->h));
    buf_byte(&b, 0); buf_byte(&b, 0);
    buf_u16(&b, (WORD)(hx < 0 ? 0 : hx));
    buf_u16(&b, (WORD)(hy < 0 ? 0 : hy));
    Buf dib; buf_init(&dib);
    build_dib(&dib, img);
    buf_u32(&b, dib.len);
    buf_u32(&b, 22);
    buf_put(&b, dib.d, dib.len);
    buf_free(&dib);
    return b;
}

static int write_cur(const wchar_t *path, const Image *img, int hx, int hy) {
    if (!img_square(img)) return 0;
    Buf b = build_cur_blob(img, hx, hy);
    int ok = write_file_all(path, b.d, b.len);
    buf_free(&b);
    return ok;
}

static void build_ani(Buf *out, Image *frames, int n, int *delays,
                      int hx, int hy, const wchar_t *name) {
    char nameU[128];
    utf16_to_utf8(name ? name : L"v0idcursor", nameU, sizeof(nameU));

    DWORD rif = buf_begin(out, "RIFF");
    buf_put(out, "ACON", 4);

    DWORD info = buf_begin(out, "LIST");
    buf_put(out, "INFO", 4);
    DWORD inam = buf_begin(out, "INAM");
    buf_put(out, nameU, (DWORD)strlen(nameU) + 1);
    buf_end(out, inam);
    buf_end(out, info);

    int steps = n;
    DWORD jif = ms_to_jif(delays && n > 0 ? delays[0] : 100);
    DWORD anih = buf_begin(out, "anih");
    buf_u32(out, 36);
    buf_u32(out, (DWORD)n);
    buf_u32(out, (DWORD)steps);
    buf_u32(out, (DWORD)frames[0].w);
    buf_u32(out, (DWORD)frames[0].h);
    buf_u32(out, 32);
    buf_u32(out, 1);
    buf_u32(out, jif);
    buf_u32(out, 1);          /* AF_ICON */
    buf_end(out, anih);

    DWORD rate = buf_begin(out, "rate");
    for (int i = 0; i < steps; i++) {
        int d = (delays && delays[i] > 0) ? delays[i] : 100;
        buf_u32(out, ms_to_jif(d));
    }
    buf_end(out, rate);

    DWORD seq = buf_begin(out, "seq ");
    for (int i = 0; i < steps; i++) buf_u32(out, (DWORD)i);
    buf_end(out, seq);

    DWORD fram = buf_begin(out, "LIST");
    buf_put(out, "fram", 4);
    for (int i = 0; i < n; i++) {
        Buf cb = build_cur_blob(&frames[i], hx, hy);
        DWORD icon = buf_begin(out, "icon");
        buf_put(out, cb.d, cb.len);
        buf_end(out, icon);
        buf_free(&cb);
    }
    buf_end(out, fram);
    buf_end(out, rif);
}

static int write_ani(const wchar_t *path, Image *frames, int n, int *delays,
                     int hx, int hy, const wchar_t *name) {
    if (n <= 0 || !img_square(&frames[0])) return 0;
    Buf b; buf_init(&b);
    build_ani(&b, frames, n, delays, hx, hy, name);
    int ok = write_file_all(path, b.d, b.len);
    buf_free(&b);
    return ok;
}

/* Resize + write generated cursor. */
static int generate_role_media(Pack *p, int idx, Image *frames, int n,
                               int *delays, int size, int hx, int hy) {
    if (idx < 0 || idx >= NROLES || n <= 0) return 0;
    if (size < 8) size = 8; if (size > 256) size = 256;
    Image *scaled = (Image*)calloc(n, sizeof(Image));
    if (!scaled) return 0;
    for (int i = 0; i < n; i++) image_resize(&frames[i], &scaled[i], size, size);
    wchar_t gdir[MAXPATHW], path[MAXPATHW], fname[160];
    _snwprintf(gdir, MAXPATHW, L"%s\\assets\\generated", p->dir); gdir[MAXPATHW-1] = 0;
    make_dirs(gdir);
    _snwprintf(fname, 160, L"%s.%s", ROLE_KEYS[idx], n > 1 ? L"ani" : L"cur");
    fname[159] = 0;
    path_join(path, MAXPATHW, gdir, fname);
    int ok;
    if (n > 1) ok = write_ani(path, scaled, n, delays, hx, hy, ROLE_LABELS[idx]);
    else ok = write_cur(path, &scaled[0], hx, hy);
    for (int i = 0; i < n; i++) image_free(&scaled[i]);
    free(scaled);
    if (!ok) return 0;
    pack_set_role_file(p, idx, path);
    p->roles[idx].hx = hx;
    p->roles[idx].hy = hy;
    p->roles[idx].hsize = size;
    pack_save(p);
    return 1;
}

/* ------------------------------------------------------------------ */
/* procedural app icon                                                */
/* ------------------------------------------------------------------ */

/* Write a one-image .ico using the same DIB builder as the cursor writer,
 * then let Windows parse it. Avoids fragile CreateIconIndirect paths. */
static HICON icon_from_bgra(const unsigned char *bgra, int w, int h) {
    if (!bgra || w <= 0 || h <= 0) return NULL;
    Image im;
    im.px = (unsigned char*)bgra;
    im.w = w; im.h = h;

    Buf ico;
    buf_init(&ico);
    buf_u16(&ico, 0);
    buf_u16(&ico, 1);          /* type 1 = icon */
    buf_u16(&ico, 1);
    buf_byte(&ico, (unsigned char)(w >= 256 ? 0 : w));
    buf_byte(&ico, (unsigned char)(h >= 256 ? 0 : h));
    buf_byte(&ico, 0);
    buf_byte(&ico, 0);
    buf_u16(&ico, 1);          /* planes */
    buf_u16(&ico, 32);         /* bitcount */
    Buf dib;
    buf_init(&dib);
    build_dib(&dib, &im);
    buf_u32(&ico, dib.len);
    buf_u32(&ico, 22);
    buf_put(&ico, dib.d, dib.len);
    buf_free(&dib);

    wchar_t tmp[MAXPATHW];
    _snwprintf(tmp, MAXPATHW, L"%s\\v0id-icon-%lu.ico", g_exeDir,
               (unsigned long)GetCurrentProcessId());
    tmp[MAXPATHW-1] = 0;
    HICON ic = NULL;
    if (write_file_all(tmp, ico.d, ico.len)) {
        ic = (HICON)LoadImageW(NULL, tmp, IMAGE_ICON, w, h, LR_LOADFROMFILE);
        DeleteFileW(tmp);
    }
    buf_free(&ico);
    return ic;
}

static int point_in_poly(int x, int y, const int *pts, int npts) {
    int inside = 0;
    for (int i = 0, j = npts - 1; i < npts; j = i++) {
        int xi = pts[i*2], yi = pts[i*2+1];
        int xj = pts[j*2], yj = pts[j*2+1];
        if (((yi > y) != (yj > y)) &&
            (x < (xj - xi) * (y - yi) / (yj - yi + (yj >= yi ? 1 : -1)) + xi))
            inside = !inside;
    }
    return inside;
}

static HICON make_app_icon(int sz) {
    if (sz < 16) sz = 16;
    Image im;
    if (!image_alloc(&im, sz, sz)) return NULL;
    int c = sz / 2;
    int rOuter = sz * 46 / 100;
    int rInner = sz * 40 / 100;
    /* arrow polygon from a canonical 12x19 shape */
    static const int base[16] = {0,0, 0,18, 4,14, 7,19, 9,18, 6,13, 11,13, 0,0};
    int pts[16];
    int scale = sz * 62 / 100 / 19;
    if (scale < 1) scale = 1;
    int ox = sz * 27 / 100, oy = sz * 19 / 100;
    for (int i = 0; i < 8; i++) {
        pts[i*2] = ox + base[i*2] * scale;
        pts[i*2+1] = oy + base[i*2+1] * scale;
    }
    for (int y = 0; y < sz; y++) {
        for (int x = 0; x < sz; x++) {
            int dx = x - c, dy = y - c;
            int d2 = dx*dx + dy*dy;
            unsigned char *p = im.px + ((size_t)y * sz + x) * 4;
            if (d2 <= rOuter*rOuter) {
                int t = (y * 255) / (sz > 1 ? sz - 1 : 1);
                /* dark navy disc (BGRA) */
                p[2] = (unsigned char)(14 + t * 12 / 255);
                p[1] = (unsigned char)(20 + t * 22 / 255);
                p[0] = (unsigned char)(34 + t * 40 / 255);
                p[3] = 255;
                if (d2 >= rInner*rInner) {
                    /* sapphire rim: brighter toward the upper left */
                    int lift = (-(dx + dy) + sz) * 90 / (sz * 2 + 1);
                    if (lift < 0) lift = 0;
                    int rr = 34 + lift / 2;
                    int gg = 84 + lift;
                    int bb = 190 + lift;
                    if (bb > 255) bb = 255;
                    p[2] = (unsigned char)rr;
                    p[1] = (unsigned char)gg;
                    p[0] = (unsigned char)bb;
                    p[3] = 255;
                }
                if (point_in_poly(x, y, pts, 8)) {
                    p[0] = 245; p[1] = 249; p[2] = 255; p[3] = 255;
                }
            }
        }
    }
    HICON ic = (HICON)icon_from_bgra(im.px, sz, sz);
    image_free(&im);
    return ic;
}
/* ------------------------------------------------------------------ */
/* paths + config                                                     */
/* ------------------------------------------------------------------ */

static wchar_t g_cfgPath[MAXPATHW];
static wchar_t g_statePath[MAXPATHW];
static wchar_t g_backupDir[MAXPATHW];
static wchar_t g_packDir[MAXPATHW];   /* active pack dir */
static int g_genSize = 32;
static int g_fps = 0;                 /* 0 = honor source delays */
static int g_autostart = 0;
static int g_applied = 0;
static int g_confirmApply = 1;        /* first apply always asks */

static void paths_init(void) {
    get_exe_dir(g_exeDir, MAXPATHW);
    path_join(g_cfgPath, MAXPATHW, g_exeDir, L"config.ini");
    path_join(g_statePath, MAXPATHW, g_exeDir, L"state.ini");
    path_join(g_backupDir, MAXPATHW, g_exeDir, L"backup");
    make_dirs(g_backupDir);
}

static void config_load(void) {
    ini_ensure_unicode(g_cfgPath);
    ini_get(g_cfgPath, L"app", L"pack", L"", g_packDir, MAXPATHW);
    {
        int def = GetSystemMetrics(SM_CXCURSOR);
        if (def < 32 || def > 256) def = 32;
        g_genSize = ini_get_int(g_cfgPath, L"app", L"size", def);
    }
    g_fps = ini_get_int(g_cfgPath, L"app", L"fps", 0);
    g_autostart = ini_get_int(g_cfgPath, L"app", L"autostart", 0);
    if (g_genSize < 32) g_genSize = 32;
    if (g_genSize > 256) g_genSize = 256;
    if (g_fps < 0) g_fps = 0;
    if (g_fps > 120) g_fps = 120;
}

static void config_save(void) {
    ini_ensure_unicode(g_cfgPath);
    ini_set(g_cfgPath, L"app", L"pack", g_packDir);
    ini_set_int(g_cfgPath, L"app", L"size", g_genSize);
    ini_set_int(g_cfgPath, L"app", L"fps", g_fps);
    ini_set_int(g_cfgPath, L"app", L"autostart", g_autostart);
}

static void autostart_apply(int on) {
    HKEY k;
    if (RegCreateKeyExW(HKEY_CURRENT_USER,
            L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",
            0, NULL, 0, KEY_SET_VALUE, NULL, &k, NULL) != ERROR_SUCCESS) return;
    if (on) {
        wchar_t exe[MAXPATHW], quoted[MAXPATHW + 8];
        get_exe_path(exe, MAXPATHW);
        _snwprintf(quoted, MAXPATHW + 8, L"\"%s\"", exe);
        quoted[MAXPATHW + 7] = 0;
        RegSetValueExW(k, L"v0idcursor", 0, REG_SZ, (const BYTE*)quoted,
                       (DWORD)((wcslen(quoted) + 1) * sizeof(wchar_t)));
    } else {
        RegDeleteValueW(k, L"v0idcursor");
    }
    RegCloseKey(k);
}

/* ------------------------------------------------------------------ */
/* registry snapshot / apply / restore                                */
/* ------------------------------------------------------------------ */

typedef struct {
    wchar_t value[NROLES][MAXPATHW];
    DWORD type[NROLES];
    int present[NROLES];
    wchar_t scheme[160];
    int schemePresent;
    DWORD baseSize;
    int baseSizePresent;
} RegSnap;

static void reg_read(RegSnap *s) {
    ZeroMemory(s, sizeof(*s));
    HKEY k;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Control Panel\\Cursors", 0,
                      KEY_READ, &k) != ERROR_SUCCESS) return;
    for (int i = 0; i < NROLES; i++) {
        DWORD type = 0, cb = MAXPATHW * sizeof(wchar_t);
        wchar_t tmp[MAXPATHW];
        ZeroMemory(tmp, sizeof(tmp));
        LONG r = RegQueryValueExW(k, ROLE_KEYS[i], NULL, &type, (BYTE*)tmp, &cb);
        if (r == ERROR_SUCCESS) {
            tmp[MAXPATHW - 1] = 0;
            str_copy(s->value[i], MAXPATHW, tmp);
            s->type[i] = type;
            s->present[i] = 1;
        }
    }
    DWORD type = 0, cb = 160 * sizeof(wchar_t);
    wchar_t tmp[160];
    ZeroMemory(tmp, sizeof(tmp));
    if (RegQueryValueExW(k, L"", NULL, &type, (BYTE*)tmp, &cb) == ERROR_SUCCESS) {
        tmp[159] = 0;
        str_copy(s->scheme, 160, tmp);
        s->schemePresent = 1;
    }
    /* CursorBaseSize controls how large Windows draws the scheme cursors. */
    DWORD bs = 0, bcb = sizeof(bs), btype = 0;
    if (RegQueryValueExW(k, L"CursorBaseSize", NULL, &btype, (BYTE*)&bs, &bcb) == ERROR_SUCCESS
        && btype == REG_DWORD) {
        s->baseSize = bs;
        s->baseSizePresent = 1;
    }
    RegCloseKey(k);
}

static void snap_save(const wchar_t *path, const RegSnap *s) {
    ini_ensure_unicode(path);
    wchar_t b[64];
    SYSTEMTIME st; GetLocalTime(&st);
    _snwprintf(b, 64, L"%04d-%02d-%02d %02d:%02d:%02d", st.wYear, st.wMonth, st.wDay,
               st.wHour, st.wMinute, st.wSecond);
    b[63] = 0;
    ini_set(path, L"meta", L"time", b);
    ini_set(path, L"meta", L"scheme", s->scheme);
    ini_set_int(path, L"meta", L"scheme_present", s->schemePresent);
    ini_set_int(path, L"meta", L"base_size", (int)s->baseSize);
    ini_set_int(path, L"meta", L"base_size_present", s->baseSizePresent);
    for (int i = 0; i < NROLES; i++) {
        ini_set_int(path, ROLE_KEYS[i], L"present", s->present[i]);
        ini_set(path, ROLE_KEYS[i], L"value", s->value[i]);
    }
}

static int snap_load(const wchar_t *path, RegSnap *s) {
    ZeroMemory(s, sizeof(*s));
    if (!file_exists(path)) return 0;
    ini_get(path, L"meta", L"scheme", L"", s->scheme, 160);
    s->schemePresent = ini_get_int(path, L"meta", L"scheme_present", 0);
    s->baseSize = (DWORD)ini_get_int(path, L"meta", L"base_size", 0);
    s->baseSizePresent = ini_get_int(path, L"meta", L"base_size_present", 0);
    for (int i = 0; i < NROLES; i++) {
        s->present[i] = ini_get_int(path, ROLE_KEYS[i], L"present", 0);
        ini_get(path, ROLE_KEYS[i], L"value", L"", s->value[i], MAXPATHW);
    }
    return 1;
}

static void cursor_size_apply(int px);

static void reg_write_snap(const RegSnap *s) {
    HKEY k;    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Control Panel\\Cursors", 0,
                      KEY_SET_VALUE, &k) != ERROR_SUCCESS) return;
    for (int i = 0; i < NROLES; i++) {
        if (s->present[i]) {
            DWORD type = s->type[i] ? s->type[i] : REG_SZ;
            if (type != REG_SZ && type != REG_EXPAND_SZ) type = REG_SZ;
            RegSetValueExW(k, ROLE_KEYS[i], 0, type, (const BYTE*)s->value[i],
                           (DWORD)((wcslen(s->value[i]) + 1) * sizeof(wchar_t)));
        } else {
            RegDeleteValueW(k, ROLE_KEYS[i]);
        }
    }
    if (s->schemePresent) {
        RegSetValueExW(k, L"", 0, REG_SZ, (const BYTE*)s->scheme,
                       (DWORD)((wcslen(s->scheme) + 1) * sizeof(wchar_t)));
    } else {
        RegDeleteValueW(k, L"");
    }
    if (s->baseSizePresent) {
        DWORD bs = s->baseSize;
        RegSetValueExW(k, L"CursorBaseSize", 0, REG_DWORD, (const BYTE*)&bs, sizeof(bs));
    }
    RegCloseKey(k);
    if (s->baseSizePresent) cursor_size_apply((int)s->baseSize);
}

static void cursors_refresh(void) {
    SystemParametersInfoW(SPI_SETCURSORS, 0, NULL, SPIF_UPDATEINIFILE | SPIF_SENDCHANGE);
}

/* Undocumented Win10/11 action used by Settings to resize pointers live.
 * SPI_SETCURSORS alone does not refresh CursorBaseSize. */
#define SPI_SET_CURSOR_SIZE_V0 0x2029
static void cursor_size_apply(int px) {
    /* Windows accepts 32..256 here; below 32 it keeps the 32 px base. */
    if (px < 32) px = 32;
    if (px > 256) px = 256;
    SystemParametersInfoW(SPI_SET_CURSOR_SIZE_V0, 0, (PVOID)(INT_PTR)px,
                          SPIF_UPDATEINIFILE | SPIF_SENDCHANGE);
    /* Tell shell/apps that the pointer size changed so cached cursors reload. */
    DWORD_PTR unused = 0;
    SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0,
                        (LPARAM)L"CursorSize", SMTO_ABORTIFHUNG, 300, &unused);
}

static void reg_write_pack(const Pack *p) {
    HKEY k;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Control Panel\\Cursors", 0,
                      KEY_SET_VALUE, &k) != ERROR_SUCCESS) return;
    for (int i = 0; i < NROLES; i++) {
        const RoleEntry *r = &p->roles[i];
        if (r->file[0] && file_exists(r->file)) {
            RegSetValueExW(k, ROLE_KEYS[i], 0, REG_SZ, (const BYTE*)r->file,
                           (DWORD)((wcslen(r->file) + 1) * sizeof(wchar_t)));
        } else {
            RegDeleteValueW(k, ROLE_KEYS[i]);
        }
    }
    if (p->name[0]) {
        RegSetValueExW(k, L"", 0, REG_SZ, (const BYTE*)p->name,
                       (DWORD)((wcslen(p->name) + 1) * sizeof(wchar_t)));
    }
    /* Make Windows draw the scheme at the size the slider chose. Without this,
     * Windows keeps rescaling to the old CursorBaseSize and the applied size
     * appears not to change. */
    {
        int px = g_genSize;
        if (px < 32) px = 32;
        if (px > 256) px = 256;
        DWORD bs = (DWORD)px;
        RegSetValueExW(k, L"CursorBaseSize", 0, REG_DWORD, (const BYTE*)&bs, sizeof(bs));
    }
    RegCloseKey(k);
    cursor_size_apply(g_genSize);
    cursors_refresh();
}

static int state_pending_get(wchar_t *backup, int cap) {
    backup[0] = 0;
    if (!file_exists(g_statePath)) return 0;
    int pending = ini_get_int(g_statePath, L"state", L"pending", 0);
    ini_get(g_statePath, L"state", L"backup", L"", backup, cap);
    return pending && backup[0] && file_exists(backup);
}

static void state_set(int pending, const wchar_t *backup) {
    ini_ensure_unicode(g_statePath);
    ini_set_int(g_statePath, L"state", L"pending", pending);
    ini_set(g_statePath, L"state", L"backup", backup ? backup : L"");
}

static void backup_name(wchar_t *out, int cap) {
    SYSTEMTIME st; GetLocalTime(&st);
    wchar_t n[160];
    _snwprintf(n, 160, L"registry-%04d%02d%02d-%02d%02d%02d.ini",
               st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    n[159] = 0;
    path_join(out, cap, g_backupDir, n);
}

static wchar_t g_backupPath[MAXPATHW];
static wchar_t g_originalPath[MAXPATHW];

static int copy_file_w(const wchar_t *src, const wchar_t *dst);

static void original_path_init(void) {
    if (!g_originalPath[0])
        path_join(g_originalPath, MAXPATHW, g_backupDir, L"original.ini");
}

/* Import the oldest timestamped snapshot made by older builds, so an existing
 * user keeps their real pre-v0idcursor cursors as the original. */
static void original_migrate(void) {
    original_path_init();
    if (file_exists(g_originalPath)) return;
    wchar_t pat[MAXPATHW];
    path_join(pat, MAXPATHW, g_backupDir, L"registry-*.ini");
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    wchar_t oldest[160];
    oldest[0] = 0;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        if (!oldest[0] || lstrcmpiW(fd.cFileName, oldest) < 0)
            lstrcpynW(oldest, fd.cFileName, 160);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    if (oldest[0]) {
        wchar_t src[MAXPATHW];
        path_join(src, MAXPATHW, g_backupDir, oldest);
        copy_file_w(src, g_originalPath);
    }
}

/* Older original.ini files predate size tracking; record the current base size
 * once so a later restore can put the pointer size back. */
static void original_patch_base_size(void) {
    original_path_init();
    if (!file_exists(g_originalPath)) return;
    if (ini_get_int(g_originalPath, L"meta", L"base_size_present", 0)) return;
    HKEY k;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Control Panel\\Cursors", 0,
                      KEY_READ, &k) != ERROR_SUCCESS) return;
    DWORD bs = 0, cb = sizeof(bs), type = 0;
    if (RegQueryValueExW(k, L"CursorBaseSize", NULL, &type, (BYTE*)&bs, &cb) == ERROR_SUCCESS
        && type == REG_DWORD) {
        ini_set_int(g_originalPath, L"meta", L"base_size", (int)bs);
        ini_set_int(g_originalPath, L"meta", L"base_size_present", 1);
    }
    RegCloseKey(k);
}

/* Capture the true original once; later applies never overwrite it. */
static void original_ensure(void) {
    original_path_init();
    original_migrate();
    if (file_exists(g_originalPath)) {
        original_patch_base_size();
        return;
    }
    RegSnap snap;
    reg_read(&snap);
    snap_save(g_originalPath, &snap);
}

/* Applies the pack. The pre-v0idcursor cursor state is snapshotted only once;
 * later applies never replace it with an already-custom state. */
static int apply_pack(Pack *p) {
    if (!g_applied) {
        original_ensure();
        str_copy(g_backupPath, MAXPATHW, g_originalPath);
        g_applied = 1;
        state_set(1, g_backupPath);
    }
    reg_write_pack(p);
    config_save();
    return 1;
}

static int restore_original(void) {
    wchar_t backup[MAXPATHW];
    backup[0] = 0;
    if (!g_backupPath[0]) {
        if (!state_pending_get(backup, MAXPATHW)) {
            /* No active apply: still let the user restore the true original. */
            original_path_init();
            original_migrate();
            original_patch_base_size();
            if (file_exists(g_originalPath)) {
                str_copy(backup, MAXPATHW, g_originalPath);
            } else {
                if (g_applied) { g_applied = 0; state_set(0, L""); }
                return 0;
            }
        }
        str_copy(g_backupPath, MAXPATHW, backup);
    }
    RegSnap snap;
    if (!snap_load(g_backupPath, &snap)) return 0;
    reg_write_snap(&snap);
    cursors_refresh();
    g_applied = 0;
    g_backupPath[0] = 0;
    state_set(0, L"");
    return 1;
}

/* ------------------------------------------------------------------ */
/* text file reading (INF can be ANSI or UTF-16)                      */
/* ------------------------------------------------------------------ */

static wchar_t *read_text_w(const wchar_t *path) {
    unsigned char *buf = NULL;
    DWORD len = 0;
    if (!read_file_all(path, &buf, &len) || len < 2) { if (buf) free(buf); return NULL; }
    wchar_t *out = NULL;
    if (buf[0] == 0xFF && buf[1] == 0xFE) {
        DWORD cch = (len - 2) / 2;
        out = (wchar_t*)calloc(cch + 2, sizeof(wchar_t));
        if (out) memcpy(out, buf + 2, cch * 2);
    } else if (buf[0] == 0xFE && buf[1] == 0xFF) {
        DWORD cch = (len - 2) / 2;
        out = (wchar_t*)calloc(cch + 2, sizeof(wchar_t));
        if (out) for (DWORD i = 0; i < cch; i++)
            out[i] = (wchar_t)((buf[2 + i*2] << 8) | buf[3 + i*2]);
    } else {
        int cch = MultiByteToWideChar(CP_ACP, 0, (char*)buf, (int)len, NULL, 0);
        if (cch > 0) {
            out = (wchar_t*)calloc(cch + 2, sizeof(wchar_t));
            if (out) MultiByteToWideChar(CP_ACP, 0, (char*)buf, (int)len, out, cch);
        }
    }
    free(buf);
    return out;
}

static wchar_t *trim_w(wchar_t *s) {
    while (*s == L' ' || *s == L'\t' || *s == L'\r' || *s == L'\n' || *s == L'"') s++;
    int n = (int)wcslen(s);
    while (n > 0) {
        wchar_t c = s[n-1];
        if (c == L' ' || c == L'\t' || c == L'\r' || c == L'\n' || c == L'"') s[--n] = 0;
        else break;
    }
    return s;
}

static void strip_quotes(wchar_t *s) {
    int n = (int)wcslen(s);
    if (n >= 2 && s[0] == L'"' && s[n-1] == L'"') {
        memmove(s, s + 1, (n - 2 + 1) * sizeof(wchar_t));
    }
}

static const wchar_t *basename_ptr(const wchar_t *p) {
    const wchar_t *d = wcsrchr(p, L'\\');
    return d ? d + 1 : p;
}

/* ------------------------------------------------------------------ */
/* pack import: INF schemes and loose folders                         */
/* ------------------------------------------------------------------ */

typedef struct { wchar_t key[64]; wchar_t val[MAXPATHW]; } InfString;

static int inf_get_string(InfString *arr, int n, const wchar_t *key, wchar_t *out, int cap) {
    for (int i = 0; i < n; i++) {
        if (lstrcmpiW(arr[i].key, key) == 0) { str_copy(out, cap, arr[i].val); return 1; }
    }
    return 0;
}

static void inf_expand(const wchar_t *in, InfString *arr, int n, wchar_t *out, int cap) {
    int o = 0;
    for (int i = 0; in[i] && o < cap - 1; ) {
        if (in[i] == L'%') {
            int j = i + 1;
            while (in[j] && in[j] != L'%') j++;
            if (in[j] == L'%') {
                wchar_t key[64];
                int kl = j - i - 1;
                if (kl > 0 && kl < 63) {
                    memcpy(key, in + i + 1, kl * sizeof(wchar_t));
                    key[kl] = 0;
                    wchar_t val[MAXPATHW];
                    if (inf_get_string(arr, n, key, val, MAXPATHW)) {
                        for (int k = 0; val[k] && o < cap - 1; k++) out[o++] = val[k];
                        i = j + 1;
                        continue;
                    }
                }
            }
        }
        out[o++] = in[i++];
    }
    out[o] = 0;
}

/* Parse [Strings] and the Schemes value from an INF. Returns 1 if it found
 * at least one role path. */
static int import_from_inf(const wchar_t *infPath, const wchar_t *srcDir,
                           wchar_t files[NROLES][MAXPATHW], wchar_t *schemeName, int schemeCap) {
    wchar_t *txt = read_text_w(infPath);
    if (!txt) return 0;
    InfString strings[128];
    int nstr = 0;
    wchar_t schemeValue[4096];
    schemeValue[0] = 0;

    wchar_t section[64] = L"";
    wchar_t *p = txt;
    while (*p) {
        wchar_t *line = p;
        while (*p && *p != L'\n') p++;
        if (*p == L'\n') { *p = 0; p++; }
        wchar_t *s = trim_w(line);
        if (!*s || s[0] == L';') continue;
        if (s[0] == L'[') {
            wchar_t *e = wcschr(s, L']');
            if (e) { *e = 0; str_copy(section, 64, s + 1); }
            continue;
        }
        wchar_t *eq = wcschr(s, L'=');
        if (!eq) continue;
        *eq = 0;
        wchar_t *key = trim_w(s);
        wchar_t *val = trim_w(eq + 1);
        if (lstrcmpiW(section, L"Strings") == 0) {
            if (nstr < 128) {
                str_copy(strings[nstr].key, 64, key);
                str_copy(strings[nstr].val, MAXPATHW, val);
                nstr++;
            }
        } else if (lstrcmpiW(section, L"Scheme.Reg") == 0 &&
                   wcsstr(val, L"Control Panel\\Cursors\\Schemes")) {
            /* value is the comma separated cursor list (4th field) */
            int commas = 0;
            wchar_t *v = val;
            while (*v) {
                if (*v == L',') { commas++; if (commas == 3) { v++; break; } }
                v++;
            }
            if (commas >= 3) str_copy(schemeValue, 4096, v);
        }
    }
    free(txt);

    if (schemeName && schemeCap) {
        wchar_t nm[MAXPATHW];
        if (!inf_get_string(strings, nstr, L"SCHEME_NAME", nm, MAXPATHW))
            str_copy(nm, MAXPATHW, L"Imported cursor pack");
        /* strip quotes left over */
        strip_quotes(nm);
        str_copy(schemeName, schemeCap, nm);
    }

    int found = 0;
    if (schemeValue[0]) {
        wchar_t expanded[8192];
        inf_expand(schemeValue, strings, nstr, expanded, 8192);
        wchar_t *ctx = expanded;
        int idx = 0;
        while (*ctx && idx < NROLES) {
            wchar_t *comma = wcschr(ctx, L',');
            if (comma) *comma = 0;
            wchar_t token[MAXPATHW];
            str_copy(token, MAXPATHW, trim_w(ctx));
            strip_quotes(token);
            wchar_t *bn = (wchar_t*)basename_ptr(token);
            if (*bn) {
                wchar_t full[MAXPATHW];
                path_join(full, MAXPATHW, srcDir, bn);
                if (file_exists(full)) {
                    str_copy(files[idx], MAXPATHW, full);
                    found++;
                }
            }
            idx++;
            if (!comma) break;
            ctx = comma + 1;
        }
    }
    return found;
}

static int import_from_folder(const wchar_t *srcDir, wchar_t files[NROLES][MAXPATHW]) {
    wchar_t pat[MAXPATHW];
    path_join(pat, MAXPATHW, srcDir, L"*");
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    /* collect cursor files */
    wchar_t names[256][MAXPATHW];
    int nn = 0;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        if (ext_is(fd.cFileName, L".cur") || ext_is(fd.cFileName, L".ani")) {
            if (nn < 256) { str_copy(names[nn], MAXPATHW, fd.cFileName); nn++; }
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    if (!nn) return 0;

    int used[256];
    ZeroMemory(used, sizeof(used));
    int found = 0;
    for (int i = 0; i < NROLES; i++) {
        /* direct key match first */
        int pick = -1;
        for (int k = 0; k < nn; k++) {
            wchar_t base[MAXPATHW], lc[MAXPATHW];
            str_copy(base, MAXPATHW, basename_ptr(names[k]));
            wchar_t *dot = wcsrchr(base, L'.');
            if (dot) *dot = 0;
            str_copy(lc, MAXPATHW, base);
            to_lower(lc);
            if (!used[k] && lstrcmpiW(lc, ROLE_KEYS[i]) == 0) { pick = k; break; }
        }
        if (pick < 0) {
            /* hints, separated by | */
            wchar_t hints[512];
            str_copy(hints, 512, ROLE_HINTS[i]);
            wchar_t *hp = hints;
            while (*hp && pick < 0) {
                wchar_t *bar = wcschr(hp, L'|');
                if (bar) *bar = 0;
                for (int k = 0; k < nn; k++) {
                    if (used[k]) continue;
                    wchar_t lc[MAXPATHW], hint[128];
                    str_copy(lc, MAXPATHW, names[k]);
                    to_lower(lc);
                    str_copy(hint, 128, hp);
                    to_lower(hint);
                    if (wcsstr(lc, hint)) { pick = k; break; }
                }
                if (!bar) break;
                hp = bar + 1;
            }
        }
        if (pick >= 0) {
            used[pick] = 1;
            path_join(files[i], MAXPATHW, srcDir, names[pick]);
            found++;
        }
    }
    return found;
}

static int copy_file_w(const wchar_t *src, const wchar_t *dst) {
    mkdir_parent(dst);
    return CopyFileW(src, dst, FALSE) != 0;
}

/* Import a folder or .inf into packs/<slug>. Returns 1 on success. */
static int import_pack(const wchar_t *source, wchar_t *outDir, int outCap) {
    wchar_t srcDir[MAXPATHW], infPath[MAXPATHW];
    infPath[0] = 0;
    if (dir_exists(source)) {
        str_copy(srcDir, MAXPATHW, source);
    } else if (file_exists(source)) {
        str_copy(infPath, MAXPATHW, source);
        str_copy(srcDir, MAXPATHW, source);
        wchar_t *bs = wcsrchr(srcDir, L'\\');
        if (bs) *bs = 0; else srcDir[0] = 0;
    } else {
        return 0;
    }

    wchar_t files[NROLES][MAXPATHW];
    ZeroMemory(files, sizeof(files));
    wchar_t scheme[160];
    scheme[0] = 0;
    int found = 0;
    if (infPath[0]) found = import_from_inf(infPath, srcDir, files, scheme, 160);
    if (found == 0) {
        /* if source is a folder containing one INF, try it */
        if (!infPath[0]) {
            wchar_t pat[MAXPATHW];
            path_join(pat, MAXPATHW, srcDir, L"*.inf");
            WIN32_FIND_DATAW fd;
            HANDLE h = FindFirstFileW(pat, &fd);
            if (h != INVALID_HANDLE_VALUE) {
                do {
                    wchar_t tryInf[MAXPATHW];
                    path_join(tryInf, MAXPATHW, srcDir, fd.cFileName);
                    found = import_from_inf(tryInf, srcDir, files, scheme, 160);
                    if (found) break;
                } while (FindNextFileW(h, &fd));
                FindClose(h);
            }
        }
        if (found == 0) found = import_from_folder(srcDir, files);
    }
    if (found == 0) return 0;

    if (!scheme[0]) {
        /* folder name */
        wchar_t base[MAXPATHW];
        str_copy(base, MAXPATHW, srcDir);
        wchar_t *bs = wcsrchr(base, L'\\');
        str_copy(scheme, 160, bs ? bs + 1 : base);
        if (!scheme[0]) str_copy(scheme, 160, L"Imported cursor pack");
    }

    wchar_t dstDir[MAXPATHW];
    pack_dir_for_name(g_exeDir, scheme, dstDir, MAXPATHW);
    if (dir_exists(dstDir)) {
        /* ensure unique */
        for (int n = 2; n < 100; n++) {
            wchar_t alt[160], cand[MAXPATHW];
            _snwprintf(alt, 160, L"%s (%d)", scheme, n);
            alt[159] = 0;
            pack_dir_for_name(g_exeDir, alt, cand, MAXPATHW);
            if (!dir_exists(cand)) { str_copy(dstDir, MAXPATHW, cand); break; }
        }
    }
    make_dirs(dstDir);

    Pack p;
    ZeroMemory(&p, sizeof(p));
    str_copy(p.name, 160, scheme);
    str_copy(p.dir, MAXPATHW, dstDir);
    path_join(p.ini, MAXPATHW, dstDir, L"pack.ini");

    wchar_t assetDir[MAXPATHW];
    path_join(assetDir, MAXPATHW, dstDir, L"assets");
    make_dirs(assetDir);

    int assigned = 0;
    for (int i = 0; i < NROLES; i++) {
        if (!files[i][0]) continue;
        const wchar_t *ext = ext_is(files[i], L".cur") ? L".cur" : L".ani";
        wchar_t fname[160], dst[MAXPATHW];
        _snwprintf(fname, 160, L"%02d_%s%s", i + 1, ROLE_KEYS[i], ext);
        fname[159] = 0;
        path_join(dst, MAXPATHW, assetDir, fname);
        if (!copy_file_w(files[i], dst)) continue;
        pack_set_role_file(&p, i, dst);
        Anim a;
        if (anim_load_file(&a, dst)) {
            p.roles[i].hx = a.hx;
            p.roles[i].hy = a.hy;
            p.roles[i].hsize = a.size > 0 ? a.size : 32;
            anim_free(&a);
        } else {
            p.roles[i].hsize = 32;
        }
        assigned++;
    }
    if (!assigned) return 0;
    pack_save(&p);
    if (outDir && outCap) str_copy(outDir, outCap, dstDir);
    return 1;
}

/* ------------------------------------------------------------------ */
/* source generation + regeneration                                   */
/* ------------------------------------------------------------------ */

static void role_default_hotspot(int idx, int size, int *hx, int *hy) {
    double fx = 0.0, fy = 0.0;
    switch (idx) {
        case 0:  fx = 0.02; fy = 0.02; break; /* Arrow */
        case 1:  fx = 0.02; fy = 0.02; break; /* Help */
        case 2:  fx = 0.05; fy = 0.05; break; /* AppStarting */
        case 3:  fx = 0.50; fy = 0.50; break; /* Wait */
        case 4:  fx = 0.50; fy = 0.50; break; /* Crosshair */
        case 5:  fx = 0.50; fy = 0.50; break; /* IBeam */
        case 6:  fx = 0.05; fy = 0.05; break; /* NWPen */
        case 7:  fx = 0.50; fy = 0.50; break; /* No */
        case 8:  fx = 0.50; fy = 0.50; break; /* SizeNS */
        case 9:  fx = 0.50; fy = 0.50; break; /* SizeWE */
        case 10: fx = 0.50; fy = 0.50; break; /* SizeNWSE */
        case 11: fx = 0.50; fy = 0.50; break; /* SizeNESW */
        case 12: fx = 0.50; fy = 0.50; break; /* SizeAll */
        case 13: fx = 0.50; fy = 0.05; break; /* UpArrow */
        case 14: fx = 0.10; fy = 0.05; break; /* Hand */
        case 15: fx = 0.10; fy = 0.10; break; /* Pin */
        case 16: fx = 0.10; fy = 0.10; break; /* Person */
    }
    *hx = (int)(fx * size + 0.5);
    *hy = (int)(fy * size + 0.5);
    if (*hx >= size) *hx = size - 1;
    if (*hy >= size) *hy = size - 1;
}

static int role_has_source(const RoleEntry *r) { return r->source[0] && file_exists(r->source); }

/* make sure there is a pack folder to write into before generating media */
static int ensure_pack(void) {
    if (g_pack.dir[0] && dir_exists(g_pack.dir)) return 1;
    wchar_t dir[MAXPATHW];
    pack_dir_for_name(g_exeDir, L"My Cursors", dir, MAXPATHW);
    make_dirs(dir);
    ZeroMemory(&g_pack, sizeof(g_pack));
    str_copy(g_pack.name, 160, L"My Cursors");
    str_copy(g_pack.dir, MAXPATHW, dir);
    path_join(g_pack.ini, MAXPATHW, dir, L"pack.ini");
    str_copy(g_packDir, MAXPATHW, dir);
    pack_save(&g_pack);
    config_save();
    return 1;
}

static int load_role_source_frames(const RoleEntry *r, Image **frames, int *n, int *delays) {
    *frames = NULL; *n = 0;
    if (!role_has_source(r)) return 0;
    if (r->isSheet) {
        Image *one = NULL;
        int n1 = 0, d[8];
        if (!image_load_frames(r->source, &one, &n1, d, 1)) return 0;
        int ok = image_split_sheet(&one[0], frames, n, MAXFRAMES);
        image_free(&one[0]);
        free(one);
        if (!ok) return 0;
        for (int i = 0; i < *n; i++) delays[i] = 100;
        return 1;
    }
    return image_load_frames(r->source, frames, n, delays, MAXFRAMES);
}

static void apply_fps_override(int n, int *delays) {
    if (g_fps > 0 && n > 1) {
        int d = 1000 / g_fps;
        if (d < 10) d = 10;
        for (int i = 0; i < n; i++) delays[i] = d;
    }
}

static int regenerate_role(int idx, int size, int hx, int hy) {
    if (idx < 0 || idx >= NROLES) return 0;
    RoleEntry *r = &g_pack.roles[idx];
    if (!role_has_source(r)) return 0;
    Image *frames = NULL;
    int n = 0, delays[MAXFRAMES];
    for (int i = 0; i < MAXFRAMES; i++) delays[i] = 100;
    if (!load_role_source_frames(r, &frames, &n, delays)) return 0;
    apply_fps_override(n, delays);
    int ok = generate_role_media(&g_pack, idx, frames, n, delays, size, hx, hy);
    for (int i = 0; i < n; i++) image_free(&frames[i]);
    free(frames);
    return ok;
}

/* Rebuild any role (including imported .cur/.ani files that have no editable
 * source image) at the current size / FPS. Original imported files are kept in
 * assets\source so repeated size changes never compound resampling. */
static void thumbs_reset(void);

static int restyle_role(int idx) {
    if (idx < 0 || idx >= NROLES) return 0;
    RoleEntry *r = &g_pack.roles[idx];
    if (!r->file[0] || !file_exists(r->file)) return 0;
    if (role_has_source(r)) {
        int hx = r->hx, hy = r->hy;
        if (r->hsize > 0 && (r->hx || r->hy)) {
            double fx = (double)r->hx / r->hsize, fy = (double)r->hy / r->hsize;
            hx = (int)(fx * g_genSize + 0.5);
            hy = (int)(fy * g_genSize + 0.5);
        } else {
            role_default_hotspot(idx, g_genSize, &hx, &hy);
        }
        return regenerate_role(idx, g_genSize, hx, hy);
    }

    wchar_t sdir[MAXPATHW], sname[160], scopy[MAXPATHW];
    _snwprintf(sdir, MAXPATHW, L"%s\\assets\\source", g_pack.dir);
    sdir[MAXPATHW - 1] = 0;
    make_dirs(sdir);
    const wchar_t *ext = ext_is(r->file, L".cur") ? L".cur" : L".ani";
    _snwprintf(sname, 160, L"%s%s", ROLE_KEYS[idx], ext);
    sname[159] = 0;
    path_join(scopy, MAXPATHW, sdir, sname);
    if (!file_exists(scopy)) copy_file_w(r->file, scopy);
    const wchar_t *readPath = file_exists(scopy) ? scopy : r->file;

    Anim a;
    if (!anim_load_file(&a, readPath)) return 0;
    int n = a.nframes;
    if (n <= 0) { anim_free(&a); return 0; }
    Image *frames = (Image*)calloc((size_t)n, sizeof(Image));
    if (!frames) { anim_free(&a); return 0; }
    int delays[MAXFRAMES];
    for (int i = 0; i < MAXFRAMES; i++) delays[i] = 100;
    for (int i = 0; i < n; i++) {
        if (!icon_to_image(a.icons[i], &frames[i])) {
            for (int k = 0; k < i; k++) image_free(&frames[k]);
            free(frames);
            anim_free(&a);
            return 0;
        }
        if (i < a.steps && a.delay[i] > 0) delays[i] = a.delay[i];
    }
    apply_fps_override(n, delays);

    int hx, hy;
    if (r->hsize > 0 && (r->hx || r->hy)) {
        double fx = (double)r->hx / r->hsize, fy = (double)r->hy / r->hsize;
        hx = (int)(fx * g_genSize + 0.5);
        hy = (int)(fy * g_genSize + 0.5);
    } else if (a.size > 0) {
        hx = (int)((double)a.hx * g_genSize / a.size + 0.5);
        hy = (int)((double)a.hy * g_genSize / a.size + 0.5);
    } else {
        role_default_hotspot(idx, g_genSize, &hx, &hy);
    }
    int ok = generate_role_media(&g_pack, idx, frames, n, delays, g_genSize, hx, hy);
    for (int i = 0; i < n; i++) image_free(&frames[i]);
    free(frames);
    anim_free(&a);
    return ok;
}

static int restyle_all(void) {
    int any = 0;
    for (int i = 0; i < NROLES; i++) {
        if (g_pack.roles[i].file[0]) any |= restyle_role(i);
    }
    thumbs_reset();
    return any;
}

/* ------------------------------------------------------------------ */
/* dynamic Win32 helpers (TCC ships no commdlg/shlobj headers)        */
/* ------------------------------------------------------------------ */

typedef struct tagOFNW_V0 {
    DWORD lStructSize; HWND hwndOwner; HINSTANCE hInstance;
    LPCWSTR lpstrFilter; LPWSTR lpstrCustomFilter; DWORD nMaxCustFilter;
    DWORD nFilterIndex; LPWSTR lpstrFile; DWORD nMaxFile;
    LPWSTR lpstrFileTitle; DWORD nMaxFileTitle; LPCWSTR lpstrInitialDir;
    LPCWSTR lpstrTitle; DWORD Flags; WORD nFileOffset; WORD nFileExtension;
    LPCWSTR lpstrDefExt; LPARAM lCustData; void *lpfnHook;
    LPCWSTR lpTemplateName; void *pvReserved; DWORD dwReserved; DWORD FlagsEx;
} OPENFILENAMEW_V0;

static BOOL get_open_file_name(OPENFILENAMEW_V0 *ofn) {
    typedef BOOL (WINAPI *PFN)(OPENFILENAMEW_V0*);
    static PFN p = NULL; static int tried = 0;
    if (!tried) { HMODULE h = LoadLibraryW(L"comdlg32.dll"); if (h) p = (PFN)GetProcAddress(h, "GetOpenFileNameW"); tried = 1; }
    return p ? p(ofn) : FALSE;
}

typedef void *PIDL_V0;
typedef struct {
    HWND hwndOwner; PIDL_V0 pidlRoot; LPWSTR pszDisplayName;
    LPCWSTR lpszTitle; UINT ulFlags; void *lpfn; LPARAM lParam; int iImage;
} BROWSEINFOW_V0;

static PIDL_V0 browse_for_folder(BROWSEINFOW_V0 *bi) {
    typedef PIDL_V0 (WINAPI *PFN)(BROWSEINFOW_V0*);
    static PFN p = NULL; static int tried = 0;
    if (!tried) { HMODULE h = LoadLibraryW(L"shell32.dll"); if (h) p = (PFN)GetProcAddress(h, "SHBrowseForFolderW"); tried = 1; }
    return p ? p(bi) : NULL;
}
static BOOL path_from_pidl(PIDL_V0 pidl, LPWSTR out) {
    typedef BOOL (WINAPI *PFN)(PIDL_V0, LPWSTR);
    static PFN p = NULL; static int tried = 0;
    if (!tried) { HMODULE h = LoadLibraryW(L"shell32.dll"); if (h) p = (PFN)GetProcAddress(h, "SHGetPathFromIDListW"); tried = 1; }
    return p ? p(pidl, out) : FALSE;
}
static void co_task_mem_free(void *p) {
    typedef void (WINAPI *PFN)(void*);
    static PFN f = NULL; static int tried = 0;
    if (!tried) { HMODULE h = LoadLibraryW(L"ole32.dll"); if (h) f = (PFN)GetProcAddress(h, "CoTaskMemFree"); tried = 1; }
    if (f) f(p);
}
static void shell_open(const wchar_t *p) {
    typedef HINSTANCE (WINAPI *PFN)(HWND, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, INT);
    static PFN f = NULL; static int tried = 0;
    if (!tried) { HMODULE h = LoadLibraryW(L"shell32.dll"); if (h) f = (PFN)GetProcAddress(h, "ShellExecuteW"); tried = 1; }
    if (f) f(NULL, L"open", p, NULL, NULL, SW_SHOWNORMAL);
}

static int pick_image(wchar_t *out, int cap) {
    if (!out || cap < 32) return 0;
    out[0] = 0;
    wchar_t tmp[1024];
    tmp[0] = 0;
    OPENFILENAMEW_V0 ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_hwnd;
    ofn.lpstrFilter = L"Images (*.png;*.gif;*.jpg;*.jpeg;*.bmp)\0*.png;*.gif;*.jpg;*.jpeg;*.bmp\0All files (*.*)\0*.*\0\0";
    ofn.lpstrFile = tmp;
    ofn.nMaxFile = 1024;
    ofn.lpstrTitle = L"Choose a cursor image, GIF, or spritesheet";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_EXPLORER | OFN_HIDEREADONLY;
    if (!get_open_file_name(&ofn)) return 0;
    str_copy(out, cap, tmp);
    return 1;
}

static int pick_pack_folder(wchar_t *out, int cap) {
    if (!out || cap < 32) return 0;
    out[0] = 0;
    wchar_t disp[512];
    disp[0] = 0;
    BROWSEINFOW_V0 bi;
    ZeroMemory(&bi, sizeof(bi));
    bi.hwndOwner = g_hwnd;
    bi.pszDisplayName = disp;
    bi.lpszTitle = L"Select a cursor pack folder (with .cur/.ani files or an .inf)";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_EDITBOX | BIF_NEWDIALOGSTYLE;
    PIDL_V0 pidl = browse_for_folder(&bi);
    if (!pidl) return 0;
    wchar_t path[MAXPATHW];
    path[0] = 0;
    BOOL ok = path_from_pidl(pidl, path);
    co_task_mem_free(pidl);
    if (!ok || !path[0]) return 0;
    str_copy(out, cap, path);
    return 1;
}

/* ------------------------------------------------------------------ */
/* UI state                                                           */
/* ------------------------------------------------------------------ */

#ifndef FW_SEMIBOLD
#define FW_SEMIBOLD 600
#endif
#ifndef DEFAULT_CHARSET
#define DEFAULT_CHARSET 1
#endif
#ifndef CLEARTYPE_QUALITY
#define CLEARTYPE_QUALITY 5
#endif
#ifndef DT_END_ELLIPSIS
#define DT_END_ELLIPSIS 0x00008000
#define DT_SINGLELINE 0x00000020
#define DT_VCENTER 0x00000004
#define DT_LEFT 0x00000000
#define DT_RIGHT 0x00000002
#define DT_WORDBREAK 0x00000010
#define DT_NOPREFIX 0x00000800
#endif

static HICON g_icon = NULL;
static int g_sel = 0;
static int g_hover = -1;
static int g_drag = 0;          /* 1=size 2=fps */
static int g_confirm = 0;
static RegSnap g_confirmSnap;
static wchar_t g_status[300] = L"Ready.";
static int g_statusKind = 0;
static int g_previewDirty = 1;
static Anim g_preview;
static int g_previewFor = -1;
static int g_previewStep = 0;
static DWORD g_previewTick = 0;
static HICON g_thumb[NROLES];
static int g_thumbState[NROLES];  /* 0 untried, 1 ok, -1 fail */
static wchar_t g_lastBackup[MAXPATHW];

typedef struct { int id; RECT r; RECT r2; int kind; } UiRect; /* kind: 0 button 1 slider */
#define NUI 24
static UiRect g_ui[NUI];
static int g_nui = 0;

static HFONT g_fTitle, g_fBig, g_fBody, g_fSmall, g_fMono;

static RECT g_rcList, g_rcRight, g_rcBottom, g_rcPreview, g_rcMeta;
static int g_clientW = 1000, g_clientH = 740;

enum {
    BTN_NONE = 0,
    BTN_IMPORT, BTN_APPLY, BTN_RESTORE, BTN_IMAGE, BTN_SHEET, BTN_CLEAR, BTN_REGEN,
    BTN_AUTOSTART, BTN_OPENFOLDER, BTN_CONFIRM_APPLY, BTN_CONFIRM_CANCEL,
    SLD_SIZE, SLD_FPS
};

static int ui_add(int id, int x, int y, int w, int h, int kind) {
    if (g_nui >= NUI) return -1;
    g_ui[g_nui].id = id;
    g_ui[g_nui].r.left = x; g_ui[g_nui].r.top = y;
    g_ui[g_nui].r.right = x + w; g_ui[g_nui].r.bottom = y + h;
    g_ui[g_nui].kind = kind;
    return g_nui++;
}

static RECT *ui_rect(int id) {
    for (int i = 0; i < g_nui; i++) if (g_ui[i].id == id) return &g_ui[i].r;
    return NULL;
}

static void layout_ui(void) {
    g_nui = 0;
    int W = g_clientW, H = g_clientH;
    g_rcList.left = S(20); g_rcList.top = S(92);
    g_rcList.right = S(392); g_rcList.bottom = S(562);
    g_rcRight.left = S(404); g_rcRight.top = S(92);
    g_rcRight.right = W - S(20); g_rcRight.bottom = S(562);
    g_rcBottom.left = S(20); g_rcBottom.top = S(576);
    g_rcBottom.right = W - S(20); g_rcBottom.bottom = H - S(18);

    int px = S(428), py = S(166), ps = S(238);
    g_rcPreview.left = px; g_rcPreview.top = py;
    g_rcPreview.right = px + ps; g_rcPreview.bottom = py + ps;

    int bx = S(428), by = S(416), bh = S(30);
    ui_add(BTN_IMAGE, bx, by, S(122), bh, 0);
    ui_add(BTN_SHEET, bx + S(130), by, S(100), bh, 0);
    ui_add(BTN_CLEAR, bx + S(238), by, S(66), bh, 0);
    ui_add(BTN_REGEN, bx + S(312), by, S(88), bh, 0);

    int ry = S(592);
    ui_add(SLD_SIZE, S(94), ry, S(292), S(22), 1);
    ui_add(SLD_FPS, S(516), ry, S(200), S(22), 1);
    ui_add(BTN_AUTOSTART, S(790), ry - S(4), S(160), S(30), 0);

    int by2 = S(640), bh2 = S(32);
    ui_add(BTN_IMPORT, S(40), by2, S(158), bh2, 0);
    ui_add(BTN_OPENFOLDER, S(208), by2, S(132), bh2, 0);
    ui_add(BTN_RESTORE, W - S(340), by2, S(150), bh2, 0);
    ui_add(BTN_APPLY, W - S(170), by2, S(150), bh2, 0);

    if (g_confirm) {
        int cw = S(792), ch = S(566);
        int cx = (W - cw) / 2, cy = (H - ch) / 2;
        ui_add(BTN_CONFIRM_APPLY, cx + cw - S(360), cy + ch - S(58), S(160), S(34), 0);
        ui_add(BTN_CONFIRM_CANCEL, cx + cw - S(180), cy + ch - S(58), S(160), S(34), 0);
    }
}

/* ------------------------------------------------------------------ */
/* drawing helpers                                                    */
/* ------------------------------------------------------------------ */

static void fill_rect(HDC dc, RECT r, COLORREF c) {
    HBRUSH b = CreateSolidBrush(c);
    FillRect(dc, &r, b);
    DeleteObject(b);
}

static void fill_round(HDC dc, RECT r, int rad, COLORREF fill, COLORREF border) {
    HBRUSH b = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 1, border);
    HGDIOBJ ob = SelectObject(dc, b);
    HGDIOBJ op = SelectObject(dc, pen);
    RoundRect(dc, r.left, r.top, r.right, r.bottom, rad, rad);
    SelectObject(dc, ob);
    SelectObject(dc, op);
    DeleteObject(b);
    DeleteObject(pen);
}

static void text_at(HDC dc, const wchar_t *s, RECT r, HFONT f, COLORREF c, UINT flags) {
    HGDIOBJ old = SelectObject(dc, f);
    SetTextColor(dc, c);
    SetBkMode(dc, TRANSPARENT);
    DrawTextW(dc, s, -1, &r, flags | DT_NOPREFIX);
    SelectObject(dc, old);
}

static void text_out(HDC dc, const wchar_t *s, int x, int y, int w, int h,
                     HFONT f, COLORREF c, UINT flags) {
    RECT r; r.left = x; r.top = y; r.right = x + w; r.bottom = y + h;
    text_at(dc, s, r, f, c, flags);
}

static void draw_check(HDC dc, int x, int y, int sz, int on) {
    RECT r; r.left = x; r.top = y; r.right = x + sz; r.bottom = y + sz;
    fill_round(dc, r, S(5), on ? C_SAPPH : C_PANEL2, on ? C_ACCENT : C_LINE);
    if (on) {
        HPEN pen = CreatePen(PS_SOLID, S(2), RGB(255,255,255));
        HGDIOBJ op = SelectObject(dc, pen);
        MoveToEx(dc, x + sz/5, y + sz/2, NULL);
        LineTo(dc, x + sz*2/5, y + sz*4/5);
        LineTo(dc, x + sz*4/5, y + sz/4);
        SelectObject(dc, op);
        DeleteObject(pen);
    }
}

static void draw_button(HDC dc, int id, const wchar_t *label, int accented, int danger) {
    RECT *rp = ui_rect(id);
    if (!rp) return;
    RECT r = *rp;
    int hot = (g_hover == id);
    COLORREF fill = accented ? (hot ? RGB(86,140,255) : RGB(58,106,232)) : C_PANEL2;
    COLORREF border = accented ? RGB(110,160,255) : C_LINE;
    COLORREF txt = C_TEXT;
    if (danger) { fill = hot ? RGB(96,38,48) : RGB(64,30,39); border = RGB(150,60,76); }
    if (hot && !accented && !danger) fill = RGB(36,44,62);
    fill_round(dc, r, S(8), fill, border);
    text_at(dc, label, r, g_fBody, txt, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

static void draw_slider(HDC dc, int id, int val, int lo, int hi, const wchar_t *label, const wchar_t *value) {
    RECT *rp = ui_rect(id);
    if (!rp) return;
    RECT r = *rp;
    text_out(dc, label, r.left - S(52), r.top - S(3), S(48), S(24), g_fSmall, C_MUTED,
             DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    int cy = (r.top + r.bottom) / 2;
    RECT track; track.left = r.left; track.top = cy - S(3);
    track.right = r.right; track.bottom = cy + S(3);
    HBRUSH b = CreateSolidBrush(C_PANEL2);
    FillRect(dc, &track, b); DeleteObject(b);
    int t = (hi > lo) ? (val - lo) * 1000 / (hi - lo) : 0;
    RECT fill = track;
    fill.right = track.left + (track.right - track.left) * t / 1000;
    b = CreateSolidBrush(C_SAPPH); FillRect(dc, &fill, b); DeleteObject(b);
    int kx = track.left + (track.right - track.left) * t / 1000;
    RECT knob; knob.left = kx - S(7); knob.right = kx + S(7);
    knob.top = cy - S(7); knob.bottom = cy + S(7);
    fill_round(dc, knob, S(14), C_TEXT, C_ACCENT);
    text_out(dc, value, r.right + S(10), r.top - S(3), S(78), S(24), g_fMono, C_TEXT,
             DT_LEFT | DT_VCENTER | DT_SINGLELINE);
}

static void checkerboard(HDC dc, RECT r) {
    int cell = S(10);
    for (int y = r.top; y < r.bottom; y += cell) {
        for (int x = r.left; x < r.right; x += cell) {
            int odd = (((x - r.left) / cell) + ((y - r.top) / cell)) & 1;
            RECT s; s.left = x; s.top = y;
            s.right = x + cell > r.right ? r.right : x + cell;
            s.bottom = y + cell > r.bottom ? r.bottom : y + cell;
            fill_rect(dc, s, odd ? RGB(22,27,38) : RGB(17,21,30));
        }
    }
}

static void thumb_ensure(int i) {
    if (i < 0 || i >= NROLES || g_thumbState[i] != 0) return;
    RoleEntry *r = &g_pack.roles[i];
    if (!r->file[0] || !file_exists(r->file)) { g_thumbState[i] = -1; return; }
    Anim a;
    if (anim_load_file_ex(&a, r->file, 1) && a.nframes > 0) {
        g_thumb[i] = a.icons[0];
        a.icons[0] = NULL;
        g_thumbState[i] = 1;
        anim_free(&a);
    } else {
        g_thumbState[i] = -1;
    }
}

static void thumbs_reset(void) {
    for (int i = 0; i < NROLES; i++) {
        if (g_thumb[i]) DestroyIcon(g_thumb[i]);
        g_thumb[i] = NULL;
        g_thumbState[i] = 0;
    }
    g_previewDirty = 1;
}

static void preview_ensure(void) {
    if (!g_previewDirty && g_previewFor == g_sel) return;
    anim_free(&g_preview);
    g_previewFor = g_sel;
    g_previewDirty = 0;
    g_previewStep = 0;
    g_previewTick = GetTickCount();
    RoleEntry *r = &g_pack.roles[g_sel];
    if (!r->file[0] || !file_exists(r->file)) return;
    anim_load_file(&g_preview, r->file);
}

static void preview_icon_rect(int *ix, int *iy, int *side) {
    int panelW = g_rcPreview.right - g_rcPreview.left;
    int panelH = g_rcPreview.bottom - g_rcPreview.top;
    int panel = (panelW < panelH ? panelW : panelH) * 82 / 100;
    int s = panel * g_genSize / 128;
    int minS = S(24);
    if (minS > panel) minS = panel;
    if (s < minS) s = minS;
    if (s > panel) s = panel;
    if (s < 1) s = 1;
    *side = s;
    *ix = g_rcPreview.left + (panelW - s) / 2;
    *iy = g_rcPreview.top + (panelH - s) / 2;
}

static void draw_preview(HDC dc) {
    RECT r = g_rcPreview;
    fill_round(dc, r, S(10), RGB(13,16,23), C_LINE);
    RECT inner = r;
    InflateRect(&inner, -S(1), -S(1));
    checkerboard(dc, inner);
    preview_ensure();

    RoleEntry *role = &g_pack.roles[g_sel];
    if (g_preview.nframes > 0) {
        int side, ix, iy;
        preview_icon_rect(&ix, &iy, &side);
        int frame = 0;
        if (g_preview.kind == 2 && g_preview.steps > 0)
            frame = g_preview.seq[g_previewStep % g_preview.steps];
        if (frame < 0 || frame >= g_preview.nframes) frame = 0;
        DrawIconEx(dc, ix, iy, g_preview.icons[frame], side, side, 0, NULL, DI_NORMAL);

        int hs = g_preview.size > 0 ? g_preview.size : 32;
        double fx = hs ? (double)g_preview.hx / hs : 0.0;
        double fy = hs ? (double)g_preview.hy / hs : 0.0;
        if (fx < 0) fx = 0; if (fx > 1) fx = 1;
        if (fy < 0) fy = 0; if (fy > 1) fy = 1;
        int markX = ix + (int)(fx * side);
        int markY = iy + (int)(fy * side);
        HPEN pen = CreatePen(PS_SOLID, S(1), RGB(255,90,120));
        HGDIOBJ op = SelectObject(dc, pen);
        MoveToEx(dc, markX - S(8), markY, NULL); LineTo(dc, markX + S(8), markY);
        MoveToEx(dc, markX, markY - S(8), NULL); LineTo(dc, markX, markY + S(8));
        SelectObject(dc, op);
        DeleteObject(pen);
    } else {
        text_out(dc, L"No cursor media", r.left, r.top + (r.bottom - r.top)/2 - S(10),
                 r.right - r.left, S(24), g_fBody, C_MUTED, DT_CENTER | DT_SINGLELINE);
        text_out(dc, L"Use \"Image / GIF\" or \"Spritesheet\"", r.left,
                 r.top + (r.bottom - r.top)/2 + S(14), r.right - r.left, S(24),
                 g_fSmall, C_MUTED, DT_CENTER | DT_SINGLELINE);
    }
}

static void draw_ui(HDC dc) {
    RECT full; full.left = 0; full.top = 0; full.right = g_clientW; full.bottom = g_clientH;
    fill_rect(dc, full, C_BG);

    /* header */
    if (g_icon) DrawIconEx(dc, S(22), S(16), g_icon, S(40), S(40), 0, NULL, DI_NORMAL);
    text_out(dc, L"v0idcursor", S(74), S(12), S(360), S(30), g_fBig, C_TEXT,
             DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    text_out(dc, L"custom cursors for every state", S(76), S(42), S(420), S(22),
             g_fSmall, C_MUTED, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    /* status pill */
    {
        const wchar_t *st = g_applied ? L"ACTIVE" : L"NOT APPLIED";
        COLORREF sc = g_applied ? C_OK : C_MUTED;
        RECT pr; pr.left = g_clientW - S(150); pr.top = S(20);
        pr.right = g_clientW - S(24); pr.bottom = S(54);
        fill_round(dc, pr, S(17), RGB(20,26,36), g_applied ? RGB(40,90,62) : C_LINE);
        text_out(dc, st, pr.left, pr.top, pr.right - pr.left, pr.bottom - pr.top,
                 g_fSmall, sc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    /* left list */
    fill_round(dc, g_rcList, S(12), C_PANEL, C_LINE);
    text_out(dc, L"CURSOR STATES", g_rcList.left + S(16), g_rcList.top + S(10),
             S(240), S(20), g_fSmall, C_MUTED, DT_LEFT | DT_SINGLELINE);
    text_out(dc, L"click to preview", g_rcList.right - S(150), g_rcList.top + S(10),
             S(134), S(20), g_fSmall, RGB(90,101,120), DT_RIGHT | DT_SINGLELINE);

    int rowY = g_rcList.top + S(36);
    int rowH = S(23);
    for (int i = 0; i < NROLES; i++) {
        RECT rr; rr.left = g_rcList.left + S(8); rr.top = rowY;
        rr.right = g_rcList.right - S(8); rr.bottom = rowY + rowH;
        int sel = (i == g_sel);
        if (sel) fill_round(dc, rr, S(7), RGB(31,40,58), RGB(53,76,116));
        else if (g_hover == 1000 + i) fill_round(dc, rr, S(7), RGB(24,30,42), RGB(34,42,58));
        thumb_ensure(i);
        if (g_thumb[i]) {
            DrawIconEx(dc, rr.left + S(8), rr.top + S(3), g_thumb[i], S(17), S(17), 0, NULL, DI_NORMAL);
        } else {
            RECT sq; sq.left = rr.left + S(8); sq.top = rr.top + S(4);
            sq.right = sq.left + S(16); sq.bottom = sq.top + S(16);
            fill_round(dc, sq, S(4), RGB(24,29,40), C_LINE);
        }
        RoleEntry *re = &g_pack.roles[i];
        COLORREF lc = sel ? C_TEXT : RGB(186,197,216);
        text_out(dc, ROLE_LABELS[i], rr.left + S(32), rr.top, rr.right - rr.left - S(96),
                 rowH, g_fBody, lc, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        const wchar_t *tag = L"";
        COLORREF tc = C_MUTED;
        if (re->kind == 2) { tag = L"ANI"; tc = C_ACCENT; }
        else if (re->kind == 1) { tag = L"CUR"; tc = C_OK; }
        else if (re->kind == 3) { tag = L"IMG"; tc = C_WARN; }
        if (tag[0]) text_out(dc, tag, rr.right - S(44), rr.top, S(38), rowH,
                             g_fMono, tc, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
        rowY += rowH;
    }

    /* right panel */
    fill_round(dc, g_rcRight, S(12), C_PANEL, C_LINE);
    text_out(dc, ROLE_LABELS[g_sel], S(428), S(104), S(500), S(30), g_fTitle, C_TEXT,
             DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    {
        RoleEntry *r = &g_pack.roles[g_sel];
        wchar_t sub[512];
        if (r->file[0]) {
            _snwprintf(sub, 512, L"%s  •  %dx%d  •  hotspot %d,%d",
                       file_name(r->file), (int)0, (int)0, r->hx, r->hy);
            sub[511] = 0;
            /* show real native size from preview if available */
            int native = (g_previewFor == g_sel && g_preview.size > 0) ? g_preview.size : r->hsize;
            _snwprintf(sub, 512, L"%s  •  %dpx  •  hotspot %d,%d",
                       file_name(r->file), native, r->hx, r->hy);
            sub[511] = 0;
        } else {
            str_copy(sub, 512, L"No file assigned");
        }
        text_out(dc, sub, S(428), S(134), S(540), S(22), g_fMono, C_MUTED,
                 DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }

    draw_preview(dc);

    draw_button(dc, BTN_IMAGE, L"Image / GIF", 0, 0);
    draw_button(dc, BTN_SHEET, L"Spritesheet", 0, 0);
    draw_button(dc, BTN_CLEAR, L"Clear", 0, 1);
    draw_button(dc, BTN_REGEN, L"Regenerate", 0, 0);

    {
        RoleEntry *r = &g_pack.roles[g_sel];
        wchar_t line[512];
        if (r->file[0]) {
            int native = (g_previewFor == g_sel && g_preview.size > 0) ? g_preview.size : r->hsize;
            double fx = native ? (double)r->hx / native : 0.0;
            double fy = native ? (double)r->hy / native : 0.0;
            _snwprintf(line, 512, L"Hotspot tip: %.0f%%, %.0f%%   (%d,%d of %dpx)",
                       fx * 100, fy * 100, r->hx, r->hy, native);
            line[511] = 0;
        } else {
            str_copy(line, 512, L"Pick media, then click the preview to place the hotspot.");
        }
        text_out(dc, line, S(428), S(456), S(540), S(20), g_fSmall, C_MUTED,
                 DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
        if (role_has_source(r))
            text_out(dc, L"Source kept — size changes and hotspot edits regenerate this cursor.",
                     S(428), S(478), S(540), S(20), g_fSmall, RGB(96,150,210),
                     DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
        else
            text_out(dc, L"Imported file — its embedded hotspot is used as-is.",
                     S(428), S(478), S(540), S(20), g_fSmall, RGB(120,128,144),
                     DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
    }

    /* bottom panel */
    fill_round(dc, g_rcBottom, S(12), C_PANEL, C_LINE);
    wchar_t val[64];
    _snwprintf(val, 64, L"%d px", g_genSize); val[63] = 0;
    draw_slider(dc, SLD_SIZE, g_genSize, 32, 256, L"SIZE", val);
    _snwprintf(val, 64, g_fps ? L"%d fps" : L"source", g_fps); val[63] = 0;
    draw_slider(dc, SLD_FPS, g_fps, 0, 60, L"FPS", val);
    draw_check(dc, S(794), S(596), S(18), g_autostart);
    text_out(dc, L"Run at login", S(820), S(590), S(130), S(30), g_fSmall, C_TEXT,
             DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    draw_button(dc, BTN_IMPORT, L"Import Pack...", 0, 0);
    draw_button(dc, BTN_OPENFOLDER, L"Open Folder", 0, 0);
    draw_button(dc, BTN_RESTORE, L"Restore Default", 0, 0);
    draw_button(dc, BTN_APPLY, L"Apply Cursors", 1, 0);

    text_out(dc, g_status, S(352), S(640), S(300), S(32), g_fSmall,
             g_statusKind == 1 ? C_OK : (g_statusKind == 2 ? C_WARN : C_MUTED),
             DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    /* confirmation overlay */
    if (g_confirm) {
        RECT scrim = full; fill_rect(dc, scrim, RGB(6,8,12));
        int cw = S(792), ch = S(566);
        int cx = (g_clientW - cw) / 2, cy = (g_clientH - ch) / 2;
        RECT box; box.left = cx; box.top = cy; box.right = cx + cw; box.bottom = cy + ch;
        fill_round(dc, box, S(14), RGB(18,22,31), RGB(52,66,90));
        text_out(dc, L"Apply this cursor pack?", cx + S(26), cy + S(18), cw - S(52), S(34),
                 g_fTitle, C_TEXT, DT_LEFT | DT_SINGLELINE);
        text_out(dc, L"HKEY_CURRENT_USER\\Control Panel\\Cursors  —  nothing is written until you confirm.",
                 cx + S(26), cy + S(52), cw - S(52), S(20), g_fMono, C_MUTED,
                 DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
        text_out(dc, L"Original values are backed up first and restored automatically when v0idcursor exits.",
                 cx + S(26), cy + S(74), cw - S(52), S(20), g_fSmall, RGB(96,150,210),
                 DT_LEFT | DT_SINGLELINE);

        int ty = cy + S(104);
        text_out(dc, L"STATE", cx + S(26), ty, S(190), S(18), g_fSmall, C_MUTED, DT_LEFT|DT_SINGLELINE);
        text_out(dc, L"CURRENT (SOURCE)", cx + S(222), ty, S(230), S(18), g_fSmall, C_MUTED, DT_LEFT|DT_SINGLELINE);
        text_out(dc, L"AFTER APPLY", cx + S(470), ty, S(280), S(18), g_fSmall, C_MUTED, DT_LEFT|DT_SINGLELINE);
        ty += S(22);
        for (int i = 0; i < NROLES; i++) {
            if (i & 1) {
                RECT zebra; zebra.left = cx + S(14); zebra.right = cx + cw - S(14);
                zebra.top = ty - S(1); zebra.bottom = ty + S(17);
                fill_rect(dc, zebra, RGB(22,27,37));
            }
            text_out(dc, ROLE_LABELS[i], cx + S(26), ty, S(188), S(17), g_fSmall,
                     C_TEXT, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
            const wchar_t *old = g_confirmSnap.present[i] && g_confirmSnap.value[i][0]
                                 ? file_name(g_confirmSnap.value[i]) : L"(Windows default)";
            const wchar_t *nw = g_pack.roles[i].file[0] ? file_name(g_pack.roles[i].file)
                                                        : L"(not set)";
            text_out(dc, old, cx + S(222), ty, S(232), S(17), g_fMono,
                     RGB(150,160,178), DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
            text_out(dc, L"\x2192", cx + S(456), ty, S(18), S(17), g_fSmall, C_MUTED,
                     DT_LEFT | DT_SINGLELINE);
            text_out(dc, nw, cx + S(470), ty, S(290), S(17), g_fMono,
                     RGB(150,205,255), DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
            ty += S(18);
        }
        text_out(dc, L"Backup file:", cx + S(26), cy + ch - S(84), S(120), S(20),
                 g_fSmall, C_MUTED, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        text_out(dc, g_backupPath[0] ? file_name(g_backupPath) : L"(created on confirm)",
                 cx + S(120), cy + ch - S(84), cw - S(500), S(20), g_fMono, C_MUTED,
                 DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        draw_button(dc, BTN_CONFIRM_APPLY,
                    file_exists(g_originalPath) ? L"Apply" : L"Back up & Apply", 1, 0);
        draw_button(dc, BTN_CONFIRM_CANCEL, L"Cancel", 0, 0);
    }
}

/* ------------------------------------------------------------------ */
/* actions                                                            */
/* ------------------------------------------------------------------ */

static void set_status(const wchar_t *msg, int kind) {
    str_copy(g_status, 300, msg);
    g_statusKind = kind;
}

static void import_pack_ui(void) {
    wchar_t folder[MAXPATHW];
    if (!pick_pack_folder(folder, MAXPATHW)) return;
    wchar_t out[MAXPATHW];
    out[0] = 0;
    if (!import_pack(folder, out, MAXPATHW)) {
        set_status(L"Import failed: no .cur/.ani files or usable INF found.", 2);
        InvalidateRect(g_hwnd, NULL, FALSE);
        return;
    }
    str_copy(g_packDir, MAXPATHW, out);
    if (!pack_load_dir(&g_pack, out)) {
        set_status(L"Pack imported but pack.ini could not be read.", 2);
        InvalidateRect(g_hwnd, NULL, FALSE);
        return;
    }
    config_save();
    g_sel = 0;
    g_confirm = 0;
    thumbs_reset();
    set_status(L"Pack imported and structured into packs\\.", 1);
    InvalidateRect(g_hwnd, NULL, FALSE);
}

static void assign_media(int asSheet) {
    wchar_t src[MAXPATHW];
    if (!pick_image(src, MAXPATHW)) return;
    if (!gdiplus_init()) {
        set_status(L"Image decoding unavailable (gdiplus.dll not found).", 2);
        InvalidateRect(g_hwnd, NULL, FALSE);
        return;
    }
    ensure_pack();
    /* copy the source into the pack so regeneration keeps working */
    wchar_t sdir[MAXPATHW], sname[160], sdst[MAXPATHW];
    _snwprintf(sdir, MAXPATHW, L"%s\\assets\\source", g_pack.dir); sdir[MAXPATHW-1] = 0;
    make_dirs(sdir);
    _snwprintf(sname, 160, L"%s%s%s", ROLE_KEYS[g_sel], asSheet ? L"_sheet" : L"", file_ext(src));
    sname[159] = 0;
    path_join(sdst, MAXPATHW, sdir, sname);
    if (!copy_file_w(src, sdst)) {
        set_status(L"Could not copy the source image into the pack.", 2);
        InvalidateRect(g_hwnd, NULL, FALSE);
        return;
    }
    RoleEntry *r = &g_pack.roles[g_sel];
    str_copy(r->source, MAXPATHW, sdst);
    rel_path(g_pack.dir, sdst, r->sourceRel, MAXPATHW);
    r->isSheet = asSheet;

    /* hotspot: keep the previous normalized position when available */
    int hx, hy;
    if (r->hsize > 0 && (r->hx || r->hy)) {
        double fx = (double)r->hx / r->hsize;
        double fy = (double)r->hy / r->hsize;
        hx = (int)(fx * g_genSize + 0.5);
        hy = (int)(fy * g_genSize + 0.5);
    } else {
        role_default_hotspot(g_sel, g_genSize, &hx, &hy);
    }
    if (!regenerate_role(g_sel, g_genSize, hx, hy)) {
        set_status(L"Media loaded but cursor generation failed.", 2);
    } else {
        set_status(asSheet ? L"Spritesheet frames generated." : L"Cursor generated from image/GIF.", 1);
    }
    thumbs_reset();
    InvalidateRect(g_hwnd, NULL, FALSE);
}

static void clear_role(void) {
    RoleEntry *r = &g_pack.roles[g_sel];
    r->file[0] = 0; r->rel[0] = 0;
    r->source[0] = 0; r->sourceRel[0] = 0;
    r->isSheet = 0; r->kind = 0;
    pack_save(&g_pack);
    thumbs_reset();
    set_status(L"State cleared. Apply again to update Windows.", 0);
    InvalidateRect(g_hwnd, NULL, FALSE);
}

static void regenerate_selected(void) {
    RoleEntry *r = &g_pack.roles[g_sel];
    if (!role_has_source(r)) {
        set_status(L"This state has no editable source image.", 2);
        InvalidateRect(g_hwnd, NULL, FALSE);
        return;
    }
    int hx = r->hx, hy = r->hy;
    if (r->hsize > 0 && r->hsize != g_genSize) {
        double fx = (double)r->hx / r->hsize, fy = (double)r->hy / r->hsize;
        hx = (int)(fx * g_genSize + 0.5);
        hy = (int)(fy * g_genSize + 0.5);
    }
    if (regenerate_role(g_sel, g_genSize, hx, hy)) {
        set_status(L"Regenerated at the current size.", 1);
    } else {
        set_status(L"Regeneration failed.", 2);
    }
    thumbs_reset();
    InvalidateRect(g_hwnd, NULL, FALSE);
}

static void begin_apply(void) {
    int any = 0;
    for (int i = 0; i < NROLES; i++) if (g_pack.roles[i].file[0]) any = 1;
    if (!any) {
        set_status(L"Nothing to apply — import or create cursor media first.", 2);
        InvalidateRect(g_hwnd, NULL, FALSE);
        return;
    }
    reg_read(&g_confirmSnap);
    /* Show the stable original snapshot in the dialog. It is captured only the
     * very first time (or migrated from an older build); later applies reuse it
     * instead of overwriting it with an already-custom cursor state. */
    original_path_init();
    original_migrate();
    if (file_exists(g_originalPath)) {
        original_patch_base_size();
        str_copy(g_backupPath, MAXPATHW, g_originalPath);
    } else g_backupPath[0] = 0;
    g_confirm = 1;
    layout_ui();
    set_status(L"Review the changes, then confirm.", 0);
    InvalidateRect(g_hwnd, NULL, FALSE);
}

static void do_apply(void) {
    g_confirm = 0;
    layout_ui();
    restyle_all();
    apply_pack(&g_pack);
    if (g_backupPath[0]) str_copy(g_lastBackup, MAXPATHW, g_backupPath);
    set_status(L"Applied. Original cursors are backed up and will return on exit.", 1);
    InvalidateRect(g_hwnd, NULL, FALSE);
}

static void do_restore(void) {
    int r = MessageBoxW(g_hwnd,
        L"Restore the cursor state that was active before v0idcursor changed it?\n\n"
        L"This writes the backed-up values back to HKCU\\Control Panel\\Cursors.",
        L"Restore original cursors", MB_YESNO | MB_ICONQUESTION);
    if (r != IDYES) return;
    if (restore_original()) set_status(L"Original cursors restored.", 1);
    else set_status(L"No backup found; nothing to restore.", 2);
    InvalidateRect(g_hwnd, NULL, FALSE);
}

/* ------------------------------------------------------------------ */
/* tray                                                               */
/* ------------------------------------------------------------------ */

typedef struct _NOTIFYICONDATAW_V0 {
    DWORD cbSize; HWND hWnd; UINT uID; UINT uFlags; UINT uCallbackMessage;
    HICON hIcon; WCHAR szTip[128]; DWORD dwState; DWORD dwStateMask;
    WCHAR szInfo[256]; UINT uTimeoutOrVersion; WCHAR szInfoTitle[64];
    DWORD dwInfoFlags; GUID guidItem; HICON hBalloonIcon;
} NOTIFYICONDATAW_V0;

static NOTIFYICONDATAW_V0 g_nid;

static BOOL shell_notify_icon(DWORD msg, NOTIFYICONDATAW_V0 *nid) {
    typedef BOOL (WINAPI *PFN)(DWORD, NOTIFYICONDATAW_V0*);
    static PFN p = NULL; static int tried = 0;
    if (!tried) { HMODULE h = LoadLibraryW(L"shell32.dll"); if (h) p = (PFN)GetProcAddress(h, "Shell_NotifyIconW"); tried = 1; }
    return p ? p(msg, nid) : FALSE;
}

static void tray_add(void) {
    ZeroMemory(&g_nid, sizeof(g_nid));
    g_nid.cbSize = sizeof(g_nid);
    g_nid.hWnd = g_hwnd;
    g_nid.uID = TRAY_ID;
    g_nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    g_nid.uCallbackMessage = WM_TRAY;
    g_nid.hIcon = g_icon ? g_icon : LoadIconW(NULL, MAKEINTRESOURCEW(32512));
    str_copy(g_nid.szTip, 128, L"v0idcursor");
    shell_notify_icon(NIM_ADD, &g_nid);
}

static void tray_remove(void) { shell_notify_icon(NIM_DELETE, &g_nid); }

static void tray_menu(void) {
    POINT p; GetCursorPos(&p);
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING, ID_TRAY_SHOW, L"Open v0idcursor");
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING, ID_TRAY_APPLY, L"Apply current pack");
    AppendMenuW(m, MF_STRING, ID_TRAY_RESTORE, L"Restore original cursors");
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING, ID_TRAY_EXIT, L"Restore && Exit");
    SetForegroundWindow(g_hwnd);
    TrackPopupMenu(m, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, p.x, p.y, 0, g_hwnd, NULL);
    DestroyMenu(m);
}

/* ------------------------------------------------------------------ */
/* window procedure                                                   */
/* ------------------------------------------------------------------ */

static void show_window(void) {
    ShowWindow(g_hwnd, SW_SHOW);
    SetForegroundWindow(g_hwnd);
    InvalidateRect(g_hwnd, NULL, FALSE);
}

static void hide_to_tray(void) {
    ShowWindow(g_hwnd, SW_HIDE);
}

static void quit_app(void) {
    restore_original();
    tray_remove();
    DestroyWindow(g_hwnd);
}

static int hit_ui(int x, int y) {
    for (int i = 0; i < g_nui; i++) {
        /* While the confirmation overlay is up, only its own buttons may be
         * hit; the sliders/buttons underneath must not steal the click. */
        if (g_confirm && g_ui[i].id != BTN_CONFIRM_APPLY && g_ui[i].id != BTN_CONFIRM_CANCEL)
            continue;
        if (x >= g_ui[i].r.left && x < g_ui[i].r.right &&
            y >= g_ui[i].r.top && y < g_ui[i].r.bottom)
            return g_ui[i].id;
    }
    return 0;
}

static void set_slider_value(int id, int x) {
    RECT *r = ui_rect(id);
    if (!r) return;
    int lo = (id == SLD_SIZE) ? 32 : 0;
    int hi = (id == SLD_SIZE) ? 256 : 60;
    int t = (x - r->left) * 1000 / (r->right - r->left);
    if (t < 0) t = 0;
    if (t > 1000) t = 1000;
    int v = lo + (hi - lo) * t / 1000;
    if (id == SLD_SIZE) g_genSize = v; else g_fps = v;
    config_save();
}

static void select_role(int i) {
    if (i < 0 || i >= NROLES) return;
    if (g_sel != i) {
        g_sel = i;
        g_previewDirty = 1;
    }
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        g_hwnd = hwnd;
        return 0;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        HDC mem = CreateCompatibleDC(dc);
        HBITMAP bmp = CreateCompatibleBitmap(dc, g_clientW, g_clientH);
        HGDIOBJ old = SelectObject(mem, bmp);
        draw_ui(mem);
        BitBlt(dc, 0, 0, g_clientW, g_clientH, mem, 0, 0, SRCCOPY);
        SelectObject(mem, old);
        DeleteObject(bmp);
        DeleteDC(mem);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_TIMER:
        if (wp == TIMER_ANIM) {
            if (g_confirm) return 0;
            preview_ensure();
            if (g_preview.kind == 2 && g_preview.steps > 0) {
                DWORD now = GetTickCount();
                int guard = 0;
                while (g_previewTick && now - g_previewTick >= (DWORD)g_preview.delay[g_previewStep % g_preview.steps]
                       && guard++ < 16) {
                    g_previewTick += (DWORD)g_preview.delay[g_previewStep % g_preview.steps];
                    g_previewStep = (g_previewStep + 1) % g_preview.steps;
                }
                if (!g_previewTick) g_previewTick = now;
                InvalidateRect(hwnd, &g_rcPreview, FALSE);
            }
        }
        return 0;

    case WM_MOUSEMOVE: {
        int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
        if (g_drag == 1) set_slider_value(SLD_SIZE, x);
        else if (g_drag == 2) set_slider_value(SLD_FPS, x);
        int h = hit_ui(x, y);
        if (!h) {
            int rowY = g_rcList.top + S(36), rowH = S(23);
            if (x >= g_rcList.left && x < g_rcList.right) {
                for (int i = 0; i < NROLES; i++) {
                    if (y >= rowY && y < rowY + rowH) { h = 1000 + i; break; }
                    rowY += rowH;
                }
            }
        }
        if (h != g_hover) { g_hover = h; InvalidateRect(hwnd, NULL, FALSE); }
        else if (g_drag) InvalidateRect(hwnd, &g_rcBottom, FALSE);
        return 0;
    }

    case WM_LBUTTONUP:
        if (g_drag) {
            int was = g_drag;
            g_drag = 0;
            /* Size and FPS both re-encode every cursor (including imported
             * .cur/.ani packs) so the preview and the applied cursors match. */
            if (was == 1) {
                if (restyle_all()) set_status(L"Size updated. Click Apply to use it.", 1);
            } else if (was == 2) {
                if (restyle_all())
                    set_status(g_fps > 0 ? L"FPS updated. Click Apply to use it."
                                         : L"Frame timing updated. Click Apply to use it.", 1);
            }
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;

    case WM_LBUTTONDOWN: {
        SetCapture(hwnd);
        int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
        if (g_confirm) {
            int id = hit_ui(x, y);
            if (id == BTN_CONFIRM_APPLY) { ReleaseCapture(); do_apply(); return 0; }
            if (id == BTN_CONFIRM_CANCEL) {
                ReleaseCapture();
                g_confirm = 0; layout_ui();
                set_status(L"Apply cancelled. No registry changes were made.", 0);
                InvalidateRect(hwnd, NULL, FALSE);
                return 0;
            }
            return 0;
        }
        int id = hit_ui(x, y);
        if (id == SLD_SIZE || id == SLD_FPS) {
            g_drag = (id == SLD_SIZE) ? 1 : 2;
            set_slider_value(id, x);
            InvalidateRect(hwnd, &g_rcBottom, FALSE);
            return 0;
        }
        if (id == BTN_IMPORT) import_pack_ui();
        else if (id == BTN_APPLY) begin_apply();
        else if (id == BTN_RESTORE) do_restore();
        else if (id == BTN_IMAGE) assign_media(0);
        else if (id == BTN_SHEET) assign_media(1);
        else if (id == BTN_CLEAR) clear_role();
        else if (id == BTN_REGEN) regenerate_selected();
        else if (id == BTN_OPENFOLDER) shell_open(g_pack.dir);
        else if (id == BTN_AUTOSTART) {
            int want = !g_autostart;
            if (MessageBoxW(hwnd,
                want ? L"Add v0idcursor to HKCU\\Software\\Microsoft\\Windows\\CurrentVersion\\Run?"
                     : L"Remove v0idcursor from the Windows startup list?",
                L"Startup setting", MB_YESNO | MB_ICONQUESTION) == IDYES) {
                g_autostart = want;
                autostart_apply(want);
                config_save();
                set_status(want ? L"Startup enabled." : L"Startup disabled.", 0);
            }
        } else {
            int rowY = g_rcList.top + S(36), rowH = S(23);
            if (x >= g_rcList.left && x < g_rcList.right) {
                for (int i = 0; i < NROLES; i++) {
                    if (y >= rowY && y < rowY + rowH) { select_role(i); break; }
                    rowY += rowH;
                }
            }
            if (x >= g_rcPreview.left && x < g_rcPreview.right &&
                y >= g_rcPreview.top && y < g_rcPreview.bottom) {
                RoleEntry *r = &g_pack.roles[g_sel];
                if (role_has_source(r) || !r->file[0]) {
                    int side, ix, iy;
                    preview_icon_rect(&ix, &iy, &side);
                    int size = g_genSize;
                    double fx = (double)(x - ix) / side;
                    double fy = (double)(y - iy) / side;
                    if (fx < 0) fx = 0; if (fx > 1) fx = 1;
                    if (fy < 0) fy = 0; if (fy > 1) fy = 1;
                    int hx = (int)(fx * size + 0.5), hy = (int)(fy * size + 0.5);
                    if (hx >= size) hx = size - 1;
                    if (hy >= size) hy = size - 1;
                    r->hx = hx; r->hy = hy; r->hsize = size;
                    pack_save(&g_pack);
                    if (r->file[0] && restyle_role(g_sel)) {
                        thumbs_reset();
                        set_status(L"Hotspot updated and cursor regenerated.", 1);
                    } else {
                        set_status(L"Hotspot saved; assign media to generate this cursor.", 0);
                    }
                }
            }
        }
        if (!g_drag) ReleaseCapture();
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    }

    case WM_TRAY:
        if (lp == WM_RBUTTONUP || lp == WM_CONTEXTMENU) { tray_menu(); return 0; }
        if (lp == WM_LBUTTONDBLCLK || lp == WM_LBUTTONUP) { show_window(); return 0; }
        return 0;

    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_TRAY_SHOW: show_window(); break;
        case ID_TRAY_APPLY: begin_apply(); show_window(); break;
        case ID_TRAY_RESTORE: do_restore(); break;
        case ID_TRAY_EXIT: quit_app(); break;
        }
        return 0;

    case WM_SYSCOMMAND:
        if ((wp & 0xFFF0) == SC_MINIMIZE) { hide_to_tray(); return 0; }
        break;

    case WM_CLOSE:
        quit_app();
        return 0;

    case WM_ENDSESSION:
        if (wp) restore_original();
        return 0;

    case WM_DESTROY:
        tray_remove();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

/* ------------------------------------------------------------------ */
/* entry point                                                        */
/* ------------------------------------------------------------------ */

static void dpi_aware(void) {
    typedef BOOL (WINAPI *PFN_CTX)(void*);
    typedef BOOL (WINAPI *PFN_OLD)(void);
    HMODULE u = GetModuleHandleW(L"user32.dll");
    if (!u) return;
    PFN_CTX p = (PFN_CTX)GetProcAddress(u, "SetProcessDpiAwarenessContext");
    if (p && p((void*)-4)) return;
    PFN_OLD p2 = (PFN_OLD)GetProcAddress(u, "SetProcessDPIAware");
    if (p2) p2();
}

static int get_dpi_system(void) {
    typedef UINT (WINAPI *PFN)(void);
    HMODULE u = GetModuleHandleW(L"user32.dll");
    if (u) {
        PFN p = (PFN)GetProcAddress(u, "GetDpiForSystem");
        if (p) { UINT d = p(); if (d >= 96) return (int)d; }
    }
    HDC dc = GetDC(NULL);
    int d = GetDeviceCaps(dc, LOGPIXELSX);
    ReleaseDC(NULL, dc);
    return d ? d : 96;
}

static void make_fonts(void) {
    g_fBig = CreateFontW(-S(22), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET,
                         OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                         DEFAULT_PITCH, L"Segoe UI");
    g_fTitle = CreateFontW(-S(17), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET,
                           OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                           DEFAULT_PITCH, L"Segoe UI");
    g_fBody = CreateFontW(-S(13), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                          OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                          DEFAULT_PITCH, L"Segoe UI");
    g_fSmall = CreateFontW(-S(11), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                           OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                           DEFAULT_PITCH, L"Segoe UI");
    g_fMono = CreateFontW(-S(11), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                          OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                          FIXED_PITCH, L"Consolas");
}

static int cli_import_arg(wchar_t *out, int cap) {
    const wchar_t *cl = GetCommandLineW();
    const wchar_t *p = wcsstr(cl, L"--import");
    if (!p) return 0;
    p += 8;
    while (*p == L' ' || *p == L'\t') p++;
    if (*p == L'"') {
        p++;
        int o = 0;
        while (*p && *p != L'"' && o < cap - 1) out[o++] = *p++;
        out[o] = 0;
    } else {
        int o = 0;
        while (*p && *p != L' ' && *p != L'\t' && o < cap - 1) out[o++] = *p++;
        out[o] = 0;
    }
    return out[0] != 0;
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR lpCmdLine, int nShowCmd) {
    (void)hPrev; (void)lpCmdLine;

    dpi_aware();
    g_dpi = get_dpi_system();
    paths_init();
    config_load();

    /* CLI import: restructure a pack and exit (no window, no registry) */
    {
        wchar_t imp[MAXPATHW];
        if (cli_import_arg(imp, MAXPATHW)) {
            wchar_t out[MAXPATHW];
            out[0] = 0;
            int ok = import_pack(imp, out, MAXPATHW);
            char logU[1024];
            wchar_t logW[600];
            if (ok) {
                str_copy(g_packDir, MAXPATHW, out);
                config_save();
                _snwprintf(logW, 600, L"import ok: %s", out);
            } else {
                _snwprintf(logW, 600, L"import failed: %s", imp);
            }
            logW[599] = 0;
            utf16_to_utf8(logW, logU, sizeof(logU));
            wchar_t logPath[MAXPATHW];
            path_join(logPath, MAXPATHW, g_exeDir, L"import.log");
            write_file_all(logPath, logU, (DWORD)strlen(logU));
            return ok ? 0 : 1;
        }
    }

    /* Single instance first: a second launch must never disturb the cursors
     * of the instance that is still running. */
    HANDLE mutex = CreateMutexW(NULL, TRUE, L"v0idcursor_single_instance");
    if (mutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND other = FindWindowW(APP_CLASS, NULL);
        if (other) { ShowWindow(other, SW_SHOW); SetForegroundWindow(other); }
        CloseHandle(mutex);
        return 0;
    }

    /* crash recovery: only the first instance restores a leftover apply */
    {
        wchar_t pend[MAXPATHW];
        if (state_pending_get(pend, MAXPATHW)) {
            RegSnap s;
            if (snap_load(pend, &s)) {
                reg_write_snap(&s);
                cursors_refresh();
            }
            state_set(0, L"");
        }
    }

    /* default generation size: match the Windows cursor size when unset */
    {
        wchar_t tmp[32];
        ini_get(g_cfgPath, L"app", L"size", L"", tmp, 32);
        if (!tmp[0]) {
            int def = GetSystemMetrics(SM_CXCURSOR);
            if (def < 16 || def > 128) def = 32;
            g_genSize = def;
            config_save();
        }
    }

    if (!g_packDir[0]) {
        /* fall back to the first pack we can find */
        wchar_t pat[MAXPATHW];
        path_join(pat, MAXPATHW, g_exeDir, L"packs\\*");
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileW(pat, &fd);
        if (h != INVALID_HANDLE_VALUE) {
            do {
                if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                    if (lstrcmpW(fd.cFileName, L".") == 0 || lstrcmpW(fd.cFileName, L"..") == 0) continue;
                    wchar_t d[MAXPATHW];
                    path_join(d, MAXPATHW, g_exeDir, L"packs");
                    path_join(d, MAXPATHW, d, fd.cFileName);
                    wchar_t ini[MAXPATHW];
                    path_join(ini, MAXPATHW, d, L"pack.ini");
                    if (file_exists(ini)) {
                        str_copy(g_packDir, MAXPATHW, d);
                        config_save();
                        break;
                    }
                }
            } while (FindNextFileW(h, &fd));
            FindClose(h);
        }
    }

    if (g_packDir[0]) {
        if (!pack_load_dir(&g_pack, g_packDir))
            ZeroMemory(&g_pack, sizeof(g_pack));
    }
    if (!g_pack.name[0]) {
        str_copy(g_pack.name, 160, L"No pack loaded");
        str_copy(g_pack.dir, MAXPATHW, g_packDir);
        path_join(g_pack.ini, MAXPATHW, g_packDir[0] ? g_packDir : g_exeDir, L"pack.ini");
    }

    /* Prefer the icon embedded in the EXE (resource ID 1, multi-size),
     * fall back to the procedural icon for un-embedded dev builds. */
    HMODULE selfMod = GetModuleHandleW(NULL);
    g_icon = (HICON)LoadImageW(selfMod, MAKEINTRESOURCEW(1), IMAGE_ICON, S(32), S(32), 0);
    if (!g_icon) g_icon = make_app_icon(S(40));
    if (!g_icon) g_icon = LoadIconW(NULL, MAKEINTRESOURCEW(32512));
    HICON iconBig = (HICON)LoadImageW(selfMod, MAKEINTRESOURCEW(1), IMAGE_ICON,
                                      GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), 0);
    HICON iconSmall = (HICON)LoadImageW(selfMod, MAKEINTRESOURCEW(1), IMAGE_ICON,
                                        GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0);
    if (!iconBig) iconBig = g_icon;
    if (!iconSmall) iconSmall = g_icon;

    WNDCLASSEXW wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
    wc.hIcon = iconBig;
    wc.hIconSm = iconSmall;
    wc.hbrBackground = NULL;
    wc.lpszClassName = APP_CLASS;
    RegisterClassExW(&wc);

    RECT wr;
    wr.left = 0; wr.top = 0;
    wr.right = S(1000); wr.bottom = S(740);
    AdjustWindowRect(&wr, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);
    g_clientW = S(1000); g_clientH = S(740);
    int ww = wr.right - wr.left, wh = wr.bottom - wr.top;
    int sx = (GetSystemMetrics(SM_CXSCREEN) - ww) / 2;
    int sy = (GetSystemMetrics(SM_CYSCREEN) - wh) / 2;
    if (sy < 0) sy = 0;

    make_fonts();
    layout_ui();

    g_hwnd = CreateWindowExW(0, APP_CLASS, L"v0idcursor",
                             WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                             sx, sy, ww, wh, NULL, NULL, hInst, NULL);
    if (!g_hwnd) return 1;

    SendMessageW(g_hwnd, WM_SETICON, ICON_BIG, (LPARAM)iconBig);
    SendMessageW(g_hwnd, WM_SETICON, ICON_SMALL, (LPARAM)iconSmall);
    tray_add();
    SetTimer(g_hwnd, TIMER_ANIM, 30, NULL);

    set_status(L"Ready. Import a pack or assign media, then Apply.", 0);
    ShowWindow(g_hwnd, nShowCmd);
    UpdateWindow(g_hwnd);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    /* belt and braces: never leave the registry pointing at us */
    restore_original();
    if (mutex) { ReleaseMutex(mutex); CloseHandle(mutex); }
    return 0;
}


