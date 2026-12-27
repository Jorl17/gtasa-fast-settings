/* AppRecipes.FastSettings.asi 1.0.0: makes Open San Andreas read its settings at once.
 *
 * Open San Andreas asks Windows for each key of OSAScripts.ini and of every OSAAddon.ini, and Windows reads the whole file again for each
 * one. We put our own functions in its import table. They keep the files in memory and return the same texts and numbers
 * (settings_file.h). Its files stay as they are, and all other files are read by Windows.
 *
 * The settings are read in DllMain of OSAScripts.asi, so we must be loaded before it. Mod Loader loads the plugins of a folder with a lower
 * priority first: Open San Andreas has 55 in modloader.ini, and folders without a number have 50. Windows calls us when the file is in
 * memory. Its import table is empty at that time, so we first change its entry point, which runs after Windows has filled the table. */

#define VERSION "1.0.0"

#include "settings_file.h"
#include "plugin_log.h"

#define PLUGIN L"OSAScripts.asi"
static const char *const FILES[] = {"OSAScripts.ini", "scripts.osaini", "OSAScripts.Burglary.ini", "burglary.osaini", "OSAAddon.ini"};

typedef DWORD(WINAPI *GetText)(const char *section, const char *key, const char *otherwise, char *out, DWORD size, const char *path);
typedef UINT(WINAPI *GetNumber)(const char *section, const char *key, INT otherwise, const char *path);
static GetText g_get_text;
static GetNumber g_get_number;
static uint8_t *g_entry, g_entry_code[5];
static int g_replaced, g_answered, g_asked; /* functions that we replaced, and how many calls we and Windows have answered */
static DWORD g_started;
static char g_log[MAX_PATH];

static void log_line(const char *format, ...) {
    va_list args;
    va_start(args, format);
    plugin_log_v(g_log, format, args);
    va_end(args);
}

static int is_ours(const char *path) {
    const char *name = path;
    for (const char *c = path; c && *c; c++)
        if (*c == '\\' || *c == '/') name = c + 1;
    for (size_t i = 0; name && i < sizeof FILES / sizeof *FILES; i++)
        if (settings_same(name, FILES[i])) return 1;
    return 0;
}

static DWORD WINAPI our_text(const char *section, const char *key, const char *otherwise, char *out, DWORD size, const char *path) {
    DWORD length;
    if (is_ours(path) && settings_text(section, key, otherwise, out, size, path, &length)) {
        g_answered++;
        SetLastError(ERROR_SUCCESS);
        return length;
    }
    g_asked++;
    return g_get_text(section, key, otherwise, out, size, path);
}

static UINT WINAPI our_number(const char *section, const char *key, INT otherwise, const char *path) {
    UINT number;
    if (is_ours(path) && settings_number(section, key, otherwise, path, &number)) {
        g_answered++;
        SetLastError(ERROR_SUCCESS);
        return number;
    }
    g_asked++;
    return g_get_number(section, key, otherwise, path);
}

static int write_code(void *place, const void *code, size_t size) {
    DWORD old;
    if (!VirtualProtect(place, size, PAGE_EXECUTE_READWRITE, &old)) return 0;
    memcpy(place, code, size);
    VirtualProtect(place, size, old, &old);
    FlushInstructionCache(GetCurrentProcess(), place, size);
    return 1;
}

static const IMAGE_NT_HEADERS32 *headers_of(const uint8_t *module) {
    return (const IMAGE_NT_HEADERS32 *)(const void *)(module + ((const IMAGE_DOS_HEADER *)(const void *)module)->e_lfanew);
}

