#pragma once

#include <Windows.h>

class MemDCBitmap
{
	RECT rcWnd;
	HWND hWnd;
	HDC hMemDC;
	unsigned char* bmBuf;

	int _CreateDCBitmap(HWND hwnd);

public:
	unsigned long width;
	unsigned long height;
	HBITMAP hBitmap;

	static MemDCBitmap* CreateDCBitmap(HWND hwnd);
	int SetPixel(int xx, int yy, int color);
	HBITMAP GetHBitmap();
	HDC GetMemDC();
	unsigned long GetPixel(int xx, int yy);
};

