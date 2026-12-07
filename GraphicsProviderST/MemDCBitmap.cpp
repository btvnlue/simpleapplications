#include "MemDCBitmap.h"

MemDCBitmap* MemDCBitmap::CreateDCBitmap(HWND hwnd)
{
	MemDCBitmap* self = NULL;
	if (hwnd) {
		self = new MemDCBitmap();
		self->_CreateDCBitmap(hwnd);
	}

	return self;
}

int MemDCBitmap::_CreateDCBitmap(HWND hwnd) {
	hWnd = hwnd;
	GetClientRect(hwnd, &rcWnd);
	HDC hdc = GetDC(hwnd);
	if (hdc) {
		hMemDC = CreateCompatibleDC(hdc);
		BITMAPINFO bmif{};
		//HBITMAP hbcdc = (HBITMAP)GetCurrentObject(hdc, OBJ_BITMAP);
		//SIZE bmsz{};
		//BOOL btn;
		//btn = GetBitmapDimensionEx(hbcdc, &bmsz);
		//int rtn = GetDIBits(hdc, hbcdc, 0, rcwnd.bottom - rcwnd.top, NULL, (LPBITMAPINFO) & bmif, DIB_RGB_COLORS);
		//int xx = GetDeviceCaps(hdc, LOGPIXELSX);
		//int yy = GetDeviceCaps(hdc, LOGPIXELSY);

		//HBITMAP hbNew = CreateCompatibleBitmap(hdc, rcwnd.right - rcwnd.left, rcwnd.bottom - rcwnd.top);
		bmif.bmiHeader.biCompression = BI_RGB;
		bmif.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
		bmif.bmiHeader.biWidth = rcWnd.right - rcWnd.left;
		bmif.bmiHeader.biWidth -= bmif.bmiHeader.biWidth < 200 ? 0 : 200;
		bmif.bmiHeader.biHeight = rcWnd.bottom - rcWnd.top;
		bmif.bmiHeader.biHeight -= bmif.bmiHeader.biHeight < 200 ? 0 : 200;
		bmif.bmiHeader.biPlanes = 1;
		bmif.bmiHeader.biBitCount = 32;
		bmif.bmiHeader.biCompression = BI_RGB;
		bmif.bmiHeader.biSizeImage = 0;
		bmif.bmiHeader.biXPelsPerMeter = 0;
		bmif.bmiHeader.biYPelsPerMeter = 0;
		bmif.bmiHeader.biClrUsed = 0;
		bmif.bmiHeader.biClrImportant = 0;

		width = bmif.bmiHeader.biWidth;
		height = bmif.bmiHeader.biHeight;

		HBITMAP hbNew = CreateDIBSection(hdc, (LPBITMAPINFO)&bmif, DIB_RGB_COLORS, (void**)&bmBuf, NULL, 0);
		if (hbNew) {
			hBitmap = hbNew;
			HBITMAP hbori = (HBITMAP)SelectObject(hMemDC, hbNew);
			if (hbori) {
				DeleteObject(hbori);
			}
		}

		ReleaseDC(hwnd, hdc);
	}

	return 0;
}

long CalcProviderShift(long ww, long hh, long xx, long yy)
{
	long line = hh - yy - 1;
	long shift = line * ww + xx;
	shift *= 4;

	return shift;
}

int MemDCBitmap::SetPixel(int xx, int yy, int color)
{
	POINT cpnt = { xx, yy };
	int shift = CalcProviderShift(width, height, xx, yy);
	(*(unsigned long*)(bmBuf + shift)) = color;

	return 0;
}

HBITMAP MemDCBitmap::GetHBitmap()
{
	return hBitmap;
}

HDC MemDCBitmap::GetMemDC()
{
	return hMemDC;
}
unsigned long MemDCBitmap::GetPixel(int xx, int yy)
{
	int shift = CalcProviderShift(width, height, xx, yy);
	unsigned long ppx = (*(unsigned long*)(bmBuf + shift));
	ppx &= 0xffffff;
	return ppx;
}