/* The place of a function in the import table of a module, or NULL. */
static void **import_of(uint8_t *module, const char *function) {
    const IMAGE_DATA_DIRECTORY *dir = &headers_of(module)->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir->VirtualAddress) return NULL;
    for (const IMAGE_IMPORT_DESCRIPTOR *d = (const void *)(module + dir->VirtualAddress); d->Name; d++) {
        const IMAGE_THUNK_DATA32 *names = (const void *)(module + d->OriginalFirstThunk);
        if (!d->OriginalFirstThunk) continue;
        for (int i = 0; names[i].u1.AddressOfData; i++) {
            if (names[i].u1.Ordinal & IMAGE_ORDINAL_FLAG32) continue;
            if (!strcmp((const char *)((const IMAGE_IMPORT_BY_NAME *)(const void *)(module + names[i].u1.AddressOfData))->Name, function))
                return (void **)(void *)(module + d->FirstThunk) + i;
        }
    }
    return NULL;
}

static void replace_functions(uint8_t *module) {
    void **text = import_of(module, "GetPrivateProfileStringA"), **number = import_of(module, "GetPrivateProfileIntA");
    if (!text || !number) return;
    void *new_text = (void *)our_text, *new_number = (void *)our_number;
    g_get_text = (GetText)*text;
    g_get_number = (GetNumber)*number;
    g_replaced = write_code(text, &new_text, sizeof new_text) + write_code(number, &new_number, sizeof new_number);
}

/* This runs in the place of the entry point of the plugin. */
static BOOL WINAPI our_entry(HINSTANCE module, DWORD reason, LPVOID reserved) {
    write_code(g_entry, g_entry_code, sizeof g_entry_code);
    replace_functions((uint8_t *)module);
    BOOL result = ((BOOL(WINAPI *)(HINSTANCE, DWORD, LPVOID))(void *)g_entry)(module, reason, reserved);
    log_line(VERSION ": Open San Andreas is loaded, after %lu ms. We answered %d of its questions about settings, and Windows %d.%s", GetTickCount() - g_started,
             g_answered, g_asked, g_replaced == 2 ? "" : " Our functions are not in its import table.");
    return result;
}

/* The parameters of LdrRegisterDllNotification, which has no declaration in the Windows headers. */
typedef struct { USHORT length, maximum; const wchar_t *text; } NtString;
typedef struct { ULONG flags; const NtString *path, *name; void *base; ULONG size; } DllLoaded;
typedef VOID(CALLBACK *DllNotification)(ULONG reason, const DllLoaded *data, void *context);
typedef LONG(NTAPI *Register)(ULONG flags, DllNotification function, void *context, void **cookie);
enum { DLL_LOADED = 1 };

static VOID CALLBACK on_dll(ULONG reason, const DllLoaded *data, void *context) {
    const size_t length = wcslen(PLUGIN);
    (void)context;
    if (reason != DLL_LOADED || g_entry || data->name->length != length * sizeof(wchar_t) || _wcsnicmp(data->name->text, PLUGIN, length)) return;
    uint8_t *module = data->base, jump[5] = {0xE9};
    DWORD entry = headers_of(module)->OptionalHeader.AddressOfEntryPoint;
    if (!entry) return;
    g_entry = module + entry;
    memcpy(g_entry_code, g_entry, sizeof g_entry_code);
    int32_t distance = (int32_t)((uint8_t *)(void *)our_entry - (g_entry + sizeof jump));
    memcpy(jump + 1, &distance, sizeof distance);
    g_started = GetTickCount();
    write_code(g_entry, jump, sizeof jump);
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID reserved) {
    static void *cookie;
    (void)reserved;
    if (reason != DLL_PROCESS_ATTACH) return TRUE;
    DisableThreadLibraryCalls(self);
    DWORD n = GetModuleFileNameA(self, g_log, MAX_PATH);
    char *dot = strrchr(g_log, '.');
    if (!n || n >= MAX_PATH || !dot) return TRUE;
    strcpy(dot, ".log");
    if (GetModuleHandleW(PLUGIN)) {
        log_line(VERSION " off: Open San Andreas was loaded before us, so it has read its settings already.");
        return TRUE;
    }
    Register register_notification = (Register)(void *)GetProcAddress(GetModuleHandleA("ntdll.dll"), "LdrRegisterDllNotification");
    if (!register_notification || register_notification(0, on_dll, NULL, &cookie)) log_line(VERSION " off: Windows does not tell us when a plugin is loaded.");
    return TRUE;
}
