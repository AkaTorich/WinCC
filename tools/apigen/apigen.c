// apigen — WinAPI hash + typedef generator for dynamic API resolution.
// Walks DLL export tables for function names and hashes,
// then searches Windows SDK headers for prototypes to build typedefs.
//
// Usage:
//   apigen                                — default DLLs, auto-detect SDK
//   apigen kernel32.dll user32.dll        — specific DLLs
//   apigen -sdk "C:\...\Include\10.0.x\um" kernel32.dll
//   apigen -o api_defs.h                  — write to file instead of stdout
//
// Output: #define H_Name + typedef t_Name for every exported function.

#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#ifndef DONT_RESOLVE_DLL_IMPORTS
#define DONT_RESOLVE_DLL_IMPORTS 0x00000001
#endif

// ---- hash (djb2) ----

static unsigned int api_hash(const char *s)
{
    unsigned int h = 5381;
    while (*s)
        h = ((h << 5) + h) + (unsigned char)*s++;
    return h;
}

// ---- exported function entry ----

typedef struct {
    char name[256];
    char dll[64];
    unsigned int hash;
    char ret_type[64];
    char params[1024];
    char header[64];        // the header that declares it (for the #include list)
    int  has_proto;
} ApiEntry;

#define MAX_ENTRIES 131072
static ApiEntry g_entries[MAX_ENTRIES];
static int g_count;

// ---- fast lookup: hash table of names we're looking for ----

#define NAME_HASH_SIZE 524288       // must stay well above the number of functions (open addressing)
static int g_name_ht[NAME_HASH_SIZE]; // index into g_entries, -1 = empty

static unsigned int name_slot(const char *name)
{
    unsigned int h = 0;
    while (*name) h = h * 31 + (unsigned char)*name++;
    return h & (NAME_HASH_SIZE - 1);
}

static void name_ht_init(void)
{
    memset(g_name_ht, 0xFF, sizeof(g_name_ht)); // -1
}

static void name_ht_add(int idx)
{
    unsigned int slot = name_slot(g_entries[idx].name);
    while (g_name_ht[slot] != -1)
        slot = (slot + 1) & (NAME_HASH_SIZE - 1);
    g_name_ht[slot] = idx;
}

static int name_ht_find(const char *name)
{
    unsigned int slot = name_slot(name);
    while (g_name_ht[slot] != -1) {
        if (strcmp(g_entries[g_name_ht[slot]].name, name) == 0)
            return g_name_ht[slot];
        slot = (slot + 1) & (NAME_HASH_SIZE - 1);
    }
    return -1;
}

// ---- known-type filter (WinCC headers) ----

#define TYPE_HT_SIZE 262144
static char *g_type_ht[TYPE_HT_SIZE];
static int g_wcc_mode;

static void type_add(const char *name)
{
    if (!name[0]) return;
    unsigned int slot = name_slot(name) & (TYPE_HT_SIZE - 1);
    for (int i = 0; i < TYPE_HT_SIZE; i++) {
        int idx = (slot + i) & (TYPE_HT_SIZE - 1);
        if (!g_type_ht[idx]) { g_type_ht[idx] = _strdup(name); return; }
        if (strcmp(g_type_ht[idx], name) == 0) return;
    }
}

static int type_exists(const char *name)
{
    unsigned int slot = name_slot(name) & (TYPE_HT_SIZE - 1);
    for (int i = 0; i < TYPE_HT_SIZE; i++) {
        int idx = (slot + i) & (TYPE_HT_SIZE - 1);
        if (!g_type_ht[idx]) return 0;
        if (strcmp(g_type_ht[idx], name) == 0) return 1;
    }
    return 0;
}

static int type_known(const char *w)
{
    if (!w[0] || strcmp(w, "...") == 0 || strcmp(w, "void") == 0 ||
        strcmp(w, "int") == 0 || strcmp(w, "long") == 0 ||
        strcmp(w, "short") == 0 || strcmp(w, "char") == 0 ||
        strcmp(w, "float") == 0 || strcmp(w, "double") == 0 ||
        strcmp(w, "unsigned") == 0 || strcmp(w, "signed") == 0 ||
        strcmp(w, "const") == 0 || strcmp(w, "struct") == 0 ||
        strcmp(w, "enum") == 0 || strcmp(w, "union") == 0 ||
        strcmp(w, "volatile") == 0 || strcmp(w, "__int64") == 0)
        return 1;
    return type_exists(w);
}

static void scan_wcc_header(const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f) return;
    char line[2048];
    while (fgets(line, sizeof(line), f)) {
        char *p = line;
        while (*p == ' ' || *p == '\t') p++;
        if (strncmp(p, "typedef", 7) == 0 || (*p == '}' && p[1] == ' ')) {
            char *semi = strchr(p, ';');
            if (!semi) continue;
            char *e = semi;
            while (e > p) {
                while (e > p && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r' ||
                       e[-1] == '\n' || e[-1] == '*')) e--;
                if (e <= p) break;
                char *id_end = e;
                while (e > p && (((unsigned char)e[-1] >= 'A' && (unsigned char)e[-1] <= 'Z') ||
                       ((unsigned char)e[-1] >= 'a' && (unsigned char)e[-1] <= 'z') ||
                       ((unsigned char)e[-1] >= '0' && (unsigned char)e[-1] <= '9') ||
                       e[-1] == '_')) e--;
                int len = (int)(id_end - e);
                if (len > 1 && len < 128) {
                    char name[128];
                    memcpy(name, e, len); name[len] = 0;
                    if ((name[0] >= 'A' && name[0] <= 'Z') || name[0] == '_')
                        type_add(name);
                }
                while (e > p && (e[-1] == ' ' || e[-1] == '\t')) e--;
                if (e > p && e[-1] == ',') e--;
                else break;
            }
        }
        else if (p[0] == '#' && strncmp(p + 1, "define", 6) == 0) {
            char *d = p + 7;
            while (*d == ' ' || *d == '\t') d++;
            if (!((*d >= 'A' && *d <= 'Z') || *d == '_')) continue;
            char name[128]; int n = 0;
            while (n < 127 && ((*d >= 'A' && *d <= 'Z') || (*d >= 'a' && *d <= 'z') ||
                   (*d >= '0' && *d <= '9') || *d == '_'))
                name[n++] = *d++;
            name[n] = 0;
            if (n > 1) type_add(name);
        }
    }
    fclose(f);
}

// ---- the headers reachable from a seed (windows.h), within the MinGW include dir ----
// the type filter (type_add) and the prototype scan both work on exactly these, so every
// typedef kept uses only types that #include <windows.h> + <intrin.h> really define.

#define MAX_HDRS 16384
static char g_seen_hdr[MAX_HDRS][64];
static int g_seen_hdr_n;
static char g_closure[MAX_HDRS][MAX_PATH];
static int g_closure_n;

static int hdr_seen(const char *name)
{
    for (int i = 0; i < g_seen_hdr_n; i++)
        if (_stricmp(g_seen_hdr[i], name) == 0) return 1;
    if (g_seen_hdr_n < MAX_HDRS) { strncpy(g_seen_hdr[g_seen_hdr_n], name, 63); g_seen_hdr[g_seen_hdr_n++][63] = 0; }
    return 0;
}

// find a header by name under the MinGW include dir (top level, then psdk_inc, sys, gdiplus...)
static int find_header(const char *inc, const char *name, char *out, int cap)
{
    _snprintf(out, cap, "%s\\%s", inc, name);
    if (GetFileAttributesA(out) != INVALID_FILE_ATTRIBUTES) return 1;
    static const char *sub[] = { "psdk_inc", "sys", "gdiplus", "GL", 0 };
    for (int i = 0; sub[i]; i++) {
        _snprintf(out, cap, "%s\\%s\\%s", inc, sub[i], name);
        if (GetFileAttributesA(out) != INVALID_FILE_ATTRIBUTES) return 1;
    }
    return 0;
}

static char *read_file(const char *path, long *out_size);

// the macros WinCC defines when it compiles with the MinGW headers (preprocess.c, sdk mode): a
// header behind "#ifdef X" for one of these is reached, behind "#ifdef X" for anything else is not
static int macro_defined(const char *name)
{
    static const char *def[] = {
        "_WIN32", "_WIN64", "_M_X64", "_M_AMD64", "__WINCC__", "__WINCC_SDK__",
        "_MSC_VER", "_MSC_EXTENSIONS", "__x86_64", "__x86_64__", "__amd64", "__amd64__",
        "WIN32", "_INTEGRAL_MAX_BITS", "_AMD64_",
        "_WIN32_WINNT", "WINVER", "_WIN32_IE", "NTDDI_VERSION",    // the version macros api.h sets
        0 };
    for (int i = 0; def[i]; i++)
        if (strcmp(def[i], name) == 0) return 1;
    return 0;
}

