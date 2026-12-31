// What Windows has and Blood's packages do not reach: data sealed for this account, and an icon
// beside the clock with its notifications. The icon lives on a thread of its own, so that its menu
// and its messages never wait for the window's.
#include <windows.h>
#include <shellapi.h>
#include <wincrypt.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

#define ICON_MESSAGE (WM_APP + 1)
#define NOTE_MESSAGE (WM_APP + 2)

static HWND g_hwnd;
static HICON g_icon;
static volatile LONG g_asked;
static UINT g_taskbar;
static CRITICAL_SECTION g_lock;
static wchar_t g_title[64], g_text[256];

/// Seals or opens `in` for the account that runs the app. Returns how many bytes, or 0.
static uint64_t protect(int seal, const uint8_t *in, uint64_t len, uint8_t *out, uint64_t cap) {
    DATA_BLOB from = {(DWORD)len, (BYTE *)in}, to = {0, NULL};
    if (len == 0 || len > 65536) return 0;
    BOOL ok = seal ? CryptProtectData(&from, L"viber-team", NULL, NULL, NULL, CRYPTPROTECT_UI_FORBIDDEN, &to)
                   : CryptUnprotectData(&from, NULL, NULL, NULL, NULL, CRYPTPROTECT_UI_FORBIDDEN, &to);
    if (!ok) return 0;
    uint64_t n = to.cbData <= cap ? to.cbData : 0;
    if (n) memcpy(out, to.pbData, n);
    SecureZeroMemory(to.pbData, to.cbData);
    LocalFree(to.pbData);
    return n;
}

uint64_t viber_win_seal(const uint8_t *in, uint64_t len, uint8_t *out, uint64_t cap) { return protect(1, in, len, out, cap); }
uint64_t viber_win_open(const uint8_t *in, uint64_t len, uint8_t *out, uint64_t cap) { return protect(0, in, len, out, cap); }

/// The app's mark: a V on a violet square with round corners.
static HICON draw_icon(int n) {
    BITMAPV5HEADER h = {.bV5Size = sizeof h, .bV5Width = n, .bV5Height = -n, .bV5Planes = 1, .bV5BitCount = 32, .bV5Compression = BI_BITFIELDS,
                        .bV5RedMask = 0xff0000, .bV5GreenMask = 0xff00, .bV5BlueMask = 0xff, .bV5AlphaMask = 0xff000000u};
    uint32_t *px = NULL;
    HDC dc = GetDC(NULL);
    HBITMAP colour = CreateDIBSection(dc, (BITMAPINFO *)&h, DIB_RGB_COLORS, (void **)&px, NULL, 0);
    ReleaseDC(NULL, dc);
    if (!colour) return NULL;
    for (int y = 0; y < n; y++) {
        for (int x = 0; x < n; x++) {
            float u = (x + 0.5f) / n, v = (y + 0.5f) / n, r = 0.24f;
            float dx = fabsf(u - 0.5f) - (0.5f - r), dy = fabsf(v - 0.5f) - (0.5f - r);
            float out = sqrtf((dx > 0 ? dx * dx : 0) + (dy > 0 ? dy * dy : 0)) - r;
            float cover = 0.5f - out * n;
            cover = cover < 0 ? 0 : cover > 1 ? 1 : cover;
            // The V, as the distance to a line from its top corner to its foot, mirrored.
            float a = fabsf(u - 0.5f), t = (v - 0.28f) / 0.46f;
            float off = fabsf(a - 0.22f * (1 - t)) * 0.9f;
            float ink = t < 0 || t > 1.02f ? 0 : 0.5f + (0.075f - off) * n;
            ink = ink < 0 ? 0 : ink > 1 ? 1 : ink;
            float red = 109 + 59 * v, green = 93 - 8 * v, blue = 250;
            red += (255 - red) * ink; green += (255 - green) * ink; blue += (255 - blue) * ink;
            px[y * n + x] = (uint32_t)(cover * 255) << 24 | (uint32_t)(red * cover) << 16 | (uint32_t)(green * cover) << 8 | (uint32_t)(blue * cover);
        }
    }
    HBITMAP mask = CreateBitmap(n, n, 1, 1, NULL);
    ICONINFO info = {TRUE, 0, 0, mask, colour};
    HICON icon = CreateIconIndirect(&info);
    DeleteObject(mask);
    DeleteObject(colour);
    return icon;
}

static void fill(NOTIFYICONDATAW *d) {
    memset(d, 0, sizeof *d);
    d->cbSize = sizeof *d;
    d->hWnd = g_hwnd;
    d->uID = 1;
}

static BOOL add_icon(void) {
    NOTIFYICONDATAW d;
    fill(&d);
    d.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    d.uCallbackMessage = ICON_MESSAGE;
    d.hIcon = g_icon;
    lstrcpynW(d.szTip, L"viber-team", 128);
    return Shell_NotifyIconW(NIM_ADD, &d);
}

