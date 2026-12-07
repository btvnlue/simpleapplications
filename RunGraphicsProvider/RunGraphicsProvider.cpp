// RunGraphicsProvider.cpp : Defines the entry point for the application.
//

#include "framework.h"
#include "RunGraphicsProvider.h"
#include "../RunSimpleGraphics/GraphicStructure.h"
#define MAX_LOADSTRING 100

#include <shobjidl_core.h>
#include <string>

// Global Variables:
HINSTANCE hInst;                                // current instance
WCHAR szTitle[MAX_LOADSTRING];                  // The title bar text
WCHAR szWindowClass[MAX_LOADSTRING];            // the main window class name

// Forward declarations of functions included in this code module:
ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);

#define WM_U_INITIALIZE_WINDOW WM_USER + 0x1001

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    // TODO: Place code here.

    // Initialize global strings
    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_RUNGRAPHICSPROVIDER, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    // Perform application initialization:
    if (!InitInstance (hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_RUNGRAPHICSPROVIDER));

    MSG msg;

    // Main message loop:
    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    return (int) msg.wParam;
}



//
//  FUNCTION: MyRegisterClass()
//
//  PURPOSE: Registers the window class.
//
ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style          = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc    = WndProc;
    wcex.cbClsExtra     = 0;
    wcex.cbWndExtra     = 0;
    wcex.hInstance      = hInstance;
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_RUNGRAPHICSPROVIDER));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = (HBRUSH)(COLOR_WINDOW+1);
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_RUNGRAPHICSPROVIDER);
    wcex.lpszClassName  = szWindowClass;
    wcex.hIconSm        = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

int SetBmpMemPixel1(unsigned char* buf, int offset, COLORREF color) {
    unsigned char chv;

    chv = color >> 16 & 0xFF;
    *(buf + offset) = chv;
    chv = color >> 8 & 0xFF;
    *(buf + offset + 1) = chv;
    chv = color & 0xFF;
    *(buf + offset + 2) = chv;
    chv = 0xFF;
    *(buf + offset + 3) = chv;

    return 0;
}

struct StFileSource {
    HANDLE hFile;
    std::wstring filename;
    long long currpos = 0;
    long long size;
};

struct StWindowProvider {
    HWND hMain = NULL;
    HBITMAP hbMain = NULL;
    HDC hMemDC = NULL;
    unsigned char* bmbuf = NULL;
    RECT area{ 0 };
    POINT drawpoint;
    RECT anchor;
    StFileSource filesource;
} provider;

long CalcProviderShift(StWindowProvider& pvd, POINT point)
{
    long line = pvd.area.bottom - point.y - 1;
    long shift = line * pvd.area.right + point.x;
    shift *= 4;

    return shift;
}

int SetBmpMemPixelXY(StWindowProvider& pvd, int xx, int yy, COLORREF color) {
    POINT cpnt = { xx, yy };
    int shift = CalcProviderShift(pvd, cpnt);
    int rtn = SetBmpMemPixel1(pvd.bmbuf, shift, color);

    return rtn;
}

#define VALIDSHIFT 1022

int BmValidatePoint(StWindowProvider& pvd, POINT cpoint)
{
    int rtn = 0;

    //if (((cpoint.x + cpoint.y * (pvd.area.right - pvd.area.left)) % VALIDSHIFT) == 0) {
    //    rtn = 1;
    //}

    if ((cpoint.x >= pvd.anchor.left) && (cpoint.x < pvd.anchor.right)) {
        if ((cpoint.y >= pvd.anchor.top) && (cpoint.y < pvd.anchor.bottom)) {
            rtn = 2;
        }
    }


    //begin point, need to be the last checking
    if (cpoint.x < 0 || cpoint.y < 0) {
        rtn = 0xa;
    }

    return rtn;
}

