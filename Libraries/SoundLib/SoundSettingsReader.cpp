/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SoundLib

Codaphela SoundLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SoundLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SoundLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/StringHelper.h"
#include "SoundSettingsReader.h"


static const char* gaszSoundKinds[SK_Count] = { "Music", "Effects", "Ambience", "Interface" };
static const char* gaszSoundGivesWay[SGW_Count] = { "Oldest", "Quietest", "New" };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundSettingsReader::Init(CMarkupTag* pcTag, CChars* pszError)
{
	mpcTag = pcTag;
	mpszError = pszError;
	muiRead = 0;
	mbFailed = false;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if it hasn't one, which is an error.
//
//////////////////////////////////////////////////////////////////////////
const char* CSoundSettingsReader::ReadName(void)
{
	const char*		szName;

	szName = mpcTag->GetStringAttribute("Name");
	if ((szName == NULL) || (szName[0] == '\0'))
	{
		Fail("This tag needs a ", "Name");
		return NULL;
	}
	muiRead++;
	return szName;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundSettingsReader::Read(const char* szAttribute, float64* pfValue, float64 fMin, float64 fMax)
{
	float64		fValue;

	if (!Has(szAttribute))
	{
		return;
	}
	if (!mpcTag->GetFloat64Attribute(szAttribute, &fValue) || !((fValue >= fMin) && (fValue <= fMax)))
	{
		Fail("This isn't a number, or is too big or small: ", szAttribute);
		return;
	}
	*pfValue = fValue;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundSettingsReader::Read(const char* szAttribute, int32* piValue)
{
	ReadWhole(szAttribute, MIN_INT, piValue);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundSettingsReader::Read(const char* szAttribute, uint32* puiValue)
{
	int32	iValue;

	if (ReadWhole(szAttribute, 0, &iValue))
	{
		*puiValue = (uint32)iValue;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundSettingsReader::Read(const char* szAttribute, size* puiValue)
{
	int32	iValue;

	if (ReadWhole(szAttribute, 0, &iValue))
	{
		*puiValue = (size)iValue;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundSettingsReader::Read(const char* szAttribute, bool* pbValue)
{
	if (Has(szAttribute) && !mpcTag->GetBoolAttribute(szAttribute, pbValue))
	{
		Fail("This is neither true nor false: ", szAttribute);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundSettingsReader::ReadKind(const char* szAttribute, ESoundKind* peKind)
{
	size	uiKind;

	uiKind = ReadWord(szAttribute, gaszSoundKinds, SK_Count);
	if (uiKind != ARRAY_ELEMENT_NOT_FOUND)
	{
		*peKind = (ESoundKind)uiKind;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundSettingsReader::ReadGivesWay(const char* szAttribute, ESoundGivesWay* peGivesWay)
{
	size	uiGivesWay;

	uiGivesWay = ReadWord(szAttribute, gaszSoundGivesWay, SGW_Count);
	if (uiGivesWay != ARRAY_ELEMENT_NOT_FOUND)
	{
		*peGivesWay = (ESoundGivesWay)uiGivesWay;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether all that was asked for was read, and there was nothing else.
//
//////////////////////////////////////////////////////////////////////////
bool CSoundSettingsReader::Finish(void)
{
	if (!mbFailed && (muiRead != mpcTag->GetNumAttributes()))
	{
		Fail("This tag has an attribute that isn't known", NULL);
	}
	return !mbFailed;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the tag has it and it's to be read.
//
//////////////////////////////////////////////////////////////////////////
bool CSoundSettingsReader::Has(const char* szAttribute)
{
	if (mbFailed || (mpcTag->GetStringAttribute(szAttribute) == NULL))
	{
		return false;
	}
	muiRead++;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundSettingsReader::Fail(const char* szMessage, const char* szAttribute)
{
	mpcTag->Error(mpszError, szMessage, szAttribute);
	mbFailed = true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it was there, and a whole number of at least iMin.
//
//////////////////////////////////////////////////////////////////////////
bool CSoundSettingsReader::ReadWhole(const char* szAttribute, int32 iMin, int32* piValue)
{
	int32	iValue;

	if (!Has(szAttribute))
	{
		return false;
	}
	if (!mpcTag->GetInt32Attribute(szAttribute, &iValue) || (iValue < iMin))
	{
		Fail("This isn't a whole number, or is too small: ", szAttribute);
		return false;
	}
	*piValue = iValue;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Which of the words it is: ARRAY_ELEMENT_NOT_FOUND if it isn't there.
//
//////////////////////////////////////////////////////////////////////////
size CSoundSettingsReader::ReadWord(const char* szAttribute, const char* const* aszWords, size uiWords)
{
	size	uiWord;

	if (!Has(szAttribute))
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}
	uiWord = FindStringInList(mpcTag->GetStringAttribute(szAttribute), aszWords, uiWords);
	if (uiWord == ARRAY_ELEMENT_NOT_FOUND)
	{
		Fail("This isn't one of the words it may be: ", szAttribute);
	}
	return uiWord;
}

