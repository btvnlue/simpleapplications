// GraphicsRecieverST.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <iostream>
#include <Windows.h>

struct ScreenData
{
	unsigned long width;
	unsigned long height;
	unsigned long size;
	HLOCAL hMem;
	unsigned char* pmem;
	int magicvalid;
	int startx;
	int starty;
};

struct BlockData
{
	unsigned long width;
	unsigned long height;
	int startpixel;
	int size;
	unsigned char* data;
	HLOCAL hmem;
	int page;
	int currpage;
	int complete;
};

int SaveBmpFile(ScreenData* scr)
{
	BITMAPFILEHEADER   bmfHeader;
	BITMAPINFOHEADER   bi;

	bi.biSize = sizeof(BITMAPINFOHEADER);
	bi.biWidth = scr->width;
	bi.biHeight = scr->height;
	bi.biPlanes = 1;
	bi.biBitCount = 32;
	bi.biCompression = BI_RGB;
	bi.biSizeImage = 0;
	bi.biXPelsPerMeter = 0;
	bi.biYPelsPerMeter = 0;
	bi.biClrUsed = 0;
	bi.biClrImportant = 0;

	HANDLE hFile = CreateFile(L"C:\\Temp\\test.bmp",
		GENERIC_WRITE,
		0,
		NULL,
		CREATE_ALWAYS,
		FILE_ATTRIBUTE_NORMAL, NULL);

	// Add the size of the headers to the size of the bitmap to get the total file size.
	DWORD dwSizeofDIB = scr->size + sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);

	// Offset to where the actual bitmap bits start.
	bmfHeader.bfOffBits = (DWORD)sizeof(BITMAPFILEHEADER) + (DWORD)sizeof(BITMAPINFOHEADER);

	// Size of the file.
	bmfHeader.bfSize = dwSizeofDIB;

	// bfType must always be BM for Bitmaps.
	bmfHeader.bfType = 0x4D42; // BM.
	DWORD dwWrite;
	WriteFile(hFile, (LPSTR)&bmfHeader, sizeof(BITMAPFILEHEADER), &dwWrite, NULL);
	WriteFile(hFile, (LPSTR)&bi, sizeof(BITMAPINFOHEADER), &dwWrite, NULL);
	WriteFile(hFile, (LPSTR)scr->pmem, scr->size, &dwWrite, NULL);

	CloseHandle(hFile);

	return 0;
}

int SnapScreen(ScreenData* outData)
{
	//HDC hHitDC = GetDC(NULL);
	RECT rectWnd;
	HWND hDesk = GetDesktopWindow();
	GetWindowRect(hDesk, &rectWnd);
	GetClientRect(hDesk, &rectWnd);
	//HDC hHitDC = GetDCEx(hDesk, NULL, DCX_WINDOW);
	HDC hHitDC = CreateDC(L"DISPLAY", NULL, NULL, NULL);
	HDC hMemDC = CreateCompatibleDC(hHitDC);

	//int xx = GetDeviceCaps(hHitDC, HORZRES);
	//int yy = GetDeviceCaps(hHitDC, VERTRES);

	int xshift = GetSystemMetrics(SM_XVIRTUALSCREEN);
	int yshift = GetSystemMetrics(SM_YVIRTUALSCREEN);
	int ww = GetSystemMetrics(SM_CXVIRTUALSCREEN);
	int hh = GetSystemMetrics(SM_CYVIRTUALSCREEN);

	rectWnd.left = 0;
	rectWnd.right = ww;
	rectWnd.top = 0;
	rectWnd.bottom = hh;

	outData->width = ww;
	outData->height = hh;

	HBITMAP hBitmap = CreateCompatibleBitmap(hHitDC, rectWnd.right, rectWnd.bottom);
	HBITMAP hOldBitmap = (HBITMAP)SelectObject(hMemDC, hBitmap);
	//SetStretchBltMode(hHitDC, HALFTONE);
	//StretchBlt(hMemDC, 0, 0, rectWnd.right, rectWnd.bottom, hHitDC, 0, 0, ww, hh, SRCCOPY);
	BitBlt(hMemDC, 0, 0, rectWnd.right, rectWnd.bottom, hHitDC, xshift, yshift, SRCCOPY | CAPTUREBLT);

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
	outData->size = dwBmpSize;

	HGLOBAL hDIB = GlobalAlloc(GHND, dwBmpSize);
	if (hDIB) {
		unsigned char* lpbitmap = (unsigned char*)GlobalLock(hDIB);

		int irtn = GetDIBits(hMemDC, hBitmap, 0,
			(UINT)bmpMem.bmHeight,
			lpbitmap,
			(BITMAPINFO*)&bi, DIB_RGB_COLORS);

		if (outData->pmem == NULL) {
			HANDLE hheap = GetProcessHeap();

			HLOCAL hloc = LocalAlloc(LHND, dwBmpSize);
			if (hloc) {
				outData->pmem = (unsigned char*)LocalLock(hloc);
				memcpy_s(outData->pmem, dwBmpSize, lpbitmap, dwBmpSize);
				LocalUnlock(outData->hMem);
			}
		}

		SaveBmpFile(outData);
		GlobalUnlock(hDIB);
		GlobalFree(hDIB);
	}

	//DeleteObject(hOldBitmap);
	ReleaseDC(NULL, hHitDC);
	ReleaseDC(NULL, hMemDC);
	DeleteDC(hMemDC);
	return 0;
}

