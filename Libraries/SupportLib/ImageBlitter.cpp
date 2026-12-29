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
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/TypeNames.h"
#include "StandardLib/ChannelsAccessorCreator.h"
#include "ImageRowBlitterFactory.h"
#include "ImageBlitter.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageBlitter::Init(Ptr<CImageCel> pSourceCel, Ptr<CImage> pDestImage)
{
	PreInit();

	ValidatePtr(pSourceCel);
	ValidatePtr(pDestImage);

	mwSourceCel = pSourceCel;
	mpDestImage = pDestImage;

	mcFormat.Init();

	macRowBlitters.Init();
	mcContext.Init();
	maiRowStarts.Init();

	mpcSizing = NULL;
	mpcDestination = NULL;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The blitter draws into pcDestination (CImageBlitterDestination) instead
// of its image's pixels.  Before Configure.
//
//////////////////////////////////////////////////////////////////////////
void CImageBlitter::SetDestination(CImageBlitterDestination* pcDestination)
{
	mpcDestination = pcDestination;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageBlitter::Configure(CImageRowBlitterFactory* pcBlitterFactory, bool bAllowSizing)
{
	bool			bResult;
	Ptr<CImage>		pSourceImage;

	if (mpcDestination)
	{
		return ConfigureDestination(pcBlitterFactory, bAllowSizing);
	}

	if (bAllowSizing)
	{
		EnableSizing(pcBlitterFactory);
	}

	pSourceImage = SourceCel()->GetSourceImage();
	bResult = PopulateColourFormat(&mcFormat);
	if (!bResult)
	{
		return false;
	}

	bResult = PopulateOpacityFormat(&mcFormat);
	if (!bResult)
	{
		return false;
	}

	bResult = CreateImageRowBlitters(&mcFormat, pcBlitterFactory, bAllowSizing);
	if (!bResult)
	{
		return false;
	}

	PopulateContext(&mcContext);
	PopulateRowStarts();

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The cel's runs of pixels drawn by the destination's own row blitters, so
// only the cel's format matters: a byte of each colour, in the order the
// destination reads them, and a byte of opacity.  It isn't sized.
//
//////////////////////////////////////////////////////////////////////////
bool CImageBlitter::ConfigureDestination(CImageRowBlitterFactory* pcBlitterFactory, bool bAllowSizing)
{
	CColourFormatHelper		cSourceFormatHelper;

	if (bAllowSizing)
	{
		return false;
	}
	if (!PopulateSourceColourFormat() || !PopulateOpacityFormat(&mcFormat))
	{
		return false;
	}
	if ((mcFormat.meSourceAlphaBits != ARGB_8bit) || (mcFormat.meColourBits != CRGB_24bit) || (mcFormat.meColourOrder != mpcDestination->meColourOrder))
	{
		return false;
	}
	if (!CreateImageRowBlittersByOpacity(mpcDestination->mpcTranslucent, mpcDestination->mpcOpaque, pcBlitterFactory, false))
	{
		return false;
	}

	cSourceFormatHelper.Init(mcFormat.meSourceColourFormat, mcFormat.meColourOrder, mcFormat.meColourBits, mcFormat.meSourceAlphaBits);
	mcContext.Init(SourceCel()->GetSourceImage(), &cSourceFormatHelper, mpcDestination);
	PopulateRowStarts();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageBlitter::AllowsSizing(void)
{
	return mpcSizing != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageBlitter::EnableSizing(CImageRowBlitterFactory* pcBlitterCache)
{
	size							iNumBlitters;
	size							i;
	COffsetImageRowBlitter*			pcOffsetImageRowBlitter;
	CBaseImageRowSizingBlitter*		pcImageRowSizingBlitter;

	//A destination's own row blitters have no sizing forms.
	if ((mpcSizing == NULL) && (mpcDestination == NULL))
	{
		mpcSizing = NewMalloc<CSizingImageBlitterSize>();
		mpcSizing->Init();

		iNumBlitters = macRowBlitters.NumElements();
		for (i = 0; i < iNumBlitters; i++)
		{
			pcOffsetImageRowBlitter = macRowBlitters.Get(i);

			pcImageRowSizingBlitter = pcBlitterCache->CreateImageRowSizingBlitter(pcOffsetImageRowBlitter->mpcBlitter);
			pcOffsetImageRowBlitter->SetImageRowSizingBlitter(pcImageRowSizingBlitter);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The source cel's colour format, order, colour bits and alpha bits.
// False if any of them is unknown.
//
//////////////////////////////////////////////////////////////////////////
bool CImageBlitter::PopulateSourceColourFormat(void)
{
	EColourOrder	eSourceColourOrder;
	ERGBColourBits	eSourceColourBits;
	Ptr<CImage>		pSourceImage;

	pSourceImage = SourceCel()->GetSourceImage();

	eSourceColourOrder = pSourceImage->GetColourOrder();
	if (eSourceColourOrder == CCO_Unknown)
	{
		return false;
	}

	mcFormat.meSourceColourFormat = pSourceImage->GetColourFormat();
	if (mcFormat.meSourceColourFormat == CFT_Unknown)
	{
		return false;
	}

	eSourceColourBits = pSourceImage->GetColourBits();
	if (eSourceColourBits == CRGB_Unknown)
	{
		return false;
	}

	mcFormat.meSourceAlphaBits = pSourceImage->GetAlphaBits();
	if (mcFormat.meSourceAlphaBits == ARGB_Unknown)
	{
		return false;
	}

	mcFormat.meColourOrder = eSourceColourOrder;
	mcFormat.meColourBits = eSourceColourBits;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageBlitter::PopulateColourFormat(CImageBlitterFormat* pcFormat)
{
	EColourOrder	eDestColourOrder;
	ERGBColourBits	eDestColourBits;

	if (!PopulateSourceColourFormat())
	{
		return false;
	}

	eDestColourOrder = mpDestImage->GetColourOrder();
	if (eDestColourOrder == CCO_Unknown)
	{
		return false;
	}

	mcFormat.meDestColourFormat = mpDestImage->GetColourFormat();
	if (mcFormat.meDestColourFormat == CFT_Unknown)
	{
		return false;
	}

	eDestColourBits = mpDestImage->GetColourBits();
	if (eDestColourBits == CRGB_Unknown)
	{
		return false;
	}

	mcFormat.meDestAlphaBits = mpDestImage->GetAlphaBits();
	if (mcFormat.meDestAlphaBits == ARGB_Unknown)
	{
		return false;
	}

	if (mcFormat.meColourOrder != eDestColourOrder)
	{
		return false;
	}

	if (mcFormat.meColourBits != eDestColourBits)
	{
		return false;
	}

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The image's opacity channel if it is a whole byte, 255 opaque (not
// reversed), else NULL.
//
//////////////////////////////////////////////////////////////////////////
static CChannel* ImageBlitterByteOpacity(CChannels* pcChannels)
{
	CArrayChannelOffset*	pacChannels;
	CChannel*				pcChannel;
	size					i;

	pacChannels = pcChannels->GetChannelOffsets();
	for (i = 0; i < pacChannels->NumElements(); i++)
	{
		pcChannel = pacChannels->Get(i);
		if (pcChannel->iChannel == IMAGE_OPACITY)
		{
			if ((pcChannel->eType == PT_uint8) && !pcChannel->bReverse && (pcChannel->miByteSize == 1) && pcChannel->Is8BitAligned())
			{
				return pcChannel;
			}
			return NULL;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the cel's pixels are all opaque, some of them clear or some of
// them partly covered.  A byte opacity is read as the byte it is (a
// font's: DRGViewPlan D-10, where the float accessor was most of a
// glyph's set-up on the HCP65); any other through a float accessor.
//
//////////////////////////////////////////////////////////////////////////
bool CImageBlitter::PopulateOpacityFormat(CImageBlitterFormat* pcFormat)
{
	Ptr<CImage>			pSourceImage;
	CSubImage*			pcSubImage;
	CInt32Rect*			pcSourcePixelRect;
	size				x;
	size				y;
	CChannelsAccessor*	pcOpacityAccessor;
	size				uiImageWidth;
	CChannels*			pcChannels;
	CChannel*			pcByteOpacity;
	uint8*				puiPixel;
	size				uiStride;
	float32				fAlpha;
	bool				bTransparent;
	bool				bTranslucent;
	size				uiBottom;
	size				uiRight;

	bTransparent = false;
	bTranslucent = false;

	pSourceImage = SourceCel()->GetSourceImage();
	pcChannels = pSourceImage->GetChannelsToRead();
	if (mcFormat.meSourceAlphaBits == ARGB_Unknown)
	{
		mcFormat.meSourceOpacity = CPO_None;
		return true;
	}

	//An image with an ignored channel (e.g. RGBX) has alpha bits but no opacity channel.
	if (!pSourceImage->HasChannel(IMAGE_OPACITY))
	{
		mcFormat.meSourceOpacity = CPO_None;
		return true;
	}

	if (mcFormat.meSourceAlphaBits != ARGB_None)
	{
		pcSubImage = SourceCel()->GetSubImage();
		pcSourcePixelRect = &pcSubImage->mcImageRect;
		uiImageWidth = pSourceImage->GetWidth();
		uiBottom = pcSourcePixelRect->GetBottom();
		uiRight = pcSourcePixelRect->GetRight();
		pcByteOpacity = ImageBlitterByteOpacity(pcChannels);
		if (pcByteOpacity && pcChannels->GetData())
		{
			//Once a pixel is partly covered the answer is known.
			uiStride = pcChannels->GetByteStride();
			for (y = pcSourcePixelRect->GetTop(); (y < uiBottom) && !bTranslucent; y++)
			{
				puiPixel = (uint8*)pcChannels->GetData() + ((lsize)y * uiImageWidth + pcSourcePixelRect->GetLeft()) * uiStride + pcByteOpacity->miByteOffset;
				for (x = pcSourcePixelRect->GetLeft(); x < uiRight; x++)
				{
					if (*puiPixel == 0)
					{
						bTransparent = true;
					}
					else if (*puiPixel != 0xFF)
					{
						bTranslucent = true;
						break;
					}
					puiPixel += uiStride;
				}
			}
		}
		else
		{
			pcOpacityAccessor = CChannelsAccessorCreator::CreateSingleChannelAccessor(pcChannels, IMAGE_OPACITY, PT_float32);
			if (pcOpacityAccessor == NULL)
			{
				return false;
			}
			for (y = pcSourcePixelRect->GetTop(); y < uiBottom; y++)
			{
				for (x = pcSourcePixelRect->GetLeft(); x < uiRight; x++)
				{
					fAlpha = *((float32*)pcOpacityAccessor->Get(x + (lsize)y * uiImageWidth));
					if (fAlpha == 1.0f)
					{
					}
					else if (fAlpha == 0.0f)
					{
						bTransparent = true;
					}
					else
					{
						bTranslucent = true;
					}
				}
			}
			UFree(pcOpacityAccessor);
		}
	}

	if (bTranslucent)
	{
		mcFormat.meSourceOpacity = CPO_Translucent;
	}
	else if (bTransparent)
	{
		mcFormat.meSourceOpacity = CPO_Transparent;
	}
	else
	{
		mcFormat.meSourceOpacity = CPO_Opaque;
	}

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageBlitter::CreateImageRowBlitters(CImageBlitterFormat* pcFormat, CImageRowBlitterFactory* pcBlitterFactory, bool bAllowSizing)
{
	size			uiSourceByteStride;
	size			uiDestByteStride;
	Ptr<CImage>		pSourceImage;
	bool			bDestOpacity;
	bool			bSameLayout;

	pSourceImage = SourceCel()->GetSourceImage();
	uiSourceByteStride = pSourceImage->GetPixelByteStride();
	uiDestByteStride = mpDestImage->GetPixelByteStride();

	//The alpha bits of an image with an ignored channel (e.g. RGBX) are the size of the ignored channel.  Only write alpha if the destination has an opacity channel.
	bDestOpacity = mpDestImage->HasChannel(IMAGE_OPACITY);

	//Pixels can only be copied whole if the channels are in the same place in both images (e.g. not XRGB into RGBX).
	bSameLayout = (uiSourceByteStride == uiDestByteStride) && (mcFormat.meSourceColourFormat == mcFormat.meDestColourFormat);

	if (((mcFormat.meSourceOpacity == CPO_None) || (mcFormat.meSourceOpacity == CPO_Opaque)) && bSameLayout && !bDestOpacity)
	{
		return CreateImageRowBlitterContiguous(pcFormat, pcBlitterFactory, bAllowSizing);
	}
	else if (((mcFormat.meSourceOpacity == CPO_None) || (mcFormat.meSourceOpacity == CPO_Opaque)) && bSameLayout && bDestOpacity)
	{
		return CreateImageRowBlitterByteAlignedOpaqueDestAlpha(pcFormat, pcBlitterFactory, bAllowSizing);
	}
	else if (((mcFormat.meSourceOpacity == CPO_None) || (mcFormat.meSourceOpacity == CPO_Opaque)) && !bSameLayout && !bDestOpacity)
	{
		return CreateImageRowBlitterByteAlignedOpaque(pcFormat, pcBlitterFactory, bAllowSizing);
	}
	else if (((mcFormat.meSourceOpacity == CPO_None) || (mcFormat.meSourceOpacity == CPO_Opaque)) && !bSameLayout && bDestOpacity)
	{
		return CreateImageRowBlitterByteAlignedOpaqueDestAlpha(pcFormat, pcBlitterFactory, bAllowSizing);
	}
	else if ((mcFormat.meSourceAlphaBits == ARGB_8bit) && (mcFormat.meColourBits == CRGB_24bit) && !bDestOpacity)
	{
		return CreateImageRowBlitterRGBByteAlphaByteTranslucent(pcFormat, pcBlitterFactory, bAllowSizing);
	}
	else if ((mcFormat.meSourceAlphaBits == ARGB_8bit) && (mcFormat.meColourBits == CRGB_24bit) && bDestOpacity)
	{
		return CreateImageRowBlitterRGBByteAlphaByteTranslucentDestAlpha(pcFormat, pcBlitterFactory, bAllowSizing);
	}
	else
	{
		//Fallback to an accessor based "blitter".
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageBlitter::CreateImageRowBlitterContiguous(CImageBlitterFormat* pcFormat, CImageRowBlitterFactory* pcBlitterFactory, bool bAllowSizing)
{
	return CreateImageRowBlitterUseCacheFunc(pcFormat, pcBlitterFactory, &CImageRowBlitterFactory::CreateImageRowBlitterContiguous, bAllowSizing);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageBlitter::CreateImageRowBlitterByteAlignedOpaque(CImageBlitterFormat* pcFormat, CImageRowBlitterFactory* pcBlitterFactory, bool bAllowSizing)
{
	return CreateImageRowBlitterUseCacheFunc(pcFormat, pcBlitterFactory, &CImageRowBlitterFactory::CreateImageRowBlitterByteAlignedOpaque, bAllowSizing);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageBlitter::CreateImageRowBlitterByteAlignedOpaqueDestAlpha(CImageBlitterFormat* pcFormat, CImageRowBlitterFactory* pcBlitterFactory, bool bAllowSizing)
{
	return CreateImageRowBlitterUseCacheFunc(pcFormat, pcBlitterFactory, &CImageRowBlitterFactory::CreateImageRowBlitterByteAlignedOpaqueDestAlpha, bAllowSizing);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageBlitter::CreateImageRowBlitterUseCacheFunc(CImageBlitterFormat* pcFormat, CImageRowBlitterFactory* pcBlitterFactory, CreateImageRowBlitterFunc fCreate, bool bAllowSizing)
{
	CInt32Rect				cRect;
	size					y;
	size					uiBottom;
	size					xEnd;
	size					xStart;
	CBaseImageRowBlitter*	pcRowBlitter;

	SourceCel()->GetImageSourceBounds(&cRect);
	uiBottom = cRect.GetBottom();
	xEnd = cRect.GetRight();
	xStart = cRect.GetLeft();
	for (y = cRect.GetTop(); y < uiBottom; y++)
	{
		pcRowBlitter = (pcBlitterFactory->*fCreate)();
		AddBlitter(pcRowBlitter, pcBlitterFactory, xStart, xEnd, y, bAllowSizing);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageBlitter::CreateImageRowBlitterRGBByteAlphaByteTranslucent(CImageBlitterFormat* pcFormat, CImageRowBlitterFactory* pcBlitterFactory, bool bAllowSizing)
{
	return CreateImageRowBlitterRGBByteAlphaByteUseCacheFunc(pcFormat, pcBlitterFactory, &CImageRowBlitterFactory::CreateImageRowBlitterRGBByteAlphaByteTranslucent, &CImageRowBlitterFactory::CreateImageRowBlitterByteAlignedOpaque, bAllowSizing);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageBlitter::CreateImageRowBlitterRGBByteAlphaByteTranslucentDestAlpha(CImageBlitterFormat* pcFormat, CImageRowBlitterFactory* pcBlitterFactory, bool bAllowSizing)
{
	return CreateImageRowBlitterRGBByteAlphaByteUseCacheFunc(pcFormat, pcBlitterFactory, &CImageRowBlitterFactory::CreateImageRowBlitterRGBByteAlphaByteTranslucentDestAlpha, &CImageRowBlitterFactory::CreateImageRowBlitterByteAlignedOpaqueDestAlpha, bAllowSizing);
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageBlitter::CreateImageRowBlitterRGBByteAlphaByteUseCacheFunc(CImageBlitterFormat* pcFormat, CImageRowBlitterFactory* pcBlitterFactory, CreateImageRowBlitterFunc fCreateRGBByteAlphaByteTranslucent, CreateImageRowBlitterFunc fCreateByteAlignedOpaque, bool bAllowSizing)
{
	return CreateImageRowBlittersByOpacity((pcBlitterFactory->*fCreateRGBByteAlphaByteTranslucent)(), (pcBlitterFactory->*fCreateByteAlignedOpaque)(), pcBlitterFactory, bAllowSizing);
}


//////////////////////////////////////////////////////////////////////////
//
// The cel's rows as runs of pixels, each drawn by pcTranslucent if its
// pixels are neither clear nor opaque, by pcOpaque if they are opaque;
// clear runs aren't drawn.
//
//////////////////////////////////////////////////////////////////////////
bool CImageBlitter::CreateImageRowBlittersByOpacity(CBaseImageRowBlitter* pcTranslucent, CBaseImageRowBlitter* pcOpaque, CImageRowBlitterFactory* pcBlitterFactory, bool bAllowSizing)
{
	CInt32Rect				cRect;
	size					x, y;
	size					uiBottom;
	size					xEnd;
	size					xStart;
	Ptr<CImage>				pSourceImage;
	size					uiAlpha;
	CImageAccessor*			pcAccessorOpacity;
	size					uiLastType;
	size					uiThisType;

	pSourceImage = SourceCel()->GetSourceImage();
	pcAccessorOpacity = CImageAccessorCreator::Create(&pSourceImage, PT_uint8, IMAGE_OPACITY, CHANNEL_STOP);

	SourceCel()->GetImageSourceBounds(&cRect);
	uiBottom = cRect.GetBottom();
	xEnd = cRect.GetRight();
	uiLastType = 0;
	for (y = cRect.GetTop(); y < uiBottom; y++)
	{
		xStart = cRect.GetLeft();
		for (x = xStart; x < xEnd; x++)
		{
			uiAlpha = *((uint8*)pcAccessorOpacity->Get((int32)x, (int32)y));
			if (uiAlpha == 0)
			{
				uiThisType = 0;
			}
			else if (uiAlpha == 255)
			{
				uiThisType = 255;
			}
			else
			{
				uiThisType = 1;
			}

			if (uiLastType != uiThisType)
			{
				if (uiLastType == 1)
				{
					AddBlitter(pcTranslucent, pcBlitterFactory, xStart, x, y, bAllowSizing);
				}
				else if (uiLastType == 255)
				{
					AddBlitter(pcOpaque, pcBlitterFactory, xStart, x, y, bAllowSizing);
				}
				xStart = x;
				uiLastType = uiThisType;
			}
		}

		if (uiLastType != 0)
		{
			if (uiLastType == 1)
			{
				AddBlitter(pcTranslucent, pcBlitterFactory, xStart, x, y, bAllowSizing);
			}
			else if (uiLastType == 255)
			{
				AddBlitter(pcOpaque, pcBlitterFactory, xStart, x, y, bAllowSizing);
			}
		}
	}

	UFree(pcAccessorOpacity);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageBlitter::Free(void)
{
	SafeKill(mpcSizing);
	maiRowStarts.Kill();
	macRowBlitters.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageBlitter::Class(void)
{
	Transient();  //Made again, for the image as it is, when it is needed: never saved.
	U_Unknown(CArrayOffsetImageRowBlitter, macRowBlitters);
	W_Pointer(mwSourceCel);
	M_Pointer(mpDestImage);
	U_Data(CImageBlitterFormat, mcFormat);
	U_Unknown(CImageBlitterContext, mcContext);
	U_Unknown(CArrayInt32, maiRowStarts);
	U_Pointer(mpcSizing);
	U_Pointer(mpcDestination);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageBlitter::AddBlitter(CBaseImageRowBlitter* pcImageRowBlitter, CImageRowBlitterFactory* pcBlitterFactory, size uiXStart, size uiXEnd, size uiYOffset, bool bAllowSizing)
{
	COffsetImageRowBlitter*			pcOffsetImageRowBlitter;
	CBaseImageRowSizingBlitter*		pcImageRowSizingBlitter;

	if (bAllowSizing)
	{
		pcImageRowSizingBlitter = pcBlitterFactory->CreateImageRowSizingBlitter(pcImageRowBlitter);
	}
	else
	{
		pcImageRowSizingBlitter = NULL;
	}

	pcOffsetImageRowBlitter = macRowBlitters.Add();
	pcOffsetImageRowBlitter->Init(pcImageRowBlitter, pcImageRowSizingBlitter, uiXStart, uiXEnd, uiYOffset);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CImageBlitter::GetCel(void)
{
	return mwSourceCel.Get();
}


//////////////////////////////////////////////////////////////////////////
//
// The cel, while drawing: whoever draws with this keeps it.
//
//////////////////////////////////////////////////////////////////////////
CImageCel* CImageBlitter::SourceCel(void)
{
	return (CImageCel*)mwSourceCel.Object();
}


EColourOpacity CImageBlitter::GetSourceOpacity(void) const { return mcFormat.meSourceOpacity; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageBlitter::PopulateContext(CImageBlitterContext* pcContext)
{
	CColourFormatHelper		cSourceFormatHelper;
	CColourFormatHelper		cDestFormatHelper;

	cSourceFormatHelper.Init(mcFormat.meSourceColourFormat, mcFormat.meColourOrder, mcFormat.meColourBits, mcFormat.meSourceAlphaBits);
	cDestFormatHelper.Init(mcFormat.meDestColourFormat, mcFormat.meColourOrder, mcFormat.meColourBits, mcFormat.meDestAlphaBits);

	pcContext->Init(SourceCel()->GetSourceImage(), mpDestImage, &cSourceFormatHelper, &cDestFormatHelper);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageBlitter::PopulateRowStarts(void)
{
	CInt32Rect					cRect;
	int32						iHeight;
	uint32						y;
	size						ui;
	size						uiNumElements;
	int32*						paiRowStarts;
	COffsetImageRowBlitter*		pcOffsetImageRowBlitter;

	//The segments were added a row at a time from the top so the segments of a row follow on from the row above.
	SourceCel()->GetImageSourceBounds(&cRect);
	iHeight = cRect.GetHeight();
	maiRowStarts.Resize(iHeight + 1);
	paiRowStarts = maiRowStarts.GetData();

	uiNumElements = macRowBlitters.NumElements();
	ui = 0;
	for (y = 0; y <= (uint32)iHeight; y++)
	{
		while (ui < uiNumElements)
		{
			pcOffsetImageRowBlitter = macRowBlitters.Get(ui);
			if ((int32)pcOffsetImageRowBlitter->msOffset.y >= cRect.GetTop() + (int32)y)
			{
				break;
			}
			ui++;
		}
		paiRowStarts[y] = (int32)ui;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageBlitter::PopulateSizingTables(int32 iDestWidth, int32 iDestHeight)
{
	return mpcSizing->PopulateSizingTables(SourceCel()->GetSubImage(), iDestWidth, iDestHeight);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageBlitter::ClipDestRect(CInt32Rect* pcClip, CInt32Rect* pcDestRect)
{
	if (mpcDestination)
	{
		pcDestRect->Init(0, 0, (int32)mpcDestination->muiWidth, (int32)mpcDestination->muiHeight);
	}
	else
	{
		pcDestRect->Init(0, 0, mpDestImage->GetWidth(), mpDestImage->GetHeight());
	}

	if (pcClip)
	{
		if (pcClip->msTopLeft.x > pcDestRect->msTopLeft.x)
		{
			pcDestRect->msTopLeft.x = pcClip->msTopLeft.x;
		}
		if (pcClip->msTopLeft.y > pcDestRect->msTopLeft.y)
		{
			pcDestRect->msTopLeft.y = pcClip->msTopLeft.y;
		}
		if (pcClip->msBottomRight.x < pcDestRect->msBottomRight.x)
		{
			pcDestRect->msBottomRight.x = pcClip->msBottomRight.x;
		}
		if (pcClip->msBottomRight.y < pcDestRect->msBottomRight.y)
		{
			pcDestRect->msBottomRight.y = pcClip->msBottomRight.y;
		}
		if ((pcDestRect->msBottomRight.x <= pcDestRect->msTopLeft.x) ||
			(pcDestRect->msBottomRight.y <= pcDestRect->msTopLeft.y))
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
bool CImageBlitter::Blit(int32 iDestX, int32 iDestY, CInt32Rect* pcClip)
{
	size						uiNumElements;
	size						ui;
	COffsetImageRowBlitter*		pcOffsetImageRowBlitter;
	int32						xSourceStart;
	int32						xSourceEnd;
	int32						ySource;
	CInt32Rect					cDestRect;
	CInt32Rect					cSourceRect;
	int32						yDest;
	int32						xDestStart;
	void*						pvSource;
	void*						pvDest;
	int32						iSourceLeft;
	int32						iSourceTop;
	int32						xDestOffset;
	int32						yDestOffset;
	int32						xLength;
	CSubImage*					pcSubImage;

	pvSource = (void*)SourceCel()->GetSourceImage()->GetConstData();  //Only read: the source doesn't count as changed.
	if (mpcDestination)
	{
		//The destination's pixels may have moved, or be another size, since the last blit.
		mcContext.SetDestination(mpcDestination);
		pvDest = mpcDestination->mpvData;
	}
	else
	{
		pvDest = mpDestImage->GetData();
	}

	//The cel's alignment moves where it is drawn as well as where it is clipped (see GetImageDestBounds).
	pcSubImage = SourceCel()->GetSubImage();
	iSourceLeft = SourceCel()->GetSourceLeft() - pcSubImage->msAlignment.x;
	iSourceTop = SourceCel()->GetSourceTop() - pcSubImage->msAlignment.y;
	if (!ClipDestRect(pcClip, &cDestRect))
	{
		return true;
	}
	SourceCel()->GetImageDestBounds(iDestX, iDestY, &cSourceRect);

	if (cSourceRect.Outside(&cDestRect))
	{
		return true;
	}

	uiNumElements = macRowBlitters.NumElements();
	if (cSourceRect.Inside(&cDestRect))
	{
		for (ui = 0; ui < uiNumElements; ui++)
		{
			pcOffsetImageRowBlitter = macRowBlitters.Get(ui);

			ySource = (int32)pcOffsetImageRowBlitter->msOffset.y;
			yDestOffset = ySource - iSourceTop;
			yDest = iDestY + yDestOffset;

			xSourceStart = (int32)pcOffsetImageRowBlitter->msOffset.x;
			xSourceEnd = (int32)pcOffsetImageRowBlitter->muiXEnd;

			xDestOffset = xSourceStart - iSourceLeft;
			xDestStart = iDestX + xDestOffset;

			pcOffsetImageRowBlitter->mpcBlitter->Copy(&mcContext, pvSource, pvDest, xDestStart, yDest, xSourceStart, xSourceEnd, ySource);
		}

		return true;
	}
	else
	{
		for (ui = 0; ui < uiNumElements; ui++)
		{
			pcOffsetImageRowBlitter = macRowBlitters.Get(ui);

			ySource = (int32)pcOffsetImageRowBlitter->msOffset.y;
			yDestOffset = ySource - iSourceTop;
			yDest = iDestY + yDestOffset;

			if ((yDest >= cDestRect.msTopLeft.y) && (yDest < cDestRect.msBottomRight.y))
			{
				xSourceStart = (int32)pcOffsetImageRowBlitter->msOffset.x;
				xSourceEnd = (int32)pcOffsetImageRowBlitter->muiXEnd;

				xDestOffset = xSourceStart - iSourceLeft;
				xDestStart = iDestX + xDestOffset;

				if (xDestStart < cDestRect.msTopLeft.x)
				{
					xSourceStart += cDestRect.msTopLeft.x - xDestStart;
					xDestStart = cDestRect.msTopLeft.x;
				}
				xLength = xSourceEnd - xSourceStart;
				if (xDestStart + xLength > cDestRect.msBottomRight.x)
				{
					xSourceEnd -= xDestStart + xLength - cDestRect.msBottomRight.x;
				}

				//A row segment can lie entirely outside the clip even when the rest of the cel does not.
				if (xSourceStart >= xSourceEnd)
				{
					continue;
				}

				pcOffsetImageRowBlitter->mpcBlitter->Copy(&mcContext, pvSource, pvDest, xDestStart, yDest, xSourceStart, xSourceEnd, ySource);
			}
		}

		return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageBlitter::Blit(int32 iDestX, int32 iDestY, int32 iDestWidth, int32 iDestHeight, CInt32Rect* pcClip)
{
	CSubImage*					pcSubImage;
	int32						iFullWidth;
	int32						iFullHeight;
	int32						iImageHeight;
	int32						iSourceLeft;
	CInt32Rect					cDestRect;
	int32						iLeft;
	int32						iTop;
	int32						xVisibleStart;
	int32						xVisibleEnd;
	int32						yVisibleStart;
	int32						yVisibleEnd;
	uint32						y;
	int32						iImageRow;
	int32						iLastRow;	//The cel's that the row above was drawn from.
	int32						xStart;
	int32						xEnd;
	int32*						paiSourceX;
	int32*						paiSourceY;
	int32*						paiDestX;
	int32*						paiRowStarts;
	size						ui;
	size						uiEnd;
	COffsetImageRowBlitter*		pcRowBlitter;
	void*						pvSource;
	void*						pvDest;
	void*						pvRow;

	if (!AllowsSizing())
	{
		return false;
	}

	//The whole cel, transparent borders included, is drawn iDestWidth by iDestHeight.  Rows and columns of the cel are
	//repeated to stretch it and dropped to shrink it.
	pcSubImage = SourceCel()->GetSubImage();
	iFullWidth = pcSubImage->GetFullWidth();
	iFullHeight = pcSubImage->GetFullHeight();
	if ((iDestWidth == iFullWidth) && (iDestHeight == iFullHeight))
	{
		return Blit(iDestX, iDestY, pcClip);
	}

	if ((iDestWidth <= 0) || (iDestHeight <= 0) || (iFullWidth <= 0) || (iFullHeight <= 0))
	{
		return true;
	}

	if (!ClipDestRect(pcClip, &cDestRect))
	{
		return true;
	}

	//The alignment is sized with the cel so a centred cel stays centred on its position.
	iLeft = iDestX + (int32)(((int64)pcSubImage->msAlignment.x * iDestWidth) / iFullWidth);
	iTop = iDestY + (int32)(((int64)pcSubImage->msAlignment.y * iDestHeight) / iFullHeight);

	//The visible part of the sized cel relative to its top left.
	xVisibleStart = cDestRect.msTopLeft.x - iLeft;
	if (xVisibleStart < 0)
	{
		xVisibleStart = 0;
	}
	xVisibleEnd = cDestRect.msBottomRight.x - iLeft;
	if (xVisibleEnd > iDestWidth)
	{
		xVisibleEnd = iDestWidth;
	}
	yVisibleStart = cDestRect.msTopLeft.y - iTop;
	if (yVisibleStart < 0)
	{
		yVisibleStart = 0;
	}
	yVisibleEnd = cDestRect.msBottomRight.y - iTop;
	if (yVisibleEnd > iDestHeight)
	{
		yVisibleEnd = iDestHeight;
	}
	if ((xVisibleStart >= xVisibleEnd) || (yVisibleStart >= yVisibleEnd))
	{
		return true;
	}

	PopulateSizingTables(iDestWidth, iDestHeight);

	pvSource = (void*)SourceCel()->GetSourceImage()->GetConstData();
	pvDest = mpDestImage->GetData();
	paiSourceX = mpcSizing->GetSizedSourceX();
	paiSourceY = mpcSizing->GetSizedSourceY();
	paiDestX = mpcSizing->GetSizedDestX();
	paiRowStarts = maiRowStarts.GetData();
	iSourceLeft = pcSubImage->mcImageRect.msTopLeft.x - pcSubImage->msOffsetTopLeft.x;
	iImageHeight = pcSubImage->GetImageHeight();

	iLastRow = -1;
	for (y = (uint32)yVisibleStart; y < (uint32)yVisibleEnd; y++)
	{
		//Rows in the cel's transparent borders have nothing to draw.
		iImageRow = paiSourceY[y];
		if ((iImageRow < 0) || (iImageRow >= iImageHeight))
		{
			continue;
		}

		uiEnd = paiRowStarts[iImageRow + 1];
		for (ui = paiRowStarts[iImageRow]; ui < uiEnd; ui++)
		{
			pcRowBlitter = macRowBlitters.Get(ui);

			xStart = paiDestX[(int32)pcRowBlitter->msOffset.x - iSourceLeft];
			xEnd = paiDestX[(int32)pcRowBlitter->muiXEnd - iSourceLeft];
			if (xStart < xVisibleStart)
			{
				xStart = xVisibleStart;
			}
			if (xEnd > xVisibleEnd)
			{
				xEnd = xVisibleEnd;
			}

			//Shrinking can drop every column of a segment and clipping can leave a segment entirely outside.
			if (xStart >= xEnd)
			{
				continue;
			}

			if (iDestWidth == iFullWidth)
			{
				//Only the height changes so the columns are copied one for one by the faster blitters.
				pcRowBlitter->mpcBlitter->Copy(&mcContext, pvSource, pvDest, iLeft + xStart, iTop + (int32)y, paiSourceX[xStart], paiSourceX[xStart] + (xEnd - xStart), pcRowBlitter->msOffset.y);
			}
			else if ((iImageRow == iLastRow) && pcRowBlitter->mpcSizingBlitter->WritesWholePixels(&mcContext))
			{
				pvRow = RemapSinglePointer(pvDest, (iTop + (lsize)y) * mcContext.miDestRowStride + (iLeft + (lsize)xStart) * mcContext.miDestPixelStride);
				memcpy(pvRow, RemapSinglePointer(pvRow, -(ptrdiff)mcContext.miDestRowStride), (size)(xEnd - xStart) * mcContext.miDestPixelStride);
			}
			else
			{
				pcRowBlitter->mpcSizingBlitter->Copy(&mcContext, pvSource, pvDest, iLeft + xStart, iLeft + xEnd, iTop + (int32)y, &paiSourceX[xStart], pcRowBlitter->msOffset.y);
			}
		}
		iLastRow = iImageRow;
	}

	return true;
}