// a macro's value for #if: 0 if not defined; the version macros get a high value so "_WIN32_WINNT
// >= 0x0600" is true; any other defined macro counts as 1.
static long macro_value(const char *name)
{
    if (!strcmp(name, "_WIN32_WINNT") || !strcmp(name, "WINVER") || !strcmp(name, "_WIN32_IE"))
        return 0x0A00;
    if (!strcmp(name, "NTDDI_VERSION")) return 0x0A000000L;
    return macro_defined(name) ? 1 : 0;
}

// a tiny evaluator for #if expressions: defined(X), !defined(X), &&, ||, (), numbers, identifiers
// and the comparisons >= <= > < == !=. Enough to tell which declarations a header really gives.
static const char *g_pp;
static long pp_or(void);

static void pp_skip(void) { while (*g_pp == ' ' || *g_pp == '\t') g_pp++; }

static long pp_primary(void)
{
    pp_skip();
    if (*g_pp == '!') { g_pp++; return !pp_primary(); }
    if (*g_pp == '(') { g_pp++; long v = pp_or(); pp_skip(); if (*g_pp == ')') g_pp++; return v; }
    if (!strncmp(g_pp, "defined", 7) && !(g_pp[7] >= 'A')) {
        g_pp += 7; pp_skip();
        int par = 0; if (*g_pp == '(') { par = 1; g_pp++; pp_skip(); }
        char n[128]; int i = 0;
        while (i < 127 && (isalnum((unsigned char)*g_pp) || *g_pp == '_')) n[i++] = *g_pp++;
        n[i] = 0; pp_skip(); if (par && *g_pp == ')') g_pp++;
        return macro_defined(n) ? 1 : 0;
    }
    if (isdigit((unsigned char)*g_pp)) {
        long v = strtol(g_pp, (char **)&g_pp, 0);
        while (*g_pp == 'L' || *g_pp == 'l' || *g_pp == 'U' || *g_pp == 'u') g_pp++;
        return v;
    }
    if (isalpha((unsigned char)*g_pp) || *g_pp == '_') {
        char n[128]; int i = 0;
        while (i < 127 && (isalnum((unsigned char)*g_pp) || *g_pp == '_')) n[i++] = *g_pp++;
        n[i] = 0;
        pp_skip();
        if (*g_pp == '(') {     // a function-like macro, e.g. WINAPI_FAMILY_PARTITION(...): skip its
            int d = 0;          // arguments and treat it as true (we build for the desktop)
            do { if (*g_pp == '(') d++; else if (*g_pp == ')') d--; g_pp++; } while (*g_pp && d > 0);
            return 1;
        }
        return macro_value(n);
    }
    if (*g_pp) g_pp++;      // an unknown character
    return 0;
}

static long pp_cmp(void)
{
    long v = pp_primary();
    for (;;) {
        pp_skip();
        if (!strncmp(g_pp, ">=", 2)) { g_pp += 2; v = v >= pp_primary(); }
        else if (!strncmp(g_pp, "<=", 2)) { g_pp += 2; v = v <= pp_primary(); }
        else if (!strncmp(g_pp, "==", 2)) { g_pp += 2; v = v == pp_primary(); }
        else if (!strncmp(g_pp, "!=", 2)) { g_pp += 2; v = v != pp_primary(); }
        else if (*g_pp == '>') { g_pp++; v = v > pp_primary(); }
        else if (*g_pp == '<') { g_pp++; v = v < pp_primary(); }
        else break;
    }
    return v;
}

static long pp_and(void)
{
    long v = pp_cmp();
    for (;;) { pp_skip(); if (!strncmp(g_pp, "&&", 2)) { g_pp += 2; long r = pp_cmp(); v = v && r; } else break; }
    return v;
}

static long pp_or(void)
{
    long v = pp_and();
    for (;;) { pp_skip(); if (!strncmp(g_pp, "||", 2)) { g_pp += 2; long r = pp_and(); v = v || r; } else break; }
    return v;
}

// the whole #if / #elif condition (the text after the keyword): true or false
static int pp_eval(const char *expr)
{
    g_pp = expr;
    return pp_or() != 0;
}

// Is the #if/#ifdef/#ifndef line true? Only the simple, certain cases prune a branch; anything
// else (a comparison, an unknown expression) is taken, so a real header is never dropped.
// *known is set to 0 when we are not sure (the caller then takes the branch).
static int cond_value(const char *d, int *known)
{
    *known = 1;
    while (*d == ' ' || *d == '\t') d++;
    if (strncmp(d, "ifdef", 5) == 0) {
        d += 5; while (*d == ' ' || *d == '\t') d++;
        char n[128]; int i = 0;
        while (i < 127 && (isalnum((unsigned char)*d) || *d == '_')) n[i++] = *d++;
        n[i] = 0;
        return macro_defined(n);
    }
    if (strncmp(d, "ifndef", 6) == 0) {
        d += 6; while (*d == ' ' || *d == '\t') d++;
        char n[128]; int i = 0;
        while (i < 127 && (isalnum((unsigned char)*d) || *d == '_')) n[i++] = *d++;
        n[i] = 0;
        return !macro_defined(n);
    }
    if (strncmp(d, "if", 2) == 0) {
        d += 2; while (*d == ' ' || *d == '\t') d++;
        if (strcmp(d, "0") == 0 || strncmp(d, "0 ", 2) == 0) return 0;
        if (strcmp(d, "1") == 0 || strncmp(d, "1 ", 2) == 0) return 1;
        int neg = 0;
        if (*d == '!') { neg = 1; d++; while (*d == ' ') d++; }
        if (strncmp(d, "defined", 7) == 0) {
            d += 7; while (*d == ' ' || *d == '(') d++;
            char n[128]; int i = 0;
            while (i < 127 && (isalnum((unsigned char)*d) || *d == '_')) n[i++] = *d++;
            n[i] = 0;
            while (*d == ' ' || *d == ')') d++;
            if (*d == 0 || *d == '/') return neg ? !macro_defined(n) : macro_defined(n);   // single defined()
        }
        *known = 0;     // a comparison or compound expression: take it, to be safe
        return 1;
    }
    *known = 0;
    return 1;
}

// headers never pulled into the closure: OLE1 (ole.h/oleg) clashes with ole2.h, and a few that
// only compile under C++ or as part of another file. Functions found only in these get no typedef.
static int header_denied(const char *base)
{
    static const char *deny[] = {
        "ole.h", "oleg.h", "dde.h", "ddeml.h", "winnls32.h",
        // the C library: WinCC uses its OWN headers for these (not MinGW's), so a function MinGW
        // declares here may not be declared the same when api.h compiles -- leave those general
        "stdio.h", "stdlib.h", "string.h", "wchar.h", "math.h", "time.h", "ctype.h", "errno.h",
        "locale.h", "signal.h", "setjmp.h", "malloc.h", "process.h", "io.h", "direct.h", "fcntl.h",
        "conio.h", "memory.h", "search.h", "mbstring.h", "wctype.h", "assert.h", "stddef.h", "stdarg.h",
        "sys/stat.h", "sys/types.h", "sys/timeb.h", "sys/utime.h",
        0 };
    for (int i = 0; deny[i]; i++)
        if (_stricmp(base, deny[i]) == 0) return 1;
    // corecrt*, _mingw*, vadefs, crtdefs -- the CRT's own plumbing
    if (!_strnicmp(base, "corecrt", 7) || !_strnicmp(base, "_mingw", 6) ||
        !_stricmp(base, "vadefs.h") || !_stricmp(base, "crtdefs.h"))
        return 1;
    return 0;
}