int SnapScreenHeap(ScreenData* outData)
{
	//HDC hHitDC = GetDC(NULL);
	RECT rectWnd;
	HWND hDesk = GetDesktopWindow();
	GetWindowRect(hDesk, &rectWnd);
	GetClientRect(hDesk, &rectWnd);
	//HDC hHitDC = GetDCEx(hDesk, NULL, DCX_WINDOW);
	HDC hHitDC = CreateDC(L"DISPLAY", NULL, NULL, NULL);
	HDC hMemDC = CreateCompatibleDC(hHitDC);

	//int xx = GetDeviceCaps(hHitDC, HORZRES);
	//int yy = GetDeviceCaps(hHitDC, VERTRES);

	int xshift = GetSystemMetrics(SM_XVIRTUALSCREEN);
	int yshift = GetSystemMetrics(SM_YVIRTUALSCREEN);
	int ww = GetSystemMetrics(SM_CXVIRTUALSCREEN);
	int hh = GetSystemMetrics(SM_CYVIRTUALSCREEN);

	rectWnd.left = 0;
	rectWnd.right = ww;
	rectWnd.top = 0;
	rectWnd.bottom = hh;

	outData->width = ww;
	outData->height = hh;

	HBITMAP hBitmap = CreateCompatibleBitmap(hHitDC, rectWnd.right, rectWnd.bottom);
	HBITMAP hOldBitmap = (HBITMAP)SelectObject(hMemDC, hBitmap);
	//SetStretchBltMode(hHitDC, HALFTONE);
	//StretchBlt(hMemDC, 0, 0, rectWnd.right, rectWnd.bottom, hHitDC, 0, 0, ww, hh, SRCCOPY);
	BitBlt(hMemDC, 0, 0, rectWnd.right, rectWnd.bottom, hHitDC, xshift, yshift, SRCCOPY | CAPTUREBLT);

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
	outData->size = dwBmpSize;

	//HGLOBAL hDIB = GlobalAlloc(GHND, dwBmpSize);
	HANDLE hheap = GetProcessHeap();
	if (hheap) {
		unsigned char* lpbitmap = (unsigned char*)HeapAlloc(hheap, HEAP_ZERO_MEMORY, dwBmpSize);

		int irtn = GetDIBits(hMemDC, hBitmap, 0,
			(UINT)bmpMem.bmHeight,
			lpbitmap,
			(BITMAPINFO*)&bi, DIB_RGB_COLORS);

		if (outData->pmem == NULL) {
			HANDLE hheap = GetProcessHeap();
			outData->pmem = (unsigned char*)HeapAlloc(hheap, HEAP_ZERO_MEMORY, dwBmpSize);
		}

		memcpy_s(outData->pmem, dwBmpSize, lpbitmap, dwBmpSize);

		SaveBmpFile(outData);
		HeapFree(hheap, 0, lpbitmap);
	}

	//DeleteObject(hOldBitmap);
	ReleaseDC(NULL, hHitDC);
	ReleaseDC(NULL, hMemDC);
	DeleteDC(hMemDC);
	return 0;
}

unsigned long GetScreenMemPixel(ScreenData* scr, int xx, int yy)
{
	unsigned long pcc;
	int shift = (scr->height - yy - 1) * scr->width + xx;
	shift *= 4;

	pcc = *((unsigned long*)(scr->pmem + shift));
	pcc &= 0xffffff;
	return pcc;
}

#define MAGIC_MARK_A 0x55aa55
#define MAGIC_MARK_B 0xaa55aa