int BmGetNextPoint(StWindowProvider& pvd, POINT& curr)
{
    int xx = curr.x;
    int yy = curr.y;
    int rtn = 0;

    if (xx >= 0) {
        xx++;
    }
    if (xx >= pvd.area.right) {
        yy++;
        xx = pvd.area.left;
    }
    if (yy >= pvd.area.bottom) {
        yy = -1;
        xx = -1;
        rtn = 1;
    }
    curr.x = xx;
    curr.y = yy;

    return rtn;
}

int BmGetNextValidPoint(StWindowProvider& pvd, POINT& point)
{
    bool keepseek = true;
    int rtn;

    while (keepseek) {
        rtn = BmGetNextPoint(pvd, point);
        if (rtn == 0) {
            rtn = BmValidatePoint(pvd, point);
            if (rtn == 0) {
                keepseek = false;
            }
        }
        else {
            keepseek = false;
            rtn = 0xa;
        }
    }

    return rtn;
}

#define BYTEPERPIXEL 3

static int DrawBmBuffer(StWindowProvider& pvd, unsigned char* buf, long ssz) {
    POINT spoint = pvd.drawpoint;
    POINT cpoint = spoint;
    int rtn = 0;
    DWORD ppx;
    DWORD pwx;
    DWORD pixelcount = 0;
    int pxpos = 0;
    int bufpos = 0;
    int ptt = BmGetNextValidPoint(pvd, cpoint);
    bool keepdraw = ssz > 0;
    keepdraw &= ptt == 0;

    while (keepdraw) {
        if (pxpos >= BYTEPERPIXEL) {
            SetBmpMemPixelXY(pvd, cpoint.x, cpoint.y, ppx);
            rtn = BmGetNextValidPoint(pvd, cpoint);
            pixelcount++;
            ppx = 0;
            pxpos = 0;

            if (rtn > 0) {
                rtn = 2;
                keepdraw = false;
            }
        }
        else {
            switch (pxpos) {
            case 0:
            {
                ppx = buf[bufpos];
            }
            break;
            case 1:
            {
                pwx = buf[bufpos];
                pwx <<= 8;
                ppx |= pwx;
            }
            break;
            case 2:
            {
                pwx = buf[bufpos];
                pwx <<= 16;
                ppx |= pwx;
            }
            break;
            }
            pxpos++;
            bufpos++;
            if (bufpos >= ssz) {
                keepdraw = FALSE;
            }
        }
    }

    if (pxpos > 0) {
        SetBmpMemPixelXY(pvd, cpoint.x, cpoint.y, ppx);
        rtn = BmGetNextPoint(pvd, cpoint);
        pixelcount++;
    }

    if (rtn == 0) {
        pvd.drawpoint = cpoint;
        ppx = pixelcount & 0xFFFFFF;

        SetBmpMemPixelXY(pvd, spoint.x, spoint.y, ppx);
    }
    return rtn;
}

#define MagicColorA RGB(0x55, 0xAA, 0x55)
#define MagicColorB RGB(0xAA, 0x55, 0xAA)

static int DrawBmAnchor(StWindowProvider& pvd) {
    BITMAP bm;
    BOOL swColor = TRUE;

    int itn = GetObject(pvd.hbMain, sizeof(bm), &bm);
    if (itn > 0) {
        if (pvd.bmbuf) {
            pvd.anchor = { 0, 0, 9, 9 };
            for (int ii = pvd.anchor.top; ii < pvd.anchor.bottom - 1; ii++) {
                for (int jj = pvd.anchor.left; jj < pvd.anchor.right - 1; jj++) {
                    SetBmpMemPixelXY(pvd, jj, ii, swColor ? MagicColorA : MagicColorB);
                    swColor = swColor ? FALSE : TRUE;
                }
            }
            pvd.drawpoint = { 9, 0 };
        }
    }

    return 0;
}

unsigned char GetBufferCheckSum(unsigned char* buf, long ssz)
{
    unsigned char csum = 0;
    long idx = 0;
    while (idx < ssz) {
        csum ^= buf[idx];
        idx++;
    }

    return csum;
}

#define VALIDCOLOR 0xF0F0F0

