#include "ApplicationProvider.h"
#include "MemDCBitmap.h"
#include <ShObjIdl.h>

#define APPRGB(rr, gg, bb) RGB(bb, gg, rr)
int ApplicationProvider::_CreateApplicationProvider(HWND hwnd)
{
    hWnd = hwnd;
    return 0;
}

ApplicationProvider* ApplicationProvider::CreateApplicationProvider(HWND hwnd)
{
    ApplicationProvider* app = new ApplicationProvider();
    app->_CreateApplicationProvider(hwnd);
    return app;
}

int ApplicationProvider::InitializeApplication()
{
    bitmap = MemDCBitmap::CreateDCBitmap(hWnd);
    cmdpos = 0;
    return 0;
}

HDC ApplicationProvider::GetMemDC()
{
    return bitmap->GetMemDC();
}

int ApplicationProvider::CleanupBackground()
{
    for (unsigned long yy = 0; yy < bitmap->height; yy++) {
        for (unsigned long xx = 0; xx < bitmap->width; xx++) {
            bitmap->SetPixel(xx, yy, APPRGB(0xFF, 0xAA, 0xAA));
        }
    }
    return 0;
}

#define MAGIC_MARK_A 0x55AA55
#define MAGIC_MARK_B 0xAA55AA

int ApplicationProvider::SetupBlockView()
{

    for (int ii = 0; ii < 4; ii++) {
        bitmap->SetPixel(ii * 2, 0, MAGIC_MARK_A);
        bitmap->SetPixel(ii * 2 + 1, 0, MAGIC_MARK_B);
    }
    bitmap->SetPixel(8, 0, bitmap->width);
    bitmap->SetPixel(9, 0, bitmap->height);

    if (edblock.currpos < edblock.size) {
        page_no++;
        bitmap->SetPixel(11, 0, 0);
    }
    else {
        bitmap->SetPixel(11, 0, 1);
    }
    bitmap->SetPixel(10, 0, page_no);


    datastartpixel = 32;
    viewbytesize = bitmap->width * bitmap->height;
    viewbytesize -= datastartpixel;
    viewbytesize *= 3;

    viewbyteshift = 0;
    return 0;
}

int ApplicationProvider::SetViewByte(int shift, unsigned char byte)
{
    int xx, yy;
    int mm;

    mm = shift % 3;
    yy = shift / 3;
    xx = yy % bitmap->width;
    yy /= bitmap->width;
    unsigned long ppx = bitmap->GetPixel(xx, yy);

    unsigned long pbt = byte;
    pbt <<= (mm == 2 ? 16 : (mm == 1 ? 8 : 0));
    ppx &= (mm == 2 ? 0xffff : (mm == 1 ? 0xff00ff : 0xffff00));
    ppx |= pbt;
    bitmap->SetPixel(xx, yy, ppx);

    return 0;
}

int ApplicationProvider::SetViewBuffer(int shift, unsigned char* buf, int size)
{
    int keeprun = 1;
    int pos = 0;
    int shpos = shift;

    while (keeprun) {
        if (shpos % 3) {
            SetViewByte(shpos, buf[pos]);
            pos++;
        }
        else {
            if (size >= pos + 3) {
                int xx, yy;
                yy = shpos / 3;
                xx = yy % bitmap->width;
                yy /= bitmap->width;
                unsigned long vv;
                vv = buf[pos + 2];
                vv <<= 8;
                vv |= buf[pos + 1];
                vv <<= 8;
                vv |= buf[pos];
                bitmap->SetPixel(xx, yy, vv);
                pos += 3;
            }
            else {
                SetViewByte(shpos, buf[pos]);
                pos++;
            }
        }

        shpos = shift + pos;
        if (pos >= size) {
            keeprun = 0;
        }
    }
    return shpos;
}

#pragma pack(push, 1)
struct ViewDataFrame
{
    unsigned char tag[3] = { 0xEE, 0xAA, 0xBB };
    int seq;
    int size;
    unsigned char data[998];
};
#pragma pack(pop)

