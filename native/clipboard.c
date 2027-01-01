// Images on the Windows clipboard. A PNG file keeps the opacity, and the bitmap is for programs that don't read PNG.
#include <stddef.h>
#include <stdint.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <string.h>

static BOOL put(UINT format, const uint8_t *bytes, size_t size) {
    if (!format || !size) return FALSE;
    HGLOBAL data = GlobalAlloc(GMEM_MOVEABLE, size);
    void *to = data ? GlobalLock(data) : NULL;
    if (to) {
        memcpy(to, bytes, size);
        GlobalUnlock(data);
        // From here on the memory belongs to Windows.
        if (SetClipboardData(format, data)) return TRUE;
    }
    if (data) GlobalFree(data);
    return FALSE;
}

// Replaces what's on the clipboard. Returns 1, or 0 if nothing of it got there.
int32_t native_clipboard_put(const uint8_t *png, size_t png_size, const uint8_t *dib, size_t dib_size) {
    BOOL open = FALSE, done = FALSE;
    // Another program can hold the clipboard for a moment.
    for (int i = 0; i < 6 && !open; i++) {
        open = OpenClipboard(GetActiveWindow());
        if (!open) Sleep(10);
    }
    if (!open) return 0;
    if (EmptyClipboard()) {
        done |= put(RegisterClipboardFormatW(L"PNG"), png, png_size);
        done |= put(CF_DIB, dib, dib_size);
    }
    CloseClipboard();
    return done;
}
#elif !defined(__linux__)
int32_t native_clipboard_put(const uint8_t *png, size_t png_size, const uint8_t *dib, size_t dib_size) {
    (void)png, (void)png_size, (void)dib, (void)dib_size;
    return 0;
}
#endif
