// Which DLL has a name, by the import libraries of MinGW-w64 (WinCC\mingw\lib\lib*.a): with
// --sdk a program may call any function of Windows -- d3d11, dxgi, bcrypt, winhttp... --
// and is not asked for -l. Each lib*.a is a GNU archive of small COFF objects made by dlltool:
//   the "iname" object -- its .idata$7 holds the DLL's name ("d3d11.dll");
//   the "head" object -- it names the iname object;
//   one object per function -- it defines __imp_Name, names the head, and its .idata$6 holds
//   the name the DLL exports.
// Objects of the short form (Microsoft's: 0, 0xFFFF, then "Name\0dll\0") are read as well.
// The C library's import libraries (msvcrt, ucrt...) are left out: the C library is WinCC's own.
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "cc.h"
#include "implib.h"

typedef struct { const char *name; const char *dll; } ImpEntry;
static ImpEntry *g_tab;
static size_t g_cap, g_count;
static int g_loaded;

static unsigned imp_hash(const char *s, int len)
{
    unsigned h = 2166136261u;
    for (int i = 0; i < len; i++)
        h = (h ^ (unsigned char)s[i]) * 16777619u;
    return h;
}

// api-ms-win-*.dll are the newer names of the same functions: kernel32.dll is taken before them
static int umbrella(const char *dll)
{
    return !_strnicmp(dll, "api-ms-", 7) || !_strnicmp(dll, "ext-ms-", 7);
}

static void imp_put(const char *name, const char *dll)
{
    if ((g_count + 1) * 2 > g_cap) {
        size_t cap = g_cap ? g_cap * 2 : 65536;
        ImpEntry *t = calloc(cap, sizeof(ImpEntry));
        for (size_t i = 0; i < g_cap; i++)
            if (g_tab[i].name) {
                size_t k = imp_hash(g_tab[i].name, (int)strlen(g_tab[i].name)) & (cap - 1);
                while (t[k].name) k = (k + 1) & (cap - 1);
                t[k] = g_tab[i];
            }
        free(g_tab);
        g_tab = t;
        g_cap = cap;
    }
    size_t k = imp_hash(name, (int)strlen(name)) & (g_cap - 1);
    while (g_tab[k].name) {
        if (!strcmp(g_tab[k].name, name)) {
            if (umbrella(g_tab[k].dll) && !umbrella(dll))
                g_tab[k].dll = dll;
            return;
        }
        k = (k + 1) & (g_cap - 1);
    }
    g_tab[k].name = name;
    g_tab[k].dll = dll;
    g_count++;
}

static char *dup_n(const char *s, size_t n)
{
    char *c = malloc(n + 1);
    memcpy(c, s, n);
    c[n] = 0;
    return c;
}

static unsigned rd16(const unsigned char *p) { return p[0] | p[1] << 8; }
static unsigned rd32(const unsigned char *p) { return p[0] | p[1] << 8 | p[2] << 16 | (unsigned)p[3] << 24; }

// what one archive tells: function -> head, head -> iname, iname -> DLL
typedef struct { char *a, *b; } Pair;
typedef struct { Pair *v; int n, cap; } Pairs;

static void pairs_add(Pairs *p, char *a, char *b)
{
    if (p->n == p->cap) {
        p->cap = p->cap ? p->cap * 2 : 256;
        p->v = realloc(p->v, sizeof(Pair) * (size_t)p->cap);
    }
    p->v[p->n].a = a;
    p->v[p->n++].b = b;
}

static const char *pairs_find(Pairs *p, const char *a)
{
    for (int i = 0; i < p->n; i++)
        if (!strcmp(p->v[i].a, a))
            return p->v[i].b;
    return 0;
}

// a symbol's name: in its 8 bytes, or at an offset of the string table
static const char *sym_name(const unsigned char *s, const unsigned char *strtab, size_t strsize, char buf[9])
{
    if (rd32(s) == 0) {
        unsigned off = rd32(s + 4);
        return off < strsize ? (const char *)strtab + off : "";
    }
    memcpy(buf, s, 8);
    buf[8] = 0;
    return buf;
}

// ---- the GUIDs of libuuid.a, libdxguid.a...: IID_IUnknown, FOLDERID_Documents, CLSID_... ----
// a constant of exactly 16 bytes in a data section of an object that imports nothing

typedef struct { const char *name; unsigned char g[16]; } GuidEntry;
static GuidEntry *g_gtab;
static size_t g_gcap, g_gcount;

static void guid_put(const char *name, const unsigned char *g)
{
    if ((g_gcount + 1) * 2 > g_gcap) {
        size_t cap = g_gcap ? g_gcap * 2 : 65536;
        GuidEntry *t = calloc(cap, sizeof(GuidEntry));
        for (size_t i = 0; i < g_gcap; i++)
            if (g_gtab[i].name) {
                size_t k = imp_hash(g_gtab[i].name, (int)strlen(g_gtab[i].name)) & (cap - 1);
                while (t[k].name) k = (k + 1) & (cap - 1);
                t[k] = g_gtab[i];
            }
        free(g_gtab);
        g_gtab = t;
        g_gcap = cap;
    }
    size_t k = imp_hash(name, (int)strlen(name)) & (g_gcap - 1);
    while (g_gtab[k].name) {
        if (!strcmp(g_gtab[k].name, name))
            return;
        k = (k + 1) & (g_gcap - 1);
    }
    g_gtab[k].name = name;
    memcpy(g_gtab[k].g, g, 16);
    g_gcount++;
}

