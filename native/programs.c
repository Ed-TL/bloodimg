// Starting other programs, and the Recycle Bin of Windows.
#include <stddef.h>
#include <stdint.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objbase.h>
#include <shellapi.h>
#include <stdlib.h>
#include <string.h>

int32_t native_start(const uint8_t *program, const uint8_t *argument) {
    wchar_t name[2048], path[32768];
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)program, -1, name, 2048) ||
        !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)argument, -1, path, 32768)) return (int32_t)GetLastError();
    // File names have no quotes in them.
    wchar_t *line = malloc((wcslen(name) + wcslen(path) + 6) * sizeof *line);
    if (!line) return ERROR_NOT_ENOUGH_MEMORY;
    wcscpy(line, L"\"");
    wcscat(line, name);
    wcscat(line, L"\" \"");
    wcscat(line, path);
    wcscat(line, L"\"");
    STARTUPINFOW how = {.cb = sizeof how};
    PROCESS_INFORMATION is;
    BOOL done = CreateProcessW(NULL, line, NULL, NULL, FALSE, 0, NULL, NULL, &how, &is);
    DWORD error = done ? 0 : GetLastError();
    free(line);
    if (done) {
        CloseHandle(is.hThread);
        CloseHandle(is.hProcess);
    }
    return (int32_t)error;
}

int32_t native_recycle(const uint16_t *path) {
    size_t n = wcslen((const wchar_t *)path);
    // A list of paths, which ends with an empty one.
    wchar_t *list = calloc(n + 2, sizeof *list);
    if (!list) return ERROR_NOT_ENOUGH_MEMORY;
    memcpy(list, path, n * sizeof *list);
    HRESULT com = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    // If the file can't go to the Recycle Bin, as on some drives, Windows asks before deleting it for good.
    SHFILEOPSTRUCTW how = {.wFunc = FO_DELETE, .pFrom = list, .fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI | FOF_WANTNUKEWARNING};
    int error = SHFileOperationW(&how);
    if (SUCCEEDED(com)) CoUninitialize();
    free(list);
    return error ? error : how.fAnyOperationsAborted ? -1 : 0;
}
#elif !defined(__linux__)
int32_t native_start(const uint8_t *program, const uint8_t *argument) {
    (void)program, (void)argument;
    return 1;
}
#endif

#ifndef _WIN32
int32_t native_recycle(const uint16_t *path) {
    (void)path;
    return 1;
}
#endif

#ifndef __linux__
// The window looks for news by itself while workers are busy.
int32_t native_bell_open(void) { return -1; }
void native_bell_ring(void) {}
void native_bell_hush(void) {}
#endif