// Every header reachable from a seed, following ALL #include lines (no #if guessing -- the
// compiler decides what is really defined; we just want to reach every Win32 header). Each is
// added to g_closure, which is then both the type source and the list of headers to scan/emit.
static void scan_closure(const char *inc, const char *seed)
{
    char base[64];
    const char *slash = strrchr(seed, '/');
    const char *bslash = strrchr(seed, '\\');
    const char *b = slash > bslash ? slash : bslash;
    strncpy(base, b ? b + 1 : seed, 63); base[63] = 0;
    if (header_denied(base)) return;
    if (hdr_seen(base)) return;
    char path[MAX_PATH];
    if (!find_header(inc, base, path, MAX_PATH)) return;
    if (g_closure_n < MAX_HDRS) { strncpy(g_closure[g_closure_n], path, MAX_PATH - 1); g_closure[g_closure_n++][MAX_PATH - 1] = 0; }

    long sz;
    char *buf = read_file(path, &sz);
    if (!buf) return;
    char *p = buf;
    while (*p) {
        char *nl = strchr(p, '\n');
        if (nl) *nl = 0;
        char *t = p;
        while (*t == ' ' || *t == '\t') t++;
        if (t[0] == '#') {
            char *d = t + 1;
            while (*d == ' ' || *d == '\t') d++;
            if (strncmp(d, "include", 7) == 0) {
                char *q = d + 7;
                while (*q == ' ' || *q == '\t') q++;
                char close = *q == '<' ? '>' : *q == '"' ? '"' : 0;
                if (close) {
                    char *e = strchr(q + 1, close);
                    if (e && e - (q + 1) < 200) {
                        char inc_name[256];
                        memcpy(inc_name, q + 1, e - (q + 1)); inc_name[e - (q + 1)] = 0;
                        scan_closure(inc, inc_name);      // depth-first; g_seen_hdr stops cycles
                    }
                }
            }
        }
        if (!nl) break;
        p = nl + 1;
    }
    free(buf);
}

static void scan_wcc_dir(const char *dir)
{
    char pattern[MAX_PATH];
    _snprintf(pattern, MAX_PATH, "%s\\*", dir);
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(pattern, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (fd.cFileName[0] == '.') continue;
        char path[MAX_PATH];
        _snprintf(path, MAX_PATH, "%s\\%s", dir, fd.cFileName);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) { scan_wcc_dir(path); continue; }
        char *ext = strrchr(fd.cFileName, '.');
        if (!ext || _stricmp(ext, ".h") != 0) continue;
        scan_wcc_header(path);
    } while (FindNextFileA(h, &fd));
    FindClose(h);
}

static int typedef_types_ok(const char *ret, const char *params)
{
    char buf[2048];
    // check return type words
    strncpy(buf, ret, 2047); buf[2047] = 0;
    char *p = buf;
    while (*p) {
        while (*p == ' ' || *p == '*') p++;
        if (!*p) break;
        char *ws = p;
        while (*p && *p != ' ' && *p != '*') p++;
        char save = *p; *p = 0;
        if (!type_known(ws)) return 0;
        *p = save;
    }
    // check each param
    char pbuf[2048];
    strncpy(pbuf, params, 2047); pbuf[2047] = 0;
    p = pbuf;
    while (*p) {
        // find comma at depth 0
        int depth = 0;
        char *start = p;
        while (*p) {
            if (*p == '(') depth++;
            if (*p == ')') depth--;
            if (*p == ',' && depth == 0) break;
            p++;
        }
        char sep = *p; *p = 0;
        // parse one param: strip const/volatile/struct/*, check remaining words
        char *q = start;
        while (*q) {
            while (*q == ' ' || *q == '*' || *q == '\t') q++;
            if (!*q) break;
            char *ws = q;
            while (*q && *q != ' ' && *q != '*' && *q != '\t') q++;
            char sv = *q; *q = 0;
            if (!type_known(ws)) { return 0; }
            *q = sv;
        }
        *p = sep;
        if (*p) p++;
    }
    return 1;
}

// ---- walk PE export table ----

static int enum_exports(const char *dllname)
{
    HMODULE dll = LoadLibraryExA(dllname, NULL, DONT_RESOLVE_DLL_IMPORTS);
    if (!dll) {
        fprintf(stderr, "  SKIP %-24s (error %lu)\n", dllname, GetLastError());
        return 0;
    }

    IMAGE_DOS_HEADER *dos = (IMAGE_DOS_HEADER *)dll;
    IMAGE_NT_HEADERS *nt  = (IMAGE_NT_HEADERS *)((BYTE *)dll + dos->e_lfanew);
    DWORD rva = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT].VirtualAddress;
    if (!rva) { FreeLibrary(dll); return 0; }

    IMAGE_EXPORT_DIRECTORY *exp = (IMAGE_EXPORT_DIRECTORY *)((BYTE *)dll + rva);
    DWORD *names = (DWORD *)((BYTE *)dll + exp->AddressOfNames);
    int added = 0;

    for (DWORD i = 0; i < exp->NumberOfNames && g_count < MAX_ENTRIES; i++) {
        const char *fname = (const char *)dll + names[i];
        if (fname[0] == '_' || fname[0] == '?' || fname[0] == '#') continue;
        if (strchr(fname, '@')) continue;

        strncpy(g_entries[g_count].name, fname, 255);
        strncpy(g_entries[g_count].dll, dllname, 63);
        g_entries[g_count].hash = api_hash(fname);
        g_entries[g_count].has_proto = 0;
        name_ht_add(g_count);
        g_count++;
        added++;
    }

    FreeLibrary(dll);
    return added;
}

