#include "DllMain.h"
#include <cstring>

namespace Base
{
	namespace Utils
	{
		PBYTE FindPattern(const char* pszModuleName, const char* pszSignature)
		{
			const HMODULE hModule = GetModuleHandleA(pszModuleName);
			if(!hModule || !pszSignature)
				return nullptr;

			auto PatternToByte = [](const char* pszPattern) -> std::vector<int>
			{
				std::vector<int> vBytes;
				char* pszStart = const_cast<char*>(pszPattern);
				char* pszEnd = pszStart + std::strlen(pszPattern);

				for(char* pszCurrent = pszStart; pszCurrent < pszEnd; ++pszCurrent)
				{
					if(*pszCurrent == '?')
					{
						++pszCurrent;
						if(*pszCurrent == '?')
							++pszCurrent;

						vBytes.push_back(-1);
					}
					else
					{
						vBytes.push_back((int)strtoul(pszCurrent, &pszCurrent, 16));
					}
				}

				return vBytes;
			};

			const PIMAGE_DOS_HEADER pDosHeader = (PIMAGE_DOS_HEADER)hModule;
			const PIMAGE_NT_HEADERS pNtHeaders = (PIMAGE_NT_HEADERS)((PBYTE)hModule + pDosHeader->e_lfanew);
			const DWORD dwSizeOfImage = pNtHeaders->OptionalHeader.SizeOfImage;
			const std::vector<int> vPatternBytes = PatternToByte(pszSignature);
			PBYTE pbScanBytes = (PBYTE)hModule;
			const size_t uPatternSize = vPatternBytes.size();
			const int* pPatternData = vPatternBytes.data();

			if(!uPatternSize || dwSizeOfImage <= uPatternSize)
				return nullptr;

			for(DWORD i = 0; i < dwSizeOfImage - uPatternSize; ++i)
			{
				bool bFound = true;

				for(size_t j = 0; j < uPatternSize; ++j)
				{
					if(pbScanBytes[i + j] != pPatternData[j] && pPatternData[j] != -1)
					{
						bFound = false;
						break;
					}
				}

				if(bFound)
					return &pbScanBytes[i];
			}

			return nullptr;
		}

		ULONG PatternSearch(std::string sModuleName, PBYTE pbPattern, std::string sMask,
			ULONG uCodeBase, ULONG uSizeOfCode)
		{
			BOOL bPatternDidMatch = FALSE;
			HMODULE hModule = GetModuleHandle(sModuleName.c_str());

			if (!hModule)
				return 0x0;

			PIMAGE_DOS_HEADER pDsHeader = PIMAGE_DOS_HEADER(hModule);
			PIMAGE_NT_HEADERS pPeHeader = PIMAGE_NT_HEADERS(LONG(hModule) + pDsHeader->e_lfanew);
			PIMAGE_OPTIONAL_HEADER pOptionalHeader = &pPeHeader->OptionalHeader;

			if (uCodeBase == 0x0)
				uCodeBase = (ULONG)hModule + pOptionalHeader->BaseOfCode;

			if (uSizeOfCode == 0x0)
				uSizeOfCode = pOptionalHeader->SizeOfCode;

			ULONG uArraySize = sMask.length();

			if (!uCodeBase || !uSizeOfCode || !uArraySize)
				return 0x0;

			for (size_t i = uCodeBase; i <= uCodeBase + uSizeOfCode; i++)
			{
				for (size_t t = 0; t < uArraySize; t++)
				{
					if (*((PBYTE)i + t) == pbPattern[t] || sMask.c_str()[t] == '?')
						bPatternDidMatch = TRUE;

					else
					{
						bPatternDidMatch = FALSE;
						break;
					}
				}

				if (bPatternDidMatch)
					return i;
			}

			return 0x0;
		}

		HMODULE GetModuleHandleSafe(const char* pszModuleName)
		{
			HMODULE hmModuleHandle = NULL;

			do
			{
				hmModuleHandle = GetModuleHandle(pszModuleName);
				Sleep(1);
			} while (hmModuleHandle == NULL);

			return hmModuleHandle;
		}

	}

#ifdef DEBUGMODE
	namespace Debug
	{
		bool AttachDebugConsole(void)
		{
			FILE* g_pConStream;

			if (!AttachConsole(ATTACH_PARENT_PROCESS))
			{
				if (!AllocConsole())
					return false;
			}

			if (!SetConsoleTitle("DebugMessages"))
				return false;

			errno_t err = freopen_s(&g_pConStream, "CONOUT$", "w", stdout);

			if (err != 0)
				return false;

			return true;
		}
		void LOG(const char* output)
		{
			printf(output);
			printf("\n");
		}
	}
#endif
}