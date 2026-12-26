/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela MicroprocessorLib

Codaphela MicroprocessorLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela MicroprocessorLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela MicroprocessorLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdint.h>
#include <string.h>
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "StateXMLFields.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool LoadStateBool(CMarkupTag* pcTag, const char* szName, bool* pbValue)
{
	if (!pcTag->GetBoolAttribute(szName, pbValue))
	{
		return gcLogger.Error2(__METHOD__, " [", pcTag->GetName(), "] ", szName, " must be true or false.", NULL);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool LoadStateInt64(CMarkupTag* pcTag, const char* szName, int64 iMinimum, int64 iMaximum, int64* piValue)
{
	if (!pcTag->GetInt64Attribute(szName, piValue) || (*piValue < iMinimum) || (*piValue > iMaximum))
	{
		*piValue = 0;
		return gcLogger.Error2(__METHOD__, " [", pcTag->GetName(), "] ", szName, " must be a whole number in range.", NULL);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SaveStateBytes(CXMLWriter* pcWriter, const char* szName, const uint8* puiBytes, size uiCount)
{
	CChars	szBytes;
	size	i;

	szBytes.Init();
	for (i = 0; i < uiCount; i++)
	{
		szBytes.AppendHex(puiBytes[i], 2);
	}
	pcWriter->Attribute(szName, szBytes.Text());
	szBytes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SaveNumberedUnset(CXMLWriter* pcWriter, size uiNumber, bool bUnset)
{
	CChars	szName;

	if (bUnset)
	{
		szName.Init("unset");
		szName.Append((int32)uiNumber);
		pcWriter->Attribute(szName.Text(), true);
		szName.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void LoadNumberedUnset(CMarkupTag* pcTag, size uiNumber, bool* pbUnset)
{
	CChars	szName;

	szName.Init("unset");
	szName.Append((int32)uiNumber);
	if (!pcTag->GetBoolAttribute(szName.Text(), pbUnset))
	{
		*pbUnset = false;
	}
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool LoadStateBytes(CMarkupTag* pcTag, const char* szName, uint8* puiBytes, size uiCount)
{
	const char*	szBytes;
	size		uiHigh;
	size		uiLow;
	size		i;

	szBytes = pcTag->GetStringAttribute(szName);
	if (StrEmpty(szBytes) || (StrLen(szBytes) != uiCount * 2))
	{
		return gcLogger.Error2(__METHOD__, " [", pcTag->GetName(), "] ", szName, " hasn't the right number of hexadecimal digits.", NULL);
	}
	for (i = 0; i < uiCount; i++)
	{
		uiHigh = GetCharHex(szBytes[i * 2]);
		uiLow = GetCharHex(szBytes[i * 2 + 1]);
		if ((uiHigh == MAX_SIZE) || (uiLow == MAX_SIZE))
		{
			return gcLogger.Error2(__METHOD__, " [", pcTag->GetName(), "] ", szName, " isn't all hexadecimal digits.", NULL);
		}
		puiBytes[i] = (uint8)((uiHigh << 4) | uiLow);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The index of szValue in aszNames, or -1 (and an error logged).
//
//////////////////////////////////////////////////////////////////////////
int LoadStateName(CMarkupTag* pcTag, const char* szName, const char** aszNames, int iNumNames)
{
	char*	szValue;
	size	uiName;

	szValue = pcTag->GetStringAttribute(szName);
	if (szValue != NULL)
	{
		uiName = FindStringInList(szValue, aszNames, (size)iNumNames);
		if (uiName != ARRAY_ELEMENT_NOT_FOUND)
		{
			return (int)uiName;
		}
	}
	gcLogger.Error2(__METHOD__, " [", pcTag->GetName(), "] has no ", szName, " or an unknown one [", (szValue != NULL) ? szValue : "", "].", NULL);
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The field's value, sign extended if it's signed.
//
//////////////////////////////////////////////////////////////////////////
static int64 GetStateXMLField(const SStateXMLField* psField, void* pvState)
{
	uint64	uiValue;
	uint64	uiSign;

	uiValue = 0;
	memcpy(&uiValue, (uint8*)pvState + psField->uiOffset, psField->uiBytes);
	if ((psField->eType == SXFT_Signed) && (psField->uiBytes < 8))
	{
		uiSign = (uint64)1 << (psField->uiBytes * 8 - 1);
		uiValue = (uiValue ^ uiSign) - uiSign;
	}
	return (int64)uiValue;
}


//////////////////////////////////////////////////////////////////////////
//
// Every field as an attribute.
//
//////////////////////////////////////////////////////////////////////////
void SaveStateXMLFields(CXMLWriter* pcWriter, const SStateXMLField* asFields, size uiNumFields, void* pvState)
{
	size	i;

	for (i = 0; i < uiNumFields; i++)
	{
		if (asFields[i].eType == SXFT_Bool)
		{
			pcWriter->Attribute(asFields[i].szName, *((bool*)((uint8*)pvState + asFields[i].uiOffset)));
		}
		else if (asFields[i].eType == SXFT_Bytes)
		{
			SaveStateBytes(pcWriter, asFields[i].szName, (uint8*)pvState + asFields[i].uiOffset, asFields[i].uiBytes);
		}
		else
		{
			pcWriter->Attribute(asFields[i].szName, GetStateXMLField(&asFields[i], pvState));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every field from its attribute, each in its type's range.  Every field
// is tried, so each missing or bad one is logged; false if any was.
//
//////////////////////////////////////////////////////////////////////////
bool LoadStateXMLFields(CMarkupTag* pcTag, const SStateXMLField* asFields, size uiNumFields, void* pvState)
{
	const SStateXMLField*	psField;
	size					i;
	bool					bResult;
	int64					iValue;
	int64					iMinimum;
	int64					iMaximum;
	uint32					uiBits;

	bResult = true;
	for (i = 0; i < uiNumFields; i++)
	{
		psField = &asFields[i];
		if (psField->eType == SXFT_Bool)
		{
			bResult &= LoadStateBool(pcTag, psField->szName, (bool*)((uint8*)pvState + psField->uiOffset));
			continue;
		}
		if (psField->eType == SXFT_Bytes)
		{
			bResult &= LoadStateBytes(pcTag, psField->szName, (uint8*)pvState + psField->uiOffset, psField->uiBytes);
			continue;
		}

		uiBits = psField->uiBytes * 8;
		if (uiBits >= 64)
		{
			iMinimum = INT64_MIN;
			iMaximum = INT64_MAX;
		}
		else if (psField->eType == SXFT_Signed)
		{
			iMinimum = -((int64)1 << (uiBits - 1));
			iMaximum = ((int64)1 << (uiBits - 1)) - 1;
		}
		else
		{
			iMinimum = 0;
			iMaximum = ((int64)1 << uiBits) - 1;
		}
		bResult &= LoadStateInt64(pcTag, psField->szName, iMinimum, iMaximum, &iValue);
		memcpy((uint8*)pvState + psField->uiOffset, &iValue, psField->uiBytes);
	}
	return bResult;
}