static int DrawBmValidPoints(StWindowProvider& pvd)
{
    POINT vpoint;
    bool keepdraw = true;
    int pidx = VALIDSHIFT;
    int xx;
    int yy;
    int vtn;

    while (keepdraw) {
        yy = pidx / (pvd.area.right - pvd.area.left);
        xx = pidx % (pvd.area.right - pvd.area.left);
        if (yy < (pvd.area.bottom - pvd.area.top)) {
            vpoint = { xx, yy };
            vtn = BmValidatePoint(pvd, vpoint);
            if (vtn == 1) {
                SetBmpMemPixelXY(pvd, vpoint.x, vpoint.y, VALIDCOLOR);
            }
            pidx += VALIDSHIFT;
        }
        else {
            keepdraw = false;
        }
    }

    return 0;
}

#define DBFS_INVALID_FILE_3 3
#define DBFS_FINISH_DRAW_2 2
#define DBFS_READ_FILE_1 1
#define DBFS_NORMAL_0 0
#define DBFS_EOF_5 5

int DrawBmFileSection(StWindowProvider& pvd, long long currpos) {
    HANDLE hfile = CreateFile(pvd.filesource.filename.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    FrameFileSection1 ffs;
    char chs[3] = { 'F', '0', '0' };
    memcpy_s(ffs.tags, 3, "F00", 3);
    int rtn = DBFS_NORMAL_0;

    if (hfile == INVALID_HANDLE_VALUE) {
        rtn = DBFS_INVALID_FILE_3;
    }
    
    if (currpos >= pvd.filesource.size) {
        rtn = DBFS_EOF_5;
    }

    if (rtn == DBFS_NORMAL_0) {
        if (pvd.filesource.currpos > 0) {
            LARGE_INTEGER l64;
            l64.QuadPart = pvd.filesource.currpos;
            
            SetFilePointer(hfile, l64.LowPart, &l64.HighPart, FILE_BEGIN);
        }
        BOOL btn = ReadFile(hfile, ffs.data, sizeof(ffs.data), &ffs.size, NULL);
        ffs.pos = pvd.filesource.currpos;
        pvd.filesource.currpos += ffs.size;
        CloseHandle(hfile);

        if (btn) {
            rtn = DrawBmBuffer(pvd, (unsigned char*) & ffs, sizeof(ffs));
            if (rtn > 0) {
                rtn = DBFS_FINISH_DRAW_2;
            }
        }
        else {
            rtn = DBFS_READ_FILE_1;
        }
    }
    return rtn;
}

int DrawBmFileContent(StWindowProvider& pvd)
{
    int rtn = 0;
    bool keepdraw = true;
    LARGE_INTEGER fsize;

    HANDLE hfile = CreateFile(pvd.filesource.filename.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    fsize.QuadPart = 0;
    fsize.LowPart = SetFilePointer(hfile, 0, &fsize.HighPart, FILE_END);
    CloseHandle(hfile);
    pvd.filesource.size = fsize.QuadPart;
//    wchar_t buf[300];

    while (keepdraw) {
//        swprintf_s(buf, sizeof(buf) - 1, L"filesize: %I64d currpos: %I64d\n", pvd.filesource.size, pvd.filesource.currpos);
//        OutputDebugString(buf);
        rtn = DrawBmFileSection(pvd, pvd.filesource.currpos);
        if (rtn > 0) {
            keepdraw = false;
        }
    }

    return rtn;
}

static int InitDrawBitmap(StWindowProvider & pvd) {
    if (pvd.hbMain) {
        DrawBmAnchor(pvd);

        FrameDescription1 fmd;
        fmd.size = sizeof(FrameDescription1);
        fmd.rcFrame = pvd.area;
        fmd.checksum = 0;
        fmd.spotDist = VALIDSHIFT;

        fmd.checksum = GetBufferCheckSum((unsigned char*) & fmd, sizeof(FrameDescription1));
        DrawBmBuffer(pvd, (unsigned char*) & fmd, sizeof(FrameDescription1));
        DrawBmValidPoints(pvd);

        pvd.filesource.filename = std::wstring(L"C:\\Temp\\test.bmp");

        if (pvd.filesource.filename.length() > 0) {
            DrawBmFileContent(pvd);
        }
    }

    return 0;
}

static int InitGraphicBitmap(StWindowProvider& pvd, HWND hwnd) {
    RECT rcwnd = {0};
    BOOL rebuildBitmap = FALSE;

    if (pvd.hMain != hwnd) {
        pvd.hMain = hwnd;
    }

    if (pvd.hbMain) {
        SIZE bmsz{};
        BOOL btn;
        btn = GetBitmapDimensionEx(pvd.hbMain, &bmsz);
        if (btn) {
            GetClientRect(pvd.hMain, &rcwnd);
            if (((rcwnd.right - rcwnd.left) == bmsz.cx) && ((rcwnd.bottom - rcwnd.top) == bmsz.cy)) {
                rebuildBitmap = FALSE;
            }
            else {
                rebuildBitmap = TRUE;
            }
        }
    }
    else {
        rebuildBitmap = TRUE;
    }

    if (rebuildBitmap) {
        GetClientRect(pvd.hMain, &rcwnd);
        pvd.area = rcwnd;
        HDC hdc = GetDC(pvd.hMain);
        pvd.hMemDC = CreateCompatibleDC(hdc);
        pvd.drawpoint = { 0, 0 };
        BITMAPINFO bmif{};
        //HBITMAP hbcdc = (HBITMAP)GetCurrentObject(hdc, OBJ_BITMAP);
        //SIZE bmsz{};
        //BOOL btn;
        //btn = GetBitmapDimensionEx(hbcdc, &bmsz);
        //int rtn = GetDIBits(hdc, hbcdc, 0, rcwnd.bottom - rcwnd.top, NULL, (LPBITMAPINFO) & bmif, DIB_RGB_COLORS);
        //int xx = GetDeviceCaps(hdc, LOGPIXELSX);
        //int yy = GetDeviceCaps(hdc, LOGPIXELSY);

        if (TRUE) {
            //HBITMAP hbNew = CreateCompatibleBitmap(hdc, rcwnd.right - rcwnd.left, rcwnd.bottom - rcwnd.top);
            bmif.bmiHeader.biCompression = BI_RGB;
            bmif.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            bmif.bmiHeader.biWidth = rcwnd.right - rcwnd.left;
            bmif.bmiHeader.biHeight = rcwnd.bottom - rcwnd.top;
            bmif.bmiHeader.biPlanes = 1;
            bmif.bmiHeader.biBitCount = 32;
            bmif.bmiHeader.biCompression = BI_RGB;
            bmif.bmiHeader.biSizeImage = 0;
            bmif.bmiHeader.biXPelsPerMeter = 0;
            bmif.bmiHeader.biYPelsPerMeter = 0;
            bmif.bmiHeader.biClrUsed = 0;
            bmif.bmiHeader.biClrImportant = 0;

            HBITMAP hbNew = CreateDIBSection(hdc, (LPBITMAPINFO)&bmif, DIB_RGB_COLORS, (void**)&pvd.bmbuf, NULL, 0);
            if (hbNew) {
                SelectObject(pvd.hMemDC, hbNew);

                HBITMAP hbori = pvd.hbMain;
                pvd.hbMain = hbNew;
                if (hbori) {
                    DeleteObject(hbori);
                }
            }
        };
        ReleaseDC(hwnd, hdc);
    }

    return 0;
}
//
//   FUNCTION: InitInstance(HINSTANCE, int)
//
//   PURPOSE: Saves instance handle and creates main window
//
//   COMMENTS:
//
//        In this function, we save the instance handle in a global variable and
//        create and display the main program window.
//
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   hInst = hInstance; // Store instance handle in our global variable

   HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, nullptr, nullptr, hInstance, nullptr);

   if (!hWnd)
   {
      return FALSE;
   }

   ShowWindow(hWnd, nCmdShow);
   UpdateWindow(hWnd);

   PostMessage(hWnd, WM_U_INITIALIZE_WINDOW, 0, 0);

   return TRUE;
}

