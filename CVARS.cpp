#include "DllMain.h"

cCVARS g_CVARS;

std::string CvarNames[MAX_CVARS];

void cCVARS::Init(HMODULE hinstDLL)
{
	GetModuleFileName(hinstDLL, szIniFilePath, 2048);

	for(int i = strlen(szIniFilePath); i > 0; i--)
	{
		if(szIniFilePath[i] == '\\')
		{
			szIniFilePath[i + 1] = 0;
			break;
		}
	}

	for(int i = 0; i < MAX_CVARS; i++)
	{
		char szName[10];
		sprintf(szName, /*[var%i]*/XorStr<0xC0, 8, 0x685B0EEB>("\x9B\xB7\xA3\xB1\xE1\xAC\x9B" + 0x685B0EEB).s, i);
		CvarNames[i] = szName;
	}
}

static bool ParseConfigValue(const std::string& sContent, const char* pszVarName, float& fOut)
{
	char szKey[16];
	sprintf(szKey, "%s=", pszVarName);

	size_t iPos = sContent.find(szKey);
	if(iPos == std::string::npos)
		return false;

	fOut = (float)atof(sContent.c_str() + iPos + strlen(szKey));
	return true;
}

static float FindVarValueLegacy(const char* szTextArray, const char* pszVarName)
{
	int iLen = strlen(pszVarName) - 1;

	for(int i = 0; i < (int)strlen(szTextArray); i++)
	{
		if(szTextArray[i] == pszVarName[0])
		{
			bool bSkipThis = false;

			for(int i2 = 1; i2 <= iLen; i2++)
			{
				if(szTextArray[i + i2] != pszVarName[i2])
				{
					bSkipThis = true;
					break;
				}
			}

			if(bSkipThis)
				continue;

			return (float)atof(&szTextArray[i + iLen + 1]);
		}
	}

	return 0.0f;
}

void cCVARS::HandleConfig(const char* pszConfigName, int iType)
{
	char szConfigDir[2048];
	sprintf(szConfigDir, "%sconfigs\\", szIniFilePath);
	CreateDirectoryA(szConfigDir, NULL);

	char szFilePath[2048];
	sprintf(szFilePath, "%s%s", szConfigDir, pszConfigName);

	if(iType == SaveConfig)
	{
		std::ofstream fOut(szFilePath, std::ios::out | std::ios::trunc);
		if(!fOut.is_open())
			return;

#ifdef DEBUGMODE
		Base::Debug::LOG("");
		Base::Debug::LOG("Settings Saved!");
		Base::Debug::LOG("");
#endif

		for(int varindex = 0; varindex < MAX_CVARS; varindex++)
		{
			fOut << CvarNames[varindex].data() << "=" << CvarList[varindex] << "\n";

#ifdef DEBUGMODE
			char szLog[256];
			sprintf(szLog, "%s =  %f", CvarNames[varindex].data(), CvarList[varindex]);
			Base::Debug::LOG(szLog);
#endif
		}

#ifdef DEBUGMODE
		Base::Debug::LOG("");
#endif
	}
	else if(iType == LoadConfig)
	{
		std::string sLoadResponse;

		std::ifstream fIn(szFilePath);
		if(fIn.is_open())
		{
			std::ostringstream ss;
			ss << fIn.rdbuf();
			sLoadResponse = ss.str();
		}

		if(sLoadResponse.empty())
		{
			char szLegacyPath[2048];
			sprintf(szLegacyPath, "%s%s", szIniFilePath, pszConfigName);

			std::ifstream fLegacy(szLegacyPath);
			if(fLegacy.is_open())
			{
				std::ostringstream ss;
				ss << fLegacy.rdbuf();
				sLoadResponse = ss.str();
			}
		}

		if(sLoadResponse.empty())
			return;

#ifdef DEBUGMODE
		Base::Debug::LOG("");
		Base::Debug::LOG("Settings Loaded!");
		Base::Debug::LOG("");
#endif

		bool bUseLegacyFormat = sLoadResponse.find('=') == std::string::npos;

		for(int varindex = 0; varindex < MAX_CVARS; varindex++)
		{
			float fValue = 0.0f;
			bool bFound = false;

			if(bUseLegacyFormat)
			{
				fValue = FindVarValueLegacy(sLoadResponse.data(), CvarNames[varindex].data());
				bFound = sLoadResponse.find(CvarNames[varindex].data()) != std::string::npos;
			}
			else
				bFound = ParseConfigValue(sLoadResponse, CvarNames[varindex].data(), fValue);

			if(bFound)
				CvarList[varindex] = fValue;

#ifdef DEBUGMODE
			char szLog[256];
			sprintf(szLog, "%s =  %f", CvarNames[varindex].data(), CvarList[varindex]);
			Base::Debug::LOG(szLog);
#endif
		}

#ifdef DEBUGMODE
		Base::Debug::LOG("");
#endif
	}
}