// an export usable as API(Name): a C identifier (no '$', '@', '?' -- those can't be t_Name / H_Name)
static int is_c_name(const char *s)
{
    if (!((*s >= 'A' && *s <= 'Z') || (*s >= 'a' && *s <= 'z') || *s == '_')) return 0;
    for (const char *p = s; *p; p++)
        if (!((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9') || *p == '_'))
            return 0;
    return 1;
}

// the file offset of an RVA, by the section table
static DWORD disk_rva_to_off(const IMAGE_SECTION_HEADER *sec, int nsec, DWORD rva)
{
    for (int i = 0; i < nsec; i++) {
        DWORD va = sec[i].VirtualAddress, sz = sec[i].SizeOfRawData;
        if (sz < sec[i].Misc.VirtualSize) sz = sec[i].Misc.VirtualSize;
        if (rva >= va && rva < va + sz)
            return rva - va + sec[i].PointerToRawData;
    }
    return 0;
}

// Export names read straight from the DLL file in System32 -- no LoadLibrary, so a DLL whose
// init code would hang or pop a window never runs. This is what -all uses for every DLL.
static int enum_exports_disk(const char *dllname)
{
    char sys[MAX_PATH], path[MAX_PATH];
    GetSystemDirectoryA(sys, MAX_PATH);
    _snprintf(path, MAX_PATH, "%s\\%s", sys, dllname);
    long sz;
    unsigned char *d = (unsigned char *)read_file(path, &sz);
    if (!d) return 0;
    int added = 0;
    if (sz < 0x40 || d[0] != 'M' || d[1] != 'Z') { free(d); return 0; }
    DWORD peoff = *(DWORD *)(d + 0x3C);
    if (peoff + 0x108 > (DWORD)sz || *(DWORD *)(d + peoff) != 0x00004550) { free(d); return 0; }
    IMAGE_FILE_HEADER *fh = (IMAGE_FILE_HEADER *)(d + peoff + 4);
    int is64 = *(WORD *)(d + peoff + 24) == 0x20B;
    DWORD opt = peoff + 24;
    DWORD dir = opt + (is64 ? 112 : 96);        // DataDirectory[0] = export
    DWORD exp_rva = *(DWORD *)(d + dir);
    if (!exp_rva) { free(d); return 0; }
    IMAGE_SECTION_HEADER *sec = (IMAGE_SECTION_HEADER *)(d + opt + fh->SizeOfOptionalHeader);
    int nsec = fh->NumberOfSections;
    DWORD eo = disk_rva_to_off(sec, nsec, exp_rva);
    if (!eo || eo + sizeof(IMAGE_EXPORT_DIRECTORY) > (DWORD)sz) { free(d); return 0; }
    IMAGE_EXPORT_DIRECTORY *ed = (IMAGE_EXPORT_DIRECTORY *)(d + eo);
    DWORD no = disk_rva_to_off(sec, nsec, ed->AddressOfNames);
    for (DWORD i = 0; no && i < ed->NumberOfNames && g_count < MAX_ENTRIES; i++) {
        if (no + i * 4 + 4 > (DWORD)sz) break;
        DWORD so = disk_rva_to_off(sec, nsec, *(DWORD *)(d + no + i * 4));
        if (!so || so >= (DWORD)sz) continue;
        const char *fname = (const char *)d + so;
        if (!is_c_name(fname)) continue;            // t_Name / H_Name must be a C identifier
        if (name_ht_find(fname) >= 0) continue;     // already from an earlier DLL
        strncpy(g_entries[g_count].name, fname, 255);
        strncpy(g_entries[g_count].dll, dllname, 63);
        g_entries[g_count].hash = api_hash(fname);
        g_entries[g_count].has_proto = 0;
        name_ht_add(g_count);
        g_count++;
        added++;
    }
    free(d);
    return added;
}

// ---- string helpers ----

static char *trim(char *s)
{
    while (*s == ' ' || *s == '\t') s++;
    char *e = s + strlen(s);
    while (e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r' || e[-1] == '\n')) e--;
    *e = 0;
    return s;
}

// is this a calling convention keyword?
static int is_callconv(const char *tok)
{
    return (
        strcmp(tok, "WINAPI")     == 0 ||
        strcmp(tok, "WINAPIV")    == 0 ||       // __cdecl: the varargs ones (wsprintfW...)
        strcmp(tok, "WSAAPI")     == 0 ||
        strcmp(tok, "NTAPI")      == 0 ||
        strcmp(tok, "APIENTRY")   == 0 ||
        strcmp(tok, "CALLBACK")   == 0 ||
        strcmp(tok, "__stdcall")  == 0 ||
        strcmp(tok, "__cdecl")    == 0 ||
        strcmp(tok, "WINAPI_INLINE") == 0 ||
        strcmp(tok, "PASCAL")     == 0
    );
}

// is this a declspec or linkage macro to skip?
static int is_skip_line(const char *tok)
{
    return (
        strncmp(tok, "WINBASEAPI",          10) == 0 ||
        strncmp(tok, "WINUSERAPI",          10) == 0 ||
        strncmp(tok, "WINGDIAPI",            9) == 0 ||
        strncmp(tok, "WINADVAPI",            9) == 0 ||
        strncmp(tok, "WINSOCK_API_LINKAGE", 19) == 0 ||
        strncmp(tok, "INTERNETAPI",         11) == 0 ||
        strncmp(tok, "SHSTDAPI",             8) == 0 ||
        strncmp(tok, "LWSTDAPI",             8) == 0 ||
        strncmp(tok, "NTSYSAPI",             8) == 0 ||
        strncmp(tok, "NTSYSCALLAPI",        12) == 0 ||
        strcmp(tok, "EXTERN_C")                 == 0 ||
        strcmp(tok, "extern")                   == 0 ||
        strncmp(tok, "WINOLEAPI",            9) == 0 ||
        strncmp(tok, "WINOLEAUTAPI",        12) == 0 ||
        strncmp(tok, "WINCOMMCTRLAPI",      14) == 0 ||
        strncmp(tok, "WINPATHCCHAPI",       13) == 0 ||
        strncmp(tok, "WINBASEAPI",          10) == 0 ||
        strncmp(tok, "DECLSPEC_",            9) == 0 ||
        strncmp(tok, "__declspec",          10) == 0 ||
        strncmp(tok, "__kernel_entry",      14) == 0 ||
        strncmp(tok, "_IRQL_",               6) == 0 ||
        strncmp(tok, "_Must_inspect",       13) == 0 ||
        strncmp(tok, "_Success_",            9) == 0 ||
        strncmp(tok, "_Ret_",                5) == 0 ||
        strncmp(tok, "_Post_",               6) == 0 ||
        strncmp(tok, "_Pre_",                5) == 0 ||
        strncmp(tok, "_Check_",              7) == 0 ||
        strncmp(tok, "FORCEINLINE",         11) == 0 ||
        strncmp(tok, "#",                    1) == 0 ||
        tok[0] == 0
    );
}

// is this a SAL annotation or IN/OUT to strip from param?
static int is_annotation(const char *w)
{
    if (w[0] == '_' && (
        strncmp(w, "_In_",      4) == 0 ||
        strncmp(w, "_Out",      4) == 0 ||
        strncmp(w, "_Inout_",   7) == 0 ||
        strncmp(w, "_Ret_",     5) == 0 ||
        strncmp(w, "_Post_",    6) == 0 ||
        strncmp(w, "_Pre_",     5) == 0 ||
        strncmp(w, "_When_",    6) == 0 ||
        strncmp(w, "_Fre",      4) == 0 ||
        strncmp(w, "_Deref",    6) == 0 ||
        strncmp(w, "_COM_",     5) == 0 ||
        strncmp(w, "_Field_",   7) == 0 ||
        strncmp(w, "_Null_",    6) == 0 ||
        strncmp(w, "_Notnull_", 9) == 0 ||
        strncmp(w, "_Success_", 9) == 0 ||
        strncmp(w, "_Must_",    6) == 0 ||
        strncmp(w, "_Reserved_",10) == 0 ||
        strncmp(w, "__drv_",    6) == 0
    )) return 1;
    if (strcmp(w, "IN")       == 0) return 1;
    if (strcmp(w, "OUT")      == 0) return 1;
    if (strcmp(w, "OPTIONAL") == 0) return 1;
    if (strcmp(w, "CONST")    == 0) return 1;
    return 0;
}

// is this token an annotation/SAL macro to skip from param?
// handles _When_(...), _Pre_notnull_, _Post_invalid_, etc. with nested parens
static int is_sal_token(const char *w)
{
    if (is_annotation(w)) return 1;
    if (w[0] == '_' && w[1] == '_') return 1; // __out_data_source, __drv_*, etc.
    if (strncmp(w, "_When_(", 7) == 0) return 1;
    if (strncmp(w, "_Post_", 6) == 0) return 1;
    if (strncmp(w, "_Pre_", 5) == 0) return 1;
    return 0;
}

// strip annotation expressions including _When_(expr, ...) from param string
// modifies buf in place
static void strip_annotations(char *buf)
{
    char out[512];
    int oi = 0;
    char *p = buf;
    while (*p && oi < 510) {
        // skip whitespace-separated tokens that are annotations
        if ((*p == '_' || *p == 'I' || *p == 'O' || *p == 'C' || *p == 'F') &&
            (p == buf || p[-1] == ' ' || p[-1] == '\t')) {
            // check if word starting here is an annotation
            char word[128];
            int wi = 0;
            char *s = p;
            // grab word (may include parens for _When_(...))
            int depth = 0;
            while (*s && wi < 127) {
                if (*s == '(') depth++;
                if (*s == ')') { if (depth > 0) { depth--; word[wi++] = *s++; if (depth == 0) break; continue; } else break; }
                if (depth == 0 && (*s == ' ' || *s == '\t' || *s == ',')) break;
                word[wi++] = *s++;
            }
            word[wi] = 0;
            if (is_sal_token(word)) {
                p = s;
                while (*p == ' ' || *p == '\t') p++;
                continue;
            }
        }
        out[oi++] = *p++;
    }
    out[oi] = 0;
    strcpy(buf, out);
}

// strip a single param to just the type (no name, no SAL)
// NOTE: does NOT use strtok
static void extract_type(const char *raw, char *out, int cap)
{
    char buf[512];
    strncpy(buf, raw, 511); buf[511] = 0;
    char *p = trim(buf);

    if (strcmp(p, "void") == 0 || strcmp(p, "VOID") == 0) { strncpy(out, "void", cap); return; }
    if (strcmp(p, "...") == 0) { strncpy(out, "...", cap); return; }

    // strip all SAL annotations
    strip_annotations(buf);
    p = trim(buf);
    if (!p[0]) { out[0] = 0; return; }

    // manual tokenize by space
    char tokens[32][128];
    int ntok = 0;
    char *s = p;
    while (*s && ntok < 32) {
        while (*s == ' ' || *s == '\t') s++;
        if (!*s) break;
        char *start = s;
        while (*s && *s != ' ' && *s != '\t') s++;
        int len = (int)(s - start);
        if (len > 127) len = 127;
        memcpy(tokens[ntok], start, len);
        tokens[ntok][len] = 0;
        ntok++;
    }

    if (ntok == 0) { out[0] = 0; return; }

    // last token is likely the param name: drop it if ntok >= 2
    int use = ntok;
    if (ntok >= 2) {
        char *last = tokens[ntok - 1];
        int has_lower = 0;
        char *lp = last;
        if (*lp == '*') lp++; // *phProv -> check phProv
        for (char *c = lp; *c; c++) if (*c >= 'a' && *c <= 'z') has_lower = 1;
        if (has_lower) use = ntok - 1;
    }

    out[0] = 0;
    for (int i = 0; i < use; i++) {
        if (i > 0) strncat(out, " ", cap - strlen(out) - 1);
        strncat(out, tokens[i], cap - strlen(out) - 1);
    }
}

// ---- read file ----

static char *read_file(const char *path, long *out_size)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = (char *)malloc(sz + 2);
    if (!buf) { fclose(f); return NULL; }
    fread(buf, 1, sz, f);
    buf[sz] = 0;
    fclose(f);
    if (out_size) *out_size = sz;
    return buf;
}

// ---- scan one header file ----
// Strategy: find lines matching "FuncName(" or "FuncName (" where FuncName is an export.
// Validate: the line directly above (trimmed, skipping blanks/SAL) must be a calling convention.
// Then the line above that (skipping blanks/declspec/SAL) is the return type.
// Then collect params from FuncName( until ");".

static void scan_header(const char *path)
{
    long sz;
    char *buf = read_file(path, &sz);
    if (!buf) return;
    // the header's own name, to remember which one declares each function
    const char *hslash = strrchr(path, '\\');
    const char *hbase = hslash ? hslash + 1 : path;

    // split into lines
    int max_lines = 200000;
    char **lines = (char **)malloc(max_lines * sizeof(char *));
    if (!lines) { free(buf); return; }

    int nlines = 0;
    char *p = buf;
    while (*p && nlines < max_lines) {
        lines[nlines++] = p;
        char *nl = strchr(p, '\n');
        if (!nl) break;
        *nl = 0;
        p = nl + 1;
    }

    // honor #if/#ifdef/#else/#endif: only functions in an active region are real declarations
    // (so one behind "#if defined(WINBASE_DECLARE_RESTORE_LAST_ERROR)" is skipped)
    int active[64], taken[64], depth = 0;
    for (int i = 0; i < nlines; i++) {
        char *dl = lines[i];
        while (*dl == ' ' || *dl == '\t') dl++;
        if (*dl == '#') {
            char *d = dl + 1;
            while (*d == ' ' || *d == '\t') d++;
            int on = 1;
            for (int k = 0; k < depth; k++) if (!active[k]) { on = 0; break; }
            if (strncmp(d, "ifdef", 5) == 0 && depth < 63) {
                char *n = d + 5; while (*n == ' ' || *n == '\t') n++;
                char nm[128]; int j = 0; while (j < 127 && (isalnum((unsigned char)*n) || *n == '_')) nm[j++] = *n++;
                nm[j] = 0; active[depth] = on && macro_defined(nm); taken[depth] = active[depth]; depth++;
            } else if (strncmp(d, "ifndef", 6) == 0 && depth < 63) {
                char *n = d + 6; while (*n == ' ' || *n == '\t') n++;
                char nm[128]; int j = 0; while (j < 127 && (isalnum((unsigned char)*n) || *n == '_')) nm[j++] = *n++;
                nm[j] = 0; active[depth] = on && !macro_defined(nm); taken[depth] = active[depth]; depth++;
            } else if (strncmp(d, "if", 2) == 0 && depth < 63) {
                active[depth] = on && pp_eval(d + 2); taken[depth] = active[depth]; depth++;
            } else if (strncmp(d, "elif", 4) == 0 && depth > 0) {
                int par = 1; for (int k = 0; k < depth - 1; k++) if (!active[k]) par = 0;
                active[depth - 1] = par && !taken[depth - 1] && pp_eval(d + 4);
                if (active[depth - 1]) taken[depth - 1] = 1;
            } else if (strncmp(d, "else", 4) == 0 && depth > 0) {
                int par = 1; for (int k = 0; k < depth - 1; k++) if (!active[k]) par = 0;
                active[depth - 1] = par && !taken[depth - 1];
            } else if (strncmp(d, "endif", 5) == 0 && depth > 0) {
                depth--;
            }
            continue;
        }
        { int on = 1; for (int k = 0; k < depth; k++) if (!active[k]) { on = 0; break; } if (!on) continue; }

        // quick check: does this line contain '(' ?
        if (!strchr(lines[i], '(')) continue;

        char *lt = trim(lines[i]);

        // the name right before the first '(' (after an optional space): "Name(", "WINAPI Name (",
        // "WINUSERAPI int WINAPI MessageBoxA(" all give the identifier just before the paren
        char *paren = strchr(lt, '(');
        if (!paren) continue;
        char *ne = paren;
        while (ne > lt && (ne[-1] == ' ' || ne[-1] == '\t')) ne--;
        char *ns = ne;
        while (ns > lt && (((unsigned char)ns[-1] >= 'A' && (unsigned char)ns[-1] <= 'Z') ||
               ((unsigned char)ns[-1] >= 'a' && (unsigned char)ns[-1] <= 'z') ||
               ((unsigned char)ns[-1] >= '0' && (unsigned char)ns[-1] <= '9') || ns[-1] == '_')) ns--;
        int fl = (int)(ne - ns);
        if (fl < 1 || fl > 255) continue;
        char fname[256];
        memcpy(fname, ns, fl); fname[fl] = 0;
        if (!((fname[0] >= 'A' && fname[0] <= 'Z') || (fname[0] >= 'a' && fname[0] <= 'z') || fname[0] == '_'))
            continue;
        char *c = paren;        // points at '('

        // is this name in our export list?
        int idx = name_ht_find(fname);
        if (idx < 0) continue;
        if (g_entries[idx].has_proto) continue;

        // VALIDATE: look backward for calling convention
        char callconv[64] = "";
        char rettype[64] = "";
        int valid = 0;

        // MinGW style: the whole head on one line -- "WINUSERAPI int WINAPI MessageBoxA(...". The
        // words before the name: a linkage macro (WINUSERAPI...) to skip, then the return type,
        // then the calling convention right before the name.
        {
            char head[512];
            int hn = (int)(c - lt);                 // from the line start to '('
            if (hn > 511) hn = 511;
            memcpy(head, lt, hn); head[hn] = 0;
            char *words[64]; int nw = 0;
            for (char *w = strtok(head, " \t"); w && nw < 64; w = strtok(0, " \t"))
                words[nw++] = w;
            // a C++ method (virtual RET WINAPI Name(...) = 0) is not a free function: &Name would
            // not compile. Skip anything with "virtual".
            int is_method = 0;
            for (int w = 0; w < nw; w++) if (!strcmp(words[w], "virtual")) is_method = 1;
            // words[nw-1] is the name; words[nw-2] should be the calling convention
            if (!is_method && nw >= 2 && is_callconv(words[nw - 2]) && !strcmp(words[nw - 1], fname)) {
                strncpy(callconv, words[nw - 2], 63);
                rettype[0] = 0;
                for (int w = 0; w < nw - 2; w++) {
                    if (is_skip_line(words[w]) || is_annotation(words[w]))
                        continue;
                    // a linkage macro: ALLCAPS ending in "API" (WINOLEAPI, SHSTDAPI, NTSYSAPI...) --
                    // never a real return type, which is HRESULT, BOOL, DWORD, a struct name...
                    int L = (int)strlen(words[w]), up = 1;
                    for (int q = 0; q < L; q++)
                        if (!((words[w][q] >= 'A' && words[w][q] <= 'Z') || words[w][q] == '_' ||
                              (words[w][q] >= '0' && words[w][q] <= '9'))) { up = 0; break; }
                    if (up && L > 3 && strcmp(words[w] + L - 3, "API") == 0)
                        continue;
                    if (rettype[0]) strncat(rettype, " ", 63 - strlen(rettype));
                    strncat(rettype, words[w], 63 - strlen(rettype));
                }
                if (rettype[0]) valid = 1;
            }
        }

        for (int b = i - 1; !valid && b >= 0 && b >= i - 8; b--) {
            char *bt = trim(lines[b]);
            if (!bt[0]) continue;
            if (is_skip_line(bt) && !is_callconv(bt)) continue;
            if (is_callconv(bt)) {
                strncpy(callconv, bt, 63);
                // now find return type above
                for (int r = b - 1; r >= 0 && r >= b - 6; r--) {
                    char *rt = trim(lines[r]);
                    if (!rt[0]) continue;
                    if (is_skip_line(rt)) continue;
                    // this should be the return type — skip if comment or junk
                    if (rt[0] == '/' || rt[0] == '*' || strchr(rt, '=') || strchr(rt, '('))
                        break;
                    strncpy(rettype, rt, 63);
                    valid = 1;
                    break;
                }
                break;
            }
            break; // non-callconv, non-skip = not a declaration
        }

        if (!valid || !rettype[0]) continue;

        // collect params from '(' until matching ')' — track paren depth
        char params_raw[4096] = "";
        int plen = 0;
        int found_end = 0;
        int pdepth = 0;
        char *after_end = 0;
        for (int pl = i; pl < nlines && pl < i + 40; pl++) {
            char *ln = lines[pl];
            char *start = (pl == i) ? (c + 1) : ln;
            for (char *s = start; *s; s++) {
                if (*s == '(') pdepth++;
                else if (*s == ')') {
                    if (pdepth == 0) { found_end = 1; after_end = s + 1; break; }
                    pdepth--;
                }
                if (*s == '\r' || *s == '\n') continue;
                if (plen < (int)sizeof(params_raw) - 1)
                    params_raw[plen++] = *s;
            }
            if (found_end) break;
        }
        params_raw[plen] = 0;

        if (!found_end) continue;
        // a real declaration ends in ';' right after the ')': not "= 0" (a C++ pure method), not
        // "{" (an inline body), not "const"/"throw" (C++). &Name is a function only for a plain decl.
        while (after_end && (*after_end == ' ' || *after_end == '\t')) after_end++;
        if (!after_end || *after_end != ';') continue;

        // split params by ',' and extract types (manual split, no strtok)
        char clean[1024] = "";
        char ptmp[2048]; strncpy(ptmp, params_raw, 2047); ptmp[2047] = 0;

        char *test = trim(ptmp);
        if (!test[0] || _stricmp(test, "void") == 0 || _stricmp(test, "VOID") == 0) {
            strcpy(clean, "void");
        } else {
            // split by commas NOT inside parentheses
            char *cur = params_raw;
            int first = 1;
            while (*cur) {
                while (*cur == ' ' || *cur == '\t') cur++;
                if (!*cur) break;
                // find next comma at depth 0
                char *end = cur;
                int depth = 0;
                while (*end) {
                    if (*end == '(') depth++;
                    else if (*end == ')') depth--;
                    else if (*end == ',' && depth == 0) break;
                    end++;
                }
                char chunk[512];
                int clen = (int)(end - cur);
                if (clen > 511) clen = 511;
                memcpy(chunk, cur, clen); chunk[clen] = 0;
                cur = *end ? end + 1 : end;

                char ptype[256];
                extract_type(chunk, ptype, sizeof(ptype));
                char *pt = trim(ptype);
                if (pt[0]) {
                    if (!first) strncat(clean, ", ", sizeof(clean) - strlen(clean) - 1);
                    strncat(clean, pt, sizeof(clean) - strlen(clean) - 1);
                    first = 0;
                }
            }
        }

        if (!clean[0]) continue;

        strncpy(g_entries[idx].ret_type, rettype, 63);
        strncpy(g_entries[idx].params, clean, 1023);
        strncpy(g_entries[idx].header, hbase, 63);
        g_entries[idx].has_proto = 1;
    }

    free(lines);
    free(buf);
}

// ---- recursively scan .h files ----

static int g_headers_scanned;

static void scan_dir(const char *dir)
{
    char pattern[MAX_PATH];
    WIN32_FIND_DATAA fd;
    HANDLE hf;

    _snprintf(pattern, MAX_PATH, "%s\\*.h", dir);
    hf = FindFirstFileA(pattern, &fd);
    if (hf != INVALID_HANDLE_VALUE) {
        do {
            char path[MAX_PATH];
            _snprintf(path, MAX_PATH, "%s\\%s", dir, fd.cFileName);
            scan_header(path);
            g_headers_scanned++;
        } while (FindNextFileA(hf, &fd));
        FindClose(hf);
    }

    _snprintf(pattern, MAX_PATH, "%s\\*", dir);
    hf = FindFirstFileA(pattern, &fd);
    if (hf != INVALID_HANDLE_VALUE) {
        do {
            if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && fd.cFileName[0] != '.') {
                char subdir[MAX_PATH];
                _snprintf(subdir, MAX_PATH, "%s\\%s", dir, fd.cFileName);
                scan_dir(subdir);
            }
        } while (FindNextFileA(hf, &fd));
        FindClose(hf);
    }
}

// ---- find SDK path ----

static int find_sdk(char *out, int cap)
{
    const char *base = "C:\\Program Files (x86)\\Windows Kits\\10\\Include";
    WIN32_FIND_DATAA fd;
    char pattern[MAX_PATH], best[64] = "";
    int best_count = 0;

    _snprintf(pattern, MAX_PATH, "%s\\10.*", base);
    HANDLE hf = FindFirstFileA(pattern, &fd);
    if (hf == INVALID_HANDLE_VALUE) return 0;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            // pick the version with the most .h files in um/
            char check[MAX_PATH];
            _snprintf(check, MAX_PATH, "%s\\%s\\um\\*.h", base, fd.cFileName);
            WIN32_FIND_DATAA hd;
            HANDLE hh = FindFirstFileA(check, &hd);
            int cnt = 0;
            if (hh != INVALID_HANDLE_VALUE) {
                do { cnt++; } while (FindNextFileA(hh, &hd));
                FindClose(hh);
            }
            if (cnt > best_count) {
                best_count = cnt;
                strncpy(best, fd.cFileName, 63);
            }
        }
    } while (FindNextFileA(hf, &fd));
    FindClose(hf);

    if (!best[0]) return 0;
    _snprintf(out, cap, "%s\\%s\\um", base, best);
    return 1;
}

