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
#include <string.h>
#include "StandardLib/ClassDefines.h"
#include "VulkanVirtual.h"


//////////////////////////////////////////////////////////////////////////
//
// Every slot empty and every page out of the cache.  bDecoded copies
// decoded texels in even where the device samples BC7.  Not made
// (IsMade) if the renderer isn't ready or the GPU has no room.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanVirtual::Init(Ptr<CVulkanRenderer> pRenderer, int32 iPages, int32 iSlots, bool bDecoded)
{
	SVulkanVirtualSlot*	psSlot;
	int32				iLevel;
	int32				i;

	PreInit();

	mpRenderer = pRenderer;
	miPages = (iPages > 0) ? iPages : 1;
	miLevels = 1;
	while ((1 << (miLevels - 1)) < miPages)
	{
		miLevels++;
	}
	miSlots = (iSlots > 0) ? iSlots : 1;
	miEntries = 0;
	for (iLevel = 0; iLevel < miLevels; iLevel++)
	{
		miEntries += NumPages(iLevel) * NumPages(iLevel);
	}
	memset(&msTable, 0, sizeof(SVulkanBuffer));
	maiTable.Init();
	mbTableChanged = false;
	memset(&msWanted, 0, sizeof(SVulkanBuffer));
	memset(masReads, 0, sizeof(masReads));
	memset(mahSources, 0, sizeof(mahSources));
	memset(&msColours, 0, sizeof(SVulkanImage));
	memset(&msNormals, 0, sizeof(SVulkanImage));
	meFormat = VK_FORMAT_B8G8R8A8_UNORM;
	masSlots.Init();
	masSlots.Resize((size)miSlots * (size)miSlots);
	for (i = 0; i < miSlots * miSlots; i++)
	{
		psSlot = masSlots.Get((size)i);
		psSlot->iLevel = -1;
		psSlot->iX = 0;
		psSlot->iY = 0;
		psSlot->uiFrame = 0;
		psSlot->bBatched = false;
	}
	memset(masColourCopies, 0, sizeof(masColourCopies));
	memset(masNormalCopies, 0, sizeof(masNormalCopies));
	muiBatched = 0;
	muiFrame = 0;
	muiNumPages = 0;
	mbMade = pRenderer->IsReady() && (miLevels <= VULKAN_VIRTUAL_MAX_LEVELS) && Make(bDecoded);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanVirtual::Class(void)
{
	Nes(M_Pointer(mpRenderer));
	U_Int32(miPages);
	U_Int32(miLevels);
	U_Int32(miSlots);
	U_Int32(miEntries);
	U_Data(SVulkanBuffer, msTable);
	U_Unknown(CArrayInt, maiTable);
	U_Data(SVulkanBuffer, msWanted);
	U_Data(SVulkanImage, msColours);
	U_Data(SVulkanImage, msNormals);
	U_Unknown(CArrayVulkanVirtualSlot, masSlots);
	U_UInt32(muiFrame);
	U_Bool(mbMade);
}


//////////////////////////////////////////////////////////////////////////
//
// Its images and buffers go once no frame in flight uses them
// (CVulkanRenderer::DestroyBuffer).
//
//////////////////////////////////////////////////////////////////////////
void CVulkanVirtual::Free(void)
{
	Ptr<CVulkanRenderer>	pRenderer;
	int						i;

	pRenderer = mpRenderer;
	if (pRenderer.IsNotNull())
	{
		pRenderer->DestroyImage(&msNormals);
		pRenderer->DestroyImage(&msColours);
		for (i = 0; i < VULKAN_VIRTUAL_READS; i++)
		{
			pRenderer->DestroyBuffer(&masReads[i].sBuffer);
		}
		pRenderer->DestroyBuffer(&msWanted);
		pRenderer->DestroyBuffer(&msTable);
	}
	maiTable.Kill();
	masSlots.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanVirtual::Save(CObjectWriter* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanVirtual::Load(CObjectReader* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The page table (every entry -1), the wanted bitmap (clear), the buffers
// it's copied out into and the two cache images, ready to be sampled: in
// the renderer's commands, or submitted and waited for if it isn't
// recording.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanVirtual::Make(bool bDecoded)
{
	Ptr<CVulkanRenderer>	pRenderer;
	SVulkanVirtualHeader*	psHeader;
	SVulkanImage*			apsImages[2];
	int32*					piEntries;
	int32					iStart;
	int32					iLevel;
	int32					i;
	int32					iTexels;
	bool					bOwn;
	bool					bResult;

	pRenderer = mpRenderer;
	meFormat = (pRenderer->HasBC7() && !bDecoded) ? VK_FORMAT_BC7_UNORM_BLOCK : VK_FORMAT_B8G8R8A8_UNORM;
	iTexels = miSlots * VIRTUAL_PAGE_TEXELS;
	if (!pRenderer->CreateBuffer(&msTable, sizeof(SVulkanVirtualHeader) + (size)miEntries * sizeof(int32), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT) ||
		!pRenderer->CreateBuffer(&msWanted, NumWantedWords() * sizeof(uint32), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT) ||
		!pRenderer->CreateImage(&msColours, iTexels, iTexels, meFormat, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT) ||
		!pRenderer->CreateImage(&msNormals, iTexels, iTexels, meFormat, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT))
	{
		return false;
	}
	for (i = 0; i < VULKAN_VIRTUAL_READS; i++)
	{
		if (!pRenderer->CreateBuffer(&masReads[i].sBuffer, NumWantedWords() * sizeof(uint32), VK_BUFFER_USAGE_TRANSFER_DST_BIT))
		{
			return false;
		}
	}

	maiTable.Resize(sizeof(SVulkanVirtualHeader) / sizeof(int32) + (size)miEntries);
	psHeader = GetHeader();
	memset(psHeader, 0, sizeof(SVulkanVirtualHeader));
	psHeader->aiSizes[0] = miPages;
	psHeader->aiSizes[1] = miLevels;
	psHeader->aiSizes[2] = miSlots;
	iStart = 0;
	for (iLevel = 0; iLevel < miLevels; iLevel++)
	{
		psHeader->aiLevelStarts[iLevel] = iStart;
		iStart += NumPages(iLevel) * NumPages(iLevel);
	}
	piEntries = GetEntries();
	for (i = 0; i < miEntries; i++)
	{
		piEntries[i] = -1;
	}
	mbTableChanged = true;
	memset(msWanted.pvMapped, 0, NumWantedWords() * sizeof(uint32));

	bOwn = pRenderer->BeginTransfer();
	apsImages[0] = &msColours;
	apsImages[1] = &msNormals;
	bResult = pRenderer->CopyToImages(apsImages, 2, NULL, NULL, 0, true) && FlushTable();
	return pRenderer->EndTransfer(bOwn) && bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The pages drawn from after this are this frame's.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanVirtual::BeginFrame(void)
{
	muiFrame++;
}


//////////////////////////////////////////////////////////////////////////
//
// After the frame's rendering, in its commands: the wanted bitmap copied
// out into a buffer no frame in flight is copying into, an unread one if
// there is one, and cleared, for WantedPages once the frame's drawn.  Left
// as it is, the next frame's wants added to it, if every buffer is still
// being copied into.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanVirtual::EndFrame(void)
{
	Ptr<CVulkanRenderer>	pRenderer;
	const CVulkanFunctions*	pcVulkan;
	VkCommandBuffer			hCommands;
	SVulkanVirtualRead*		psRead;
	SVulkanVirtualRead*		psFound;
	VkMemoryBarrier			sBarrier;
	VkBufferCopy			sCopy;
	VkDeviceSize			uiBytes;
	int						i;

	pRenderer = mpRenderer;
	if (!mbMade || !pRenderer->IsRecording())
	{
		return;
	}
	psFound = NULL;
	for (i = 0; i < VULKAN_VIRTUAL_READS; i++)
	{
		psRead = &masReads[i];
		if (pRenderer->GetVulkanDevice()->IsDone(&psRead->sMark) && ((psFound == NULL) || (psFound->bFull && !psRead->bFull)))
		{
			psFound = psRead;
		}
	}
	if (psFound == NULL)
	{
		return;
	}

	pcVulkan = pRenderer->GetFunctions();
	hCommands = pRenderer->GetCommands();
	uiBytes = NumWantedWords() * sizeof(uint32);
	memset(&sBarrier, 0, sizeof(sBarrier));
	sBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
	sBarrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
	sBarrier.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT | VK_ACCESS_TRANSFER_WRITE_BIT;
	pcVulkan->vkCmdPipelineBarrier(hCommands, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 1, &sBarrier, 0, NULL, 0, NULL);
	sCopy.srcOffset = 0;
	sCopy.dstOffset = 0;
	sCopy.size = uiBytes;
	pcVulkan->vkCmdCopyBuffer(hCommands, msWanted.hBuffer, psFound->sBuffer.hBuffer, 1, &sCopy);

	//The copy has read it before it's cleared.
	sBarrier.srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
	sBarrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
	pcVulkan->vkCmdPipelineBarrier(hCommands, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 1, &sBarrier, 0, NULL, 0, NULL);
	pcVulkan->vkCmdFillBuffer(hCommands, msWanted.hBuffer, 0, uiBytes, 0);

	sBarrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
	sBarrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT | VK_ACCESS_HOST_READ_BIT;
	pcVulkan->vkCmdPipelineBarrier(hCommands, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &sBarrier, 0, NULL, 0, NULL);

	psFound->sMark = pRenderer->GetRecordingMark();
	psFound->uiFrame = muiFrame;
	psFound->bFull = true;
}


//////////////////////////////////////////////////////////////////////////
//
// A side, at a level: at least one.
//
//////////////////////////////////////////////////////////////////////////
int32 CVulkanVirtual::NumPages(int32 iLevel) const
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
int32 CVulkanVirtual::GetSize(void) const
{
	return miPages * VIRTUAL_PAGE_USED;
}


//////////////////////////////////////////////////////////////////////////
//
// Each page's slot, after the header.
//
//////////////////////////////////////////////////////////////////////////
int32* CVulkanVirtual::GetEntries(void)
{
	return maiTable.GetData() + sizeof(SVulkanVirtualHeader) / sizeof(int32);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SVulkanVirtualHeader* CVulkanVirtual::GetHeader(void)
{
	return (SVulkanVirtualHeader*)maiTable.GetData();
}


//////////////////////////////////////////////////////////////////////////
//
// A page's colours or normals, as they're copied in.
//
//////////////////////////////////////////////////////////////////////////
size CVulkanVirtual::PageBytes(void) const
{
	if (meFormat == VK_FORMAT_BC7_UNORM_BLOCK)
	{
		return VIRTUAL_PAGE_BLOCKS * BC7_BLOCK_BYTES;
	}
	return (size)VIRTUAL_PAGE_TEXELS * VIRTUAL_PAGE_TEXELS * sizeof(uint32);
}


//////////////////////////////////////////////////////////////////////////
//
// A page's bit in the wanted bitmap, and its entry in the page table.
//
//////////////////////////////////////////////////////////////////////////
size CVulkanVirtual::WantedBit(int32 iLevel, int32 iX, int32 iY)
{
	SVulkanVirtualHeader*	psHeader;

	psHeader = GetHeader();
	return (size)psHeader->aiLevelStarts[iLevel] + ((size)iY * (size)NumPages(iLevel)) + (size)iX;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CVulkanVirtual::NumWantedWords(void) const
{
	return ((size)miEntries + 31) / 32;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanVirtual::HasPage(int32 iLevel, int32 iX, int32 iY)
{
	if (!mbMade)
	{
		return false;
	}
	return GetEntries()[WantedBit(iLevel, iX, iY)] >= 0;
}


//////////////////////////////////////////////////////////////////////////
//
// An empty slot, or the one used least lately that isn't the last level's
// page and wasn't used this frame, the first of those used as lately, as
// CRasterVirtual chooses; -1 if there's none.
//
//////////////////////////////////////////////////////////////////////////
int32 CVulkanVirtual::ChooseSlot(void)
{
	SVulkanVirtualSlot*	psSlot;
	SVulkanVirtualSlot*	psBest;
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
bool CVulkanVirtual::CanAdd(int32 iLevel, int32 iX, int32 iY)
{
	return mbMade && (HasPage(iLevel, iX, iY) || (ChooseSlot() >= 0));
}


//////////////////////////////////////////////////////////////////////////
//
// A page into the cache, as CRasterVirtual::AddPage: its slot, or -1 if
// there's none.  Its blocks (or texels) are staged now, so the page may go
// as soon as this returns, and copied to the GPU by Flush, or before this
// if the batch is full or the slot it's going in has a page waiting to be
// copied.  While the renderer records.
//
//////////////////////////////////////////////////////////////////////////
int32 CVulkanVirtual::AddPage(int32 iLevel, int32 iX, int32 iY, CVirtualPage* pcPage)
{
	Ptr<CVulkanRenderer>	pRenderer;
	SVulkanVirtualSlot*		psSlot;
	VkBufferImageCopy*		psCopy;
	uint8*					puiStaging;
	int32*					piEntries;
	size					uiEntry;
	size					uiBytes;
	VkBuffer				hStaging;
	VkDeviceSize			uiOffset;
	int32					iSlot;
	int						i;

	if (!mbMade)
	{
		return -1;
	}
	piEntries = GetEntries();
	uiEntry = WantedBit(iLevel, iX, iY);
	iSlot = piEntries[uiEntry];
	if (iSlot < 0)
	{
		iSlot = ChooseSlot();
		if (iSlot < 0)
		{
			return -1;
		}
	}
	psSlot = masSlots.Get((size)iSlot);
	if ((muiBatched == VULKAN_VIRTUAL_BATCH) || psSlot->bBatched)
	{
		if (!Flush())
		{
			return -1;
		}
	}
	uiBytes = PageBytes();
	pRenderer = mpRenderer;
	puiStaging = (uint8*)pRenderer->Stage(uiBytes * 2, &hStaging, &uiOffset);
	if (puiStaging == NULL)
	{
		return -1;
	}

	if (psSlot->iLevel >= 0)
	{
		piEntries[WantedBit(psSlot->iLevel, psSlot->iX, psSlot->iY)] = -1;
	}
	else
	{
		muiNumPages++;
	}
	psSlot->iLevel = iLevel;
	psSlot->iX = iX;
	psSlot->iY = iY;
	psSlot->uiFrame = muiFrame;
	psSlot->bBatched = true;
	piEntries[uiEntry] = iSlot;
	mbTableChanged = true;

	if (meFormat == VK_FORMAT_BC7_UNORM_BLOCK)
	{
		memcpy(puiStaging, pcPage->macColour.GetData(), uiBytes);
		memcpy(puiStaging + uiBytes, pcPage->macNormal.GetData(), uiBytes);
	}
	else
	{
		pcPage->GetTexels((uint32*)puiStaging, (uint32*)(puiStaging + uiBytes));
	}

	for (i = 0; i < 2; i++)
	{
		psCopy = (i == 0) ? &masColourCopies[muiBatched] : &masNormalCopies[muiBatched];
		memset(psCopy, 0, sizeof(VkBufferImageCopy));
		psCopy->bufferOffset = uiOffset + (VkDeviceSize)((size)i * uiBytes);
		psCopy->imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		psCopy->imageSubresource.layerCount = 1;
		psCopy->imageOffset.x = (iSlot % miSlots) * VIRTUAL_PAGE_TEXELS;
		psCopy->imageOffset.y = (iSlot / miSlots) * VIRTUAL_PAGE_TEXELS;
		psCopy->imageExtent.width = VIRTUAL_PAGE_TEXELS;
		psCopy->imageExtent.height = VIRTUAL_PAGE_TEXELS;
		psCopy->imageExtent.depth = 1;
	}
	mahSources[muiBatched] = hStaging;
	muiBatched++;
	return iSlot;
}


//////////////////////////////////////////////////////////////////////////
//
// The pages waiting copied into the cache images, and the page table, in
// the renderer's commands (submitted and waited for if it isn't
// recording).
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanVirtual::Flush(void)
{
	Ptr<CVulkanRenderer>	pRenderer;
	SVulkanImage*			apsImages[2];
	VkBufferImageCopy*		apsCopies[2];
	bool					bResult;
	bool					bOwn;
	int32					i;

	if ((muiBatched == 0) && !mbTableChanged)
	{
		return true;
	}
	pRenderer = mpRenderer;
	bOwn = pRenderer->BeginTransfer();
	bResult = true;
	if (muiBatched > 0)
	{
		apsImages[0] = &msColours;
		apsImages[1] = &msNormals;
		apsCopies[0] = masColourCopies;
		apsCopies[1] = masNormalCopies;
		bResult = pRenderer->CopyToImages(apsImages, 2, apsCopies, mahSources, muiBatched, false);
		for (i = 0; i < miSlots * miSlots; i++)
		{
			masSlots.Get((size)i)->bBatched = false;
		}
		muiBatched = 0;
	}
	bResult &= FlushTable();
	bResult &= pRenderer->EndTransfer(bOwn);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The page table copied onto the device if it's changed, in the
// commands the renderer records.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanVirtual::FlushTable(void)
{
	Ptr<CVulkanRenderer>	pRenderer;
	void*					pvTable;
	VkDeviceSize			uiBytes;

	if (!mbTableChanged)
	{
		return true;
	}
	pRenderer = mpRenderer;
	uiBytes = (VkDeviceSize)maiTable.NumElements() * sizeof(int32);
	pvTable = pRenderer->StageCopy(&msTable, 0, uiBytes);
	if (pvTable == NULL)
	{
		return false;
	}
	memcpy(pvTable, maiTable.GetData(), (size)uiBytes);
	mbTableChanged = false;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Every page the newest frame drawn wanted (EndFrame), as
// CRasterVirtual::WantedPages: those the cache has are marked used this
// frame (and the pages coarser that hold them), and those it hasn't go in
// paiDest, three ints each (level, x, y), the coarsest first.  Nothing if
// no frame copied out since has been drawn.  The copies up to it are read.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanVirtual::WantedPages(CArrayInt* paiDest)
{
	Ptr<CVulkanRenderer>	pRenderer;
	SVulkanVirtualRead*		psRead;
	SVulkanVirtualRead*		psNewest;
	uint32*	puiWanted;
	int32*	piEntries;
	int		i;
	size	uiWord;
	int32	iLevel;
	int32	iCoarser;
	int32	iIndex;
	int32	iPages;
	int32	iX;
	int32	iY;
	int32	iSlot;

	if (!mbMade)
	{
		return;
	}
	pRenderer = mpRenderer;
	psNewest = NULL;
	for (i = 0; i < VULKAN_VIRTUAL_READS; i++)
	{
		psRead = &masReads[i];
		if (psRead->bFull && pRenderer->GetVulkanDevice()->IsDone(&psRead->sMark) && ((psNewest == NULL) || (psRead->uiFrame > psNewest->uiFrame)))
		{
			psNewest = psRead;
		}
	}
	if (psNewest == NULL)
	{
		return;
	}
	for (i = 0; i < VULKAN_VIRTUAL_READS; i++)
	{
		psRead = &masReads[i];
		if (psRead->bFull && (psRead->uiFrame <= psNewest->uiFrame) && pRenderer->GetVulkanDevice()->IsDone(&psRead->sMark))
		{
			psRead->bFull = false;
		}
	}
	puiWanted = (uint32*)psNewest->sBuffer.pvMapped;
	piEntries = GetEntries();
	for (iLevel = miLevels - 1; iLevel >= 0; iLevel--)
	{
		iPages = NumPages(iLevel);
		for (iIndex = 0; iIndex < iPages * iPages; iIndex++)
		{
			uiWord = WantedBit(iLevel, 0, 0) + (size)iIndex;
			if ((puiWanted[uiWord / 32] & (1u << (uiWord % 32))) == 0)
			{
				continue;
			}
			iX = iIndex % iPages;
			iY = iIndex / iPages;
			if (piEntries[uiWord] < 0)
			{
				paiDest->Add(iLevel);
				paiDest->Add(iX);
				paiDest->Add(iY);
			}
			for (iCoarser = iLevel; iCoarser < miLevels; iCoarser++)
			{
				iSlot = piEntries[WantedBit(iCoarser, iX >> (iCoarser - iLevel), iY >> (iCoarser - iLevel))];
				if (iSlot >= 0)
				{
					masSlots.Get((size)iSlot)->uiFrame = muiFrame;
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanVirtual::IsMade(void) const { return mbMade; }
bool CVulkanVirtual::IsBC7(void) const { return meFormat == VK_FORMAT_BC7_UNORM_BLOCK; }
int32 CVulkanVirtual::GetPages(void) const { return miPages; }
int32 CVulkanVirtual::NumLevels(void) const { return miLevels; }
size CVulkanVirtual::NumPagesCached(void) const { return muiNumPages; }
SVulkanImage* CVulkanVirtual::GetColours(void) { return &msColours; }
SVulkanImage* CVulkanVirtual::GetNormals(void) { return &msNormals; }
SVulkanBuffer* CVulkanVirtual::GetTable(void) { return &msTable; }
SVulkanBuffer* CVulkanVirtual::GetWanted(void) { return &msWanted; }

