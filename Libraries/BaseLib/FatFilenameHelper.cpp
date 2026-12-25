#include <string.h>
#include <stdio.h>
#include "ArrayElementNotFound.h"
#include "StringHelper.h"
#include "FatFilenameHelper.h"


//The W65C816 has FatFilenameHelperW65C816.asm instead.
#ifndef __W65C816_ASSEMBLY__


//////////////////////////////////////////////////////////////////////////
//
// A character in upper case: a name's characters are Latin-1, so its accented
// letters too.  Two have no upper case in Latin-1, 0xDF and 0xFF.
//
//////////////////////////////////////////////////////////////////////////
static uint8 FatUpperCharacter(char c) noexcept
{
	uint8	uc;

	uc = (uint8)c;
	if (((uc >= 'a') && (uc <= 'z')) || ((uc >= 0xE0) && (uc <= 0xFE) && (uc != 0xF7)))
	{
		return (uint8)(uc - 0x20);
	}
	return uc;
}


//////////////////////////////////////////////////////////////////////////
//
// A character as a short name made here has it: in upper case, and '_' for
// one past ASCII.  A short name's are in the code page of the computer that
// reads it, which isn't known, and 0xE5 first marks a deleted entry.
//
//////////////////////////////////////////////////////////////////////////
static uint8 FatShortCharacter(char c) noexcept
{
	return ((uint8)c >= 0x80) ? (uint8)'_' : FatUpperCharacter(c);
}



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
		puiDest[i] = (uint8)szSource[i];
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
// A long name's character as Latin-1, '_' for one that isn't in it.  Never 0,
// which ends a name, for one that isn't 0.
//
//////////////////////////////////////////////////////////////////////////
static char FatNarrowCharacter(uint16 uiCharacter) noexcept
{
	return (uiCharacter > 0xFF) ? '_' : (char)uiCharacter;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two long names are the same but for case.  Two empty ones aren't: a
// part of a path with nothing in it is no entry that has no long name.
//
//////////////////////////////////////////////////////////////////////////
int CompareFatLongName(uint16* puiName1, uint16* puiName2) noexcept
{
	size	i;
	uint8	c1;
	uint8	c2;

	for (i = 0; i <= FAT_MAX_FILENAME; i++)
	{
		c1 = FatUpperCharacter(FatNarrowCharacter(puiName1[i]));
		c2 = FatUpperCharacter(FatNarrowCharacter(puiName2[i]));
		if (c1 != c2)
		{
			return 0;
		}

		if (c1 == '\0')
		{
			return i != 0;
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
			szUpper[i] = (char)FatUpperCharacter(szCurrentLevelPath[i]);
		}
		szUpper[i] = '\0';
		if ((szCurrentLevelPath[i] != '\0') || (GetFatShortNameForEntry(szConstructedShortFileName, szUpper, 1) != FAT_SUCCESS))
		{
			memset(szConstructedShortFileName, 0, 11);
		}
	}
	if (szCurrentLevelPath[0] == '\0')
	{
		//The nothing after a path's last backslash is the directory itself, its "." entry.
		memcpy(szConstructedShortFileName, ".          ", 11);
	}
	bMatch = CompareFatLongName(puiTargetFileLongName, auiLongFilename) || CompareFatShortName(szConstructedShortFileName, (char*)auiShortName);

	*pbUsingLFN = bLongFilename;
	*pbMatch = bMatch;
	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
// The first uiNumCharacters of szSource from c up to uiEnd as a short name's,
// without the spaces and dots, then spaces.
//
//////////////////////////////////////////////////////////////////////////
static void FillFatShortNamePart(char* szDest, size uiNumCharacters, const char* szSource, uint8 c, size uiEnd) noexcept
{
	size	i;

	for (i = 0; i < uiNumCharacters; i++)
	{
		while ((c < uiEnd) && ((szSource[c] == ' ') || (szSource[c] == '.')))
		{
			c++;
		}
		if (c < uiEnd)
		{
			szDest[i] = (char)FatShortCharacter(szSource[c++]);
		}
		else
		{
			szDest[i] = ' ';
		}
	}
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
				if (szSource[i] == ' ' || (uint8)szSource[i] != FatShortCharacter(szSource[i]))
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

			FillFatShortNamePart(&szName[0], 8, szSource, 0, uiDotIndex);
			FillFatShortNamePart(&szName[8], 3, szSource, (uint8)(uiDotIndex + 1), uiLength);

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
			if (bLFNDisabled && ((uint8)szName[i] != FatShortCharacter(szName[i])))
			{
				bUppercase = true;
			}

			*szDest++ = (char)FatShortCharacter(szName[i]);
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
			if (bLFNDisabled && ((uint8)szName[uiDotIndex + 1 + i] != FatShortCharacter(szName[uiDotIndex + 1 + i])))
			{
				bUppercase = true;
			}

			*szDest++ = (char)FatShortCharacter(szName[uiDotIndex + 1 + i]);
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
				auiLongFilename[i] = (uint16)tolower((uint8)szShortName[uiResult]);
			}
			else
			{
				auiLongFilename[i] = (uint8)szShortName[uiResult];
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
					auiLongFilename[i] = (uint16)tolower((uint8)szShortName[uiResult]);
				}
				else
				{
					auiLongFilename[i] = (uint8)szShortName[uiResult];
				}
				i++;
			}
		}
	}

	auiLongFilename[i] = 0x0;
}


//////////////////////////////////////////////////////////////////////////
//
// Past the backslash szPathName starts with, or past them all if it has more
// than one.
//
//////////////////////////////////////////////////////////////////////////
const char* StepPathOverSlash(const char* szPathName) noexcept
{
	if (szPathName)
	{
		while (szPathName[0] == '\\')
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
void CopyLongFilenameIntoString(char* szDestination, uint16* auiSource) noexcept
{
	size	uiIndex;

	if (szDestination[0] != '\0')
	{
		if (auiSource[0] != 0)
		{
			for (uiIndex = 0; uiIndex < 256; uiIndex++)
			{
				szDestination[uiIndex] = FatNarrowCharacter(auiSource[uiIndex]);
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

	//Latin-1 has control characters from 0x80 to 0x9F too.
	if (((uint8)c <= 0x1F) || (((uint8)c >= 0x80) && ((uint8)c <= 0x9F)))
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
// The path up to its last backslash, and the file name after it.  With no backslash it is all file name.
//
//////////////////////////////////////////////////////////////////////////
void ParsePathAndFilename(const char* szPath, char* szPathPart, const char** pszFilenamePart) noexcept
{
	size	uiFilename;
	size	uiLength;

	uiFilename = strlen(szPath);
	while ((uiFilename > 0) && (szPath[uiFilename - 1] != '\\'))
	{
		uiFilename--;
	}

	uiLength = (uiFilename > 0) ? uiFilename - 1 : 0;
	memcpy(szPathPart, szPath, uiLength);
	szPathPart[uiLength] = '\0';
	*pszFilenamePart = &szPath[uiFilename];
}

#endif // __W65C816_ASSEMBLY__

