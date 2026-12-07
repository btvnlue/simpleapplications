// RunSimpleGraphics.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <iostream>

#include <Windows.h>
#include <io.h>
#include <fcntl.h>
#include "GraphicStructure.h"

HWND hWndHit = NULL;

BOOL LayoutEnumProc(HWND hwnd, LPARAM lparam)
{
	TCHAR lpTitle[200];
	int itt;

	itt = GetWindowText(hwnd, lpTitle, 200);
	if (itt) {
		std::wcout << L"WinName: [" << lpTitle << L"]" << std::endl;
		TCHAR sWndTitle[] = L"Temp - エクスプローラー";
		//TCHAR sWndTitle[] = L"*gZu2(b1I0-Dc&3t6 - Notepad";
		if (wcscmp(lpTitle, sWndTitle) == 0) {
			hWndHit = hwnd;
		}
	}
	return 1;
}

int LayoutWindows()
{
	BOOL brtn;

	brtn = TRUE;

	brtn = EnumWindows(LayoutEnumProc, NULL);
	return 0;
}

BOOL WriteDIB(const wchar_t* szFile, HANDLE hDIB)
{
	std::wcout << "Running save function" << std::endl;
	/*HANDLE hDIB=GlobalAlloc(GPTR, sizeof(hDIBtochange));//this doesn't work, the result is four. Also the HANDLE parameter's name would be changed to hDIBtochange, so that the rest of the function uses the old 'hDIB' throughout
	cout<<endl<<sizeof(hDIBtochange);*/
	BITMAPFILEHEADER  hdr;
	LPBITMAPINFOHEADER    lpbi;
	if (!hDIB)
		return FALSE;
	HANDLE hFile = CreateFile(szFile, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if (hFile) {
		lpbi = (LPBITMAPINFOHEADER)hDIB;
		int nColors = 1 << lpbi->biBitCount;
		// Fill in the fields of the file header 
		hdr.bfType = ((WORD)('M' << 8) | 'B');    // is always "BM"
		hdr.bfSize = (DWORD) (GlobalSize(hDIB) + sizeof(hdr));
		hdr.bfReserved1 = 0;
		hdr.bfReserved2 = 0;
		hdr.bfOffBits = (DWORD)(sizeof(hdr) + lpbi->biSize + nColors * sizeof(RGBQUAD));
		// Write the file header 
		DWORD dwValue;
		BOOL btn = WriteFile(hFile, &hdr, sizeof(hdr), &dwValue, NULL);
		// Write the DIB header and the bits 
		WriteFile(hFile, lpbi, (DWORD) GlobalSize(hDIB), &dwValue, NULL);
		CloseHandle(hFile);

	}

	return TRUE;
}

int SnapWindow(HWND hWndHit)
{
 	std::wcout << L"Hit Wnd: 0x" << std::hex << hWndHit << std::endl;
	HDC hHitDC = GetDC(hWndHit);
	HDC hMemDC = CreateCompatibleDC(hHitDC);
	HDC hDrawDC = GetDC(NULL);
	RECT rectWnd = { 0 };

	int xx = GetDeviceCaps(hMemDC, HORZRES);
	int yy = GetDeviceCaps(hMemDC, VERTRES);
	if (hWndHit) {
		GetClientRect(hWndHit, &rectWnd);
	}
	else {
		rectWnd.right = xx;
		rectWnd.bottom = yy;
	}
	HBITMAP hBitmap = CreateCompatibleBitmap(hHitDC, rectWnd.right, rectWnd.bottom);
	HBITMAP hOldBitmap = (HBITMAP)SelectObject(hMemDC, hBitmap);

	BOOL btn = BitBlt(hMemDC, 0, 0, rectWnd.right - rectWnd.left, rectWnd.bottom - rectWnd.top, hHitDC, 0, 0, SRCCOPY);
	hBitmap = (HBITMAP)SelectObject(hMemDC, hOldBitmap);
	BITMAP bmpMem;
	GetObject(hBitmap, sizeof(BITMAP), &bmpMem);

	BITMAPFILEHEADER   bmfHeader;
	BITMAPINFOHEADER   bi;

	bi.biSize = sizeof(BITMAPINFOHEADER);
	bi.biWidth = bmpMem.bmWidth;
	bi.biHeight = bmpMem.bmHeight;
	bi.biPlanes = 1;
	bi.biBitCount = 32;
	bi.biCompression = BI_RGB;
	bi.biSizeImage = 0;
	bi.biXPelsPerMeter = 0;
	bi.biYPelsPerMeter = 0;
	bi.biClrUsed = 0;
	bi.biClrImportant = 0;

	DWORD dwBmpSize = ((bmpMem.bmWidth * bi.biBitCount + 31) / 32) * 4 * bmpMem.bmHeight;
	HGLOBAL hDIB = GlobalAlloc(GHND, dwBmpSize);
	char* lpbitmap = (char*)GlobalLock(hDIB);

	int irtn = GetDIBits(hMemDC, hBitmap, 0,
		(UINT)bmpMem.bmHeight,
		lpbitmap,
		(BITMAPINFO*)&bi, DIB_RGB_COLORS);
	//GlobalAlloc(GPTR, hBitmap);
	// maybe worth checking these are positive values
	HANDLE hFile = CreateFile(L"C:\\Temp\\test.bmp",
		GENERIC_WRITE,
		0,
		NULL,
		CREATE_ALWAYS,
		FILE_ATTRIBUTE_NORMAL, NULL);

	// Add the size of the headers to the size of the bitmap to get the total file size.
	DWORD dwSizeofDIB = dwBmpSize + sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);

	// Offset to where the actual bitmap bits start.
	bmfHeader.bfOffBits = (DWORD)sizeof(BITMAPFILEHEADER) + (DWORD)sizeof(BITMAPINFOHEADER);

	// Size of the file.
	bmfHeader.bfSize = dwSizeofDIB;

	// bfType must always be BM for Bitmaps.
	bmfHeader.bfType = 0x4D42; // BM.
	DWORD dwWrite;
	WriteFile(hFile, (LPSTR)&bmfHeader, sizeof(BITMAPFILEHEADER), &dwWrite, NULL);
	WriteFile(hFile, (LPSTR)&bi, sizeof(BITMAPINFOHEADER), &dwWrite, NULL);
	WriteFile(hFile, (LPSTR)lpbitmap, dwBmpSize, &dwWrite, NULL);

	// Unlock and Free the DIB from the heap.
	GlobalUnlock(hDIB);
	GlobalFree(hDIB);
	CloseHandle(hFile);

	DeleteObject(hOldBitmap);
	ReleaseDC(hWndHit, hHitDC);
	ReleaseDC(NULL, hMemDC);
	DeleteDC(hMemDC);

	return 0;
}
#define MagicColorA 0x55AA55
#define MagicColorB RGB(0xAA, 0x55, 0xAA)