int ValidateMagicBlock(ScreenData* scr, int xx, int yy)
{
	int rst = 0;
	int ppx;

	for (int ii = 0; ii < 4; ii++)
	{
		ppx = GetScreenMemPixel(scr, xx + ii * 2, yy);
		rst += ppx == MAGIC_MARK_A ? 0 : 1;
		ppx = GetScreenMemPixel(scr, xx + ii * 2 + 1, yy);
		rst += ppx == MAGIC_MARK_B ? 0 : 1;
	}

	return rst;
}
int SeekMagicLocation(ScreenData* scr)
{
	unsigned long pdd;
	//scr->pmem = (unsigned char*)LocalLock(scr->hMem);
	int keepseek = 1;
	unsigned long xx, yy;
	int rst;

	xx = 0;
	yy = 0;
	scr->magicvalid = 0;
	scr->startx = 0;
	scr->starty = 0;

	while (keepseek)
	{
		pdd = GetScreenMemPixel(scr, xx, yy);
		if (pdd == MAGIC_MARK_A) {
			std::cout << "found A @ (" << xx << "," << yy << ")" << std::endl;
			rst = ValidateMagicBlock(scr, xx, yy);
			if (rst == 0) {
				keepseek = 0;
				scr->magicvalid = 1;
				scr->startx = xx;
				scr->starty = yy;
			}
		}

		xx++;
		if (xx >= scr->width) {
			yy++;
			xx = 0;
			if (yy >= scr->height) {
				xx = 0;
				yy = 0;
				keepseek = 0;
			}
		}
	}
	//LocalUnlock(scr->hMem);
	return scr->magicvalid;
}

int UpdateScreenBlock(ScreenData* scr, BlockData* blk)
{
	blk->width = GetScreenMemPixel(scr, scr->startx + 8, scr->starty);
	blk->height = GetScreenMemPixel(scr, scr->startx + 9, scr->starty);
	blk->page = GetScreenMemPixel(scr, scr->startx + 10, scr->starty);
	blk->startpixel = 32;
	blk->complete = GetScreenMemPixel(scr, scr->startx + 11, scr->starty);
	return 0;
}

int LoadBlockData(ScreenData* scr, BlockData* blk)
{
	HANDLE hheap = GetProcessHeap();
	if (blk->data) {
		HeapFree(hheap, 0, blk->data);
		blk->data = NULL;
	}

	blk->size = blk->width * blk->height;
	blk->size -= blk->startpixel;
	blk->size *= 3;

	if (blk->data == NULL) {
		blk->data = (unsigned char*)HeapAlloc(hheap, HEAP_ZERO_MEMORY, blk->size);
	}

	int keeprun = 1;
	unsigned long px = blk->startpixel;
	unsigned long py = 0;
	int pxdata;
	int ppos = 0;

	while (keeprun) {
		pxdata = GetScreenMemPixel(scr, scr->startx + px, scr->starty + py);
		blk->data[ppos] = (unsigned char)(pxdata & 0xff);
		blk->data[ppos+1] = (unsigned char)((pxdata >> 8) & 0xff);
		blk->data[ppos+2] = (unsigned char)((pxdata >> 16) & 0xff);

		ppos+=3;
		px++;
		if (px >= blk->width) {
			py++;
			px = 0;
			if (py >= blk->height) {
				px = 0;
				py = 0;
				keeprun = 0;
			}
		}
	}
	return 0;
}

