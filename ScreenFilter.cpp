// Adjustable Screen Color Filter for Windows
// ==========================================
//
// This program uses the Windows Magnification API to apply a system-wide
// color filter. It provides a UI with two sliders to control the effect:
// 1. Black to White: Brightens the darkest parts of the screen.
// 2. White to Black: Darkens the brightest parts of the screen.
//
// How to Compile:
// 1. Use Visual Studio (Community Edition is free).
// 2. Create a new "Windows Desktop Application" C++ project.
// 3. Replace the content of the main .cpp file with this code.
// 4. Go to Project -> Properties -> Linker -> Input.
// 5. Add "Magnification.lib" and "Comctl32.lib" to "Additional Dependencies".
// 6. Build the solution (F7 or Build -> Build Solution).

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <magnification.h>
#include <shellapi.h>
#include <commctrl.h>

#pragma comment(lib, "Magnification.lib")
#pragma comment(lib, "Comctl32.lib")

// --- Global Variables & Constants ---
#define WM_TRAYICON (WM_USER + 1)

#define ID_TRAY_ICON 101
#define ID_EXIT_MENU 102
#define ID_SLIDER_B2W 201
#define ID_SLIDER_W2B 202

HWND g_hHost = NULL;
HINSTANCE g_hInstance = NULL;
NOTIFYICONDATA g_nid = {};
HWND g_hSliderB2W = NULL;
HWND g_hSliderW2B = NULL;

// --- Function Prototypes ---
LRESULT CALLBACK HostWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
void ApplyColorFilter();
void Cleanup();
void SetupTrayIcon(HWND hWnd);
void RemoveTrayIcon();
void ShowContextMenu(HWND hWnd);
void CreateUIControls(HWND hWndParent);

// --- Entry Point ---
int APIENTRY WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    g_hInstance = hInstance;

    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_BAR_CLASSES;
    InitCommonControlsEx(&icex);

    if (!MagInitialize())
    {
        MessageBox(NULL, L"Error: Could not initialize Magnification API.", L"Filter Error", MB_ICONERROR);
        return 1;
    }

    WNDCLASSEXW wcex = {};
    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = HostWndProc;
    wcex.hInstance = hInstance;
    wcex.lpszClassName = L"ScreenFilterHost";
    wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wcex.hIcon = LoadIcon(NULL, IDI_SHIELD);
    RegisterClassExW(&wcex);

    g_hHost = CreateWindowW(L"ScreenFilterHost", L"Screen Color Filter",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, 0, 320, 180, NULL, NULL, hInstance, NULL);

    if (!g_hHost)
    {
        MagUninitialize();
        MessageBox(NULL, L"Error: Could not create host window.", L"Filter Error", MB_ICONERROR);
        return 1;
    }

    ShowWindow(g_hHost, nCmdShow);
    UpdateWindow(g_hHost);

    SetupTrayIcon(g_hHost);

    // Apply initial filter (neutral)
    ApplyColorFilter();

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    Cleanup();
    return (int)msg.wParam;
}

// --- Core Functions ---

// Reads slider values and applies the combined color matrix
void ApplyColorFilter()
{
    // Get current positions of sliders (0-100)
    LRESULT b2w_pos = SendMessage(g_hSliderB2W, TBM_GETPOS, 0, 0);
    LRESULT w2b_pos = SendMessage(g_hSliderW2B, TBM_GETPOS, 0, 0);

    // Convert slider positions to float values (0.0 to 1.0)
    float blackOffset = (float)b2w_pos / 100.0f;
    float whiteScale = 1.0f - ((float)w2b_pos / 100.0f);

    // The color matrix combines scaling (for white->black) and translation (for black->white)
    // NewColor = OldColor * whiteScale + blackOffset
    MAGCOLOREFFECT magEffect = {
        {
            { whiteScale, 0.0f,       0.0f,       0.0f, 0.0f },
            { 0.0f,       whiteScale, 0.0f,       0.0f, 0.0f },
            { 0.0f,       0.0f,       whiteScale, 0.0f, 0.0f },
            { 0.0f,       0.0f,       0.0f,       1.0f, 0.0f },
            { blackOffset,blackOffset,blackOffset,0.0f, 1.0f }
        }
    };

    MagSetFullscreenColorEffect(&magEffect);
}

// --- UI and Window Management ---