int TestMagicColorBlock(HDC hdc)
{
	int xx = GetDeviceCaps(hdc, HORZRES);
	int yy = GetDeviceCaps(hdc, VERTRES);
	COLORREF pxcolor;

	for (int ii = 0; ii < yy; ii++) {
		for (int jj = 0; jj < xx; jj++) {
			pxcolor = GetPixel(hdc, jj, ii);
			if (pxcolor == MagicColorA) {
				std::wcout << L"GetPixel [" << std::dec << jj << L"x" << ii << L"] : 0x" << std::hex << pxcolor << std::endl;
			}
		}
	}
	std::wcout << ".";
	std::wcout << std::endl;
	return 0;
}

struct BmRoundBlock
{
	unsigned char* bitmp;
	int ww;
	int hh;
	bool hitanchor;
	POINT anchor;
	POINT currpoint;
	RECT anchorRect = {0, 0, 9, 9};
	FrameDescription1 frame;
} bmclock;

DWORD BmGetPixelColor(BmRoundBlock& bmb, int xx, int yy)
{
	DWORD shift;
	DWORD pxcolor;

	shift = (bmb.hh - yy - 1) * bmb.ww + xx;
	shift *= 4;

	pxcolor = *(DWORD*)(bmb.bitmp + shift);
	pxcolor &= 0xFFFFFF;

	return pxcolor;
}

int TestAnchorBlock(BmRoundBlock& bmb, int xx, int yy)
{
	int rtn = 0;
	bool keepseek = true;
	DWORD pcolor = BmGetPixelColor(bmb, xx, yy);
	if (pcolor == MagicColorA) {
		int ix = 0;
		int iy = 0;
		bool swColor = true;
		DWORD tcolor;
		while (keepseek) {
			pcolor = BmGetPixelColor(bmb, xx + ix, yy + iy);
			tcolor = swColor ? MagicColorA : MagicColorB;
			swColor = swColor ? false : true;
			if (pcolor == tcolor) {
				ix++;
				if (ix >= 9) {
					ix = 0;
					iy++;
				}
				if (iy >= 9) {
					keepseek = false;
					rtn = 1;
				}
			}
			else {
				keepseek = false;
			}
		}
	}
	return rtn;
}

