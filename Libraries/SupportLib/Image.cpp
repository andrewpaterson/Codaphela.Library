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
#include <stdlib.h>
#include <math.h>
#include "BaseLib/Atomic.h"
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/PointerRemapper.h"
#include "BaseLib/PointerFunctions.h"
#include "BaseLib/NaiveFile.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/Logger.h"
#include "BaseLib/LogString.h"
#include "BaseLib/ArrayInt.h"
#include "StandardLib/Unknowns.h"
#include "StandardLib/ObjectWriter.h"
#include "StandardLib/ObjectReader.h"
#include "StandardLib/Objects.h"
#include "ColourARGB32.h"
#include "SubImage.h"
#include "ImageAccessorCreator.h"
#include "Image.h"
#include "ImageCelBlitterCache.h"


//The stamp of the last change to any image (CImage::Changed): each change takes the next, so no two changes have the same
//until four billion have been made.  Images are made and changed on several threads at once (Sculpt's makers, each
//bake's image), so it is taken by one atomic add: a plain ++ let two threads take the same stamp, which ThreadSanitizer
//reported.  BaseLib's AtomicAdd is 32 bits on every compiler, the W65C816's included.
int32	giImageChangeStamp = 0;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::PrivateInit(void)
{
	mcChannels.Init();
	msSize.Zero();
	mpsImageChangingDesc = NULL;
	mpBlitterCache = NULL;
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::Init(void)
{
	PreInit();
	PrivateInit();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::Init(uint32 uiWidth, uint32 uiHeight)
{
	Init(uiWidth, uiHeight, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the channels of a list that starts with eFirst and ends with CHANNEL_STOP.
//
//////////////////////////////////////////////////////////////////////////
void CImage::AddChannels(EPrimitiveType eType, EChannel eFirst, va_list vaMarker)
{
	EChannel	eIC;

	eIC = eFirst;
	while (eIC != CHANNEL_STOP)
	{
		AddChannel(eIC, eType);
		eIC = VA_ARG_SIZE(vaMarker);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An image of a list of channels (AddChannels), its pixels at pvUserData unless that is
// NULL.
//
//////////////////////////////////////////////////////////////////////////
void CImage::PrivateInit(uint32 uiWidth, uint32 uiHeight, void* pvUserData, EPrimitiveType eType, EChannel eFirst, va_list vaMarker)
{
	PreInit();

	PrivateInit();
	BeginChange();
	AddChannels(eType, eFirst, vaMarker);
	SetSize(uiWidth, uiHeight);
	SetData(pvUserData);
	EndChange();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::Init(uint32 uiWidth, uint32 uiHeight, EPrimitiveType eType, EChannel eFirst, ...)
{
	va_list		vaMarker;

	va_start(vaMarker, eFirst);
	PrivateInit(uiWidth, uiHeight, NULL, eType, eFirst, vaMarker);
	va_end(vaMarker);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::Init(uint32 uiWidth, uint32 uiHeight, void* pvUserData, EPrimitiveType eType, EChannel eFirst, ...)
{
	va_list		vaMarker;

	va_start(vaMarker, eFirst);
	PrivateInit(uiWidth, uiHeight, pvUserData, eType, eFirst, vaMarker);
	va_end(vaMarker);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::Init(Ptr<CImage> pSource)
{
	PreInit();

	PrivateInit();
	BeginChange();
	AddChannels(pSource);
	SetSize(pSource->GetWidth(), pSource->GetHeight());
	EndChange();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::Init(uint32 uiWidth, uint32 uiHeight, CImageChannelsSource* pcSource)
{
	PreInit();

	PrivateInit();
	BeginChange();
	AddChannels(pcSource);
	SetSize(uiWidth, uiHeight);
	EndChange();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::Init(uint32 uiWidth, uint32 uiHeight, void* pvUserData, CImageChannelsSource* pcSource)
{
	PreInit();

	PrivateInit();
	BeginChange();
	AddChannels(pcSource);
	SetSize(uiWidth, uiHeight);
	SetData(pvUserData);
	EndChange();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::Init(uint32 uiWidth, uint32 uiHeight, Ptr<CImage> pChannelsSource)
{
	PreInit();

	PrivateInit();
	BeginChange();
	AddChannels(pChannelsSource);
	SetSize(uiWidth, uiHeight);
	EndChange();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::Init(uint32 uiWidth, uint32 uiHeight, EColourFormat eFormat, EColourOrder eOrder, ERGBColourBits eColourBits, ERGBAlphaBits eAlphaBits)
{
	CColourFormatHelper		cHelper;

	cHelper.Init(eFormat, eOrder, eColourBits, eAlphaBits);

	Init(uiWidth, uiHeight, &cHelper);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::Init(uint32 uiWidth, uint32 uiHeight, CArrayChannel* pasNewChannels)
{
	PreInit();

	size					iNumChannels;
	size					i;
	SChannel*				psChannel;

	PrivateInit();

	iNumChannels = pasNewChannels->NumElements();
	if (iNumChannels > 0)
	{
		BeginChange();

		for (i = 0; i < iNumChannels; i++)
		{
			psChannel = pasNewChannels->Get(i);
			AddChannel(psChannel);
		}

		SetSize(uiWidth, uiHeight);
		EndChange();
	}

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::Init(uint32 uiWidth, uint32 uiHeight, CColourFormatHelper* pcHelper)
{
	PreInit();

	size					iNumChannels;
	size					i;
	EChannel				eChannel;
	EPrimitiveType			eType;

	PrivateInit();

	iNumChannels = pcHelper->GetNumChannels();
	if (iNumChannels > 0)
	{
		BeginChange();

		for (i = 0; i < iNumChannels; i++)
		{
			eChannel = pcHelper->GetChannel(i);
			eType = pcHelper->GetType(i);
			AddChannel((size)eChannel, eType);
		}

		SetSize(uiWidth, uiHeight);
		EndChange();
	}

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::Class(void)
{
	M_Embedded(mcChannels);
	U_Data(SUInt32Vec2, msSize);
	U_Pointer(mpsImageChangingDesc);
	M_TransientPointer(mpBlitterCache);  //Made again the first time it is asked for (GetBlitterCache).
	U_UInt64(muiChangeStamp);
}


//////////////////////////////////////////////////////////////////////////
//
// A loaded image's stamp was taken in the run that saved it, so it takes
// a new one.
//
//////////////////////////////////////////////////////////////////////////
bool CImage::Load(CObjectReader* pcFile)
{
	bool	bResult;

	bResult = CObject::Load(pcFile);
	Changed();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::Free(void)
{
	SafeFree(mpsImageChangingDesc);
	msSize.Zero();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::ReInit(void)
{
	Free();
	mpBlitterCache = NULL;  //The blitters were made for the image as it was.
	mcChannels.ReInit();
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::ReInit(uint32 uiWidth, uint32 uiHeight, EPrimitiveType eType, EChannel eFirst, ...)
{
	va_list		vaMarker;

	Free();
	mcChannels.ReInit();

	BeginChange();
	va_start(vaMarker, eFirst);
	AddChannels(eType, eFirst, vaMarker);
	va_end(vaMarker);

	SetSize(uiWidth, uiHeight);
	EndChange();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::BeginChange(void)
{
	mcChannels.BeginChange();
	mpsImageChangingDesc = NewMalloc<SImageChangingDesc>();
	mpsImageChangingDesc->uiWidth = msSize.x;
	mpsImageChangingDesc->uiHeight = msSize.y;
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::AddChannel(SChannel* psChannel)
{
	mcChannels.AddChannel(psChannel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::AddChannel(size iChannel, EPrimitiveType eType, bool bReverse)
{
	mcChannels.AddChannel(iChannel, eType, bReverse);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::AddChannel(size iChannel, EPrimitiveType eType, char* szShortName, char* szLongName, bool bReverse)
{
	mcChannels.AddChannel(iChannel, eType, szShortName, szLongName, bReverse);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImage::AddChannel(Ptr<CImage> pSourceImage, size iChannel, EPrimitiveType eType)
{
	CChannel*		pcChannel;
	const char*		szShortName;
	const char*		szLongName;

	pcChannel = pSourceImage->GetChannel(iChannel);
	if (pcChannel)
	{
		szShortName = pSourceImage->GetChannelShortName(iChannel);
		szLongName = pSourceImage->GetChannelLongName(iChannel);
		mcChannels.AddChannel(iChannel, eType, szShortName, szLongName, pcChannel->bReverse);
		return true;
	}
	else
	{
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::AddChannel(size iChannel1, size iChannel2, EPrimitiveType eType, bool bReverse)
{
	AddChannel(iChannel1, eType, bReverse);
	AddChannel(iChannel2, eType, bReverse);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::AddChannel(size iChannel1, size iChannel2, size iChannel3, EPrimitiveType eType, bool bReverse)
{
	AddChannel(iChannel1, eType, bReverse);
	AddChannel(iChannel2, eType, bReverse);
	AddChannel(iChannel3, eType, bReverse);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: CChannels', by the image's own AddChannel.
void CImage::AddChannel(size iChannel1, size iChannel2, size iChannel3, size iChannel4, EPrimitiveType eType, bool bReverse)
{
	AddChannel(iChannel1, eType, bReverse);
	AddChannel(iChannel2, eType, bReverse);
	AddChannel(iChannel3, eType, bReverse);
	AddChannel(iChannel4, eType, bReverse);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::AddChannels(CImageChannelsSource* pcSource)
{
	size		i;
	SChannel	sChannel;

	for (i = 0; i < pcSource->NumChannels(); i++)
	{
		sChannel = pcSource->GetChannel(i);
		AddChannel(sChannel.iChannel, sChannel.eType, sChannel.bReverse);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::AddChannels(CArrayChannel* pasChannels)
{
	mcChannels.AddChannels(pasChannels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::AddChannels(Ptr<CImage> pSourceChannels)
{
	mcChannels.AddChannels(&pSourceChannels->mcChannels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImage::RemoveChannel(size iChannel)
{
	return mcChannels.RemoveChannel(iChannel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CImage::GetChannelLongName(size iChannel)
{
	return mcChannels.GetChannelLongName(iChannel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CImage::GetChannelShortName(size iChannel)
{
	return mcChannels.GetChannelShortName(iChannel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::SetSize(uint32 uiWidth, uint32 uiHeight)
{
	uint64	ulliNumPixels;

	if (IsChanging())
	{
		//A size this large is almost certainly a negative int that was converted.
		if ((uiWidth > INT32_MAX) || (uiHeight > INT32_MAX))
		{
			gcLogger.Error2(__METHOD__, " Cannot set image size to [", IntToString((int32)uiWidth), " x ", IntToString((int32)uiHeight), "].", NULL);
			uiWidth = 0;
			uiHeight = 0;
		}

		//The number of pixels is calculated in 64 bits because width * height can overflow 32 bits.
		ulliNumPixels = (uint64)uiWidth * (uint64)uiHeight;
		if (ulliNumPixels > MAX_LSIZE)
		{
			gcLogger.Error2(__METHOD__, " Image [", IntToString(uiWidth), " x ", IntToString(uiHeight), "] has more pixels than can be addressed.", NULL);
			uiWidth = 0;
			uiHeight = 0;
			ulliNumPixels = 0;
		}

		mpsImageChangingDesc->uiWidth = uiWidth;
		mpsImageChangingDesc->uiHeight = uiHeight;
		mcChannels.SetSize((lsize)ulliNumPixels);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CImage::GetHeight(void) const
{
	if (IsChanging())
	{
		return mpsImageChangingDesc->uiHeight;
	}
	return msSize.y;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CImage::GetWidth(void) const
{
	if (IsChanging())
	{
		return mpsImageChangingDesc->uiWidth;
	}
	return msSize.x;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CImage::GetImageHeight(void) const
{
	return msSize.y;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CImage::GetImageWidth(void) const
{
	return msSize.x;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImage::EndChange(void)
{
	bool	bResult;

	if (IsChanging())
	{
		msSize.Init(mpsImageChangingDesc->uiWidth, mpsImageChangingDesc->uiHeight);
		bResult = mcChannels.EndChange();
		SafeFree(mpsImageChangingDesc);
		mpBlitterCache = NULL;  //The blitters were made for the image as it was.
		Changed();

		if ((msSize.x > 0) && (msSize.y > 0) && (mcChannels.GetChannelOffsets()->NumElements() > 0) && (mcChannels.GetData() == NULL))
		{
			//The data could not be allocated (too big to address or out of memory) so the image is empty rather than the wrong size.
			gcLogger.Error2(__METHOD__, " Could not allocate image [", IntToString(msSize.x), " x ", IntToString(msSize.y), "].", NULL);
			msSize.x = 0;
			msSize.y = 0;
			return false;
		}
		return bResult;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImage::IsChanging(void) const
{
	return mcChannels.IsChanging();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::Copy(Ptr<CImage> pSource)
{
	//This assumes Image is not initialised.
	PreInit();

	msSize.x = pSource->msSize.x;
	msSize.y = pSource->msSize.y;
	if (pSource->mpsImageChangingDesc)
	{
		mpsImageChangingDesc = NewMalloc<SImageChangingDesc>();
		mpsImageChangingDesc->uiWidth = pSource->mpsImageChangingDesc->uiWidth;
		mpsImageChangingDesc->uiHeight = pSource->mpsImageChangingDesc->uiHeight;
	}
	else
	{
		mpsImageChangingDesc = NULL;
	}

	mcChannels.Copy(&pSource->mcChannels);
	mpBlitterCache = NULL;
	Changed();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCelBlitterCache> CImage::GetBlitterCache(void)
{
	//The blitters that draw onto this image.  The cache is created when first needed and dropped whenever the image's
	//size or format changes because a blitter only works for the image it was made for.
	if (mpBlitterCache.IsNull())
	{
		mpBlitterCache = OTMalloc<CImageCelBlitterCache>(this);
	}
	return mpBlitterCache;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::CopyIntoInitialised(Ptr<CImage> pSource)
{
	//This assumes Image IS initialised.

	msSize.x = pSource->msSize.x;
	msSize.y = pSource->msSize.y;
	if (pSource->mpsImageChangingDesc)
	{
		mpsImageChangingDesc = NewMalloc<SImageChangingDesc>();
		mpsImageChangingDesc->uiWidth = pSource->mpsImageChangingDesc->uiWidth;
		mpsImageChangingDesc->uiHeight = pSource->mpsImageChangingDesc->uiHeight;
	}
	else
	{
		mpsImageChangingDesc = NULL;
	}

	mcChannels.CopyIntoInitialised(&pSource->mcChannels);
	mpBlitterCache = NULL;  //The blitters were made for the image as it was.
	Changed();
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImage::RenameChannel(size iOldName, size iNewName)
{
	return mcChannels.RenameChannel(iOldName, iNewName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::ByteAlignChannels(void)
{
	mcChannels.ByteAlign();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::Black(void)
{
	mcChannels.Black();
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::White(void)
{
	mcChannels.White();
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::SetData(void* pvData)
{
	mcChannels.SetData(pvData);
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// The pixels, to be written: the image counts as changed (Changed).  A
// pixel written later through a pointer kept from here must say so again.
//
//////////////////////////////////////////////////////////////////////////
void* CImage::GetData(void)
{
	Changed();
	return mcChannels.GetData();
}


//////////////////////////////////////////////////////////////////////////
//
// The pixels, to be read only: the image doesn't count as changed.
//
//////////////////////////////////////////////////////////////////////////
const void* CImage::GetConstData(void) const
{
	return mcChannels.GetData();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CImage::GetByteSize(void)
{
	return mcChannels.GetByteSize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CImage::GetPixelSize(void) const
{
	return mcChannels.GetSize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CImage::GetPixelByteStride(void) const
{
	return mcChannels.GetByteStride();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CImage::GetPixelBitStride(void) const
{
	return mcChannels.GetBitStride();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SSizeVec2 CImage::GetDimension(void) const
{
	SSizeVec2	s;
	s.Init(msSize.x, msSize.y);
	return s;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CChannels* CImage::GetChannels(void)
{
	//Accessors write the pixels through the channels.
	Changed();
	return &mcChannels;
}


//////////////////////////////////////////////////////////////////////////
//
// The channels, for code that only reads the pixels through them (or
// their format): the image doesn't count as changed.
//
//////////////////////////////////////////////////////////////////////////
CChannels* CImage::GetChannelsToRead(void)
{
	return &mcChannels;
}


//////////////////////////////////////////////////////////////////////////
//
// Says the image's pixels have changed since its stamp was taken, for code
// that writes them through a pointer it kept (GetData).
//
//////////////////////////////////////////////////////////////////////////
void CImage::Changed(void)
{
	muiChangeStamp = (uint32)AtomicAdd(&giImageChangeStamp, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// When the image last changed: the pixels, size or format are the same as
// they were the last time this was the stamp, and no other image has it
// (until four billion changes have been stamped).  A copy of the pixels elsewhere (a GPU's texture) need only be made
// again when it differs.
//
//////////////////////////////////////////////////////////////////////////
uint64 CImage::GetChangeStamp(void) const
{
	return muiChangeStamp;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CArrayChannelOffset* CImage::GetChannelOffsets(void)
{
	return mcChannels.GetChannelOffsets();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::GetAllChannels(CArraySize* paiChannels)
{
	mcChannels.GetAllChannels(paiChannels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::GetAllChannels(CArrayChannel* pasChannels)
{
	mcChannels.GetAllChannels(pasChannels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EPrimitiveType CImage::GetPrimitiveType(void)
{
	return mcChannels.GetPrimitiveType();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::GetAllPrimitiveTypes(CArrayInt* paiPrimitiveTypes)
{
	mcChannels.GetAllPrimitiveTypes(paiPrimitiveTypes);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::GetChannelsForType(EPrimitiveType eType, CArraySize* paiChannels)
{
	mcChannels.GetChannelsForType(eType, paiChannels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CChannel* CImage::GetChannel(size iChannel)
{
	return mcChannels.GetChannel(iChannel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CChannel* CImage::GetChannelAtIndex(size iIndex)
{
	return mcChannels.GetChannelAtIndex(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImage::IsValid(int x, int y)
{
	if ((x < 0) || ((uint32)x >= msSize.x) || (y < 0) || ((uint32)y >= msSize.y))
	{
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImage::IsSameFormat(Ptr<CImage> pOther)
{
	return mcChannels.IsSameFormat(&pOther->mcChannels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImage::HasChannel(size iChannel)
{
	return mcChannels.HasChannel(iChannel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: CChannels', for an image's channels: a variable list of arguments can't be passed on.
bool CImage::HasChannels(size iFirst, ...)
{
	va_list		vaMarker;
	size		eIC;
	bool		bResult;

	eIC = iFirst;
	bResult = true;

	va_start(vaMarker, iFirst);
	while (eIC != CHANNEL_STOP)
	{
		bResult &= HasChannel(eIC);
		eIC = VA_ARG_SIZE(vaMarker);
	}
	va_end(vaMarker);

	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CImage::NumChannels(void) const
{
	return mcChannels.NumChannels();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImage::Matches(CColourFormatHelper* pcHelper, bool bReverse)
{
	size			iNumChannels;
	size			eHelperChannel;
	size			iIndex;
	CChannel*		pcChannel;
	EPrimitiveType	eHelperType;

	iNumChannels = NumChannels();
	if (iNumChannels != pcHelper->GetNumChannels())
	{
		return false;
	}

	for (iIndex = 0; iIndex < iNumChannels; iIndex++)
	{
		pcChannel = GetChannelAtIndex(iIndex);

		eHelperChannel = (size)pcHelper->GetChannel(iIndex);
		if (pcChannel->iChannel != eHelperChannel)
		{
			return false;
		}

		eHelperType = pcHelper->GetType(iIndex);
		if (pcChannel->eType != eHelperType)
		{
			return false;
		}

		if (pcChannel->bReverse != bReverse)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImage::Matches(CArrayChannel* pasChannels)
{
	size			iNumChannels;
	size			iIndex;
	CChannel*		pcChannel;
	SChannel*		psChannel;

	iNumChannels = NumChannels();
	if (iNumChannels != pasChannels->NumElements())
	{
		return false;
	}

	for (iIndex = 0; iIndex < iNumChannels; iIndex++)
	{
		pcChannel = GetChannelAtIndex(iIndex);
		psChannel = pasChannels->Get(iIndex);

		if (pcChannel->iChannel != psChannel->iChannel)
		{
			return false;
		}

		if (pcChannel->eType != psChannel->eType)
		{
			return false;
		}

		if (pcChannel->bReverse != psChannel->bReverse)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::SetChannelDebugNames(size iChannel)
{
	char*	szShortName;
	char*	szLongName;

	szLongName = gmiszImageChannelLongNames.Get((int)iChannel);
	szShortName = gmiszImageChannelShortNames.Get((int)iChannel);
	mcChannels.SetChannelDebugNames(iChannel, szShortName, szLongName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EColourOrder CImage::GetColourOrder(void)
{
	//It's possible to lose information by assuming only RGB colour channel.

	size					uiNumChannels;
	size					uiChannelIndex;
	CChannel*				pcChannel;
	int						iRed;
	int						iGreen;
	int						iBlue;
	int						iRedGreen;
	int						iGreenBlue;
	int						iBlueRed;

	iRed = -1;
	iGreen = -1;
	iBlue = -1;

	uiNumChannels = NumChannels();
	for (uiChannelIndex = 0; uiChannelIndex < uiNumChannels; uiChannelIndex++)
	{
		pcChannel = GetChannelAtIndex(uiChannelIndex);

		if (pcChannel->iChannel == IMAGE_DIFFUSE_RED)
		{
			iRed = (int)uiChannelIndex;
		}
		else if (pcChannel->iChannel == IMAGE_DIFFUSE_GREEN)
		{
			iGreen = (int)uiChannelIndex;
		}
		else if (pcChannel->iChannel == IMAGE_DIFFUSE_BLUE)
		{
			iBlue = (int)uiChannelIndex;
		}
	}

	if ((iRed == -1) || (iGreen == -1) || (iBlue == -1))
	{
		return CCO_Unknown;
	}

	iRedGreen = (int)iRed - (int)iGreen;
	iGreenBlue = (int)iGreen - (int)iBlue;
	iBlueRed = (int)iBlue - (int)iRed;

	if ((iRedGreen == -1) && (iGreenBlue == -1) && (iBlueRed == 2))
	{
		return CCO_RGB;
	}
	else if ((iBlueRed == -1) && (iRedGreen == -1) && (iGreenBlue == 2))
	{
		return CCO_BRG;
	}
	else if ((iGreenBlue == -1) && (iBlueRed == -1) && (iRedGreen == 2))
	{
		return CCO_GBR;
	}
	else if ((iBlueRed == -2) && (iGreenBlue == 1) && (iRedGreen == 1))
	{
		return CCO_BGR;
	}
	else if ((iRedGreen == -2) && (iGreenBlue == 1) && (iBlueRed == 1))
	{
		return CCO_RBG;
	}
	else if ((iRedGreen == 1) && (iGreenBlue == -2) && (iBlueRed == 1))
	{
		return CCO_GRB;
	}

	return CCO_Unknown;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EColourFormat CImage::GetColourFormat(void)
{
	//It's possible to lose information by assuming only RGB and a single alpha or unused colour channel.
	//We should already know the colour order at this point.

	size					uiNumChannels;
	size					uiChannelIndex;
	CChannel*				pcChannel;
	int						iOpacity;
	int						iIgnored;
	int						iRed;

	iOpacity = -1;
	iIgnored = -1;
	iRed = -1;

	uiNumChannels = NumChannels();
	for (uiChannelIndex = 0; uiChannelIndex < uiNumChannels; uiChannelIndex++)
	{
		pcChannel = GetChannelAtIndex(uiChannelIndex);

		if (pcChannel->iChannel == IMAGE_OPACITY)
		{
			iOpacity = (int)uiChannelIndex;
		}
		else if (pcChannel->iChannel == IMAGE_IGNORED)
		{
			iIgnored = (int)uiChannelIndex;
		}
		else if (pcChannel->iChannel == IMAGE_DIFFUSE_RED)
		{
			iRed = (int)uiChannelIndex;
		}
	}

	if ((iOpacity != -1) && (iIgnored != -1))
	{
		return CFT_Unknown;
	}

	if (iOpacity != -1)
	{
		if (iRed > iOpacity)
		{
			return CFT_ARGB;
		}
		else
		{
			return CFT_RGBA;
		}
	}

	if (iIgnored != -1)
	{
		if (iRed > iIgnored)
		{
			return CFT_XRGB;
		}
		else
		{
			return CFT_RGBX;
		}
	}

	return CFT_RGB;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ERGBColourBits CImage::GetColourBits(void)
{
	//We should already know the colour exists at this point.

	size					uiNumChannels;
	size					uiChannelIndex;
	CChannel*				pcChannel;
	EPrimitiveType			eRedType;
	EPrimitiveType			eGreenType;
	EPrimitiveType			eBlueType;

	eRedType = PT_Undefined;
	eGreenType = PT_Undefined;
	eBlueType = PT_Undefined;

	uiNumChannels = NumChannels();
	for (uiChannelIndex = 0; uiChannelIndex < uiNumChannels; uiChannelIndex++)
	{
		pcChannel = GetChannelAtIndex(uiChannelIndex);

		if (pcChannel->iChannel == IMAGE_DIFFUSE_RED)
		{
			eRedType = pcChannel->eType;
		}
		else if (pcChannel->iChannel == IMAGE_DIFFUSE_GREEN)
		{
			eGreenType = pcChannel->eType;
		}
		else if (pcChannel->iChannel == IMAGE_DIFFUSE_BLUE)
		{
			eBlueType = pcChannel->eType;
		}
	}

	if ((eRedType == PT_uint8) && (eGreenType == PT_uint8) && (eBlueType == PT_uint8))
	{
		return CRGB_24bit;
	}
	else if ((eRedType == PT_uint16) && (eGreenType == PT_uint16) && (eBlueType == PT_uint16))
	{
		return CRGB_48bit;
	}
	else if ((eRedType == PT_float32) && (eGreenType == PT_float32) && (eBlueType == PT_float32))
	{
		return CRGB_Float3;
	}
	else if ((eRedType == PT_nickle) && (eGreenType == PT_nickle) && (eBlueType == PT_nickle))
	{
		return CRGB_15bit;
	}
	else if ((eRedType == PT_nickle) && (eGreenType == PT_sixbits) && (eBlueType == PT_nickle))
	{
		return CRGB_16bit;
	}
	else if ((eRedType == PT_crumb) && (eGreenType == PT_crumb) && (eBlueType == PT_crumb))
	{
		return CRGB_6bit;
	}
	else if ((eRedType == PT_tribble) && (eGreenType == PT_tribble) && (eBlueType == PT_crumb))
	{
		return CRGB_8bit332;
	}
	else if ((eRedType == PT_tribble) && (eGreenType == PT_crumb) && (eBlueType == PT_tribble))
	{
		return CRGB_8bit323;
	}
	else if ((eRedType == PT_crumb) && (eGreenType == PT_tribble) && (eBlueType == PT_tribble))
	{
		return CRGB_8bit323;
	}

	return CRGB_Unknown;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ERGBAlphaBits CImage::GetAlphaBits(void)
{
	//We should already know the colour exists at this point.

	size					uiNumChannels;
	size					uiChannelIndex;
	CChannel*				pcChannel;
	EPrimitiveType			eOpacityType;
	EPrimitiveType			eIgnoredType;

	eIgnoredType = PT_Undefined;
	eOpacityType = PT_Undefined;

	uiNumChannels = NumChannels();
	for (uiChannelIndex = 0; uiChannelIndex < uiNumChannels; uiChannelIndex++)
	{
		pcChannel = GetChannelAtIndex(uiChannelIndex);

		if (pcChannel->iChannel == IMAGE_OPACITY)
		{
			eOpacityType = pcChannel->eType;
		}
		else if (pcChannel->iChannel == IMAGE_IGNORED)
		{
			eIgnoredType = pcChannel->eType;
		}
	}

	if ((eIgnoredType != PT_Undefined) && (eOpacityType != PT_Undefined))
	{
		return ARGB_Unknown;
	}
	else if ((eIgnoredType == PT_Undefined) && (eOpacityType == PT_Undefined))
	{
		return ARGB_None;
	}
	if (eOpacityType != PT_Undefined)
	{
		if (eOpacityType == PT_uint8)
		{
			return ARGB_8bit;
		}
		else if (eOpacityType == PT_uint16)
		{
			return ARGB_16bit;
		}
		else if (eOpacityType == PT_crumb)
		{
			return ARGB_2bit;
		}
	}
	if (eIgnoredType != PT_Undefined)
	{
		if (eIgnoredType == PT_uint8)
		{
			return ARGB_8bit;
		}
		else if (eIgnoredType == PT_uint16)
		{
			return ARGB_16bit;
		}
		else if (eIgnoredType == PT_crumb)
		{
			return ARGB_2bit;
		}
	}
	return ARGB_Unknown;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::Print(CChars* psz)
{
	CChannels*			pcChannels;
	CArraySize			aiChannels;
	size				i;
	size				uiChannel;
	CChannel*			pcChannel;
	const char*			szChannelName;
	uint32				x;
	uint32				y;
	CArrayVoidPtr		apcAccessors;  //One per channel, however many the image has.
	CChannelsAccessor*	pcAccessor;
	uint				ui;
	size				uiNumElements;

	psz->Append("Object[");
	PrintIdentifier(psz);
	psz->Append("]  Channels");
	pcChannels = GetChannels();

	aiChannels.Init();
	apcAccessors.Init();
	pcChannels->GetAllChannels(&aiChannels);

	uiNumElements = aiChannels.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		uiChannel = aiChannels.GetValue(i);
		pcChannel = GetChannel(uiChannel);

		szChannelName = GetChannelLongName(uiChannel);

		psz->Append("[(");
		PrintPrimitiveType(pcChannel->eType, psz);
		psz->Append(")\"");
		psz->Append(szChannelName);
		psz->Append("\"");

		if (pcChannel->miByteOffset != CHANNEL_NON_ALIGNED_BYTES)
		{
			psz->Append(" B:");
			psz->Append(pcChannel->miByteOffset);
		}
		psz->Append(" b:");
		psz->Append(pcChannel->miBitOffset);
		psz->Append("]  ");

		apcAccessors.Add(CChannelsAccessorCreator::CreateSingleChannelAccessor(GetChannels(), uiChannel));
	}
	psz->RemoveFromEnd(2);
	psz->AppendNewLine();
	psz->AppendNewLine();

	for (x = 0; x < msSize.x; x++)
	{
		uiNumElements = aiChannels.NumElements();
		for (i = 0; i < uiNumElements; i++)
		{
			uiChannel = aiChannels.GetValue(i);
			szChannelName = GetChannelShortName(uiChannel);
			psz->Append(szChannelName);
			psz->Append(" ");
		}
		psz->Append(" ");
	}
	psz->AppendNewLine();

	for (y = 0; y < msSize.y; y++)
	{
		for (x = 0; x < msSize.x; x++)
		{
			uiNumElements = aiChannels.NumElements();
			for (i = 0; i < uiNumElements; i++)
			{
				pcAccessor = (CChannelsAccessor*)apcAccessors.GetPtr(i);
				ui = *((uint*)pcAccessor->Get(x + y * msSize.x));
				psz->Append(" ");
				psz->AppendHexLoHi(&ui, 1);
				psz->Append(" ");
			}
			psz->Append(" ");
		}
		psz->AppendNewLine();
	}

	uiNumElements = apcAccessors.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcAccessor = (CChannelsAccessor*)apcAccessors.GetPtr(i);
		pcAccessor->Kill();
	}
	apcAccessors.Kill();
	aiChannels.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImage::Dump(void)
{
	CChars	sz;

	sz.Init();
	Print(&sz);
	sz.DumpKill();
}