// The headers api_defs.h pulls in: together they declare almost all of Win32 (and define the
// types its functions take). winsock2.h and ws2tcpip.h go before windows.h (the socket headers
// insist). Only those that exist in MinGW are used; include guards make duplicates harmless.
static const char *g_api_headers[] = {
    "winsock2.h", "ws2tcpip.h", "mswsock.h", "ws2bth.h", "mstcpip.h",
    "windows.h", "intrin.h", "winternl.h",
    "winsvc.h", "wincon.h", "winreg.h", "winver.h", "tlhelp32.h", "psapi.h",
    "wincrypt.h", "bcrypt.h", "ncrypt.h", "wincred.h", "dpapi.h",
    "sddl.h", "aclapi.h", "accctrl.h", "securitybaseapi.h", "ntsecapi.h", "secext.h",
    "lmaccess.h", "lmshare.h", "lmwksta.h", "lmserver.h", "lmapibuf.h", "lmerr.h", "dsgetdc.h",
    "iphlpapi.h", "icmpapi.h", "netioapi.h", "iptypes.h", "ipexport.h",
    "wininet.h", "winhttp.h", "urlmon.h", "dnsapi.h", "wlanapi.h",
    "shlobj.h", "shlwapi.h", "shellapi.h", "shlobj_core.h",
    "commctrl.h", "commdlg.h", "winuser.h", "wingdi.h", "dwmapi.h", "uxtheme.h",
    "wtsapi32.h", "userenv.h", "dbghelp.h", "imagehlp.h",
    "setupapi.h", "cfgmgr32.h", "powrprof.h", "timezoneapi.h", "sysinfoapi.h",
    "objbase.h", "ole2.h", "oleauto.h", "shellscalingapi.h", "versionhelpers.h",
    0
};