static const char *sym_name(const unsigned char *s, const unsigned char *strtab, size_t strsize, char buf[9]);

static void read_guids(const unsigned char *o, size_t size, const unsigned char *sec, unsigned nsec,
                       const unsigned char *syms, unsigned nsym, const unsigned char *strtab, size_t strsize)
{
    for (unsigned i = 0; i < nsym; i++) {
        const unsigned char *s = syms + (size_t)i * 18;
        int secno = (short)rd16(s + 12);
        unsigned aux = s[17];
        if (s[16] == 2 && secno > 0 && (unsigned)secno <= nsec) {
            const unsigned char *sh = sec + (size_t)(secno - 1) * 40;
            unsigned flags = rd32(sh + 36), raw = rd32(sh + 16), ptr = rd32(sh + 20), nrel = rd16(sh + 32);
            unsigned value = rd32(s + 8);
            // the next symbol of the same section ends this one
            unsigned end = raw;
            // a section of its own (COMDAT, as libuuid.a has them): nothing else in it to look for
            for (unsigned j = 0; !(value == 0 && raw == 16) && j < nsym; j++) {
                const unsigned char *t = syms + (size_t)j * 18;
                unsigned tv = rd32(t + 8);
                if ((short)rd16(t + 12) == secno && tv > value && tv < end)
                    end = tv;
                j += t[17];
            }
            if ((flags & 0x40) && !(flags & 0x20) && !nrel && end - value == 16 && ptr + (size_t)end <= size) {
                char buf[9];
                const char *nm = sym_name(s, strtab, strsize, buf);
                guid_put(dup_n(nm, strlen(nm)), o + ptr + value);
            }
        }
        i += aux;
    }
}

const unsigned char *implib_guid_of(const char *name, int len)
{
    if (!g_gcap)
        return 0;
    size_t k = imp_hash(name, len) & (g_gcap - 1);
    while (g_gtab[k].name) {
        if ((int)strlen(g_gtab[k].name) == len && !memcmp(g_gtab[k].name, name, (size_t)len))
            return g_gtab[k].g;
        k = (k + 1) & (g_gcap - 1);
    }
    return 0;
}

// one COFF object of the archive
static void read_object(const unsigned char *o, size_t size, Pairs *funcs, Pairs *heads, Pairs *inames)
{
    if (size < 20)
        return;
    if (rd16(o) == 0 && rd16(o + 2) == 0xFFFF) {        // the short form
        if (size < 20 + 2) return;
        unsigned type = rd16(o + 18) & 3;               // 0 code, 1 data, 2 const
        unsigned name_type = (rd16(o + 18) >> 2) & 7;   // 0 ordinal, 1 name, 2 noprefix, 3 undecorate
        const char *name = (const char *)o + 20;
        size_t n = strnlen(name, size - 20);
        if (20 + n + 1 >= size || name_type == 0) return;
        const char *dll = name + n + 1;
        size_t dn = strnlen(dll, size - 20 - n - 1);
        (void)type;
        imp_put(dup_n(name, n), dup_n(dll, dn));
        return;
    }
    if (rd16(o) != 0x8664)
        return;
    unsigned nsec = rd16(o + 2), symoff = rd32(o + 8), nsym = rd32(o + 12), opt = rd16(o + 16);
    if (20 + opt + (size_t)nsec * 40 > size || symoff + (size_t)nsym * 18 + 4 > size)
        return;
    const unsigned char *sec = o + 20 + opt;
    const unsigned char *syms = o + symoff;
    const unsigned char *strtab = syms + (size_t)nsym * 18;
    size_t strsize = rd32(strtab);
    if (symoff + (size_t)nsym * 18 + strsize > size)
        strsize = size - symoff - (size_t)nsym * 18;
    // the raw data of .idata$6 (hint, name) and .idata$7 (the DLL's name)
    const char *id6 = 0, *id7 = 0;
    size_t id6n = 0, id7n = 0;
    for (unsigned i = 0; i < nsec; i++) {
        const unsigned char *s = sec + i * 40;
        unsigned raw = rd32(s + 16), ptr = rd32(s + 20);
        if (!raw || ptr + (size_t)raw > size) continue;
        if (!memcmp(s, ".idata$6", 8) && raw > 2) { id6 = (const char *)o + ptr + 2; id6n = strnlen(id6, raw - 2); }
        if (!memcmp(s, ".idata$7", 8)) { id7 = (const char *)o + ptr; id7n = strnlen(id7, raw); }
    }
    const char *imp = 0, *head_def = 0, *iname_def = 0, *head_ref = 0, *iname_ref = 0;
    for (unsigned i = 0; i < nsym; i++) {
        const unsigned char *s = syms + (size_t)i * 18;
        int secno = (short)rd16(s + 12);
        unsigned cls = s[16], aux = s[17];
        if (cls == 2) {                                 // external
            char buf[9];
            const char *nm = sym_name(s, strtab, strsize, buf);
            size_t len = strlen(nm);
            int wanted = !strncmp(nm, "__imp_", 6) || !strncmp(nm, "_head_", 6) ||
                         (len > 6 && !strcmp(nm + len - 6, "_iname"));
            if (!wanted) { i += aux; continue; }
            const char *keep = dup_n(nm, len);     // the archive's bytes go when it is read
            if (secno > 0) {
                if (!strncmp(nm, "__imp_", 6)) imp = keep;
                else if (!strncmp(nm, "_head_", 6)) head_def = keep;
                else if (len > 6 && !strcmp(nm + len - 6, "_iname")) iname_def = keep;
            } else if (secno == 0) {
                if (!strncmp(nm, "_head_", 6)) head_ref = keep;
                else if (len > 6 && !strcmp(nm + len - 6, "_iname")) iname_ref = keep;
            }
        }
        i += aux;
    }
    if (!imp && !head_def && !iname_def && !head_ref && !iname_ref) {
        read_guids(o, size, sec, nsec, syms, nsym, strtab, strsize);
        return;
    }
    if (iname_def && id7 && id7n)
        pairs_add(inames, (char *)iname_def, dup_n(id7, id7n));
    else if (head_def && iname_ref)
        pairs_add(heads, (char *)head_def, (char *)iname_ref);
    else if (imp && head_ref && id6 && id6n && strlen(imp + 6) == id6n && !memcmp(imp + 6, id6, id6n))
        pairs_add(funcs, (char *)imp + 6, (char *)head_ref);    // imported by its own name
}

