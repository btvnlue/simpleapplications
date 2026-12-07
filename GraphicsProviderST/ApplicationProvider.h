#pragma once

#include <Windows.h>

#define WM_U_INITIALIZEWND  (WM_USER + 0x111)
#define WM_U_LOADSCREEN (WM_USER + 0x112)
#define WM_U_NEXTSCREEN (WM_USER + 0x113)

class MemDCBitmap;

struct EntireDataBlock
{
	WCHAR filename[MAX_PATH];
	unsigned long long size;
	unsigned long long currpos;
};

class ApplicationProvider
{
	HWND hWnd;
	int _CreateApplicationProvider(HWND hwnd);
	int viewbytesize;
	int datastartpixel;
	int viewbyteshift;
	EntireDataBlock edblock;
	char command[200];
	int cmdpos;
public:
	int page_no;
	MemDCBitmap* bitmap;
	static ApplicationProvider* CreateApplicationProvider(HWND hwnd);
	int InitializeApplication();
	HDC GetMemDC();
	int CleanupBackground();
	int SetupBlockView();
	int SetViewByte(int shift, unsigned char byte);
	int SetViewBuffer(int shift, unsigned char* buf, int size);
	int FillViewData();
	int SendBlockViewData(unsigned char* buf, int size);
	int GetOpenFilename();
	int PutInputKey(char keycode);
	int ProcessCommand(char* cmd);
};