static int cmp_u32(const void *a, const void *b)
{
    unsigned int x = *(const unsigned int *)a, y = *(const unsigned int *)b;
    return x < y ? -1 : x > y ? 1 : 0;
}

static int cmp_entry(const void *a, const void *b)
{
    const ApiEntry *ea = (const ApiEntry *)a, *eb = (const ApiEntry *)b;
    int d = _stricmp(ea->dll, eb->dll);
    return d ? d : strcmp(ea->name, eb->name);
}

// ---- main ----

int main(int argc, char **argv)
{
    static const char *defaults[] = {
        "ntdll.dll",     "kernel32.dll",   "kernelbase.dll",
        "user32.dll",    "gdi32.dll",      "advapi32.dll",
        "ws2_32.dll",    "wininet.dll",    "winhttp.dll",
        "shell32.dll",   "ole32.dll",      "oleaut32.dll",
        "crypt32.dll",   "bcrypt.dll",     "ncrypt.dll",
        "secur32.dll",   "shlwapi.dll",    "iphlpapi.dll",
        "psapi.dll",     "dbghelp.dll",    "version.dll",
        "comctl32.dll",  "comdlg32.dll",   "wtsapi32.dll",
        "netapi32.dll",  "mpr.dll",        "dnsapi.dll",
        "userenv.dll",
        NULL
    };

    char sdk_path[MAX_PATH] = "";
    char wcc_path[MAX_PATH] = "";
    const char *out_path = NULL;
    int i;
    int use_all = 0;

    int dll_count = 0;
    const char *dlls[256];

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-sdk") == 0 && i + 1 < argc) {
            strncpy(sdk_path, argv[++i], MAX_PATH - 1);
        } else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
            out_path = argv[++i];
        } else if (strcmp(argv[i], "-wcc") == 0 && i + 1 < argc) {
            strncpy(wcc_path, argv[++i], MAX_PATH - 1);
        } else if (strcmp(argv[i], "-all") == 0) {
            use_all = 1;
        } else {
            dlls[dll_count++] = argv[i];
        }
    }

    // the headers of all of Windows are MinGW-w64, bundled with WinCC: <wcc_path>\..\mingw\include
    char mingw_inc[MAX_PATH] = "", mingw_lib[MAX_PATH] = "";
    if (wcc_path[0]) {
        char wcc_root[MAX_PATH];
        strncpy(wcc_root, wcc_path, MAX_PATH - 1); wcc_root[MAX_PATH - 1] = 0;
        char *s = strrchr(wcc_root, '\\');
        if (s) *s = 0;      // drop "\include"
        _snprintf(mingw_inc, MAX_PATH, "%s\\mingw\\include", wcc_root);
        _snprintf(mingw_lib, MAX_PATH, "%s\\mingw\\lib", wcc_root);
        if (GetFileAttributesA(mingw_inc) == INVALID_FILE_ATTRIBUTES) mingw_inc[0] = 0;
    }

    if (!mingw_inc[0] && !sdk_path[0]) {
        if (!find_sdk(sdk_path, MAX_PATH)) {
            fprintf(stderr, "ERROR: no MinGW headers (WinCC\\mingw) and no Windows SDK. Use -sdk <path>.\n");
            return 1;
        }
    }
    if (mingw_inc[0]) fprintf(stderr, "Headers: %s\n", mingw_inc);
    else fprintf(stderr, "SDK: %s\n", sdk_path);

    name_ht_init();

    // the headers windows.h itself pulls in: the functions declared there get their exact type
    // (__typeof__(&Name), so __cdecl and varargs like wsprintfW are right); everything else gets
    // the general callable type. Only these are reachable with just #include <windows.h>.
    if (mingw_inc[0]) {
        scan_closure(mingw_inc, "windows.h");
        scan_closure(mingw_inc, "intrin.h");
        fprintf(stderr, "windows.h declares from %d headers\n", g_closure_n);
    }

    if (wcc_path[0] && !mingw_inc[0]) {
        g_wcc_mode = 1;
        memset(g_type_ht, 0, sizeof(g_type_ht));
        scan_wcc_dir(wcc_path);
        type_add("WINAPI"); type_add("CALLBACK"); type_add("APIENTRY");
        type_add("VOID"); type_add("PVOID"); type_add("LPVOID");
        type_add("BOOL"); type_add("DWORD"); type_add("WORD"); type_add("BYTE");
        type_add("UINT"); type_add("INT"); type_add("LONG"); type_add("ULONG");
        type_add("SHORT"); type_add("USHORT"); type_add("CHAR"); type_add("UCHAR"); type_add("WCHAR");
        type_add("HANDLE"); type_add("HMODULE"); type_add("HINSTANCE");
        type_add("HWND"); type_add("HDC"); type_add("HBRUSH"); type_add("HFONT"); type_add("HPEN");
        type_add("HBITMAP"); type_add("HRGN"); type_add("HICON"); type_add("HCURSOR"); type_add("HMENU");
        type_add("HGDIOBJ"); type_add("HKEY"); type_add("HPALETTE");
        type_add("LPSTR"); type_add("LPCSTR"); type_add("LPWSTR"); type_add("LPCWSTR");
        type_add("LPTSTR"); type_add("LPCTSTR");
        type_add("LPARAM"); type_add("WPARAM"); type_add("LRESULT");
        type_add("SIZE_T"); type_add("SSIZE_T"); type_add("DWORD_PTR"); type_add("UINT_PTR");
        type_add("INT_PTR"); type_add("ULONG_PTR"); type_add("LONG_PTR");
        type_add("ATOM"); type_add("COLORREF"); type_add("HRESULT"); type_add("NTSTATUS");
        type_add("LARGE_INTEGER"); type_add("ULARGE_INTEGER");
        type_add("FILETIME"); type_add("SYSTEMTIME");
        type_add("RECT"); type_add("POINT"); type_add("SIZE");
        type_add("SECURITY_ATTRIBUTES"); type_add("OVERLAPPED");
        type_add("CRITICAL_SECTION"); type_add("SRWLOCK");
        type_add("SC_HANDLE"); type_add("SERVICE_STATUS_HANDLE");
        type_add("FARPROC"); type_add("PROC"); type_add("HOOKPROC");
        type_add("HGLOBAL"); type_add("HLOCAL");
        type_add("LCID"); type_add("LANGID"); type_add("LCTYPE");
        type_add("SOCKET");
        type_add("ULONG64"); type_add("DWORD64"); type_add("LONGLONG"); type_add("ULONGLONG");
        int tc = 0;
        for (int t = 0; t < TYPE_HT_SIZE; t++) if (g_type_ht[t]) tc++;
        fprintf(stderr, "WinCC type filter: %d known types from %s\n", tc, wcc_path);
    }

    fprintf(stderr, "\nEnumerating exports:\n");
    if (use_all && mingw_inc[0]) {
        // every DLL in System32, its export names read from the file on disk (no LoadLibrary, so
        // nothing a DLL's init code could do can hang the run)
        char sys[MAX_PATH], search[MAX_PATH];
        GetSystemDirectoryA(sys, MAX_PATH);
        _snprintf(search, MAX_PATH, "%s\\*.dll", sys);
        WIN32_FIND_DATAA fd;
        HANDLE hf = FindFirstFileA(search, &fd);
        int cnt = 0;
        if (hf != INVALID_HANDLE_VALUE) {
            do {
                int n = enum_exports_disk(fd.cFileName);
                if (n) cnt++;
            } while (FindNextFileA(hf, &fd));
            FindClose(hf);
        }
        fprintf(stderr, "  (%d DLLs from %s)\n", cnt, sys);
    } else if (use_all) {
        // discover all DLLs from SDK .lib files
        // sdk_path = "...\Include\10.0.26100.0\um"
        // we need  = "...\Lib\10.0.26100.0\um\x64"
        char lib_path[MAX_PATH];
        {
            // find SDK root (before \Include\)
            const char *inc = strstr(sdk_path, "\\Include\\");
            const char *ver = inc ? strstr(inc + 9, "10.0.") : NULL;
            if (inc && ver) {
                // extract version string "10.0.XXXXX.0"
                char version[64];
                int vi = 0;
                while (ver[vi] && ver[vi] != '\\' && vi < 63) { version[vi] = ver[vi]; vi++; }
                version[vi] = 0;
                int root_len = (int)(inc - sdk_path);
                char root[MAX_PATH];
                memcpy(root, sdk_path, root_len); root[root_len] = 0;
                #ifdef _WIN64
                _snprintf(lib_path, MAX_PATH, "%s\\Lib\\%s\\um\\x64", root, version);
                #else
                _snprintf(lib_path, MAX_PATH, "%s\\Lib\\%s\\um\\x86", root, version);
                #endif
            } else {
                lib_path[0] = 0;
            }
        }
        fprintf(stderr, "Lib path: %s\n", lib_path);
        char search[MAX_PATH];
        _snprintf(search, MAX_PATH, "%s\\*.lib", lib_path);
        WIN32_FIND_DATAA fd;
        HANDLE hf = FindFirstFileA(search, &fd);
        if (hf != INVALID_HANDLE_VALUE) {
            int sdk_dll_count = 0;
            do {
                char dllname[256];
                strncpy(dllname, fd.cFileName, 250);
                // replace .lib with .dll
                char *dot = strrchr(dllname, '.');
                if (dot) strcpy(dot, ".dll");
                int n = enum_exports(dllname);
                if (n) {
                    fprintf(stderr, "  %-32s %5d exports\n", dllname, n);
                    sdk_dll_count++;
                }
            } while (FindNextFileA(hf, &fd));
            FindClose(hf);
            fprintf(stderr, "  (%d DLLs loaded from SDK)\n", sdk_dll_count);
        } else {
            fprintf(stderr, "  Cannot scan %s\n", lib_path);
        }
    } else if (dll_count == 0) {
        for (i = 0; defaults[i]; i++) {
            int n = enum_exports(defaults[i]);
            if (n) fprintf(stderr, "  %-24s %5d exports\n", defaults[i], n);
        }
    } else {
        for (i = 0; i < dll_count; i++) {
            int n = enum_exports(dlls[i]);
            if (n) fprintf(stderr, "  %-24s %5d exports\n", dlls[i], n);
        }
    }

    fprintf(stderr, "\nTotal exports: %d\n", g_count);
    if (!g_count) { fprintf(stderr, "Nothing found.\n"); return 1; }

    g_headers_scanned = 0;
    if (mingw_inc[0]) {
        // mark which exports windows.h declares (those get the exact type)
        for (int k = 0; k < g_closure_n; k++) { scan_header(g_closure[k]); g_headers_scanned++; }
    } else {
        fprintf(stderr, "Scanning SDK headers...\n");
        scan_dir(sdk_path);
        // also scan shared/ and ucrt/
        char extra[MAX_PATH];
        char *um_pos = strstr(sdk_path, "\\um");
        if (um_pos) {
            strncpy(extra, sdk_path, MAX_PATH - 1);
            char *p = strstr(extra, "\\um");
            if (p) {
                strcpy(p, "\\shared");
                scan_dir(extra);
                strcpy(p, "\\ucrt");
                scan_dir(extra);
            }
        }
    }

    int found = 0, filtered = 0;
    for (i = 0; i < g_count; i++) {
        if (!g_entries[i].has_proto) continue;
        if (g_wcc_mode && !mingw_inc[0] && !typedef_types_ok(g_entries[i].ret_type, g_entries[i].params))
            { filtered++; continue; }
        found++;
    }
    fprintf(stderr, "Headers scanned: %d\n", g_headers_scanned);
    fprintf(stderr, "Prototypes found: %d / %d\n", found, g_count);
    if (g_wcc_mode && !mingw_inc[0]) fprintf(stderr, "Filtered out (unknown types): %d\n", filtered);
    fprintf(stderr, "\n");

    qsort(g_entries, g_count, sizeof(ApiEntry), cmp_entry);

    int maxlen = 0;
    for (i = 0; i < g_count; i++) {
        int len = (int)strlen(g_entries[i].name);
        if (len > maxlen) maxlen = len;
    }

    FILE *out = stdout;
    if (out_path) {
        out = fopen(out_path, "w");
        if (!out) { fprintf(stderr, "Cannot write %s\n", out_path); return 1; }
    }

    fprintf(out, "// api_defs.h — generated by apigen (%d functions, %d with prototypes)\n", g_count, found);
    fprintf(out, "// Hash: djb2    Calling convention: WINAPI (__stdcall)\n");
    fprintf(out, "#pragma once\n\n");
    if (mingw_inc[0]) {
        // Only windows.h and intrin.h. A function windows.h declares keeps its exact type
        // (t_Name = pointer to the real function); the rest get a general callable pointer. So no
        // subsystem header is included and nothing can clash, yet the common functions -- including
        // the __cdecl/varargs ones like wsprintfW -- are typed right. Call every one as API(Name)(args).
        fprintf(out, "#ifndef _WIN32_WINNT\n#define _WIN32_WINNT 0x0A00\n#endif\n");
        fprintf(out, "#ifndef WINVER\n#define WINVER 0x0A00\n#endif\n");
        fprintf(out, "#include <windows.h>\n");
        fprintf(out, "#include <intrin.h>\n\n");
    } else {
        fprintf(out, "#include <windows.h>\n");
        fprintf(out, "#include <intrin.h>\n\n");
    }

    // emit resolver
    fprintf(out, "// ---- hash ----\n");
    fprintf(out, "static inline unsigned int api_hash_rt(const char *s) {\n");
    fprintf(out, "    unsigned int h = 5381;\n");
    fprintf(out, "    while (*s) h = ((h << 5) + h) + (unsigned char)*s++;\n");
    fprintf(out, "    return h;\n");
    fprintf(out, "}\n\n");

    fprintf(out, "// ---- resolver (PEB -> Ldr -> export tables) ----\n");
    fprintf(out, "static inline void* api_resolve(unsigned int hash) {\n");
    fprintf(out, "#ifdef _WIN64\n");
    fprintf(out, "    char *peb = (char *)__readgsqword(0x60);\n");
    fprintf(out, "    char *ldr = *(char **)(peb + 0x18);\n");
    fprintf(out, "    char *head = ldr + 0x20;\n");
    fprintf(out, "#else\n");
    fprintf(out, "    char *peb = (char *)__readfsdword(0x30);\n");
    fprintf(out, "    char *ldr = *(char **)(peb + 0x0C);\n");
    fprintf(out, "    char *head = ldr + 0x14;\n");
    fprintf(out, "#endif\n");
    fprintf(out, "    char *node = *(char **)head;\n");
    fprintf(out, "    while (node != head) {\n");
    fprintf(out, "#ifdef _WIN64\n");
    fprintf(out, "        char *dll = *(char **)(node + 0x20);\n");
    fprintf(out, "#else\n");
    fprintf(out, "        char *dll = *(char **)(node + 0x10);\n");
    fprintf(out, "#endif\n");
    fprintf(out, "        if (dll) {\n");
    fprintf(out, "            IMAGE_DOS_HEADER *dos = (IMAGE_DOS_HEADER *)dll;\n");
    fprintf(out, "            if (dos->e_magic == 0x5A4D) {\n");
    fprintf(out, "                IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(dll + dos->e_lfanew);\n");
    fprintf(out, "                DWORD rva = nt->OptionalHeader.DataDirectory[0].VirtualAddress;\n");
    fprintf(out, "                if (rva) {\n");
    fprintf(out, "                    IMAGE_EXPORT_DIRECTORY *exp = (IMAGE_EXPORT_DIRECTORY *)(dll + rva);\n");
    fprintf(out, "                    DWORD *names = (DWORD *)(dll + exp->AddressOfNames);\n");
    fprintf(out, "                    WORD  *ords  = (WORD  *)(dll + exp->AddressOfNameOrdinals);\n");
    fprintf(out, "                    DWORD *funcs = (DWORD *)(dll + exp->AddressOfFunctions);\n");
    fprintf(out, "                    for (DWORD i = 0; i < exp->NumberOfNames; i++)\n");
    fprintf(out, "                        if (api_hash_rt(dll + names[i]) == hash)\n");
    fprintf(out, "                            return dll + funcs[ords[i]];\n");
    fprintf(out, "                }\n");
    fprintf(out, "            }\n");
    fprintf(out, "        }\n");
    fprintf(out, "        node = *(char **)node;\n");
    fprintf(out, "    }\n");
    fprintf(out, "    return 0;\n");
    fprintf(out, "}\n\n");

    // per-DLL: hashes + typedefs
    const char *cur_dll = "";
    for (i = 0; i < g_count; i++) {
        if (_stricmp(cur_dll, g_entries[i].dll) != 0) {
            cur_dll = g_entries[i].dll;
            fprintf(out, "\n// ============ %s ============\n\n", cur_dll);

            // hashes (all)
            for (int j = i; j < g_count && _stricmp(g_entries[j].dll, cur_dll) == 0; j++)
                fprintf(out, "#define H_%-*s 0x%08X\n", maxlen + 2, g_entries[j].name, g_entries[j].hash);

            fprintf(out, "\n");

            // a typedef for EVERY function, so API(Name)(args) works for all of them: the exact type
            // when windows.h declares it (__cdecl and varargs come out right), else a general pointer
            // you can call with any arguments and cast the result of -- `void *(WINAPI *)()`.
            for (int j = i; j < g_count && _stricmp(g_entries[j].dll, cur_dll) == 0; j++) {
                if (mingw_inc[0]) {
                    if (g_entries[j].has_proto)
                        fprintf(out, "typedef __typeof__(&%s) t_%s;\n", g_entries[j].name, g_entries[j].name);
                    else
                        fprintf(out, "typedef void *(WINAPI *t_%s)();\n", g_entries[j].name);
                } else if (g_entries[j].has_proto) {
                    fprintf(out, "typedef %-10s(WINAPI *t_%s)(%s);\n",
                        g_entries[j].ret_type, g_entries[j].name, g_entries[j].params);
                }
            }
            fprintf(out, "\n");
        }
    }

    fprintf(out, "\n// ---- call macro ----\n");
    fprintf(out, "// Usage: API(MessageBoxA)(0, \"text\", \"caption\", 0);\n");
    fprintf(out, "#define API(name) ((t_##name)api_resolve(H_##name))\n");

    if (out_path) {
        fclose(out);
        fprintf(stderr, "Written to %s\n", out_path);
    }

    // collision report: by sorting the hashes (O(n log n)), not every pair (tens of thousands
    // of functions make that far too slow)
    int collisions = 0;
    unsigned int *hv = (unsigned int *)malloc((size_t)g_count * sizeof(unsigned int));
    if (hv) {
        for (i = 0; i < g_count; i++) hv[i] = g_entries[i].hash;
        qsort(hv, g_count, sizeof(unsigned int), cmp_u32);
        for (i = 1; i < g_count; i++)
            if (hv[i] == hv[i - 1]) collisions++;
        free(hv);
    }

    fprintf(stderr, "\nDone. %d hashes, %d prototypes, %d collisions.\n", g_count, found, collisions);
    return 0;
}
