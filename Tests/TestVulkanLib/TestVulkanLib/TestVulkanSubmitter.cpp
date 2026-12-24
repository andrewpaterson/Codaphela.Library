#include <string.h>
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/Logger.h"
#include "BaseLib/NumberControl.h"
#include "StandardLib/Objects.h"
#include "VulkanLib/VulkanDevice.h"
#include "VulkanLib/VulkanStaging.h"
#include "VulkanLib/VulkanSubmitter.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// Nothing submitted, the last mark is done and the recording mark isn't;
// submitting nothing recorded submits nothing; a submit takes the next
// value, which waiting finds done.
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanSubmitterMarks(CVulkanDevice* pcDevice)
{
	CVulkanSubmitter	cSubmitter;
	SVulkanMark			sLast;
	SVulkanMark			sRecording;

	AssertTrue(cSubmitter.Init(pcDevice));
	sLast = cSubmitter.GetLastMark();
	sRecording = cSubmitter.GetRecordingMark();
	AssertLong(0, (int64)sLast.uiValue);
	AssertLong(1, (int64)sRecording.uiValue);
	AssertTrue(pcDevice->IsDone(&sLast));
	AssertFalse(pcDevice->IsDone(&sRecording));

	AssertTrue(cSubmitter.Submit());
	AssertLong(0, (int64)cSubmitter.NumSubmits());
	AssertFalse(cSubmitter.IsRecording());

	AssertTrue(cSubmitter.Begin() != VK_NULL_HANDLE);
	AssertTrue(cSubmitter.IsRecording());
	AssertTrue(cSubmitter.GetCommands() != VK_NULL_HANDLE);
	AssertTrue(cSubmitter.Submit());
	AssertFalse(cSubmitter.IsRecording());
	AssertLong(1, (int64)cSubmitter.NumSubmits());
	AssertLong(1, (int64)cSubmitter.GetLastMark().uiValue);
	AssertLong(2, (int64)cSubmitter.GetRecordingMark().uiValue);
	AssertTrue(cSubmitter.Wait());
	AssertTrue(pcDevice->IsDone(&sRecording));

	cSubmitter.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A buffer destroyed after a mark not yet submitted waits for it; one
// after a mark that's done goes at once; one after a mark on a timeline
// destroyed goes with it.
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanDeviceDestroyAfter(CVulkanDevice* pcDevice)
{
	CVulkanSubmitter	cSubmitter;
	SVulkanBuffer		sBuffer;
	SVulkanMark			sMark;

	AssertTrue(cSubmitter.Init(pcDevice));
	AssertSize(0, pcDevice->NumLater());

	AssertTrue(pcDevice->CreateBuffer(&sBuffer, 256, VK_BUFFER_USAGE_TRANSFER_SRC_BIT));
	sMark = cSubmitter.GetRecordingMark();
	pcDevice->DestroyBufferAfter(&sBuffer, &sMark);
	AssertTrue(sBuffer.hBuffer == VK_NULL_HANDLE);
	AssertSize(1, pcDevice->NumLater());
	pcDevice->Collect();
	AssertSize(1, pcDevice->NumLater());

	cSubmitter.Begin();
	AssertTrue(cSubmitter.Submit());
	AssertTrue(cSubmitter.Wait());
	AssertSize(0, pcDevice->NumLater());

	AssertTrue(pcDevice->CreateBuffer(&sBuffer, 256, VK_BUFFER_USAGE_TRANSFER_SRC_BIT));
	sMark = cSubmitter.GetLastMark();
	pcDevice->DestroyBufferAfter(&sBuffer, &sMark);
	AssertTrue(sBuffer.hBuffer == VK_NULL_HANDLE);
	AssertSize(0, pcDevice->NumLater());

	AssertTrue(pcDevice->CreateBuffer(&sBuffer, 256, VK_BUFFER_USAGE_TRANSFER_SRC_BIT));
	sMark = cSubmitter.GetRecordingMark();
	pcDevice->DestroyBufferAfter(&sBuffer, &sMark);
	AssertSize(1, pcDevice->NumLater());
	cSubmitter.Kill();
	AssertSize(0, pcDevice->NumLater());
	AssertTrue(pcDevice->IsDone(&sMark));
}


//////////////////////////////////////////////////////////////////////////
//
// The mark being recorded isn't submitted until its submit is sent, the
// last is.  A descriptor set given back after a mark not yet submitted
// waits for it, and goes when its pool is destroyed after a later mark
// (the pool frees its sets), the pool waiting in its place.
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanDeviceSetsAfter(CVulkanDevice* pcDevice)
{
	CVulkanSubmitter				cSubmitter;
	const CVulkanFunctions*			pcVulkan;
	VkDescriptorSetLayoutBinding	sBinding;
	VkDescriptorSetLayoutCreateInfo	sLayout;
	VkDescriptorPoolSize			sSize;
	VkDescriptorPoolCreateInfo		sPool;
	VkDescriptorSetAllocateInfo		sAllocate;
	VkDescriptorSetLayout			hLayout;
	VkDescriptorPool				hPool;
	VkDescriptorSet					ahSets[2];
	SVulkanMark						sMark;

	AssertTrue(cSubmitter.Init(pcDevice));
	pcVulkan = pcDevice->GetFunctions();
	sMark = cSubmitter.GetRecordingMark();
	AssertFalse(pcDevice->IsSubmitted(&sMark));
	cSubmitter.Begin();
	AssertTrue(cSubmitter.Submit());
	AssertTrue(pcDevice->IsSubmitted(&sMark));
	sMark = cSubmitter.GetLastMark();
	AssertTrue(pcDevice->IsSubmitted(&sMark));
	AssertTrue(cSubmitter.Wait());

	memset(&sBinding, 0, sizeof(sBinding));
	sBinding.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
	sBinding.descriptorCount = 1;
	sBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
	memset(&sLayout, 0, sizeof(sLayout));
	sLayout.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
	sLayout.bindingCount = 1;
	sLayout.pBindings = &sBinding;
	AssertTrue(pcVulkan->vkCreateDescriptorSetLayout(pcDevice->GetDevice(), &sLayout, NULL, &hLayout) == VK_SUCCESS);
	sSize.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
	sSize.descriptorCount = 2;
	memset(&sPool, 0, sizeof(sPool));
	sPool.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
	sPool.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
	sPool.maxSets = 2;
	sPool.poolSizeCount = 1;
	sPool.pPoolSizes = &sSize;
	AssertTrue(pcVulkan->vkCreateDescriptorPool(pcDevice->GetDevice(), &sPool, NULL, &hPool) == VK_SUCCESS);
	memset(&sAllocate, 0, sizeof(sAllocate));
	sAllocate.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
	sAllocate.descriptorPool = hPool;
	sAllocate.descriptorSetCount = 1;
	sAllocate.pSetLayouts = &hLayout;
	AssertTrue(pcVulkan->vkAllocateDescriptorSets(pcDevice->GetDevice(), &sAllocate, &ahSets[0]) == VK_SUCCESS);
	AssertTrue(pcVulkan->vkAllocateDescriptorSets(pcDevice->GetDevice(), &sAllocate, &ahSets[1]) == VK_SUCCESS);

	sMark = cSubmitter.GetLastMark();
	pcDevice->FreeSetAfter(hPool, ahSets[0], &sMark);
	AssertSize(0, pcDevice->NumLater());

	sMark = cSubmitter.GetRecordingMark();
	pcDevice->FreeSetAfter(hPool, ahSets[1], &sMark);
	AssertSize(1, pcDevice->NumLater());
	pcDevice->Collect();
	AssertSize(1, pcDevice->NumLater());
	pcDevice->DestroyPoolAfter(hPool, &sMark);
	AssertSize(1, pcDevice->NumLater());

	cSubmitter.Begin();
	AssertTrue(cSubmitter.Submit());
	AssertTrue(cSubmitter.Wait());
	AssertSize(0, pcDevice->NumLater());

	pcVulkan->vkDestroyDescriptorSetLayout(pcDevice->GetDevice(), hLayout, NULL);
	cSubmitter.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Pieces staged for one submit share a chunk, aligned; one bigger than a
// chunk has its own; once the submit is done the next submit's pieces
// take its chunk again, and the big one goes.
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanStagingChunks(CVulkanDevice* pcDevice)
{
	CVulkanSubmitter	cSubmitter;
	CVulkanStaging		cStaging;
	SVulkanMark			sMark;
	SVulkanMark			sLast;
	VkBuffer			hFirst;
	VkBuffer			hBuffer;
	VkDeviceSize		uiOffset;
	void*				pv;

	AssertTrue(cSubmitter.Init(pcDevice));
	cStaging.Init(pcDevice);

	sMark = cSubmitter.GetRecordingMark();
	pv = cStaging.Stage(100, &sMark, &hFirst, &uiOffset);
	AssertNotNull(pv);
	AssertLong(0, (int64)uiOffset);
	memset(pv, 1, 100);
	pv = cStaging.Stage(100, &sMark, &hBuffer, &uiOffset);
	AssertTrue(hBuffer == hFirst);
	AssertLong(112, (int64)uiOffset);
	memset(pv, 2, 100);
	AssertSize(1, cStaging.NumChunks());

	pv = cStaging.Stage(VULKAN_STAGING_CHUNK_BYTES + 1, &sMark, &hBuffer, &uiOffset);
	AssertNotNull(pv);
	AssertFalse(hBuffer == hFirst);
	AssertLong(0, (int64)uiOffset);
	AssertSize(2, cStaging.NumChunks());
	cStaging.Collect();
	AssertSize(2, cStaging.NumChunks());

	cSubmitter.Begin();
	AssertTrue(cSubmitter.Submit());
	sLast = cSubmitter.GetLastMark();
	sMark = cSubmitter.GetRecordingMark();
	pv = cStaging.Stage(100, &sMark, &hBuffer, &uiOffset);
	AssertNotNull(pv);
	if (hBuffer == hFirst)
	{
		//The device was quick: the chunk was taken again only as its submit was done.  The other way round can't be told,
		//as the submit may have finished since Stage looked.
		AssertTrue(pcDevice->IsDone(&sLast));
	}

	AssertTrue(cSubmitter.Wait());
	cSubmitter.Begin();
	AssertTrue(cSubmitter.Submit());
	AssertTrue(cSubmitter.Wait());
	sMark = cSubmitter.GetRecordingMark();
	pv = cStaging.Stage(100, &sMark, &hBuffer, &uiOffset);
	AssertNotNull(pv);
	AssertTrue(hBuffer == hFirst);
	AssertLong(0, (int64)uiOffset);
	cStaging.Collect();
	AssertTrue(cStaging.NumChunks() <= 2);

	cStaging.Kill();
	cSubmitter.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanSubmitter(void)
{
	Ptr<CVulkanDevice>	pDevice;

	BeginTests();

	DataIOInit();
	NumberInit();
	ObjectsInit();

	pDevice = OTMalloc<CVulkanDevice>();
	if (!pDevice->IsReady())
	{
		gcLogger.Info("TestVulkanSubmitter: there's no device with Vulkan 1.3, so nothing is tested.");
	}
	else
	{
		TestVulkanSubmitterMarks(&pDevice);
		TestVulkanDeviceDestroyAfter(&pDevice);
		TestVulkanDeviceSetsAfter(&pDevice);
		TestVulkanStagingChunks(&pDevice);
	}
	pDevice = NULL;

	ObjectsKill(false);
	NumberKill();
	DataIOKill();

	TestStatistics();
}