int ApplicationProvider::FillViewData()
{
    ViewDataFrame vdf;
    int keeprun = 1;
    int rst;

    vdf.seq = 0;

    if (wcsnlen_s(edblock.filename, MAX_PATH)>0) {
        if (edblock.size > 0) {
            if (edblock.currpos < edblock.size) {
                ShowCursor(FALSE);
                HANDLE hfp = CreateFileW(
                    edblock.filename,
                    FILE_READ_DATA,
                    FILE_SHARE_READ | FILE_SHARE_WRITE,
                    NULL,
                    OPEN_EXISTING,
                    FILE_ATTRIBUTE_NORMAL,
                    NULL
                );

                if (hfp == INVALID_HANDLE_VALUE) {
                    keeprun = 0;
                }
                else {
                    LARGE_INTEGER lfp;
                    lfp.QuadPart = edblock.currpos;
                    LARGE_INTEGER cfp;
                    SetFilePointerEx(hfp, lfp, &cfp, FILE_BEGIN);
                }
                DWORD dwRead;
                BOOL btn;
                while (keeprun) {
                    vdf.size = sizeof(vdf.data);
                    btn = ReadFile(hfp, vdf.data, vdf.size, &dwRead, NULL);
                    if (btn) {
                        vdf.size = dwRead;
                        rst = SendBlockViewData((unsigned char*)&vdf, sizeof(vdf));
                        vdf.seq++;

                        if (rst) {
                            keeprun = 0;
                        }
                        else {
                            edblock.currpos += vdf.size;
                        }
                    }
                    else {
                        keeprun = 0;
                    }

                    if (edblock.currpos >= edblock.size) {
                        keeprun = 0;
                    }
                }

                CloseHandle(hfp);
            }
            else {
                int scnt = ShowCursor(TRUE);
                while (scnt <= 0) {
                    scnt = ShowCursor(TRUE);
                }
            }
        }
    }
    return 0;
}

int ApplicationProvider::SendBlockViewData(unsigned char* buf, int size)
{
    int rst = 0;

    if (viewbytesize < viewbyteshift + size) {
        rst = 1;
    }
    else {
        SetViewBuffer(viewbyteshift + datastartpixel * 3, buf, size);
        viewbyteshift += size;
    }
    return rst;
}

int ApplicationProvider::GetOpenFilename()
{
    // 1. Initialize COM
    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    if (SUCCEEDED(hr)) {
        IFileOpenDialog* pFileOpen = NULL;

        // 2. Create the FileOpenDialog object
        hr = CoCreateInstance(CLSID_FileOpenDialog, NULL, CLSCTX_ALL,
            IID_IFileOpenDialog, reinterpret_cast<void**>(&pFileOpen));

        if (SUCCEEDED(hr)) {
            // Optional: Set file type filters
            COMDLG_FILTERSPEC fileTypes[] = {
                { L"All Files", L"*.*" },
                { L"Text Documents", L"*.txt" },
            };
            pFileOpen->SetFileTypes(ARRAYSIZE(fileTypes), fileTypes);

            // 3. Show the Open dialog box
            hr = pFileOpen->Show(hWnd);

            // 4. Get the file name from the dialog box
            if (SUCCEEDED(hr)) {
                IShellItem* pItem;
                hr = pFileOpen->GetResult(&pItem);
                if (SUCCEEDED(hr)) {
                    PWSTR pszFilePath;
                    hr = pItem->GetDisplayName(SIGDN_FILESYSPATH, &pszFilePath);

                    if (SUCCEEDED(hr)) {
                        wcscpy_s(edblock.filename, pszFilePath);
                        // MessageBoxW(hWnd, edblock.filename, L"Selected File", MB_OK);
                        CoTaskMemFree(pszFilePath);

                        HANDLE hFile = CreateFileW(
                            edblock.filename,
                            FILE_READ_ATTRIBUTES,
                            FILE_SHARE_READ | FILE_SHARE_WRITE,
                            NULL,
                            OPEN_EXISTING,
                            FILE_ATTRIBUTE_NORMAL,
                            NULL
                        );
                        if (hFile != INVALID_HANDLE_VALUE) {
                            LARGE_INTEGER lsz;
                            GetFileSizeEx(hFile, &lsz);
                            edblock.size = lsz.QuadPart;
                            edblock.currpos = 0;
                            CloseHandle(hFile);
                        }
                    }
                    pItem->Release();
                }
            }
            pFileOpen->Release();
        }
        CoUninitialize();
    }
    return 0;
}

int ApplicationProvider::PutInputKey(char keycode)
{
    command[cmdpos] = (char)keycode;

    if (command[cmdpos] == '\r') {
        if (cmdpos > 0) {
            command[cmdpos] = 0;
            ProcessCommand(command);
        }
        cmdpos = 0;
    }
    else {
        cmdpos++;
    }
    return 0;
}

int ApplicationProvider::ProcessCommand(char* cmd)
{
    if (strcmp(cmd, "next") == 0) {
        PostMessage(hWnd, WM_U_NEXTSCREEN, 0, 0);
    }
    return 0;
}