int SeekBlockDataTag(BlockData* blk, int pos)
{
	int keepseek = 1;
	int shift = 0;
	int rst = pos;

	while (keepseek) {
		if ((blk->data[pos + shift] == 0xEE) && (blk->data[pos + shift + 1]==0xAA) && (blk->data[pos+shift+2]==0xBB)) {
			keepseek = 0;
			rst = pos + shift;
		}
		else {
			shift++;
		}

		if (pos + shift > blk->size - 3) {
			keepseek = 0;
			rst = -1;
		}
	}

	return rst;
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

int ExtractBlockDataContent(BlockData* blk)
{
	WCHAR fname[] = L"C:\\Temp\\content.output.bin";
	WCHAR fullfname[MAX_PATH];

	swprintf_s(fullfname, L"%s.%d", fname, blk->page);

	HANDLE hFile = CreateFile(fullfname,
		GENERIC_WRITE,
		0,
		NULL,
		CREATE_ALWAYS,
		FILE_ATTRIBUTE_NORMAL, NULL);

	unsigned long pos = 0;
	int keeprun = 1;
	int curseq = 0;
	int rst;

	DWORD dwWrite;
	std::wcout << "output file: " << fullfname;
	while (keeprun) {
		if (blk->size < pos + sizeof(ViewDataFrame)) {
			keeprun = 0;
			std::cout << std::endl;
			std::cout << "no more frame: " << curseq << " - " << pos << "/" << blk->size << std::endl;
		}
		else {
			rst = SeekBlockDataTag(blk, pos);
			if (rst == -1) {
				keeprun = 0;
				std::cout << std::endl;
				std::cout << "no tag found: " << curseq << " - " << pos << "/" << blk->size << std::endl;
			}
			else {
				ViewDataFrame* pvdf;
				pos = rst;
				pvdf = reinterpret_cast<ViewDataFrame *>(blk->data + pos);
				if (pvdf->size <= sizeof(ViewDataFrame::data)) {
					curseq = pvdf->seq;
					WriteFile(hFile, pvdf->data, pvdf->size, &dwWrite, NULL);
					std::wcout << ".";
					pos += sizeof(ViewDataFrame);
				}
				else {
					pos++;
				}
			}
		}
	}

	CloseHandle(hFile);
	return 0;
}
int OutputBlockDataFile(BlockData* blk)
{
	WCHAR fname[] = L"C:\\Temp\\test.output.bin";
	HANDLE hFile = CreateFile(fname,
		GENERIC_WRITE,
		0,
		NULL,
		CREATE_ALWAYS,
		FILE_ATTRIBUTE_NORMAL, NULL);
	DWORD dwWrite;
	WriteFile(hFile, (LPSTR)blk->data, blk->size, &dwWrite, NULL);
	//WriteFile(hFile, (LPSTR)blk->data, 2000, &dwWrite, NULL);
	std::wcout << "output file: " << fname << ": " << dwWrite << std::endl;
	CloseHandle(hFile);
	if (dwWrite == 0) {
		DWORD lerr = GetLastError();
		std::cout << "output file error: " << lerr << std::endl;
	}
	return 0;
}

int SendNextCommand()
{
	INPUT keyin = { 0 };
	char nextcmd[] = "NEXT\r";

	std::cout << "send cmd: ";
	for (int ii = 0; nextcmd[ii]; ii++) {
		keyin.type = INPUT_KEYBOARD;
		keyin.ki.wVk = nextcmd[ii];
		keyin.ki.dwFlags = 0;
		SendInput(1, &keyin, sizeof(INPUT));
		Sleep(10);
		keyin.type = INPUT_KEYBOARD;
		//keyin.ki.wVk = nextcmd[ii];
		keyin.ki.dwFlags = KEYEVENTF_KEYUP;
		SendInput(1, &keyin, sizeof(INPUT));
		Sleep(10);
		std::cout << nextcmd[ii];
	}
	std::cout << std::endl;

	return 0;
}
int main()
{
	int rst;
	ScreenData srcd = { 0 };
	BlockData block = { 0 };
	block.currpage = 999;
	int keeprun = 1;
	int nextcnt = 0;

	while (keeprun) {

		SnapScreenHeap(&srcd);
		rst = SeekMagicLocation(&srcd);
		if (rst) {
			UpdateScreenBlock(&srcd, &block);
			if (block.complete) {
				std::cout << "block completed. wait next session..." << std::endl;
				Sleep(3000);
			}
			else {
				if (block.currpage == block.page) {
					std::cout << "block page same: [" << block.page << "] waiting updates..." << std::endl;
					if (nextcnt > 0) {
						nextcnt--;
						Sleep(100);
					}
					else {
						SendNextCommand();
						nextcnt = 30;
						Sleep(100);
					}
				}
				else {
					block.currpage = block.page;
					std::cout << "block: (" << block.width << "x" << block.height << ") size: " << block.size << " page: " << block.page << std::endl;
					LoadBlockData(&srcd, &block);

					OutputBlockDataFile(&block);
					ExtractBlockDataContent(&block);
					nextcnt = 0;
				}
			}
		}
		else {
			std::cout << "no snap wnd found: waiting updates..." << std::endl;
			Sleep(3000);
		}
	}

	if (srcd.pmem) {
		HANDLE hheap = GetProcessHeap();
		HeapFree(hheap, 0, srcd.pmem);
		srcd.pmem = NULL;
	}

	if (block.data) {
		HANDLE hheap = GetProcessHeap();
		HeapFree(hheap, 0, block.data);
		block.data = NULL;
	}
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
