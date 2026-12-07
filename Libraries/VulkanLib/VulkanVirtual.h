/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela VulkanLib

Codaphela VulkanLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela VulkanLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela VulkanLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __VULKAN_VIRTUAL_H__
#define __VULKAN_VIRTUAL_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "SupportLib/VirtualTexture.h"
#include "VulkanRenderer.h"


#define VULKAN_VIRTUAL_MAX_LEVELS	32  //As Mesh.frag's page table has room for: 2^31 pages a side.
#define VULKAN_VIRTUAL_BATCH		16  //Pages copied to the GPU at once.
#define VULKAN_VIRTUAL_READS		4   //Wanted bitmaps copied out by frames in flight, for the CPU to read once each is drawn.


//The start of the page table's buffer, as Mesh.frag reads it (std430): pages a side at level 0, levels and slots a side,
//then where each level's entries start.  Each page's slot, or -1, follows.
struct SVulkanVirtualHeader
{
	int32	aiSizes[4];
	int32	aiLevelStarts[VULKAN_VIRTUAL_MAX_LEVELS];
};


//What a cache slot holds: a page of a level, and the frame it was last drawn from.  bBatched is whether a page waiting to be
//copied in is going there.
struct SVulkanVirtualSlot
{
	int32	iLevel;  //-1 for none.
	int32	iX;
	int32	iY;
	uint32	uiFrame;
	bool	bBatched;
};


typedef CArrayTemplate<SVulkanVirtualSlot>	CArrayVulkanVirtualSlot;


//A frame's wanted bitmap, copied out at its end (CVulkanVirtual::EndFrame) for WantedPages to read once its mark is done.
struct SVulkanVirtualRead
{
	SVulkanBuffer	sBuffer;
	SVulkanMark		sMark;
	uint32			uiFrame;
	bool			bFull;  //Copied into and not yet read.
};


//A scene's virtual texture as the Vulkan renderer draws it (SupportLib's unwrapping.md), RasterLib's CRasterVirtual on the
//GPU: a page table for every level, and a cache of pages, colours and normals, each an image of miSlots by miSlots pages
//(VIRTUAL_PAGE_TEXELS square, a border of VIRTUAL_PAGE_BORDER round the VIRTUAL_PAGE_USED texels each has of its level).  It
//knows nothing of where pages come from: whatever draws with it gives it them (AddPage, then Flush).
//
//A page's blocks are copied into the cache as they are, BC7, where the device samples BC7 (CVulkanRenderer::HasBC7); else
//they're decoded (CVirtualPage::GetTexels) and copied as B8G8R8A8.  The page table is a storage buffer the fragment shader
//reads (SVulkanVirtualHeader, then each page's slot or -1, the levels finest first, each a row at a time, as CRasterVirtual's),
//kept here as pages come and go and copied onto the device with the pages (Flush).  The wanted bitmap is a storage buffer the
//fragment shader sets a bit in for each page it wanted (at the level of detail it asked for); each frame's end copies it out
//and clears it (EndFrame), and WantedPages reads the newest copy whose frame has been drawn: a frame drawn into a window is
//still in flight, so its pages are loaded a frame or so late.  If every copy is still in flight, a frame's wants are left in
//the bitmap for the next.
//
//A page added when the cache is full goes in the slot used least lately, except the last level's page, which, once there, is
//never let go, nor is a page used this frame, as CRasterVirtual's (AddPage refuses, and CanAdd says so first).  Pages are
//staged as they're added and copied to the GPU VULKAN_VIRTUAL_BATCH at a time (or first, when one goes in a slot another waiting
//is going in), in the commands the renderer records (CVulkanRenderer::BeginRecording), so only while it records and not while a
//frame is drawing.  It holds its renderer (Nes), whose device must outlive it.  It isn't saved.
class CVulkanVirtual : public CObject
{
CONSTRUCTABLE(CVulkanVirtual);
DESTRUCTABLE(CVulkanVirtual);
protected:
	Ptr<CVulkanRenderer>	mpRenderer;
	int32					miPages;
	int32					miLevels;
	int32					miSlots;
	int32					miEntries;  //In the page table.
	SVulkanBuffer			msTable;
	CArrayInt				maiTable;  //What's copied into msTable: the header's ints, then the entries.
	bool					mbTableChanged;
	SVulkanBuffer			msWanted;
	SVulkanVirtualRead		masReads[VULKAN_VIRTUAL_READS];
	SVulkanImage			msColours;
	SVulkanImage			msNormals;
	VkFormat				meFormat;
	CArrayVulkanVirtualSlot	masSlots;
	VkBufferImageCopy		masColourCopies[VULKAN_VIRTUAL_BATCH];
	VkBufferImageCopy		masNormalCopies[VULKAN_VIRTUAL_BATCH];
	VkBuffer				mahSources[VULKAN_VIRTUAL_BATCH];  //Where each page waiting was staged.
	uint32					muiBatched;
	uint32					muiFrame;
	size					muiNumPages;  //In the cache.
	bool					mbMade;

public:
	void			Init(Ptr<CVulkanRenderer> pRenderer, int32 iPages, int32 iSlots, bool bDecoded);
	void			Class(void) override;
	void			Free(void) override;
	bool			Save(CObjectWriter* pcFile) override;
	bool			Load(CObjectReader* pcFile) override;

	bool			IsMade(void) const;
	bool			IsBC7(void) const;
	int32			GetPages(void) const;
	int32			NumLevels(void) const;
	int32			NumPages(int32 iLevel) const;
	size			NumPagesCached(void) const;
	int32			GetSize(void) const;

	void			BeginFrame(void);
	void			EndFrame(void);
	int32			AddPage(int32 iLevel, int32 iX, int32 iY, CVirtualPage* pcPage);
	bool			CanAdd(int32 iLevel, int32 iX, int32 iY);
	bool			Flush(void);
	bool			HasPage(int32 iLevel, int32 iX, int32 iY);
	size			WantedBit(int32 iLevel, int32 iX, int32 iY);
	size			NumWantedWords(void) const;
	void			WantedPages(CArrayInt* paiDest);

	SVulkanImage*	GetColours(void);
	SVulkanImage*	GetNormals(void);
	SVulkanBuffer*	GetTable(void);
	SVulkanBuffer*	GetWanted(void);

protected:
	bool			Make(bool bDecoded);
	int32*			GetEntries(void);
	SVulkanVirtualHeader*	GetHeader(void);
	bool			FlushTable(void);
	int32			ChooseSlot(void);
	size			PageBytes(void) const;
};


#endif // __VULKAN_VIRTUAL_H__

