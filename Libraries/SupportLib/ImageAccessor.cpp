/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SupportLib

Codaphela SupportLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SupportLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SupportLib.  If not, see <http://www.gnu.org/licenses/>.

libpng is Copyright Glenn Randers-Pehrson
zlib is Copyright Jean-loup Gailly and Mark Adler

** ------------------------------------------------------------------------ **/
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/PointerFunctions.h"
#include "BaseLib/TypeConverter.h"
#include "ImageAccessor.h"
#include "Image.h"
#include "SubImage.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageAccessor::Init(CImage* pcImage, CChannelsAccessor* pcAccessor, bool bKillChannelAccessor)
{
	mpcImage = pcImage;
	if (mpcImage)
	{
		muiWidth = pcImage->GetImageWidth();
	}
	else
	{
		muiWidth = -1;
	}
	mpcAccessor = pcAccessor;
	mbKillChannelAccessor = bKillChannelAccessor;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageAccessor::Kill(void)
{
	if (mbKillChannelAccessor)
	{
		mpcAccessor->Kill();
	}
	mpcAccessor = NULL;
	mpcImage = NULL;
	CUnknown::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CImageAccessor::Get(int32 x, int32 y)
{
	return mpcAccessor->Get(x + y * muiWidth);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageAccessor::Set(int32 x, int32 y, void* pvSource)
{
	mpcAccessor->Set(x + y * muiWidth, pvSource);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CImageAccessor::GetBufferSize(void) const
{
	return mpcAccessor->GetBufferSize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CImageAccessor::SafeGet(int32 x, int32 y)
{
	if (IsValid(x, y))
	{
		return Get(x, y);
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageAccessor::SafeSet(int32 x, int32 y, void* pvData)
{
	if (IsValid(x, y))
	{
		Set(x, y, pvData);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageAccessor::Get(int32 x, int32 y, void* pvDest)
{
	void*	pvData;
	pvData = Get(x, y);
	memcpy(pvDest, pvData, mpcAccessor->GetBufferSize());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageAccessor::IsValid(int32 x, int32 y)
{
	if ((x >= 0) && (y >= 0) && (x < (int32)muiWidth) && (y < (int32)mpcImage->GetImageHeight()))
	{
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageAccessor::MakeColour(SImageColour* psDest, CImageColour* pcColour)
{
	size					i;
	float32					fValue;
	SImageColour			sTemp;
	bool					bValid;
	void*					pvData;
	CChannelAccessor*		pcAccessor;
	size					iSize;
	CArrayChannelAccessor*	pacAccessors;
	size					uiNumElements;

	if (GetBufferSize() > sizeof(SImageColour))
	{
		//The colour representation is too big to fit.
		psDest->Zero();
		return false;
	}

	bValid = true;
	pvData = psDest;

	if (mpcAccessor->GetByteSize() == MAX_SIZE)
	{
		return false;
	}

	pacAccessors = mpcAccessor->GetAccessors();
	uiNumElements = pacAccessors->NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcAccessor = pacAccessors->Get(i);
		fValue = pcColour->GetValue(pcAccessor->miChannel);
		iSize = pcAccessor->miAccessByteSize;
		if (iSize == MAX_SIZE)
		{
			iSize = 1;
		}
		if (!IsNotANumber(&fValue))
		{
			gcTypeConverter.Do(pcAccessor->meAccessType, &sTemp, PT_float32, &fValue);

			memcpy(pvData, &sTemp, pcAccessor->miAccessByteSize);
		}
		else
		{
			//There are more channels in the accessor than are provided by the colour.
			//The destination will not be usable.
			bValid = false;
		}
		pvData = RemapSinglePointer(pvData, iSize);
	}
	return bValid;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageAccessor::IsEmpty(void) const
{
	return mpcAccessor->GetAccessors()->NumElements() == 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageAccessor::SyncDataCache(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EPrimitiveType	CImageAccessor::GetType(void) const
{
	return mpcAccessor->GetType();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CImageAccessor::GetBitSize(void) const
{
	return mpcAccessor->GetBitSize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CImageAccessor::GetByteSize(void) const
{
	return mpcAccessor->GetByteSize();
}


CChannelsAccessor* CImageAccessor::GetAccessor(void) const { return mpcAccessor; }
CImage* CImageAccessor::GetImage(void) const { return mpcImage; }
uint32 CImageAccessor::GetWidth(void) const { return muiWidth; }