static int crt_lib(const char *file)
{
    static const char *crt[] = { "libmsvcr", "libmsvcp", "libucrt", "libapi-ms-win-crt", "libcrtdll", "libmingw",
                                 "libmoldname", "libvcruntime", "libpthread", "libwinpthread", "libgcc", "libssp",
                                 "libm.a", "libquadmath", "libstdc++", "libmsvcrt", "libcrt", 0 };
    for (int i = 0; crt[i]; i++)
        if (!_strnicmp(file, crt[i], strlen(crt[i])))
            return 1;
    return 0;
}

static void read_archive(const unsigned char *d, size_t size)
{
    if (size < 8 || memcmp(d, "!<arch>\n", 8))
        return;
    Pairs funcs = { 0 }, heads = { 0 }, inames = { 0 };
    size_t pos = 8;
    while (pos + 60 <= size) {
        const unsigned char *h = d + pos;
        size_t msize = (size_t)atoll((const char *)h + 48);
        const unsigned char *body = h + 60;
        if (pos + 60 + msize > size) break;
        if (!(h[0] == '/' && (h[1] == ' ' || h[1] == '/')))     // the symbol and long-name members are not objects
            read_object(body, msize, &funcs, &heads, &inames);
        pos += 60 + msize + (msize & 1);
    }
    for (int i = 0; i < funcs.n; i++) {
        const char *iname = pairs_find(&heads, funcs.v[i].b);
        const char *dll = iname ? pairs_find(&inames, iname) : 0;
        if (dll)
            imp_put(funcs.v[i].a, dll);
    }
    free(funcs.v);
    free(heads.v);
    free(inames.v);
}

void implib_load(const char *dir)
{
    if (g_loaded)
        return;
    g_loaded = 1;
    wchar_t pattern[MAX_PATH * 2];
    MultiByteToWideChar(CP_UTF8, 0, dir, -1, pattern, MAX_PATH * 2 - 16);
    size_t dl = wcslen(pattern);
    wcscat(pattern, L"\\lib*.a");
    WIN32_FIND_DATAW fd;
    HANDLE f = FindFirstFileW(pattern, &fd);
    if (f == INVALID_HANDLE_VALUE)
        return;
    do {
        char file[MAX_PATH];
        WideCharToMultiByte(CP_UTF8, 0, fd.cFileName, -1, file, MAX_PATH, 0, 0);
        if (crt_lib(file))
            continue;
        wchar_t path[MAX_PATH * 2];
        wcsncpy(path, pattern, dl);
        path[dl] = 0;
        wcscat(path, L"\\");
        wcscat(path, fd.cFileName);
        HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
        if (h == INVALID_HANDLE_VALUE)
            continue;
        DWORD size = GetFileSize(h, 0), got = 0;
        unsigned char *d = malloc(size ? size : 1);
        if (d && ReadFile(h, d, size, &got, 0) && got == size)
            read_archive(d, size);
        CloseHandle(h);
        free(d);
    } while (FindNextFileW(f, &fd));
    FindClose(f);
}

const char *implib_dll_of(const char *name, int len)
{
    if (!g_cap)
        return 0;
    size_t k = imp_hash(name, len) & (g_cap - 1);
    while (g_tab[k].name) {
        if ((int)strlen(g_tab[k].name) == len && !memcmp(g_tab[k].name, name, (size_t)len))
            return g_tab[k].dll;
        k = (k + 1) & (g_cap - 1);
    }
    return 0;
}