int ScanBitmapBlocks(BmRoundBlock& bmb) {
	int hit;
	bool keepseek = true;
	int xx = 0;
	int yy = 0;

	while (keepseek) {
		hit = TestAnchorBlock(bmb, xx, yy);
		if (hit > 0) {
			std::wcout << L"BitMem [" << std::dec << xx << L"x" << yy << L"] : 0x" << std::hex << MagicColorA << std::endl;
			bmb.anchor.x = xx;
			bmb.anchor.y = yy;
			bmb.hitanchor = true;
			bmb.currpoint.x = 9;
			bmb.currpoint.y = 0;
			keepseek = false;
		}
		else {
			xx++;
			if (xx >= bmb.ww) {
				yy++;
				xx = 0;
			}
			if (yy >= bmb.hh) {
				yy = -1;
				xx = -1;
				keepseek = false;
			}
		}
	}

	return bmb.hitanchor?1:0;
}
int BmMoveNextPixel(BmRoundBlock& bmb, POINT& point)
{
	point.x++;
	return 0;
}

#define BYTESPERPIXEL 3

int BmGetPixelBuffer(BmRoundBlock& bmb, unsigned char* buf, long ssz)
{
	int sdidx = 0;
	int btidx = 0;
	bool keepmatch = sdidx < ssz;
	DWORD pxcolor;

	while (keepmatch) {
		if (btidx == 0) {
			pxcolor = BmGetPixelColor(bmb, bmb.anchor.x + bmb.currpoint.x, bmb.anchor.y + bmb.currpoint.y);
			buf[sdidx] = (pxcolor >> 16) & 0xFF;
			sdidx++;
			btidx++;
		}
		else if (btidx == 1) {
			buf[sdidx] = (pxcolor >> 8) & 0xFF;
			sdidx++;
			btidx++;
		}
		else if (btidx == 2) {
			buf[sdidx] = pxcolor & 0xFF;
			sdidx++;
			btidx++;
		}
		else if (btidx >= BYTESPERPIXEL) {
			BmMoveNextPixel(bmb, bmb.currpoint);
			btidx = 0;
		}

		if (sdidx >= ssz) {
			keepmatch = false;
		}
	}
	return 0;
}
#define REVERSE_DWORD(x) (((x & 0xFF) << 16) | (((x >> 8) & 0xFF) << 8) | ((x >> 16) & 0xFF))
long BmGetPixelLong(BmRoundBlock& bmb)
{
	DWORD pcolor = BmGetPixelColor(bmb, bmb.anchor.x + bmb.currpoint.x, bmb.anchor.y + bmb.currpoint.y);
	long pcnt = REVERSE_DWORD(pcolor);

	std::wcout << "pcolor: 0x" << std::hex << pcolor << " pcnt: " << std::dec << pcnt << std::endl;

	return pcnt;
}

unsigned char GetBufferChecksum(unsigned char* buf, long ssz)
{
	unsigned char sum = 0;
	for (long ii = 0; ii < ssz; ii++) {
		sum ^= buf[ii];
	}
	return sum;
}

int BmValidateAreaPoint(BmRoundBlock& bmb, POINT& pnt)
{
	int rtn = 0;
	if ((pnt.x >= bmb.anchorRect.left) && (pnt.x < bmb.anchorRect.right)) {
		if ((pnt.y >= bmb.anchorRect.top) && (pnt.y < bmb.anchorRect.bottom)) {
			rtn = 2;
		}
	}
	return rtn;
}
int BmValidateFrameSpots(BmRoundBlock& bmb)
{
	int rtn = 0;
	int ptn;
	POINT cpp;

	if (bmb.frame.spotDist > 0) {
		bool keepseek = true;
		long xx = 0;
		long yy = 0;
		while (keepseek) {
			xx += bmb.frame.spotDist;
			if (xx >= (bmb.frame.rcFrame.right - bmb.frame.rcFrame.left)) {
				yy++;
				xx -= bmb.frame.rcFrame.right - bmb.frame.rcFrame.left;
			}
			if (yy >= (bmb.frame.rcFrame.bottom - bmb.frame.rcFrame.top)) {
				keepseek = false;
			}
			cpp = { xx, yy };
			ptn = BmValidateAreaPoint(bmb, cpp);
			if (ptn == 0) {
				if ((bmb.anchor.x + xx) < bmb.ww) {
					if ((bmb.anchor.y + yy) < bmb.hh) {
						BmGetPixelColor(bmb, bmb.anchor.x + xx, bmb.anchor.y + yy);
					}
					else {
						std::wcout << "misvalid spot: [" << std::dec << xx << "x" << yy << "]" << std::endl;
						keepseek = false;
					}
				}
				else {
					std::wcout << "misvalid spot: [" << std::dec << xx << "x" << yy << "]" << std::endl;
					keepseek = false;
				}
			}
		}
	}
	return 0;
}

