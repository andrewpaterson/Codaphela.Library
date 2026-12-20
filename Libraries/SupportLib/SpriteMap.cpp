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
#include "BaseLib/Logger.h"
#include "BaseLib/LogString.h"
#include "StandardLib/Objects.h"
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"
#include "ImageCelBlitterCache.h"
#include "SpriteMap.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSpriteMap::Init(void)
{
	PreInit();

	CBlockMap::Init();
	mpCache = NULL;
	mpViewport = NULL;
	masSprites.Init();
	maCels.Init();
	maBlitters.Init();
	mcCelIndices.Init();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSpriteMap::Free(void)
{
	mcCelIndices.Kill();
	masSprites.Kill();
	CBlockMap::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSpriteMap::Class(void)
{
	CBlockMap::Class();
	U_Unknown(CArraySprite, masSprites);
	M_Embedded(maCels);
	M_TransientEmbedded(maBlitters);  //Made again by a draw that ensures them.
	U_Unknown(CMapImageCelIndex, mcCelIndices);
	M_TransientPointer(mpCache);  //Given back by its CMaps (SetCacheAndViewport), or SetBlitterCache.
	M_TransientPointer(mpViewport);  //Likewise, or SetViewport.
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CSpriteMap::Load(CObjectReader* pcFile)
{
	size		ui;
	size		uiNumSprites;
	SSprite*	psSprite;

	masSprites.Init();
	mcCelIndices.Init();
	ReturnOnFalse(CBlockMap::Load(pcFile));
	ReturnOnFalse(pcFile->ReadSize(&uiNumSprites));
	for (ui = 0; ui < uiNumSprites; ui++)
	{
		psSprite = masSprites.Add();
		ReturnOnFalse(pcFile->ReadInt32(&psSprite->sPosition.x));
		ReturnOnFalse(pcFile->ReadInt32(&psSprite->sPosition.y));
		ReturnOnFalse(pcFile->ReadSize(&psSprite->uiCel));
		if (psSprite->uiCel >= maCels.NumElements())
		{
			return gcLogger.Error2(__METHOD__, " Sprite [", SizeToString(ui), "] draws cel [", SizeToString(psSprite->uiCel), "] of a map with [", SizeToString(maCels.NumElements()), "] cels.", NULL);
		}
	}
	//The cels aren't pointed to yet: the lookup is made when a cel is next added (AddImageCel).
	if (maBlitters.NumElements() != maCels.NumElements())
	{
		return gcLogger.Error2(__METHOD__, " A map of [", SizeToString(maCels.NumElements()), "] cels has [", SizeToString(maBlitters.NumElements()), "] blitters.", NULL);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CSpriteMap::Save(CObjectWriter* pcFile)
{
	size		ui;
	size		uiNumSprites;
	SSprite*	psSprite;

	ReturnOnFalse(CBlockMap::Save(pcFile));
	uiNumSprites = masSprites.NumElements();
	ReturnOnFalse(pcFile->WriteSize(uiNumSprites));
	for (ui = 0; ui < uiNumSprites; ui++)
	{
		psSprite = masSprites.Get(ui);
		ReturnOnFalse(pcFile->WriteInt32(psSprite->sPosition.x));
		ReturnOnFalse(pcFile->WriteInt32(psSprite->sPosition.y));
		ReturnOnFalse(pcFile->WriteSize(psSprite->uiCel));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CSpriteMap::AddSprite(Ptr<CImageCel> pCel, int32 x, int32 y)
{
	return AddSprite((CImageCel*)pCel.Object(), x, y);
}


//////////////////////////////////////////////////////////////////////////
//
// pcCel is held by the map once it is added, so a caller holding it
// (a font's glyph) needn't make a Ptr for each sprite: on the HCP65 those
// were much of laying out a label (HCP65's DRGViewerFixes F4).
//
//////////////////////////////////////////////////////////////////////////
bool CSpriteMap::AddSprite(CImageCel* pcCel, int32 x, int32 y)
{
	SSprite*	psSprite;

	if (pcCel == NULL)
	{
		return false;
	}

	psSprite = masSprites.Add();
	psSprite->sPosition.Init(x, y);
	psSprite->uiCel = AddCel(pcCel);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The sprites from uiFirst on are taken out (the last added, as text laid
// out again from a line on).  The cels they drew are kept.
//
//////////////////////////////////////////////////////////////////////////
void CSpriteMap::RemoveSprites(size uiFirst)
{
	if (uiFirst < masSprites.NumElements())
	{
		masSprites.RemoveRange(uiFirst, masSprites.NumElements());
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
// The index of the cel in maCels, adding it if it isn't there yet.		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CSpriteMap::AddCel(CImageCel* pcCel)
{
	size	uiCel;
	bool	bAdded;

	uiCel = AddImageCel(&maCels, &mcCelIndices, pcCel, &bAdded);
	if (bAdded)
	{
		maBlitters.Add(NULL);
	}
	return uiCel;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CSpriteMap::NumSprites(void) const
{
	return masSprites.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SSprite* CSpriteMap::GetSprite(size uiIndex)
{
	return masSprites.SafeGet(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CSpriteMap::NumCels(void)
{
	return maCels.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CSpriteMap::GetCel(size uiCel)
{
	return maCels.Get(uiCel);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CSpriteMap::Clear(void)
{
	masSprites.ReInit();
	maCels.RemoveAll();
	maBlitters.RemoveAll();
	mcCelIndices.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CSpriteMap::BeginChange(void)
{
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CSpriteMap::EndChange(void)
{
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CSpriteMap::FindImageCels(CInt32Rect* pcRectangle, MapImageCelFunction pSpriteFunction)
{
	size			uiNumSprites;
	size			uiSprite;
	SSprite*		psSprite;
	Ptr<CImageCel>	pCel;
	CInt32Rect		cCelRect;

	uiNumSprites = masSprites.NumElements();
	for (uiSprite = 0; uiSprite < uiNumSprites; uiSprite++)
	{
		psSprite = masSprites.Get(uiSprite);
		pCel = maCels.Get(psSprite->uiCel);
		pCel->GetImageDestBounds(psSprite->sPosition.x, psSprite->sPosition.y, &cCelRect);
		if (pcRectangle->Intersect(&cCelRect))
		{
			pSpriteFunction(pCel, cCelRect.msTopLeft.x - pcRectangle->msTopLeft.x, cCelRect.msTopLeft.y - pcRectangle->msTopLeft.y);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CSpriteMap::GetImageDestBounds(CInt32Rect* pcRect)
{
	size		ui;
	size		uiNumElements;
	SSprite*	psSprite;
	CImageCel*	pcCel;
	CSubImage*	pcSubImage;
	CInt32Rect	cBounding;
	CInt32Rect	cCelRect;

	if (pcRect)
	{
		uiNumElements = masSprites.NumElements();
		if (uiNumElements > 0)
		{
			cBounding.Init();
			for (ui = 0; ui < uiNumElements; ui++)
			{
				psSprite = masSprites.Get(ui);
				pcCel = maCels.GetPlain(psSprite->uiCel);
				pcSubImage = pcCel->GetSubImage();
				if (ui == 0)
				{
					pcSubImage->GetImageDestBounds(psSprite->sPosition.x, psSprite->sPosition.y, &cBounding);
				}
				else
				{
					pcSubImage->GetImageDestBounds(psSprite->sPosition.x, psSprite->sPosition.y, &cCelRect);
					cBounding.GrowToContain(&cCelRect);
				}
			}
			pcRect->Init(&cBounding);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CSpriteMap::GetFullDestBounds(CInt32Rect* pcRect)
{
	size		ui;
	size		uiNumElements;
	SSprite*	psSprite;
	CImageCel*	pcCel;
	CSubImage*	pcSubImage;
	CInt32Rect	cBounding;
	CInt32Rect	cCelRect;

	if (pcRect)
	{
		uiNumElements = masSprites.NumElements();
		if (uiNumElements > 0)
		{
			cBounding.Init();
			for (ui = 0; ui < uiNumElements; ui++)
			{
				psSprite = masSprites.Get(ui);
				pcCel = maCels.GetPlain(psSprite->uiCel);
				pcSubImage = pcCel->GetSubImage();
				if (ui == 0)
				{
					pcSubImage->GetFullDestBounds(psSprite->sPosition.x, psSprite->sPosition.y, &cBounding);
				}
				else
				{
					pcSubImage->GetFullDestBounds(psSprite->sPosition.x, psSprite->sPosition.y, &cCelRect);
					cBounding.GrowToContain(&cCelRect);
				}
			}
			pcRect->Init(&cBounding);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CSpriteMap::WriteToImage(void)
{
	bool						bResult;
	Ptr<CImageCelBlitterCache>	pOldCache;
	Ptr<CImage>					pOldViewport;
	Ptr<CImage>					pImage;
	bool						bExists;
	CInt32Rect					cBoundingRect;

	bExists = GetFullDestBounds(&cBoundingRect);
	if (!bExists)
	{
		return NULL;
	}

	pOldViewport = mpViewport;
	pOldCache = mpCache;

	pImage = CreateViewportImage(Lifetime(), &cBoundingRect);

	mpViewport = pImage;
	mpCache = CreateBlitterCache();
	ClearCelBlitters();

	bResult = BlitSprites(cBoundingRect.msTopLeft.x, cBoundingRect.msTopLeft.y, NULL, true);

	ClearCelBlitters();
	mpViewport = pOldViewport;
	mpCache = pOldCache;

	if (!bResult)
	{
		return NULL;
	}
	return pImage;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CSpriteMap::CreateCelBlitters(void)
{
	size	ui;
	size	uiNumElements;
	bool	bResult;

	if (mpCache && mpViewport)
	{
		uiNumElements = maCels.NumElements();
		for (ui = 0; ui < uiNumElements; ui++)
		{
			bResult = CreateCelBlitter(ui);
			if (!bResult)
			{
				return false;
			}
		}
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CSpriteMap::HasCelBlitters(void)
{
	size	ui;
	size	uiNumElements;

	if (mpCache && mpViewport)
	{
		if (mpCache->GetDestImage() == mpViewport)
		{
			uiNumElements = maBlitters.NumElements();
			for (ui = 0; ui < uiNumElements; ui++)
			{
				if (maBlitters.UnsafeGetObject(ui) == NULL)
				{
					return false;
				}
			}
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CSpriteMap::UsesCelBlitters(void)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CSpriteMap::CreateCelBlitter(size uiCel)
{
	Ptr<CImageBlitter>	pBlitter;
	CImageBlitter*		pcBlitter;

	if (mpCache && mpViewport)
	{
		if (mpCache->GetDestImage() == mpViewport)
		{
			//The cache usually has the cel's blitter (another map drew it): found with plain pointers, a Ptr made only
			//for the map to keep it.
			pcBlitter = mpCache->FindImageBlitter(maCels.GetPlain(uiCel));
			if (pcBlitter != NULL)
			{
				maBlitters.Set(uiCel, Ptr<CImageBlitter>(pcBlitter));
				return true;
			}

			pBlitter = mpCache->CreateImageBlitter(maCels.Get(uiCel));
			if (pBlitter.IsNull())
			{
				return false;
			}
			maBlitters.Set(uiCel, pBlitter);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CSpriteMap::ClearCelBlitters(void)
{
	size	ui;
	size	uiNumElements;

	uiNumElements = maBlitters.NumElements();
	for (ui = 0; ui < uiNumElements; ui++)
	{
		maBlitters.Set(ui, NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: a sprite map and a tile layer draw their own cels; older than the lifetime parameter.
Ptr<CImage> CSpriteMap::CreateViewportImage(ELifetime eLifetime, CInt32Rect* pcBoundingRect)
{
	size			uiWidth;
	size			uiHeight;
	size			uiPadding;
	Ptr<CImage>		pDestImage;

	uiWidth = pcBoundingRect->GetWidth();
	uiHeight = pcBoundingRect->GetHeight();
	if (uiWidth % 8 != 0)
	{
		uiPadding = (8 - uiWidth % 8);
		uiWidth += uiPadding;
	}

	pDestImage = OLMalloc<CImage>(eLifetime, (uint32)uiWidth, (uint32)uiHeight, PT_uint8, IMAGE_OPACITY, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
	if (pDestImage)
	{
		pDestImage->Black();
	}
	return pDestImage;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CSpriteMap::CreateViewportImage(ELifetime eLifetime)
{
	bool			bExists;
	CInt32Rect		cBoundingRect;

	bExists = GetFullDestBounds(&cBoundingRect);
	if (!bExists)
	{
		return NULL;
	}

	return CreateViewportImage(eLifetime, &cBoundingRect);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCelBlitterCache> CSpriteMap::CreateBlitterCache(void)
{
	if (mpViewport)
	{
		return OTMalloc<CImageCelBlitterCache>(mpViewport);
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CSpriteMap::BlitClipped(CInt32Rect* pcViewportRect, CInt32Rect* pcClip, bool bEnsureBlitters)
{
	CInt32Rect	cClip;

	if (pcClip == NULL)
	{
		return BlitSprites(pcViewportRect->msTopLeft.x, pcViewportRect->msTopLeft.y, NULL, bEnsureBlitters);
	}

	//The blitters clip in the viewport's pixels.
	cClip.Init(pcClip->msTopLeft.x - pcViewportRect->msTopLeft.x, pcClip->msTopLeft.y - pcViewportRect->msTopLeft.y, pcClip->msBottomRight.x - pcViewportRect->msTopLeft.x, pcClip->msBottomRight.y - pcViewportRect->msTopLeft.y);
	return BlitSprites(pcViewportRect->msTopLeft.x, pcViewportRect->msTopLeft.y, &cClip, bEnsureBlitters);
}


//////////////////////////////////////////////////////////////////////////
//																		//
// Blits every sprite with iLeft, iTop of the map at the viewport's		//
// top left, cut to pcClip (viewport pixels, NULL for none).			//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CSpriteMap::BlitSprites(int32 iLeft, int32 iTop, CInt32Rect* pcClip, bool bEnsureBlitters)
{
	size			ui;
	size			uiNumElements;
	SSprite*		psSprite;
	CImageBlitter*	pcBlitter;
	bool			bResult;

	uiNumElements = masSprites.NumElements();
	for (ui = 0; ui < uiNumElements; ui++)
	{
		psSprite = masSprites.Get(ui);
		pcBlitter = (CImageBlitter*)maBlitters.UnsafeGetObject(psSprite->uiCel);
		if (pcBlitter == NULL)
		{
			if (!bEnsureBlitters)
			{
				return false;
			}
			bResult = CreateCelBlitter(psSprite->uiCel);
			if (!bResult)
			{
				return false;
			}
			pcBlitter = (CImageBlitter*)maBlitters.UnsafeGetObject(psSprite->uiCel);
		}

		bResult = pcBlitter->Blit(psSprite->sPosition.x - iLeft, psSprite->sPosition.y - iTop, pcClip);
		if (!bResult)
		{
			return false;
		}
	}

	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void		CSpriteMap::SetBlitterCache(Ptr<CImageCelBlitterCache> pCache) { mpCache = pCache; }
void		CSpriteMap::SetViewport(Ptr<CImage> pViewport) { mpViewport = pViewport; }
Ptr<CImage> CSpriteMap::GetViewport(void) const { return mpViewport; }

