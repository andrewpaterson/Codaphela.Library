#include <string.h>
#include <stdio.h>
#include "ArrayElementNotFound.h"
#include "StringHelper.h"
#include "FatFilenameHelper.h"


//The W65C816 has FatFilenameHelperW65C816.asm instead.
#ifndef __W65C816_ASSEMBLY__



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode GetFatLongNameForEntry(uint16* puiDest, char* szSource) noexcept
{
	size	i;
	size	uiLength;

	uiLength = StrLen(szSource);
	for (i = 0; i < uiLength; i++)
	{
		puiDest[i] = (uint16)szSource[i];
	}
	puiDest[i] = 0x0;

	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CompareFatShortName(char* szName1, char* szName2) noexcept
{
	return memcmp(szName1, szName2, 11) == 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CompareFatLongName(uint16* puiName1, uint16* puiName2) noexcept
{
	size	i;
	char	c1;
	char	c2;;

	for (i = 0; i <= FAT_MAX_FILENAME; i++)
	{
		c1 = toupper((char)puiName1[i]);
		c2 = toupper((char)puiName2[i]);
		if (c1 != c2)
		{
			return 0;
		}

		if (c1 == '\0')
		{
			return 1;
		}
	}
	return 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode MatchesFatFileName(bool* pbMatch, bool* pbUsingLFN, char* szConstructedShortFileName, uint16* puiTargetFileLongName, char* szCurrentLevelPath, uint16* auiLongFilename, uint8* auiShortName) noexcept
{
	bool		bLongFilename;
	bool		bMatch;
	char		szUpper[13];
	size		i;
	EFatCode	eShort;

	//The name is compared with each entry's long name as well as its short one, whatever the case (FAT's names don't
	//care about it): SONG.MOD finds the entry whose long name is Song.mod (its short name is SONG~1.MOD).
	eShort = GetFatShortNameForEntry(szConstructedShortFileName, szCurrentLevelPath, 1);
	if (GetFatLongNameForEntry(puiTargetFileLongName, szCurrentLevelPath) == FAT_INVALID_FILENAME)
	{
		return FAT_INVALID_FILENAME;
	}
	bLongFilename = true;
	if (eShort == FAT_INVALID_FILENAME)
	{
		//A name that is a short name but for its case is that short name (FAT's names don't care about case): it is made
		//from the name in upper case.  Otherwise no short name is made: one of zeros never matches an entry (a zero
		//first character ends the directory).
		for (i = 0; (i < 12) && (szCurrentLevelPath[i] != '\0'); i++)
		{
			szUpper[i] = (char)toupper(szCurrentLevelPath[i]);
		}
		szUpper[i] = '\0';
		if ((szCurrentLevelPath[i] != '\0') || (GetFatShortNameForEntry(szConstructedShortFileName, szUpper, 1) != FAT_SUCCESS))
		{
			memset(szConstructedShortFileName, 0, 11);
		}
	}
	bMatch = CompareFatLongName(puiTargetFileLongName, auiLongFilename) || CompareFatShortName(szConstructedShortFileName, (char*)auiShortName);

	*pbUsingLFN = bLongFilename;
	*pbMatch = bMatch;
	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode GetFatShortNameForEntry(char* szDest, const char* szSource, bool bLFNDisabled) noexcept
{
	char	szName[13];
	bool	bUppercase;
	size	uiDotIndex;
	size	uiLength;
	size	i;
	uint8	c;
	bool	bLFN;

	bUppercase = false;
	if (!bLFNDisabled)
	{
		bLFN = false;

		uiLength = StrLen(szSource);
		uiDotIndex = FindCharIndex('.', szSource, 0);

		if (uiDotIndex == ARRAY_ELEMENT_NOT_FOUND && uiLength > 8)
		{
			bLFN = true;
		}

		if (uiDotIndex != ARRAY_ELEMENT_NOT_FOUND)
		{
			if (uiDotIndex == 0 || uiDotIndex > 8 || (uiLength - uiDotIndex) > 4)
			{
				bLFN = true;
			}
			if (FindCharIndex('.', szSource, uiDotIndex + 1) != ARRAY_ELEMENT_NOT_FOUND)
			{
				bLFN = true;
			}
		}
		else
		{
			if (uiLength > 8)
			{
				bLFN = true;
			}
		}

		if (!bLFN)
		{
			for (i = 0; i < uiLength; i++)
			{
				if (szSource[i] == ' ' || szSource[i] != toupper(szSource[i]))
				{
					bLFN = true;
					break;
				}
			}
		}
		if (bLFN)
		{
			uiDotIndex = uiLength;
			for (i = uiLength - 1; i; i--)
			{
				if (szSource[i] == '.')
				{
					uiDotIndex = i;
					break;
				}
			}

			c = 0;
			for (i = 0; i < 8; i++)
			{
				while (c < uiDotIndex)
				{
					if (szSource[c] == ' ' || szSource[c] == '.')
					{
						c++;
					}
					else
					{
						break;
					}
				}
				if (c < uiDotIndex)
				{
					szName[i] = toupper(szSource[c++]);
				}
				else
				{
					szName[i] = ' ';
				}
			}

			c = (uint8)(uiDotIndex + 1);
			for (i = 8; i < 11; i++)
			{
				while (c < uiLength)
				{
					if (szSource[c] == ' ' || szSource[c] == '.')
					{
						c++;
					}
					else
					{
						break;
					}
				}
				if (c < uiLength)
				{
					szName[i] = toupper(szSource[c++]);
				}
				else
				{
					szName[i] = ' ';
				}
			}

			for (i = 0; i < 11; i++)
			{
				*szDest++ = szName[i];
			}

			return FAT_LFN_GENERATED;
		}
	}

	StrCpySafeStripSurroundingSpaces(szName, (char*)szSource, 12);

	uiLength = StrLen(szName);
	if (uiLength == 0 || uiLength > 12)
	{
		return FAT_INVALID_FILENAME;
	}

	uiDotIndex = FindCharIndex('.', szName, 0);

	if (uiDotIndex == ARRAY_ELEMENT_NOT_FOUND)
	{
		if (uiLength > 8)
		{
			return FAT_INVALID_FILENAME;
		}
	}
	else if (uiDotIndex == 0 || uiDotIndex > 8 || (uiLength - uiDotIndex - 1) > 3 ||
		FindCharIndex('.', szName, uiDotIndex + 1) != ARRAY_ELEMENT_NOT_FOUND)
	{
		return FAT_INVALID_FILENAME;
	}

	for (i = 0; i < 8; i++)
	{
		if (i < uiLength && i < uiDotIndex)
		{
			if (bLFNDisabled && (szName[i] != toupper(szName[i])))
			{
				bUppercase = true;
			}

			*szDest++ = toupper(szName[i]);
		}
		else
		{
			*szDest++ = ' ';
		}
	}

	for (i = 0; i < 3; i++)
	{
		if (uiDotIndex != ARRAY_ELEMENT_NOT_FOUND && uiDotIndex + 1 + i < uiLength)
		{
			if (bLFNDisabled && (szName[uiDotIndex + 1 + i] != toupper(szName[uiDotIndex + 1 + i])))
			{
				bUppercase = true;
			}

			*szDest++ = toupper(szName[uiDotIndex + 1 + i]);
		}
		else
		{
			*szDest++ = ' ';
		}
	}

	return bUppercase ? FAT_INVALID_FILENAME : FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ConvertFATShortInternalNameInto8Dot3Format(uint8* puiDest, const uint8* puiSource) noexcept
{
	if (*puiSource != FAT_KANJI_SKIP_ENTRY)
	{
		*puiDest++ = *puiSource++;
	}
	else
	{
		*puiDest++ = FAT_DELETED_ENTRY;
	}

	// if there's a second character...
	if (*puiSource != ' ')
	{
		*puiDest++ = *puiSource++;
		if (*puiSource != ' ')
		{
			*puiDest++ = *puiSource++;
			if (*puiSource != ' ')
			{
				*puiDest++ = *puiSource++;
				if (*puiSource != ' ')
				{
					*puiDest++ = *puiSource++;
					if (*puiSource != ' ')
					{
						*puiDest++ = *puiSource++;
						if (*puiSource != ' ')
						{
							*puiDest++ = *puiSource++;
							if (*puiSource != ' ')
							{
								*puiDest++ = *puiSource++;
							}
							else
							{
								puiSource++;
							}
						}
						else
						{
							puiSource += 0x2;
						}
					}
					else
					{
						puiSource += 0x3;
					}
				}
				else
				{
					puiSource += 0x4;
				}
			}
			else
			{
				puiSource += 0x5;
			}
		}
		else
		{
			puiSource += 0x6;
		}
	}
	else
	{
		puiSource += 0x7;
	}

	if (*puiSource != ' ')
	{
		*puiDest++ = '.';
		*puiDest++ = *puiSource++;
		if (*puiSource != ' ')
		{
			*puiDest++ = *puiSource++;
			if (*puiSource != ' ')
			{
				*puiDest++ = *puiSource;
			}
		}
	}
	*puiDest = '\0';
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ConstructFatLongFileNameFromShortName(uint16* auiLongFilename, char* szShortName, bool bLowercaseBase, bool bLowercaseExtension) noexcept
{
	size	i;
	size	uiResult;

	i = 0;
	for (uiResult = 0; uiResult < 8; uiResult++)
	{
		if (szShortName[uiResult] != ' ')
		{
			if (bLowercaseBase)
			{
				auiLongFilename[i] = tolower(szShortName[uiResult]);
			}
			else
			{
				auiLongFilename[i] = szShortName[uiResult];
			}
			i++;
		}
	}

	if (szShortName[8] != ' ')
	{
		auiLongFilename[i++] = '.';

		for (uiResult = 8; uiResult < 11; uiResult++)
		{
			if (szShortName[uiResult] != 0x20)
			{
				if (bLowercaseExtension)
				{
					auiLongFilename[i] = tolower(szShortName[uiResult]);
				}
				else
				{
					auiLongFilename[i] = szShortName[uiResult];
				}
				i++;
			}
		}
	}

	auiLongFilename[i] = 0x0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* StepPathOverSlash(const char* szPathName) noexcept
{
	if (szPathName)
	{
		if (szPathName[0] == '\\')
		{
			szPathName++;
		}
	}
	return szPathName;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* StepPathToSlash(const char* szPathName) noexcept
{
	while (*(--szPathName) != '\\');
	return szPathName;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CopyLongFilenameIntoString(char* szDestination, uint16* auiSource) noexcept
{
	size	uiIndex;

	if (szDestination[0] != '\0')
	{
		if (auiSource[0] != 0)
		{
			for (uiIndex = 0; uiIndex < 256; uiIndex++)
			{
				szDestination[uiIndex] = (char)auiSource[uiIndex];
				if (auiSource[uiIndex] == 0)
				{
					break;
				}
			}
		}
	}
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsIllegalFilenameCharacter(char c) noexcept
{
	size	uiIndex;

	if (c <= 0x1F)
	{
		return true;
	}

	for (uiIndex = 0; uiIndex < ILLEGAL_CHARS_COUNT; uiIndex++)
	{
		if (c == ILLEGAL_CHARS[uiIndex] && c != '.')
		{
			return true;
		}
	}

	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsIllegalFilename(const char* szName, uint16 uiLength) noexcept
{
	size		uiCharIndex;

	//A name can't end with a dot ("." and ".." are the directory's own entries).  It can start with one (".gitignore"),
	//as on Windows' and Linux's FAT.
	if ((uiLength > 0) && (szName[uiLength - 1] == '.'))
	{
		return true;
	}

	for (uiCharIndex = 0x0; uiCharIndex < uiLength; uiCharIndex++)
	{
		if (IsIllegalFilenameCharacter(szName[uiCharIndex]))
		{
			return true;
		}
	}

	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void GenerateShortNameWithSuffix(uint16 uiNameSuffix, uint8* szShortName) noexcept
{
	char	szNameSuffix[7];
	char	szDigits[6];
	size	i;
	size	c;
	size	uiSuffixLength;
	size	uiDigits;

	//"~" and the suffix's digits (not sprintf: it would link a whole formatter).
	uiDigits = 0;
	do
	{
		szDigits[uiDigits] = (char)('0' + (uiNameSuffix % 10));
		uiNameSuffix = (uint16)(uiNameSuffix / 10);
		uiDigits++;
	}
	while (uiNameSuffix != 0);
	szNameSuffix[0] = '~';
	for (c = 0; c < uiDigits; c++)
	{
		szNameSuffix[1 + c] = szDigits[uiDigits - 1 - c];
	}
	szNameSuffix[1 + uiDigits] = 0;
	uiSuffixLength = 1 + uiDigits;

	for (i = 0; i < 8 - uiSuffixLength; i++)
	{
		if (szShortName[i] == ' ')
		{
			break;
		}
	}

	for (c = 0; c < uiSuffixLength; c++)
	{
		szShortName[i] = szNameSuffix[c];
		i++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ParsePathAndFilename(const char* szPath, char* szPathPart, const char** pszFilenamePart) noexcept
{
	*pszFilenamePart = szPath + strlen(szPath);

	while (*--(*pszFilenamePart) != '\\' && (*pszFilenamePart) != szPath);

	while (szPath != *pszFilenamePart)
	{
		*szPathPart++ = *szPath++;
	}
	*szPathPart = 0;
	(*pszFilenamePart)++;
}

#endif // __W65C816_ASSEMBLY__