int ProcDataPaint(HWND hwnd, HDC hdc)
{
    //RECT rcClient;

    //::GetClientRect(hwnd, &rcClient);
    //HBITMAP hbdc = CreateCompatibleBitmap(hdc, rcClient.right - rcClient.left, rcClient.bottom - rcClient.top);
    //HBITMAP hobm = (HBITMAP)SelectObject(hdc, hbdc);
    //BOOL swColor = TRUE;

    //for (int ii = 0; ii < 9; ii++) {
    //    for (int jj = 0; jj < 9; jj++) {
    //        SetPixel(hdc, ii, jj, swColor ? MagicColorA : MagicColorB);
    //        swColor = swColor?FALSE:TRUE;
    //    }
    //}
    if (provider.hbMain) {
        RECT rcClient;
        ::GetClientRect(hwnd, &rcClient);
        //HDC hcdc = CreateCompatibleDC(hdc);
        //HBITMAP hobm = (HBITMAP)SelectObject(hcdc, hbMain);
        BitBlt(hdc, 0, 0, rcClient.right - rcClient.left, rcClient.bottom - rcClient.top, provider.hMemDC, 0, 0, SRCCOPY);
        //SelectObject(hcdc, hobm);
        //DeleteDC(hcdc);
    }

    return 0;
}