int BmGetAreaData(BmRoundBlock& bmb)
{
	if (bmb.hitanchor) {
		long pxcn = BmGetPixelLong(bmb);
		long bytecnt = pxcn * BYTESPERPIXEL;
		BmMoveNextPixel(bmb, bmb.currpoint);

		unsigned char* buf;
		HLOCAL hlc = LocalAlloc(LMEM_MOVEABLE, bytecnt);
		if (hlc) {
			buf = (unsigned char*)LocalLock(hlc);
			if (buf) {
				BmGetPixelBuffer(bmb, buf, bytecnt);
				//union FrameStructure fst;
				//if (bytecnt <= sizeof(FrameStructure)) {
				//	memcpy_s(&fst, sizeof(fst), buf, bytecnt);
				//	if ((bmb.frame.tag[0] == 'D') && (bmb.frame.tag[1] == '0') && (bmb.frame.tag[2] == '0')) {
				//		unsigned char sum = GetBufferChecksum((unsigned char*) &bmb.frame, sizeof(FrameDescription1));
				//		std::wcout << "Match FrameDescription: " << bmb.frame.rcFrame.right << "x" << bmb.frame.rcFrame.bottom << std::hex << " sum [0x" << sum << "]" << std::endl;
				//		BmValidateFrameSpots(bmb);
				//	}
				//}
			}
			LocalUnlock(hlc);
			LocalFree(hlc);
		}
	}
	return 0;
}

int SnapScreen()
{
	//HDC hHitDC = GetDC(NULL);
	RECT rectWnd;
	HWND hDesk = GetDesktopWindow();
	GetWindowRect(hDesk, &rectWnd);
	GetClientRect(hDesk, &rectWnd);
	//HDC hHitDC = GetDCEx(hDesk, NULL, DCX_WINDOW);
	HDC hHitDC = CreateDC(L"DISPLAY", NULL, NULL, NULL);
	HDC hMemDC = CreateCompatibleDC(hHitDC);

	int xx = GetDeviceCaps(hHitDC, HORZRES);
	int yy = GetDeviceCaps(hHitDC, VERTRES);

	int ww = GetSystemMetrics(SM_CXVIRTUALSCREEN);
	int hh = GetSystemMetrics(SM_CYVIRTUALSCREEN);

	rectWnd.left = 0;
	rectWnd.right = ww;
	rectWnd.top = 0;
	rectWnd.bottom = hh;

	HBITMAP hBitmap = CreateCompatibleBitmap(hHitDC, rectWnd.right, rectWnd.bottom);
	HBITMAP hOldBitmap = (HBITMAP)SelectObject(hMemDC, hBitmap);
	//SetStretchBltMode(hHitDC, HALFTONE);
	//StretchBlt(hMemDC, 0, 0, rectWnd.right, rectWnd.bottom, hHitDC, 0, 0, ww, hh, SRCCOPY);
	BitBlt(hMemDC, 0, 0, rectWnd.right, rectWnd.bottom, hHitDC, 0, 0, SRCCOPY);

	std::wcout << L"wnd size: " << rectWnd.right << "x" << rectWnd.bottom << std::endl;

	//TestMagicColorBlock(hMemDC);

	//	BOOL btn = BitBlt(hMemDC, 0, 0, rectWnd.right - rectWnd.left, rectWnd.bottom - rectWnd.top, hHitDC, 0, 0, SRCCOPY);
	hBitmap = (HBITMAP)SelectObject(hMemDC, hOldBitmap);
	BITMAP bmpMem;
	GetObject(hBitmap, sizeof(BITMAP), &bmpMem);

//	BITMAPFILEHEADER   bmfHeader;
	BITMAPINFOHEADER   bi;

	bi.biSize = sizeof(BITMAPINFOHEADER);
	bi.biWidth = bmpMem.bmWidth;
	bi.biHeight = bmpMem.bmHeight;
	bi.biPlanes = 1;
	bi.biBitCount = 32;
	bi.biCompression = BI_RGB;
	bi.biSizeImage = 0;
	bi.biXPelsPerMeter = 0;
	bi.biYPelsPerMeter = 0;
	bi.biClrUsed = 0;
	bi.biClrImportant = 0;

	DWORD dwBmpSize = ((bmpMem.bmWidth * bi.biBitCount + 31) / 32) * 4 * bmpMem.bmHeight;
	HGLOBAL hDIB = GlobalAlloc(GHND, dwBmpSize);
	unsigned char* lpbitmap = (unsigned char*)GlobalLock(hDIB);

	int irtn = GetDIBits(hMemDC, hBitmap, 0,
		(UINT)bmpMem.bmHeight,
		lpbitmap,
		(BITMAPINFO*)&bi, DIB_RGB_COLORS);
	bmclock = { lpbitmap, bi.biWidth, bi.biHeight, false, {0, 0}, {0, 0} };

	ScanBitmapBlocks(bmclock);

	if (bmclock.hitanchor) {
		BmGetAreaData(bmclock);
	}
	GlobalUnlock(hDIB);
	GlobalFree(hDIB);

	DeleteObject(hOldBitmap);
	ReleaseDC(hWndHit, hHitDC);
	ReleaseDC(NULL, hMemDC);
	DeleteDC(hMemDC);
	return 0;
}

