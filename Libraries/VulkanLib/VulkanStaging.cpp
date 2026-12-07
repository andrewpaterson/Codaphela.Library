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
#include "VulkanStaging.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanStaging::Init(CVulkanDevice* pcDevice, VkDeviceSize uiChunkBytes)
{
	mpcDevice = pcDevice;
	masChunks.Init();
	muiChunkBytes = uiChunkBytes;
}


//////////////////////////////////////////////////////////////////////////
//
// Each chunk is destroyed once the submit that reads it is done.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanStaging::Kill(void)
{
	SVulkanStagingChunk*	psChunk;
	size					i;

	for (i = 0; i < masChunks.NumElements(); i++)
	{
		psChunk = masChunks.Get(i);
		mpcDevice->DestroyBufferAfter(&psChunk->sBuffer, &psChunk->sMark);
	}
	masChunks.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Room for uiBytes the submit of psMark copies from: where to write it,
// and the buffer and offset the copy reads.  NULL if none can be made.
//
//////////////////////////////////////////////////////////////////////////
void* CVulkanStaging::Stage(VkDeviceSize uiBytes, SVulkanMark* psMark, VkBuffer* phBuffer, VkDeviceSize* puiOffset)
{
	SVulkanStagingChunk*	psChunk;
	SVulkanStagingChunk*	psFound;
	VkDeviceSize			uiAligned;
	size					i;

	uiAligned = (uiBytes + VULKAN_STAGING_ALIGNMENT - 1) & ~(VkDeviceSize)(VULKAN_STAGING_ALIGNMENT - 1);
	psFound = NULL;
	for (i = 0; i < masChunks.NumElements(); i++)
	{
		psChunk = masChunks.Get(i);
		if (IsSameVulkanMark(&psChunk->sMark, psMark) && (psChunk->uiUsed + uiAligned <= psChunk->sBuffer.uiSize))
		{
			psFound = psChunk;
			break;
		}
	}
	if (psFound == NULL)
	{
		for (i = 0; i < masChunks.NumElements(); i++)
		{
			psChunk = masChunks.Get(i);
			if ((uiAligned <= psChunk->sBuffer.uiSize) && !IsSameVulkanMark(&psChunk->sMark, psMark) && mpcDevice->IsDone(&psChunk->sMark))
			{
				psFound = psChunk;
				psFound->uiUsed = 0;
				psFound->sMark = *psMark;
				break;
			}
		}
	}
	if (psFound == NULL)
	{
		psFound = masChunks.Add();
		if (!mpcDevice->CreateBuffer(&psFound->sBuffer, (uiAligned > muiChunkBytes) ? uiAligned : muiChunkBytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT))
		{
			masChunks.Pop();
			return NULL;
		}
		psFound->uiUsed = 0;
		psFound->sMark = *psMark;
	}

	*phBuffer = psFound->sBuffer.hBuffer;
	*puiOffset = psFound->uiUsed;
	psFound->uiUsed += uiAligned;
	return (uint8*)psFound->sBuffer.pvMapped + *puiOffset;
}


//////////////////////////////////////////////////////////////////////////
//
// The chunks bigger than the usual whose submits are done go.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanStaging::Collect(void)
{
	SVulkanStagingChunk*	psChunk;
	size					i;

	for (i = masChunks.NumElements(); i > 0; i--)
	{
		psChunk = masChunks.Get(i - 1);
		if ((psChunk->sBuffer.uiSize > muiChunkBytes) && mpcDevice->IsDone(&psChunk->sMark))
		{
			mpcDevice->DestroyBuffer(&psChunk->sBuffer);
			masChunks.RemoveAt(i - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CVulkanStaging::NumChunks(void)
{
	return masChunks.NumElements();
}