void CreateUIControls(HWND hWndParent)
{
    CreateWindowW(L"STATIC", L"Black -> White", WS_CHILD | WS_VISIBLE,
        20, 20, 120, 20, hWndParent, NULL, g_hInstance, NULL);

    g_hSliderB2W = CreateWindowW(TRACKBAR_CLASSW, L"", WS_CHILD | WS_VISIBLE | TBS_AUTOTICKS,
        140, 20, 150, 30, hWndParent, (HMENU)ID_SLIDER_B2W, g_hInstance, NULL);
    SendMessage(g_hSliderB2W, TBM_SETRANGE, (WPARAM)TRUE, (LPARAM)MAKELONG(0, 100));
    SendMessage(g_hSliderB2W, TBM_SETPOS, (WPARAM)TRUE, (LPARAM)0);

    CreateWindowW(L"STATIC", L"White -> Black", WS_CHILD | WS_VISIBLE,
        20, 70, 120, 20, hWndParent, NULL, g_hInstance, NULL);

    g_hSliderW2B = CreateWindowW(TRACKBAR_CLASSW, L"", WS_CHILD | WS_VISIBLE | TBS_AUTOTICKS,
        140, 70, 150, 30, hWndParent, (HMENU)ID_SLIDER_W2B, g_hInstance, NULL);
    SendMessage(g_hSliderW2B, TBM_SETRANGE, (WPARAM)TRUE, (LPARAM)MAKELONG(0, 100));
    SendMessage(g_hSliderW2B, TBM_SETPOS, (WPARAM)TRUE, (LPARAM)0);
}

LRESULT CALLBACK HostWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        CreateUIControls(hWnd);
        break;

    case WM_HSCROLL: // Message sent when a slider is moved
        ApplyColorFilter();
        break;

    case WM_TRAYICON:
        if (lParam == WM_RBUTTONUP)
        {
            ShowContextMenu(hWnd);
        }
        else if (lParam == WM_LBUTTONUP) // Restore window on left-click
        {
            ShowWindow(hWnd, SW_RESTORE);
            SetForegroundWindow(hWnd);
        }
        break;

    case WM_SYSCOMMAND: // Handle minimize
        if (wParam == SC_MINIMIZE)
        {
            ShowWindow(hWnd, SW_HIDE); // Hide window instead of minimizing
            return 0;
        }
        return DefWindowProc(hWnd, message, wParam, lParam);

    case WM_COMMAND:
        if (LOWORD(wParam) == ID_EXIT_MENU)
        {
            DestroyWindow(hWnd);
        }
        break;

    case WM_DESTROY:
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

void SetupTrayIcon(HWND hWnd)
{
    g_nid.cbSize = sizeof(NOTIFYICONDATA);
    g_nid.hWnd = hWnd;
    g_nid.uID = ID_TRAY_ICON;
    g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    g_nid.uCallbackMessage = WM_TRAYICON;
    g_nid.hIcon = LoadIcon(NULL, IDI_SHIELD);
    wcscpy_s(g_nid.szTip, L"Screen Color Filter");
    Shell_NotifyIcon(NIM_ADD, &g_nid);
}

void RemoveTrayIcon()
{
    Shell_NotifyIcon(NIM_DELETE, &g_nid);
}

void ShowContextMenu(HWND hWnd)
{
    POINT pt;
    GetCursorPos(&pt);
    HMENU hMenu = CreatePopupMenu();
    if (hMenu)
    {
        InsertMenu(hMenu, -1, MF_BYPOSITION | MF_STRING, ID_EXIT_MENU, L"Exit");
        SetForegroundWindow(hWnd);
        TrackPopupMenu(hMenu, TPM_BOTTOMALIGN | TPM_LEFTALIGN, pt.x, pt.y, 0, hWnd, NULL);
        DestroyMenu(hMenu);
    }
}

// --- Cleanup ---
void Cleanup()
{
    RemoveTrayIcon();
    // Reset the color filter to a neutral state before exiting
    MAGCOLOREFFECT neutralEffect = {
        {
            { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
            { 0.0f, 1.0f, 0.0f, 0.0f, 0.0f },
            { 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
            { 0.0f, 0.0f, 0.0f, 1.0f, 0.0f },
            { 0.0f, 0.0f, 0.0f, 0.0f, 1.0f }
        }
    };
    MagSetFullscreenColorEffect(&neutralEffect);
    MagUninitialize();
}