int CleanupBitmaps()
{
    if (provider.hbMain) {
        HBITMAP hori = provider.hbMain;
        provider.hbMain = NULL;
        DeleteObject(hori);
    }
    return 0;
}

int GetFileSourceName(HWND hwnd, StWindowProvider& pvd)
{
    IFileDialog* pfd = NULL;
    HRESULT hr = CoCreateInstance(CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pfd));

    if (SUCCEEDED(hr)) {
        hr = pfd->Show(hwnd);
    }

    IShellItem* psist = NULL;
    if (SUCCEEDED(hr)) {
        hr = pfd->GetResult(&psist);
    }

    LPWSTR pszFile = NULL;
    if (SUCCEEDED(hr)) {
        hr = psist->GetDisplayName(SIGDN_FILESYSPATH, &pszFile);
    }

    if (SUCCEEDED(hr)) {
        pvd.filesource.filename = std::wstring(pszFile);
        CoTaskMemFree(pszFile);
        MessageBox(hwnd, pvd.filesource.filename.c_str(), L"OpenFile", MB_OK);
    }
    return 0;
}

//
//  FUNCTION: WndProc(HWND, UINT, WPARAM, LPARAM)
//
//  PURPOSE: Processes messages for the main window.
//
//  WM_COMMAND  - process the application menu
//  WM_PAINT    - Paint the main window
//  WM_DESTROY  - post a quit message and return
//
//
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            // Parse the menu selections:
            switch (wmId)
            {
            case IDM_ABOUT:
                DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
                break;
            case IDM_EXIT:
                DestroyWindow(hWnd);
                break;
            case IDM_FILE_OPEN:
                GetFileSourceName(hWnd, provider);
                break;
            default:
                return DefWindowProc(hWnd, message, wParam, lParam);
            }
        }
        break;
    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);
            ProcDataPaint(hWnd, hdc);
            EndPaint(hWnd, &ps);
        }
        break;
    case WM_DESTROY:
        CleanupBitmaps();
        PostQuitMessage(0);
        break;
    case WM_SIZE:
//        InitGraphicBitmap(hWnd);
//        InitDrawBitmap(provider);
        InvalidateRect(hWnd, NULL, TRUE);
        break;
    case WM_U_INITIALIZE_WINDOW:
        InitGraphicBitmap(provider, hWnd);
        InitDrawBitmap(provider);
        InvalidateRect(hWnd, NULL, TRUE);
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

// Message handler for about box.
INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}
