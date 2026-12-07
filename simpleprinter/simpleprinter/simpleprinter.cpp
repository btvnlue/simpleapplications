// simpleprinter.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <iostream>
#include <Windows.h>
#include <io.h>
#include <fcntl.h>

int EnumPrintsers()
{
	DWORD dwNeeded, dwReturned;
	DWORD dwSize = 0;
	HANDLE hPrinter = NULL;
	PRINTER_INFO_2* pPrinterInfo2 = NULL;
	PRINTER_INFO_1* pPrinterInfo1 = NULL;

	// Open the default printer
	/* if (!OpenPrinter(NULL, &hPrinter, NULL))
	{
		std::cerr << "Failed to open printer." << std::endl;
		return 1;
	}
	*/

	// Get the size of the printer info1 structure
	EnumPrinters(PRINTER_ENUM_LOCAL, NULL, 1, NULL, 0, &dwNeeded, &dwReturned);
	pPrinterInfo1 = (PRINTER_INFO_1*)malloc(dwNeeded);

	if (pPrinterInfo1 == NULL)
	{
		std::cerr << "Failed to allocate memory for printer info." << std::endl;
		//ClosePrinter(hPrinter);
		return 1;
	}

	// Enumerate printers
	if (EnumPrinters(PRINTER_ENUM_LOCAL, NULL, 1, (LPBYTE)pPrinterInfo1, dwNeeded, &dwSize, &dwReturned))
	{
		for (DWORD i = 0; i < dwReturned; i++)
		{
			std::wcout << L"Printer Name [Info1]: " << std::wstring(pPrinterInfo1[i].pName) << std::endl;
		}
	}
	else
	{
		std::cerr << "Failed to enumerate printers." << std::endl;
		free(pPrinterInfo1);
		//ClosePrinter(hPrinter);
		return 1;
	}
	free(pPrinterInfo1);

	// Get the size of the printer info structure
	EnumPrinters(PRINTER_ENUM_LOCAL | PRINTER_ENUM_FAVORITE, NULL, 2, NULL, 0, &dwNeeded, &dwReturned);
	pPrinterInfo2 = (PRINTER_INFO_2*)malloc(dwNeeded);

	if (pPrinterInfo2 == NULL)
	{
		std::cerr << "Failed to allocate memory for printer info." << std::endl;
		//ClosePrinter(hPrinter);
		return 1;
	}

	// Enumerate printers
	if (EnumPrinters(PRINTER_ENUM_LOCAL | PRINTER_ENUM_FAVORITE, NULL, 2, (LPBYTE)pPrinterInfo2, dwNeeded, &dwSize, &dwReturned))
	{
		for (DWORD i = 0; i < dwReturned; i++)
		{
			std::wcout << L"Printer Name [Info2]: " << pPrinterInfo2[i].pPrinterName << std::endl;
		}
	}
	else
	{
		std::cerr << "Failed to enumerate printers." << std::endl;
		free(pPrinterInfo2);
		//ClosePrinter(hPrinter);
		return 1;
	}

	free(pPrinterInfo2);
	//ClosePrinter(hPrinter);
	return 0;
}

int main()
{
	int ret;
	ret = SetConsoleCP(CP_UTF8);
	ret = SetConsoleOutputCP(CP_UTF8);
	ret = _setmode(_fileno(stdout), _O_U16TEXT);
	ret = EnumPrintsers();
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
