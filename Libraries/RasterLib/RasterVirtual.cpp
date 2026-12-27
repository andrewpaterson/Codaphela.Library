/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela RasterLib

Codaphela RasterLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela RasterLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela RasterLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/GlobalMemory.h"
#include "RasterArray.h"
#include "RasterVirtual.h"


//////////////////////////////////////////////////////////////////////////
//
// Every slot empty and every page out of the cache.  False, with nothing
// allocated, if there isn't the memory: then it mustn't be used.
//
//////////////////////////////////////////////////////////////////////////
bool CRasterVirtual::Init(int32 iPages, int32 iSlots)
{
	SRasterVirtualSlot*	psSlot;
	uint64				uiSide;
	size				uiTotal;
	int32				iLevel;
	int32				i;

	miPages = (iPages > 0) ? iPages : 1;
	miLevels = 1;
	while ((1 << (miLevels - 1)) < miPages)
	{
		miLevels++;
	}
	miSlots = (iSlots > 0) ? iSlots : 1;
	muiFrame = 0;
	muiNumPages = 0;

	maiLevelStarts.Init();
	uiTotal = 0;
	for (iLevel = 0; iLevel < miLevels; iLevel++)
	{
		maiLevelStarts.Add((int)uiTotal);
		uiTotal += (size)NumPages(iLevel) * (size)NumPages(iLevel);
	}
	maiTable.Init();
	mauiColours.Init();
	mauiNormals.Init();
	masSlots.Init();
	uiSide = (uint64)miSlots * RASTER_VIRTUAL_PAGE;
	if (!RasterResize(&maiTable, uiTotal) || !RasterResize(&mauiColours, uiSide * uiSide) || !RasterResize(&mauiNormals, uiSide * uiSide) || !RasterResize(&masSlots, (uint64)miSlots * (uint64)miSlots))
	{
		Kill();
		return false;
	}
	maiTable.SetArrayValues(-1);
	for (i = 0; i < miSlots * miSlots; i++)
	{
		psSlot = masSlots.Get((size)i);
		psSlot->iLevel = -1;
		psSlot->iX = 0;
		psSlot->iY = 0;
		psSlot->uiFrame = 0;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRasterVirtual::Kill(void)
{
	masSlots.Kill();
	mauiNormals.Kill();
	mauiColours.Kill();
	maiTable.Kill();
	maiLevelStarts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The pages drawn from after this are this frame's.
//
//////////////////////////////////////////////////////////////////////////
void CRasterVirtual::BeginFrame(void)
{
	muiFrame++;
}


//////////////////////////////////////////////////////////////////////////
//
// A side, at a level: at least one.
//
//////////////////////////////////////////////////////////////////////////
int32 CRasterVirtual::NumPages(int32 iLevel)
{
	int32	iPages;

	iPages = miPages >> iLevel;
	return (iPages > 0) ? iPages : 1;
}


//////////////////////////////////////////////////////////////////////////
//
// A side, in texels at level 0.
//
//////////////////////////////////////////////////////////////////////////
int32 CRasterVirtual::GetSize(void)
{
	return miPages * RASTER_VIRTUAL_USED;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CRasterVirtual::HasPage(int32 iLevel, int32 iX, int32 iY)
{
	return maiTable.GetValue((size)WantedBit(iLevel, iX, iY)) >= 0;
}


//////////////////////////////////////////////////////////////////////////
//
// An empty slot, or the one used least lately that isn't the last level's
// page and wasn't used this frame, the first of those used as lately; -1
// if there's none.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: CVulkanVirtual's, of its own slots: the two share no base, and a Vulkan slot has more in it.
int32 CRasterVirtual::ChooseSlot(void)
{
	SRasterVirtualSlot*	psSlot;
	SRasterVirtualSlot*	psBest;
	int32				iSlot;
	int32				iBest;

	iBest = -1;
	psBest = NULL;
	for (iSlot = 0; iSlot < miSlots * miSlots; iSlot++)
	{
		psSlot = masSlots.Get((size)iSlot);
		if (psSlot->iLevel < 0)
		{
			return iSlot;
		}
		if ((psSlot->iLevel == miLevels - 1) || (psSlot->uiFrame == muiFrame))
		{
			continue;
		}
		if ((psBest == NULL) || (psSlot->uiFrame < psBest->uiFrame))
		{
			iBest = iSlot;
			psBest = psSlot;
		}
	}
	return iBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether AddPage would take a page: it's there, or a slot can be let go.
//
//////////////////////////////////////////////////////////////////////////
bool CRasterVirtual::CanAdd(int32 iLevel, int32 iX, int32 iY)
{
	return HasPage(iLevel, iX, iY) || (ChooseSlot() >= 0);
}


//////////////////////////////////////////////////////////////////////////
//
// A page's texels (RASTER_VIRTUAL_PAGE square, 0xAARRGGBB; normals may be
// NULL) into the cache: an empty slot, or the slot ChooseSlot lets go.  Its
// slot, or -1 if every page there is the last level's or used this frame.
//
//////////////////////////////////////////////////////////////////////////
int32 CRasterVirtual::AddPage(int32 iLevel, int32 iX, int32 iY, uint32* puiColours, uint32* puiNormals)
{
	SRasterVirtualSlot*	psSlot;
	size				uiEntry;
	size				uiStride;
	size				uiStart;
	int32				iSlot;
	int32				y;

	uiEntry = WantedBit(iLevel, iX, iY);
	iSlot = maiTable.GetValue(uiEntry);
	if (iSlot < 0)
	{
		iSlot = ChooseSlot();
		if (iSlot < 0)
		{
			return -1;
		}
		psSlot = masSlots.Get((size)iSlot);
		if (psSlot->iLevel >= 0)
		{
			maiTable.SetValue(WantedBit(psSlot->iLevel, psSlot->iX, psSlot->iY), -1);
		}
		else
		{
			muiNumPages++;
		}
		psSlot->iLevel = iLevel;
		psSlot->iX = iX;
		psSlot->iY = iY;
		maiTable.SetValue(uiEntry, iSlot);
	}
	psSlot = masSlots.Get((size)iSlot);
	psSlot->uiFrame = muiFrame;

	uiStride = (size)miSlots * RASTER_VIRTUAL_PAGE;
	uiStart = (((size)(iSlot / miSlots) * RASTER_VIRTUAL_PAGE) * uiStride) + ((size)(iSlot % miSlots) * RASTER_VIRTUAL_PAGE);
	for (y = 0; y < RASTER_VIRTUAL_PAGE; y++)
	{
		memcpy(mauiColours.GetData() + uiStart + ((size)y * uiStride), puiColours + ((size)y * RASTER_VIRTUAL_PAGE), RASTER_VIRTUAL_PAGE * sizeof(uint32));
		if (puiNormals)
		{
			memcpy(mauiNormals.GetData() + uiStart + ((size)y * uiStride), puiNormals + ((size)y * RASTER_VIRTUAL_PAGE), RASTER_VIRTUAL_PAGE * sizeof(uint32));
		}
	}
	return iSlot;
}


//////////////////////////////////////////////////////////////////////////
//
// A page's bit in a wanted bitmap, and its entry in the page table.
//
//////////////////////////////////////////////////////////////////////////
size CRasterVirtual::WantedBit(int32 iLevel, int32 iX, int32 iY)
{
	return (size)maiLevelStarts.GetValue((size)iLevel) + ((size)iY * (size)NumPages(iLevel)) + (size)iX;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CRasterVirtual::NumWantedWords(void)
{
	return (maiTable.NumElements() + 31) / 32;
}


//////////////////////////////////////////////////////////////////////////
//
// Every page some bitmap of apuiWanted has, joined, and the bitmaps
// cleared: those the cache has are marked used this frame (and the pages
// coarser that hold them), and those it hasn't go in paiDest, three ints
// each (level, x, y), the coarsest first.
//
//////////////////////////////////////////////////////////////////////////
void CRasterVirtual::WantedPages(CArrayInt* paiDest, uint32** apuiWanted, size uiNumWanted)
{
	size	uiWords;
	size	uiWord;
	size	i;
	uint32	uiBits;
	int32	iLevel;
	int32	iCoarser;
	int32	iIndex;
	int32	iPages;
	int32	iX;
	int32	iY;
	int32	iSlot;

	uiWords = NumWantedWords();
	for (iLevel = miLevels - 1; iLevel >= 0; iLevel--)
	{
		iPages = NumPages(iLevel);
		for (iIndex = 0; iIndex < iPages * iPages; iIndex++)
		{
			uiWord = (size)(maiLevelStarts.GetValue((size)iLevel) + iIndex);
			uiBits = 0;
			for (i = 0; i < uiNumWanted; i++)
			{
				uiBits |= apuiWanted[i][uiWord / 32];
			}
			if ((uiBits & (1u << (uiWord % 32))) == 0)
			{
				continue;
			}
			iX = iIndex % iPages;
			iY = iIndex / iPages;
			if (maiTable.GetValue(uiWord) < 0)
			{
				paiDest->Add(iLevel);
				paiDest->Add(iX);
				paiDest->Add(iY);
			}
			for (iCoarser = iLevel; iCoarser < miLevels; iCoarser++)
			{
				iSlot = maiTable.GetValue(WantedBit(iCoarser, iX >> (iCoarser - iLevel), iY >> (iCoarser - iLevel)));
				if (iSlot >= 0)
				{
					masSlots.Get((size)iSlot)->uiFrame = muiFrame;
				}
			}
		}
	}
	for (i = 0; i < uiNumWanted; i++)
	{
		memset(apuiWanted[i], 0, uiWords * sizeof(uint32));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The slot of the page a UV is in at *piLevel, or the nearest coarser
// level's that the cache has (*piLevel moved to it); -1 for none.
//
//////////////////////////////////////////////////////////////////////////
FORCE_INLINE int32 CRasterVirtual::FindSlot(int32* piLevel, int64 iU, int64 iV)
{
	int32	iLevel;
	int32	iPages;
	int64	iSize;
	int32	iX;
	int32	iY;
	int32	iSlot;

	for (iLevel = *piLevel; iLevel < miLevels; iLevel++)
	{
		iPages = NumPages(iLevel);
		iSize = (int64)iPages * RASTER_VIRTUAL_USED;
		iX = (int32)(((iU * iSize) >> RASTER_UV_BITS) / RASTER_VIRTUAL_USED);
		iY = (int32)(((iV * iSize) >> RASTER_UV_BITS) / RASTER_VIRTUAL_USED);
		iSlot = maiTable.GetValue((size)maiLevelStarts.GetValue((size)iLevel) + ((size)iY * (size)iPages) + (size)iX);
		if (iSlot >= 0)
		{
			*piLevel = iLevel;
			return iSlot;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// A texel of a cached page: the one a UV is in, or the four round it
// blended (the page's border holds those past its edge).
//
//////////////////////////////////////////////////////////////////////////
FORCE_INLINE uint32 CRasterVirtual::SampleLevel(int32 iSlot, int32 iLevel, int64 iU, int64 iV, bool bBilinear, bool bNormals)
{
	uint32*	puiTexels;
	int64	iSize;
	int64	iX;
	int64	iY;
	int32	iPageX;
	int32	iPageY;
	size	uiStride;
	int32	x0;
	int32	y0;
	uint32	uiTop;
	uint32	uiBottom;

	puiTexels = bNormals ? mauiNormals.GetData() : mauiColours.GetData();
	uiStride = (size)miSlots * RASTER_VIRTUAL_PAGE;
	iSize = (int64)NumPages(iLevel) * RASTER_VIRTUAL_USED;
	iPageX = (int32)(((iU * iSize) >> RASTER_UV_BITS) / RASTER_VIRTUAL_USED);
	iPageY = (int32)(((iV * iSize) >> RASTER_UV_BITS) / RASTER_VIRTUAL_USED);

	//Where the page's texels start in the cache, less where its used texels start in the level.
	puiTexels += ((size)(iSlot / miSlots) * RASTER_VIRTUAL_PAGE * uiStride) + ((size)(iSlot % miSlots) * RASTER_VIRTUAL_PAGE);
	if (!bBilinear)
	{
		x0 = (int32)((iU * iSize) >> RASTER_UV_BITS) - (iPageX * RASTER_VIRTUAL_USED) + RASTER_VIRTUAL_BORDER;
		y0 = (int32)((iV * iSize) >> RASTER_UV_BITS) - (iPageY * RASTER_VIRTUAL_USED) + RASTER_VIRTUAL_BORDER;
		return puiTexels[((size)y0 * uiStride) + (size)x0];
	}

	iX = ((iU * iSize) >> (RASTER_UV_BITS - 8)) - 128 - ((int64)iPageX * RASTER_VIRTUAL_USED * 256) + (RASTER_VIRTUAL_BORDER * 256);
	iY = ((iV * iSize) >> (RASTER_UV_BITS - 8)) - 128 - ((int64)iPageY * RASTER_VIRTUAL_USED * 256) + (RASTER_VIRTUAL_BORDER * 256);
	x0 = (int32)(iX >> 8);
	y0 = (int32)(iY >> 8);
	uiTop = RasterTextureBlend(puiTexels[((size)y0 * uiStride) + (size)x0], puiTexels[((size)y0 * uiStride) + (size)(x0 + 1)], (uint32)(iX & 255));
	uiBottom = RasterTextureBlend(puiTexels[((size)(y0 + 1) * uiStride) + (size)x0], puiTexels[((size)(y0 + 1) * uiStride) + (size)(x0 + 1)], (uint32)(iX & 255));
	return RasterTextureBlend(uiTop, uiBottom, (uint32)(iY & 255));
}


//////////////////////////////////////////////////////////////////////////
//
// A texel at a level of detail (RASTER_LOD_BITS of fraction), by eFilter,
// from the colours or the normals.  The page the level of detail wants is
// noted in puiWanted (if not NULL).
//
//////////////////////////////////////////////////////////////////////////
uint32 CRasterVirtual::Sample(int64 iU, int64 iV, int32 iLod, ERasterFilter eFilter, bool bNormals, uint32* puiWanted)
{
	int32	iLevel;
	int32	iFine;
	int32	iCoarse;
	int32	iSlot;
	int32	iPages;
	int64	iSize;
	size	uiBit;
	uint32	uiFine;

	iU = (iU < 0) ? 0 : ((iU >= RASTER_UV_ONE) ? RASTER_UV_ONE - 1 : iU);
	iV = (iV < 0) ? 0 : ((iV >= RASTER_UV_ONE) ? RASTER_UV_ONE - 1 : iV);
	iLod = (iLod < 0) ? 0 : iLod;
	iLevel = (eFilter == RF_Trilinear) ? (iLod >> RASTER_LOD_BITS) : ((iLod + (RASTER_LOD_ONE / 2)) >> RASTER_LOD_BITS);
	iLevel = (iLevel >= miLevels) ? (miLevels - 1) : iLevel;

	if (puiWanted)
	{
		iPages = NumPages(iLevel);
		iSize = (int64)iPages * RASTER_VIRTUAL_USED;
		uiBit = WantedBit(iLevel, (int32)(((iU * iSize) >> RASTER_UV_BITS) / RASTER_VIRTUAL_USED), (int32)(((iV * iSize) >> RASTER_UV_BITS) / RASTER_VIRTUAL_USED));
		puiWanted[uiBit / 32] |= 1u << (uiBit % 32);
	}

	iFine = iLevel;
	iSlot = FindSlot(&iFine, iU, iV);
	if (iSlot < 0)
	{
		return 0xFFFFFFFF;
	}
	if ((eFilter != RF_Trilinear) || (iFine != iLevel) || (iLevel == miLevels - 1))
	{
		return SampleLevel(iSlot, iFine, iU, iV, eFilter != RF_Nearest, bNormals);
	}
	uiFine = SampleLevel(iSlot, iFine, iU, iV, true, bNormals);
	iCoarse = iLevel + 1;
	iSlot = FindSlot(&iCoarse, iU, iV);
	if (iSlot < 0)
	{
		return uiFine;
	}
	return RasterTextureBlend(uiFine, SampleLevel(iSlot, iCoarse, iU, iV, true, bNormals), (uint32)(iLod & (RASTER_LOD_ONE - 1)) << (8 - RASTER_LOD_BITS));
}

