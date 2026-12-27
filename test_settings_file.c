/* Compares settings_file.h with Windows.   test_settings_file.exe <INI file with a full path>...
 *
 * First with a small file of difficult cases, and then for every key of the given files, with a wrong key in every section. */
#include "settings_file.h"
#include <stdio.h>

static int g_failed, g_asked, g_answered;

static void compare(const char *section, const char *key, const char *otherwise, DWORD size, const char *path) {
    char ours[2048], theirs[2048];
    DWORD length = 0;
    UINT number = 0;
    memset(ours, 1, sizeof ours);
    memset(theirs, 1, sizeof theirs);
    g_asked += 2;
    if (settings_text(section, key, otherwise, ours, size, path, &length)) {
        g_answered++;
        DWORD expected = GetPrivateProfileStringA(section, key, otherwise, theirs, size, path);
        if (length != expected || strcmp(ours, theirs)) {
            if (g_failed++ < 10) printf("FAILED  [%s] %s: '%s' (%lu), and Windows has '%s' (%lu)\n", section, key, ours, length, theirs, expected);
        }
    }
    if (settings_number(section, key, 77, path, &number)) {
        g_answered++;
        UINT expected = GetPrivateProfileIntA(section, key, 77, path);
        if (number != expected && g_failed++ < 10) printf("FAILED  [%s] %s: %u, and Windows has %u\n", section, key, number, expected);
    }
}

static void check(int ok, const char *what) {
    printf("%s  %s\n", ok ? "ok    " : "FAILED", what);
    g_failed += !ok;
}

static void write_file(const char *path, const char *text) {
    FILE *f = fopen(path, "wb");
    fputs(text, f);
    fclose(f);
}

static void difficult_cases(void) {
    static const char *const sections[] = {"One", "ONE", "Two", "Three", "Spaces in it", "Empty", "Twice", "None", "Open"};
    static const char *const keys[] = {"a", "A", "b", "c", "d", "e", "f", "g", "h", "i", "j", "k", "l", "last", "none", ";x", "[x", "before", "two words"};
    char folder[MAX_PATH], path[MAX_PATH + 40], text[64];
    DWORD length;
    GetTempPathA(MAX_PATH, folder);
    snprintf(path, sizeof path, "%ssettings_file_%lu.ini", folder, GetCurrentProcessId());
    write_file(path, "before=1\r\n[One]\r\na=1\r\nA=2\r\n  b  =  text with spaces  \r\nc=\r\nd\r\n;x=5\r\n ; e=6\r\nf=a=b\r\ng=\"in quotes\"\r\nh='x'\r\ni=-12\r\nj=0x10\r\nk=12abc\r\n"
                     "l=1 ; comment\r\ntwo words=3\r\n\r\n[Two]\na=2\nb=3\n[ Three ]\r\na=3\r\n[Spaces in it] tail\r\na=4\r\n[Empty]\r\n[Twice]\r\na=5\r\n[Two]\r\nb=9\r\nc=8\r\n"
                     "[Twice]\r\nb=6\r\n[Open\r\na=7\r\n[None \r\n\tlast\t=\t9999999999\t");
    for (size_t s = 0; s < sizeof sections / sizeof *sections; s++)
        for (size_t k = 0; k < sizeof keys / sizeof *keys; k++) {
            compare(sections[s], keys[k], "", 256, path);
            compare(sections[s], keys[k], "default", 256, path);
            compare(sections[s], keys[k], "ends with a space ", 256, path);
            compare(sections[s], keys[k], NULL, 256, path);
            compare(sections[s], keys[k], "default", 4, path);
        }
    check(!g_failed, "difficult cases");
    check(settings_text("Two", "a", "", text, sizeof text, path, &length) && !strcmp(text, "2"), "a value before a change of the file");
    write_file(path, "[Two]\r\na=changed\r\n");
    Sleep(SETTINGS_CHECK_MS + 50);
    check(settings_text("Two", "a", "", text, sizeof text, path, &length) && !strcmp(text, "changed"), "a value after a change of the file");
    DeleteFileA(path);
    Sleep(SETTINGS_CHECK_MS + 50);
    check(!settings_text("Two", "a", "", text, sizeof text, path, &length), "Windows is asked for a file that does not exist");
    check(!settings_text("Two", "a", "", text, sizeof text, "relative.ini", &length), "Windows is asked for a path that is not complete");
}

static void whole_file(const char *path) {
    static char names[1 << 22], keys[1 << 18];
    const int before = g_failed;
    int sections = 0;
    g_asked = g_answered = 0;
    GetPrivateProfileSectionNamesA(names, sizeof names, path);
    for (const char *section = names; *section; section += strlen(section) + 1, sections++) {
        GetPrivateProfileStringA(section, NULL, "", keys, sizeof keys, path);
        for (const char *key = keys; *key; key += strlen(key) + 1) compare(section, key, "", 1024, path);
        compare(section, "NoSuchKey", "default", 1024, path);
    }
    printf("%s  %d sections, %d of %d questions answered by us: %s\n", g_failed == before && g_answered ? "ok    " : "FAILED", sections, g_answered, g_asked, path);
    g_failed += !g_answered;
}

int main(int argc, char **argv) {
    difficult_cases();
    for (int i = 1; i < argc; i++) whole_file(argv[i]);
    printf(g_failed ? "%d FAILED\n" : "all good\n", g_failed);
    return g_failed != 0;
}
