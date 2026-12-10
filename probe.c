/* What fopen() and _wfopen() do on Windows with a file name given as UTF-8.
   Not part of the library: a probe for issue #383. */
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <direct.h>
#include <windows.h>

static void hex(const char *label, const char *s)
{
    printf("%s:", label);
    for (; *s; s++)
        printf(" %02X", (unsigned char)*s);
    printf("\n");
}

static void listDir(const char *when)
{
    WIN32_FIND_DATAW d;
    HANDLE h = FindFirstFileW(L"*.txt", &d);
    printf("  files %s:\n", when);
    if (h == INVALID_HANDLE_VALUE)
    {
        printf("    (none)\n");
        return;
    }
    do
    {
        const wchar_t *p;
        printf("   ");
        for (p = d.cFileName; *p; p++)
            printf(" U+%04X", (unsigned)*p);
        printf("\n");
    } while (FindNextFileW(h, &d));
    FindClose(h);
}

static FILE *openUtf8(const char *name, const wchar_t *mode)
{
    wchar_t w[MAX_PATH];
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, name, -1, w, MAX_PATH) == 0)
        return NULL;
    return _wfopen(w, mode);
}

int main(int argc, char *argv[])
{
    /* U+0111 U+1ED3 '-' 't' 'h' U+1ECB ".txt", the name of the issue */
    const char *utf8 = "\xC4\x91\xE1\xBB\x93-th\xE1\xBB\x8B.txt";
    const char *cp1252 = "\xE9t\xE9.txt"; /* e-acute t e-acute in code page 1252: not valid UTF-8 */
    wchar_t w[MAX_PATH];
    FILE *f;
    int i;

#if defined(_MSC_VER)
    printf("compiler: MSVC %d\n", _MSC_VER);
#elif defined(__clang__)
    printf("compiler: clang %s\n", __clang_version__);
#elif defined(__GNUC__)
    printf("compiler: gcc %s\n", __VERSION__);
#endif
    printf("ACP=%u OEMCP=%u\n", GetACP(), GetOEMCP());
    hex("the name as UTF-8", utf8);
    for (i = 1; i < argc; i++)
        hex("argv as main() got it", argv[i]);

    _mkdir("probe_dir");
    _chdir("probe_dir");

    printf("1. fopen(UTF-8 name, \"w\"): ");
    f = fopen(utf8, "w");
    printf("%s\n", f ? "succeeds" : "NULL");
    if (f)
    {
        fputs("written by fopen\n", f);
        fclose(f);
    }
    listDir("after it");

    printf("2. remove(UTF-8 name): %s\n", remove(utf8) == 0 ? "0" : "fails");
    listDir("after it");

    printf("3. _wfopen(name converted from UTF-8, \"w\"): ");
    f = openUtf8(utf8, L"w");
    printf("%s\n", f ? "succeeds" : "NULL");
    if (f)
    {
        fputs("written by _wfopen\n", f);
        fclose(f);
    }
    listDir("after it");

    printf("4. fopen(UTF-8 name, \"r\") with only that file there: ");
    f = fopen(utf8, "r");
    printf("%s\n", f ? "succeeds" : "NULL");
    if (f)
        fclose(f);

    printf("5. _wfopen(name converted from UTF-8, \"r\"): ");
    f = openUtf8(utf8, L"r");
    printf("%s\n", f ? "succeeds" : "NULL");
    if (f)
        fclose(f);

    printf("6. a code page 1252 name that is not UTF-8, MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS): %d\n",
           MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, cp1252, -1, w, MAX_PATH));
    printf("7. the same without MB_ERR_INVALID_CHARS: %d\n",
           MultiByteToWideChar(CP_UTF8, 0, cp1252, -1, w, MAX_PATH));
    /* A file left under the code page reading by an older build, and the
       rightly named file next to it: which one does fopen() read? */
    remove(utf8);
    f = fopen(utf8, "w");
    if (f)
    {
        fputs("old", f);
        fclose(f);
    }
    f = openUtf8(utf8, L"w");
    if (f)
    {
        fputs("new", f);
        fclose(f);
    }
    listDir("with both there");
    {
        char buf[16] = "";
        f = fopen(utf8, "r");
        if (f)
        {
            if (fgets(buf, sizeof(buf), f) == NULL)
                buf[0] = '\0';
            fclose(f);
        }
        printf("8. both files there, fopen(UTF-8 name, \"r\") reads: %s\n", f ? buf : "NULL");
        buf[0] = '\0';
        f = openUtf8(utf8, L"r");
        if (f)
        {
            if (fgets(buf, sizeof(buf), f) == NULL)
                buf[0] = '\0';
            fclose(f);
        }
        printf("9. both files there, _wfopen(converted name, \"r\") reads: %s\n", f ? buf : "NULL");
    }
    return 0;
}
