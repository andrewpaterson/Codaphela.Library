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
#include "StandardLib/Unknowns.h"
#include "StandardLib/ChannelsAccessorContiguous.h"
#include "Image.h"
#include "ImageAccessorByte.h"
#include "ImageAccessorCreator.h"


//////////////////////////////////////////////////////////////////////////
//
// For accessors that may write the image's pixels: the image counts as
// changed (CImage::GetChannels).
//
//////////////////////////////////////////////////////////////////////////
void CImageAccessorCreator::Init(CImage* pcImage)
{
	mcCreator.Init(pcImage->GetChannels());
	mpcImage = pcImage;
}


//////////////////////////////////////////////////////////////////////////
//
// For accessors that only read the image's pixels: it doesn't count as
// changed.
//
//////////////////////////////////////////////////////////////////////////
void CImageAccessorCreator::InitToRead(CImage* pcImage)
{
	mcCreator.Init(pcImage->GetChannelsToRead());
	mpcImage = pcImage;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageAccessorCreator::Kill(void)
{
	mpcImage = NULL;
	mcCreator.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CImageAccessor* CImageAccessorCreator::Create(void)
{
	CChannelsAccessor*				pcAccessor;
	CImageAccessor*					pcChannelBased;
	CImageAccessorByte*				pcByte;
	CChannelsAccessorContiguous*	pcContiguous;

	pcAccessor = mcCreator.Create();

	if (!pcAccessor)
	{
		return NULL;
	}

	if (pcAccessor->IsContiguous())
	{
		pcContiguous = (CChannelsAccessorContiguous*)pcAccessor;
		if (pcContiguous->GetByteSize() == 1)
		{
			pcByte = UMalloc(CImageAccessorByte);
			pcByte->Init(mpcImage, pcContiguous, true);
			return pcByte;
		}
	}

	pcChannelBased = UMalloc(CImageAccessor);
	pcChannelBased->Init(mpcImage, pcAccessor, true);
	return pcChannelBased;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CImageAccessor* CImageAccessorCreator::CreateAndKill(void)
{
	CImageAccessor*	pcAccessor;

	pcAccessor = Create();
	Kill();
	return pcAccessor;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageAccessorCreator::AddAccess(EChannel iChannel, EPrimitiveType eType)
{
	mcCreator.AddAccess(iChannel, eType);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageAccessorCreator::AddAccess(EChannel iChannel1, EChannel iChannel2, EPrimitiveType eType)
{
	AddAccess(iChannel1, eType);
	AddAccess(iChannel2, eType);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageAccessorCreator::AddAccess(EChannel iChannel1, EChannel iChannel2, EChannel iChannel3, EPrimitiveType eType)
{
	AddAccess(iChannel1, eType);
	AddAccess(iChannel2, eType);
	AddAccess(iChannel3, eType);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageAccessorCreator::AddAccess(EChannel iChannel1, EChannel iChannel2, EChannel iChannel3, EChannel iChannel4, EPrimitiveType eType)
{
	AddAccess(iChannel1, eType);
	AddAccess(iChannel2, eType);
	AddAccess(iChannel3, eType);
	AddAccess(iChannel4, eType);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageAccessorCreator::AddAccess(CArraySize* paiChannels, EPrimitiveType eType)
{
	mcCreator.AddAccess(paiChannels, eType);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageAccessorCreator::AddAccess(CImage* pcImage)
{
	mcCreator.AddAccess(pcImage->GetChannelsToRead());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageAccessorCreator::AddAccess(CImageAccessor* pcChannels)
{
	mcCreator.AddAccess(pcChannels->GetAccessor());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageAccessorCreator::AddAccess(CImageColour* pcColour)
{
	CArraySize	aiChannels;

	aiChannels.Init();
	pcColour->GetChannels(&aiChannels);
	AddAccess(&aiChannels, PT_Undefined);
	aiChannels.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageAccessorCreator::AddAccessFromIntersectionOf(CArraySize* paiChannels1, CArraySize* paiChannels2)  //Hmmm...
{
	CArraySize	aiIntersection;

	aiIntersection.Init();
	aiIntersection.Intersect(paiChannels1, paiChannels2);
	AddAccess(&aiIntersection);
	aiIntersection.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CImageAccessor* CImageAccessorCreator::CreateEmpty(void)
{
	CImageAccessor*	pcAccessor;

	pcAccessor = UMalloc(CImageAccessor);
	pcAccessor->Init(NULL, NULL, false);
	return pcAccessor;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CImageAccessor* CImageAccessorCreator::Create(CImage* pcImage, size iFirst, ...)
{
	CImageAccessorCreator	cCreator;
	va_list					vaMarker;
	size					iValue;

	cCreator.Init(pcImage);

	va_start(vaMarker, iFirst);
	cCreator.AddAccess(iFirst);
	iValue = VA_ARG_SIZE(vaMarker);
	while (iValue != CHANNEL_STOP)
	{
		cCreator.AddAccess(iValue);
		iValue = VA_ARG_SIZE(vaMarker);
	}
	va_end(vaMarker);

	return cCreator.CreateAndKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CImageAccessor* CImageAccessorCreator::Create(CImage* pcImage)
{
	CImageAccessorCreator	cCreator;

	cCreator.Init(pcImage);
	cCreator.AddAccess(pcImage);
	return cCreator.CreateAndKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CImageAccessor* CImageAccessorCreator::Create(CImage* pcImage, CImage* pcChannels)
{
	CImageAccessorCreator	cCreator;

	cCreator.Init(pcImage);
	cCreator.AddAccess(pcChannels);
	return cCreator.CreateAndKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CImageAccessor* CImageAccessorCreator::Create(CImage* pcImage, CArraySize* paiChannels)
{
	CImageAccessorCreator	cCreator;

	cCreator.Init(pcImage);
	cCreator.AddAccess(paiChannels);
	return cCreator.CreateAndKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CImageAccessor* CImageAccessorCreator::Create(CImage* pcImage, CImageColour* pcColour)
{
	CImageAccessorCreator	cCreator;

	cCreator.Init(pcImage);
	cCreator.AddAccess(pcColour);
	return cCreator.CreateAndKill();
}