int WriteOutputBitmap()
{
	//GlobalAlloc(GPTR, hBitmap);
	// maybe worth checking these are positive values
/*
	HANDLE hFile = CreateFile(L"C:\\Temp\\test.bmp",
		GENERIC_WRITE,
		0,
		NULL,
		CREATE_ALWAYS,
		FILE_ATTRIBUTE_NORMAL, NULL);

	// Add the size of the headers to the size of the bitmap to get the total file size.
	DWORD dwSizeofDIB = dwBmpSize + sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);

	// Offset to where the actual bitmap bits start.
	bmfHeader.bfOffBits = (DWORD)sizeof(BITMAPFILEHEADER) + (DWORD)sizeof(BITMAPINFOHEADER);

	// Size of the file.
	bmfHeader.bfSize = dwSizeofDIB;

	// bfType must always be BM for Bitmaps.
	bmfHeader.bfType = 0x4D42; // BM.
	DWORD dwWrite;
	WriteFile(hFile, (LPSTR)&bmfHeader, sizeof(BITMAPFILEHEADER), &dwWrite, NULL);
	WriteFile(hFile, (LPSTR)&bi, sizeof(BITMAPINFOHEADER), &dwWrite, NULL);
	WriteFile(hFile, (LPSTR)lpbitmap, dwBmpSize, &dwWrite, NULL);

	// Unlock and Free the DIB from the heap.
	GlobalUnlock(hDIB);
	GlobalFree(hDIB);
	CloseHandle(hFile);

	DeleteObject(hOldBitmap);
	ReleaseDC(hWndHit, hHitDC);
	ReleaseDC(NULL, hMemDC);
	DeleteDC(hMemDC);
*/
	return 0;
}

BOOL RunMonitorenumproc(
	HMONITOR hMon,
	HDC unnamedParam2,
	LPRECT unnamedParam3,
	LPARAM unnamedParam4
) {
	if (hMon) {
		MONITORINFO infoMon = { 0 };
		GetMonitorInfo(hMon, &infoMon);
		std::wcout << "Monitor: " << infoMon.rcWork.left << L":" << infoMon.rcWork.top
			<< "x" << infoMon.rcWork.right << L":" << infoMon.rcWork.bottom << std::endl;
		SnapWindow((HWND)hMon);
	}
	return TRUE;
}
int ShowMonitors()
{
	EnumDisplayMonitors(NULL, NULL, RunMonitorenumproc, NULL);
	return 0;
}
int main()
{
	_setmode(_fileno(stdout), _O_WTEXT);
	std::wcout << L"Start Windows Graphics\n";

	//HWND hWndCmd = GetConsoleWindow();
	//ShowWindow(hWndCmd, SW_HIDE);
	//LayoutWindows();
	SnapWindow(HWND_DESKTOP);
	SnapScreen();

	//ShowMonitors();

	//ShowWindow(hWndCmd, SW_SHOW);
}

// Run program: Ctrl + F5 or Debug > Start Without Debugging menu
// Debug program: F5 or Debug > Start Debugging menu

// Tips for Getting Started: 
//   1. Use the Solution Explorer window to add/manage files
//   2. Use the Team Explorer window to connect to source control
//   3. Use the Output window to see build output and other messages
//   4. Use the Error List window to view errors
//   5. Go to Project > Add New Item to create new code files, or Project > Add Existing Item to add existing code files to the project
//   6. In the future, to open this project again, go to File > Open > Project and select the .sln file
