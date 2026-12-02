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
#ifndef __RASTER_VIRTUAL_H__
#define __RASTER_VIRTUAL_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "RasterTexture.h"


//A page: RASTER_VIRTUAL_PAGE texels square, its middle RASTER_VIRTUAL_USED texels the virtual texture's and a border of
//RASTER_VIRTUAL_BORDER all round, the texels beside them (as SupportLib's CVirtualTexture bakes them).
#define RASTER_VIRTUAL_PAGE		128
#define RASTER_VIRTUAL_BORDER	4
#define RASTER_VIRTUAL_USED		(RASTER_VIRTUAL_PAGE - (2 * RASTER_VIRTUAL_BORDER))


//What a cache slot holds: a page of a level, and the frame it was last drawn from.
struct SRasterVirtualSlot
{
	int32	iLevel;  //-1 for none.
	int32	iX;
	int32	iY;
	uint32	uiFrame;
};


typedef CArrayTemplate<SRasterVirtualSlot>	CArrayRasterVirtualSlot;


//A virtual texture as the rasteriser draws it (SupportLib's unwrapping.md): a page table, and a cache of pages.  It knows
//nothing of where pages come from: whatever draws with it gives it the pages it asks for (AddPage), colours and normals.
//
//miPages pages a side at level 0, a power of two, each level after half as many, to one.  A UV is over the whole texture,
//RASTER_UV_BITS of fraction (0 to RASTER_UV_ONE across, no repeating).  The page table has, for each page of each level,
//the slot of the cache it's in, or -1.  The cache is miSlots slots a side, each a page, colours in mauiColours and normals
//(as a bump image's) in mauiNormals, a row of texels at a time.  A page added when the cache is full goes in the slot used
//least lately (by Sample's frame, BeginFrame), except the last level's page, which, once there, is never let go: so there
//is always something to draw.  Nor is a page used this frame (wanted, or coarser than one wanted: WantedPages): a frame
//wanting more than the cache holds keeps what it has and draws the rest from coarser levels, rather than loading pages
//over pages it is drawing (unwrapping.md, decision 18); AddPage then refuses, and CanAdd says so before a page is read or
//baked.
//
//Sample is a texel at a level of detail: the page there if the cache has it, else the nearest coarser level's that it has,
//so nothing is missing, only blurred until its page comes.  As it samples it notes the page it wanted (the level asked for)
//in puiWanted, a bit a page in the order of the levels and then rows (WantedBit): each thread drawing has a bitmap of its
//own (NumWantedWords long), and whatever loads pages joins them after the frame (WantedPages).  The page drawn from is
//marked used this frame.  A sample at a level the cache has nothing of, not even the last, is white.
class CRasterVirtual
{
public:
	int32					miPages;
	int32					miLevels;
	int32					miSlots;
	CArrayInt				maiTable;  //Every level's pages, a row at a time, finest first.
	CArrayInt				maiLevelStarts;  //Where each level's pages start in maiTable.
	CArrayRasterTexel		mauiColours;
	CArrayRasterTexel		mauiNormals;
	CArrayRasterVirtualSlot	masSlots;
	uint32					muiFrame;
	size					muiNumPages;  //In the cache.

	void		Init(int32 iPages, int32 iSlots);
	void		Kill(void);

	void		BeginFrame(void);
	int32		AddPage(int32 iLevel, int32 iX, int32 iY, uint32* puiColours, uint32* puiNormals);
	bool		CanAdd(int32 iLevel, int32 iX, int32 iY);
	bool		HasPage(int32 iLevel, int32 iX, int32 iY);
	int32		NumPages(int32 iLevel);
	int32		GetSize(void);
	size		NumWantedWords(void);
	size		WantedBit(int32 iLevel, int32 iX, int32 iY);
	void		WantedPages(CArrayInt* paiDest, uint32** apuiWanted, size uiNumWanted);

	uint32		Sample(int64 iU, int64 iV, int32 iLod, ERasterFilter eFilter, bool bNormals, uint32* puiWanted);

protected:
	int32		ChooseSlot(void);
	int32		FindSlot(int32* piLevel, int64 iU, int64 iV);
	uint32		SampleLevel(int32 iSlot, int32 iLevel, int64 iU, int64 iV, bool bBilinear, bool bNormals);
};


#endif // __RASTER_VIRTUAL_H__

