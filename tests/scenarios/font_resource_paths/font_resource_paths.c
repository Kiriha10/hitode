/* Build: i686-w64-mingw32-gcc -O2 -Wall -Wextra font_resource_paths.c -o font_resource_paths.exe -lgdi32 */
// spec: WIN32-GDI-19, WINE-UNIX-6
// Uses only the authored ADV Resource Fixture, not a game font.
#include <windows.h>

static DWORD record[2];

static void save(void)
{
    DWORD written;
    HANDLE file = CreateFileA("font-resource-paths.bin", GENERIC_WRITE, 0, NULL,
                              CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) ExitProcess(2);
    if (!WriteFile(file, record, sizeof(record), &written, NULL) || written != sizeof(record))
        ExitProcess(3);
    CloseHandle(file);
}

static void check(BOOL holds)
{
    record[0]++;
    if (!holds) { save(); ExitProcess(1); }
}

static int add(const WCHAR *path, unsigned api)
{
    char ansi[MAX_PATH];
    DWORD flags = api >= 6 ? FR_PRIVATE | FR_NOT_ENUM : api < 4 ? FR_PRIVATE : 0;
    if (api & 1) return api == 1 ? AddFontResourceW(path) : AddFontResourceExW(path, flags, NULL);
    check(WideCharToMultiByte(CP_ACP, 0, path, -1, ansi, sizeof(ansi), NULL, NULL) != 0);
    return api == 0 ? AddFontResourceA(ansi) : AddFontResourceExA(ansi, flags, NULL);
}

static BOOL remove_font(const WCHAR *path, unsigned api)
{
    char ansi[MAX_PATH];
    DWORD flags = api >= 6 ? FR_PRIVATE | FR_NOT_ENUM : api < 4 ? FR_PRIVATE : 0;
    if (api & 1) return api == 1 ? RemoveFontResourceW(path) : RemoveFontResourceExW(path, flags, NULL);
    check(WideCharToMultiByte(CP_ACP, 0, path, -1, ansi, sizeof(ansi), NULL, NULL) != 0);
    return api == 0 ? RemoveFontResourceA(ansi) : RemoveFontResourceExA(ansi, flags, NULL);
}

int main(void)
{
    static const WCHAR *suffixes[] = {
        L"\\\\dat\\font-resource.ttf",
        L"\\dat\\.\\font-resource.ttf",
        L"\\dat\\..\\dat\\font-resource.ttf",
    };
    static const WCHAR *relative[] = {
        L"dat\\\\font-resource.ttf",
        L"dat/./font-resource.ttf",
        L".\\dat\\..\\dat\\font-resource.ttf",
    };
    WCHAR cwd[MAX_PATH], canonical[MAX_PATH], paths[7][MAX_PATH];
    DWORD length = GetCurrentDirectoryW(MAX_PATH, cwd);
    unsigned i, api;
    check(length != 0 && length + 48 < MAX_PATH);
    check(CreateDirectoryW(L"dat", NULL));
    check(CopyFileW(L"font-resource.ttf", L"dat\\font-resource.ttf", FALSE));
    lstrcpyW(canonical, cwd);
    lstrcatW(canonical, L"\\dat\\font-resource.ttf");
    for (i = 0; i < 3; i++) {
        lstrcpyW(paths[i], cwd);
        lstrcatW(paths[i], suffixes[i]);
        lstrcpyW(paths[i + 3], relative[i]);
    }
    lstrcpyW(paths[6], canonical);
    for (i = 0; paths[6][i]; i++) if (paths[6][i] == L'\\') paths[6][i] = L'/';
    for (i = 0; i < 7; i++) {
        check(GetFileAttributesW(paths[i]) != INVALID_FILE_ATTRIBUTES);
        for (api = 0; api < 8; api++) {
            check(add(paths[i], api) > 0);
            check(remove_font(canonical, api));
            check(!remove_font(paths[i], api));
            check(add(canonical, api) > 0);
            check(remove_font(paths[i], api));
            check(!remove_font(canonical, api));
        }
    }
    record[1] = 0xf0170040;
    save();
    return 0;
}
