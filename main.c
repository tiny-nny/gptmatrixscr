#include <windows.h>
#include <stdlib.h>
#include <time.h>

#define FONT_SIZE 18
#define TRAIL_LENGTH 20

int screenW, screenH;
int cols;
int *drops;

POINT startMouse;

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

void initMatrix() {
    screenW = GetSystemMetrics(SM_CXSCREEN);
    screenH = GetSystemMetrics(SM_CYSCREEN);

    cols = screenW / FONT_SIZE;
    drops = (int*)malloc(sizeof(int) * cols);

    srand((unsigned int)time(NULL));

    for (int i = 0; i < cols; i++) {
        drops[i] = rand() % (screenH / FONT_SIZE);
    }

    GetCursorPos(&startMouse);
}

void drawMatrix(HDC memDC) {
    SetBkMode(memDC, TRANSPARENT);

    for (int i = 0; i < cols; i++) {

        int x = i * FONT_SIZE;
        int y = drops[i] * FONT_SIZE;

        for (int t = 0; t < TRAIL_LENGTH; t++) {

            int ty = y - (t * FONT_SIZE);
            if (ty < 0) break;

            int green = 255 - (t * (255 / TRAIL_LENGTH));
            if (green < 40) green = 40;

            SetTextColor(memDC, RGB(0, green, 0));

            char c = (char)(33 + rand() % 94);
            TextOutA(memDC, x, ty, &c, 1);
        }

        drops[i]++;

        if (drops[i] * FONT_SIZE > screenH && (rand() % 100) > 95) {
            drops[i] = 0;
        }
    }
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {

        case WM_CREATE:
            initMatrix();
            SetTimer(hwnd, 1, 33, NULL); // ~30 FPS
            while (ShowCursor(FALSE) >= 0); // hide cursor fully
            return 0;

        case WM_MOUSEMOVE: {
            POINT p;
            GetCursorPos(&p);

            if (abs(p.x - startMouse.x) > 5 ||
                abs(p.y - startMouse.y) > 5) {
                PostQuitMessage(0);
            }
            return 0;
        }

        case WM_KEYDOWN:
            PostQuitMessage(0);
            return 0;

        case WM_TIMER:
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);

            HDC memDC = CreateCompatibleDC(hdc);
            HBITMAP bmp = CreateCompatibleBitmap(hdc, screenW, screenH);
            SelectObject(memDC, bmp);

            // black background
            RECT rect = {0, 0, screenW, screenH};
            HBRUSH black = CreateSolidBrush(RGB(0, 0, 0));
            FillRect(memDC, &rect, black);
            DeleteObject(black);

            drawMatrix(memDC);

            BitBlt(hdc, 0, 0, screenW, screenH, memDC, 0, 0, SRCCOPY);

            DeleteObject(bmp);
            DeleteDC(memDC);

            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_DESTROY:
            KillTimer(hwnd, 1);
            free(drops);
            while (ShowCursor(TRUE) < 0); // restore cursor
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine, int nCmdShow) {

    const char CLASS_NAME[] = "MATRIX_SCR_FINAL";

    WNDCLASSA wc = {0};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);

    RegisterClassA(&wc);

    HWND hwnd = CreateWindowExA(
        WS_EX_TOPMOST,
        CLASS_NAME,
        "Matrix Screensaver",
        WS_POPUP,
        0, 0,
        GetSystemMetrics(SM_CXSCREEN),
        GetSystemMetrics(SM_CYSCREEN),
        NULL, NULL, hInstance, NULL
    );

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    return 0;
}