static LRESULT CALLBACK on_message(HWND w, UINT m, WPARAM a, LPARAM b) {
    if (m == ICON_MESSAGE) {
        if (LOWORD(b) == WM_LBUTTONUP || LOWORD(b) == NIN_BALLOONUSERCLICK) InterlockedExchange(&g_asked, 1);
        if (LOWORD(b) == WM_RBUTTONUP) {
            HMENU menu = CreatePopupMenu();
            POINT p;
            GetCursorPos(&p);
            AppendMenuW(menu, MF_STRING, 1, L"Open viber-team");
            AppendMenuW(menu, MF_STRING, 2, L"Quit");
            // Without this the menu stays when the user clicks elsewhere.
            SetForegroundWindow(w);
            int picked = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY, p.x, p.y, 0, w, NULL);
            DestroyMenu(menu);
            if (picked) InterlockedExchange(&g_asked, picked);
        }
        return 0;
    }
    if (m == NOTE_MESSAGE) {
        NOTIFYICONDATAW d;
        fill(&d);
        d.uFlags = NIF_INFO;
        d.dwInfoFlags = NIIF_USER;
        d.hBalloonIcon = g_icon;
        EnterCriticalSection(&g_lock);
        lstrcpynW(d.szInfoTitle, g_title, 64);
        lstrcpynW(d.szInfo, g_text, 256);
        LeaveCriticalSection(&g_lock);
        Shell_NotifyIconW(NIM_MODIFY, &d);
        return 0;
    }
    // Explorer started again and forgot every icon.
    if (m == g_taskbar && g_taskbar) { add_icon(); return 0; }
    if (m == WM_CLOSE) {
        NOTIFYICONDATAW d;
        fill(&d);
        Shell_NotifyIconW(NIM_DELETE, &d);
        DestroyWindow(w);
        return 0;
    }
    if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(w, m, a, b);
}

static DWORD WINAPI run(void *ready) {
    WNDCLASSW c = {.lpfnWndProc = on_message, .hInstance = GetModuleHandleW(NULL), .lpszClassName = L"viber-team-icon"};
    RegisterClassW(&c);
    g_taskbar = RegisterWindowMessageW(L"TaskbarCreated");
    g_hwnd = CreateWindowExW(0, c.lpszClassName, L"", 0, 0, 0, 0, 0, NULL, NULL, c.hInstance, NULL);
    g_icon = draw_icon(32);
    BOOL ok = g_hwnd && add_icon();
    if (!ok && g_hwnd) { DestroyWindow(g_hwnd); g_hwnd = NULL; }
    SetEvent((HANDLE)ready);
    if (!ok) return 0;
    MSG m;
    while (GetMessageW(&m, NULL, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
    return 0;
}

/// Puts the icon beside the clock. Whether there is one now.
int32_t viber_win_icon(void) {
    static HANDLE thread;
    if (thread) return g_hwnd != NULL;
    InitializeCriticalSection(&g_lock);
    HANDLE ready = CreateEventW(NULL, TRUE, FALSE, NULL);
    thread = CreateThread(NULL, 0, run, ready, 0, NULL);
    if (thread) WaitForSingleObject(ready, 3000);
    return g_hwnd != NULL;
}

/// What the user asked for at the icon since the last time: 1 to open the window, 2 to quit.
int32_t viber_win_asked(void) { return (int32_t)InterlockedExchange(&g_asked, 0); }

static void widen(const uint8_t *s, uint64_t n, wchar_t *out, int cap) {
    // Cut at a whole character, since the call fails on half of one.
    if (n > (uint64_t)(cap - 1)) { n = (uint64_t)(cap - 1); while (n > 0 && (s[n] & 0xC0) == 0x80) n--; }
    int k = n ? MultiByteToWideChar(CP_UTF8, 0, (const char *)s, (int)n, out, cap - 1) : 0;
    out[k] = 0;
}

void viber_win_tell(const uint8_t *title, uint64_t tn, const uint8_t *text, uint64_t n) {
    if (!g_hwnd) return;
    EnterCriticalSection(&g_lock);
    widen(title, tn, g_title, 64);
    widen(text, n, g_text, 256);
    LeaveCriticalSection(&g_lock);
    PostMessageW(g_hwnd, NOTE_MESSAGE, 0, 0);
}

void viber_win_gone(void) { if (g_hwnd) SendMessageTimeoutW(g_hwnd, WM_CLOSE, 0, 0, SMTO_ABORTIFHUNG, 1000, NULL); }

/// Whether a window of this program is the one the user works in.
int32_t viber_win_in_front(void) {
    DWORD pid = 0;
    HWND w = GetForegroundWindow();
    if (w) GetWindowThreadProcessId(w, &pid);
    return pid == GetCurrentProcessId();
}
