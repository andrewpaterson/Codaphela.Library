/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela VulkanWindowLib

Codaphela VulkanWindowLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela VulkanWindowLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela VulkanWindowLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "BaseLib/Logger.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageCopier.h"
#include "VulkanCanvasShaders.h"
#include "VulkanCanvasPainter.h"


#define VULKAN_CANVAS_TEXTURE_AGE	600  //Submits a texture is kept after it was last drawn while its image lives.
#define VULKAN_CANVAS_SPARE_AGE		120  //Submits a spare texture is kept for a new image of its size.
#define VULKAN_CANVAS_SPARE_TEXTURES	8  //The most spare textures kept.


//////////////////////////////////////////////////////////////////////////
//
// Makes everything it can, and is ready if it all was.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvasPainter::Init(Ptr<CVulkanDevice> pDevice)
{
	PreInit();

	mpDevice = pDevice;
	mcVulkan.Init();
	mhDevice = VK_NULL_HANDLE;
	mhCommands = VK_NULL_HANDLE;
	mhTextureLayout = VK_NULL_HANDLE;
	mhPipelineLayout = VK_NULL_HANDLE;
	mhSampler = VK_NULL_HANDLE;
	memset(ahTexturedPipelines, 0, sizeof(ahTexturedPipelines));
	mhSolidPipeline = VK_NULL_HANDLE;
	mbRecording = false;
	mpsTarget = NULL;
	mhBoundPipeline = VK_NULL_HANDLE;
	mcSubmitter.Init(NULL);
	mcStaging.Init(&mpDevice);
	ClearVulkanBuffer(&msReadBack);
	maTextureImages.Init();
	masTextures.Init();
	mcTextureSlots.Init();
	masSpareTextures.Init();
	muiTexturesMade = 0;
	mpOverlay = NULL;
	memset(&msOverlay, 0, sizeof(msOverlay));

	mbReady = false;
	if (mpDevice.IsNotNull() && mpDevice->IsReady())
	{
		mcVulkan.CopyFunctions(mpDevice->GetFunctions());
		mhDevice = mpDevice->GetDevice();
		mbReady = mcVulkan.LoadDevice(mhDevice) && mcSubmitter.Init(&mpDevice) && CreatePipelines();
	}

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvasPainter::Class(void)
{
	Transient();  //The UI is built by code: never saved.
	Nes(M_Pointer(mpDevice));  //The device is freed after the painter, which destroys what it made on it.
	U_Data(CVulkanFunctions, mcVulkan);
	U_Pointer(mhDevice);
	U_Bool(mbReady);
	U_Bool(mbRecording);
	U_Pointer(mpsTarget);
	U_Unknown(CVulkanSubmitter, mcSubmitter);
	U_Unknown(CVulkanStaging, mcStaging);
	M_Embedded(maTextureImages);
	U_Unknown(CArrayVulkanCanvasTexture, masTextures);
	U_Unknown(CMapVulkanTextureSlots, mcTextureSlots);
	U_Unknown(CArrayVulkanCanvasTexture, masSpareTextures);
	U_UInt64(muiTexturesMade);
	M_Pointer(mpOverlay);
	U_Unknown(SVulkanCanvasImage, msOverlay);
}


//////////////////////////////////////////////////////////////////////////
//
// Waits for what it submitted, then destroys what it made.  Its canvases
// have been killed, so their images are gone or waiting for a mark,
// which the submitter killed makes done.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvasPainter::Free(void)
{
	size	i;

	mbRecording = false;
	mpsTarget = NULL;
	mcSubmitter.Kill();
	if (mhDevice)
	{
		mcVulkan.vkDeviceWaitIdle(mhDevice);
		for (i = 0; i < masTextures.NumElements(); i++)
		{
			DestroyTexture(masTextures.Get(i));
		}
		for (i = 0; i < masSpareTextures.NumElements(); i++)
		{
			DestroyTexture(masSpareTextures.Get(i));
		}
		DestroyCanvasImage(&msOverlay);
		mpDevice->Collect();
		mcStaging.Kill();
		mpDevice->DestroyBuffer(&msReadBack);
		for (i = 0; i < NUM_VULKAN_CANVAS_BLENDS; i++)
		{
			if (ahTexturedPipelines[i])	mcVulkan.vkDestroyPipeline(mhDevice, ahTexturedPipelines[i], NULL);
		}
		if (mhSolidPipeline)	mcVulkan.vkDestroyPipeline(mhDevice, mhSolidPipeline, NULL);
		if (mhSampler)			mcVulkan.vkDestroySampler(mhDevice, mhSampler, NULL);
		if (mhPipelineLayout)	mcVulkan.vkDestroyPipelineLayout(mhDevice, mhPipelineLayout, NULL);
		if (mhTextureLayout)	mcVulkan.vkDestroyDescriptorSetLayout(mhDevice, mhTextureLayout, NULL);
	}
	else
	{
		mcStaging.Kill();
	}
	masSpareTextures.Kill();
	mcTextureSlots.Kill();
	masTextures.Kill();
	mcVulkan.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A textured quad's image is a combined image and sampler, read with
// texelFetch, so the sampler is never used to filter; every quad's push
// constants are SVulkanCanvasQuad.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanCanvasPainter::CreatePipelines(void)
{
	VkDescriptorSetLayoutBinding	sBinding;
	VkDescriptorSetLayoutCreateInfo	sLayout;
	VkPushConstantRange				sPushConstants;
	VkPipelineLayoutCreateInfo		sPipelineLayout;
	VkSamplerCreateInfo				sSampler;
	VkShaderModule					hVertex;
	VkShaderModule					hTextured;
	VkShaderModule					hSolid;
	bool							bResult;
	int								i;

	memset(&sBinding, 0, sizeof(sBinding));
	sBinding.binding = 0;
	sBinding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	sBinding.descriptorCount = 1;
	sBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
	memset(&sLayout, 0, sizeof(sLayout));
	sLayout.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
	sLayout.bindingCount = 1;
	sLayout.pBindings = &sBinding;
	if (mcVulkan.vkCreateDescriptorSetLayout(mhDevice, &sLayout, NULL, &mhTextureLayout) < 0)
	{
		return false;
	}

	memset(&sPushConstants, 0, sizeof(sPushConstants));
	sPushConstants.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
	sPushConstants.size = sizeof(SVulkanCanvasQuad);
	memset(&sPipelineLayout, 0, sizeof(sPipelineLayout));
	sPipelineLayout.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
	sPipelineLayout.setLayoutCount = 1;
	sPipelineLayout.pSetLayouts = &mhTextureLayout;
	sPipelineLayout.pushConstantRangeCount = 1;
	sPipelineLayout.pPushConstantRanges = &sPushConstants;
	if (mcVulkan.vkCreatePipelineLayout(mhDevice, &sPipelineLayout, NULL, &mhPipelineLayout) < 0)
	{
		return false;
	}

	memset(&sSampler, 0, sizeof(sSampler));
	sSampler.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
	sSampler.magFilter = VK_FILTER_NEAREST;
	sSampler.minFilter = VK_FILTER_NEAREST;
	sSampler.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
	sSampler.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
	sSampler.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
	sSampler.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
	if (mcVulkan.vkCreateSampler(mhDevice, &sSampler, NULL, &mhSampler) < 0)
	{
		return false;
	}

	hVertex = mpDevice->CreateShader(gauiVulkanCanvasVertexShader, sizeof(gauiVulkanCanvasVertexShader));
	hTextured = mpDevice->CreateShader(gauiVulkanCanvasTexturedShader, sizeof(gauiVulkanCanvasTexturedShader));
	hSolid = mpDevice->CreateShader(gauiVulkanCanvasSolidShader, sizeof(gauiVulkanCanvasSolidShader));
	bResult = (hVertex != VK_NULL_HANDLE) && (hTextured != VK_NULL_HANDLE) && (hSolid != VK_NULL_HANDLE);
	if (bResult)
	{
		for (i = 0; i < NUM_VULKAN_CANVAS_BLENDS; i++)
		{
			ahTexturedPipelines[i] = CreatePipeline(hVertex, hTextured, (EVulkanCanvasBlend)i);
			bResult &= (ahTexturedPipelines[i] != VK_NULL_HANDLE);
		}
		mhSolidPipeline = CreatePipeline(hVertex, hSolid, VCB_Replace);
		bResult &= (mhSolidPipeline != VK_NULL_HANDLE);
	}
	if (hVertex)	mcVulkan.vkDestroyShaderModule(mhDevice, hVertex, NULL);
	if (hTextured)	mcVulkan.vkDestroyShaderModule(mhDevice, hTextured, NULL);
	if (hSolid)		mcVulkan.vkDestroyShaderModule(mhDevice, hSolid, NULL);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Two triangles made from the vertex index, no vertex buffers, drawn into
// a canvas's format.  VK_NULL_HANDLE if it can't be made.
//
//////////////////////////////////////////////////////////////////////////
VkPipeline CVulkanCanvasPainter::CreatePipeline(VkShaderModule hVertex, VkShaderModule hFragment, EVulkanCanvasBlend eBlend)
{
	VkPipelineShaderStageCreateInfo				asStages[2];
	VkPipelineVertexInputStateCreateInfo		sVertexInput;
	VkPipelineInputAssemblyStateCreateInfo		sAssembly;
	VkPipelineViewportStateCreateInfo			sViewport;
	VkPipelineRasterizationStateCreateInfo		sRasterisation;
	VkPipelineMultisampleStateCreateInfo		sMultisample;
	VkPipelineColorBlendAttachmentState			sBlendAttachment;
	VkPipelineColorBlendStateCreateInfo			sBlend;
	VkDynamicState								aeDynamic[2];
	VkPipelineDynamicStateCreateInfo			sDynamic;
	VkPipelineRenderingCreateInfo				sRendering;
	VkGraphicsPipelineCreateInfo				sCreate;
	VkFormat									eFormat;
	VkPipeline									hPipeline;

	memset(asStages, 0, sizeof(asStages));
	asStages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	asStages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
	asStages[0].module = hVertex;
	asStages[0].pName = "main";
	asStages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	asStages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
	asStages[1].module = hFragment;
	asStages[1].pName = "main";

	memset(&sVertexInput, 0, sizeof(sVertexInput));
	sVertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

	memset(&sAssembly, 0, sizeof(sAssembly));
	sAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
	sAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

	memset(&sViewport, 0, sizeof(sViewport));
	sViewport.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
	sViewport.viewportCount = 1;
	sViewport.scissorCount = 1;

	memset(&sRasterisation, 0, sizeof(sRasterisation));
	sRasterisation.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
	sRasterisation.polygonMode = VK_POLYGON_MODE_FILL;
	sRasterisation.cullMode = VK_CULL_MODE_NONE;
	sRasterisation.frontFace = VK_FRONT_FACE_CLOCKWISE;
	sRasterisation.lineWidth = 1.0f;

	memset(&sMultisample, 0, sizeof(sMultisample));
	sMultisample.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
	sMultisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

	memset(&sBlendAttachment, 0, sizeof(sBlendAttachment));
	sBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
	if (eBlend != VCB_Replace)
	{
		//Opacity over opacity is the same for both: as + ad (1 - as), as BlendOverByte.
		sBlendAttachment.blendEnable = VK_TRUE;
		sBlendAttachment.srcColorBlendFactor = (eBlend == VCB_StraightOver) ? VK_BLEND_FACTOR_SRC_ALPHA : VK_BLEND_FACTOR_ONE;
		sBlendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
		sBlendAttachment.colorBlendOp = VK_BLEND_OP_ADD;
		sBlendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
		sBlendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
		sBlendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;
	}
	memset(&sBlend, 0, sizeof(sBlend));
	sBlend.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
	sBlend.attachmentCount = 1;
	sBlend.pAttachments = &sBlendAttachment;

	aeDynamic[0] = VK_DYNAMIC_STATE_VIEWPORT;
	aeDynamic[1] = VK_DYNAMIC_STATE_SCISSOR;
	memset(&sDynamic, 0, sizeof(sDynamic));
	sDynamic.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
	sDynamic.dynamicStateCount = 2;
	sDynamic.pDynamicStates = aeDynamic;

	eFormat = VULKAN_CANVAS_FORMAT;
	memset(&sRendering, 0, sizeof(sRendering));
	sRendering.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
	sRendering.colorAttachmentCount = 1;
	sRendering.pColorAttachmentFormats = &eFormat;

	memset(&sCreate, 0, sizeof(sCreate));
	sCreate.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
	sCreate.pNext = &sRendering;
	sCreate.stageCount = 2;
	sCreate.pStages = asStages;
	sCreate.pVertexInputState = &sVertexInput;
	sCreate.pInputAssemblyState = &sAssembly;
	sCreate.pViewportState = &sViewport;
	sCreate.pRasterizationState = &sRasterisation;
	sCreate.pMultisampleState = &sMultisample;
	sCreate.pColorBlendState = &sBlend;
	sCreate.pDynamicState = &sDynamic;
	sCreate.layout = mhPipelineLayout;

	hPipeline = VK_NULL_HANDLE;
	mcVulkan.vkCreateGraphicsPipelines(mhDevice, VK_NULL_HANDLE, 1, &sCreate, NULL, &hPipeline);
	return hPipeline;
}


//////////////////////////////////////////////////////////////////////////
//
// An image a canvas draws into, and that can be drawn on another canvas,
// copied into and read.  Its pixels are undefined until drawn.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanCanvasPainter::CreateCanvasImage(SVulkanCanvasImage* psImage, int32 iWidth, int32 iHeight)
{
	VkImageUsageFlags	uiUsage;

	memset(psImage, 0, sizeof(SVulkanCanvasImage));
	if (!mbReady || (iWidth <= 0) || (iHeight <= 0))
	{
		return false;
	}
	uiUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
	if (!mpDevice->CreateImage(&psImage->sImage, iWidth, iHeight, VULKAN_CANVAS_FORMAT, uiUsage, VK_IMAGE_ASPECT_COLOR_BIT))
	{
		return false;
	}
	psImage->eLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	psImage->iWidth = iWidth;
	psImage->iHeight = iHeight;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Once every submit that may draw it is done: what's being recorded, or
// the last submit if nothing is.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvasPainter::DestroyCanvasImage(SVulkanCanvasImage* psImage)
{
	SVulkanMark		sMark;

	if (psImage->sImage.hImage == VK_NULL_HANDLE)
	{
		return;
	}
	if (mpsTarget == psImage)
	{
		EndRendering();
	}
	sMark = mbRecording ? mcSubmitter.GetRecordingMark() : mcSubmitter.GetLastMark();
	mpDevice->DestroyImageAfter(&psImage->sImage, &sMark);
	mpDevice->DestroyPoolAfter(psImage->hPool, &sMark);
	memset(psImage, 0, sizeof(SVulkanCanvasImage));
}


//////////////////////////////////////////////////////////////////////////
//
// The set that samples it, in its own pool so it goes with the image.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanCanvasPainter::CreateDescriptorSet(SVulkanCanvasImage* psImage)
{
	VkDescriptorPoolSize			sPoolSize;
	VkDescriptorPoolCreateInfo		sPool;
	VkDescriptorSetAllocateInfo		sAllocate;
	VkDescriptorImageInfo			sImageInfo;
	VkWriteDescriptorSet			sWrite;

	sPoolSize.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	sPoolSize.descriptorCount = 1;
	memset(&sPool, 0, sizeof(sPool));
	sPool.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
	sPool.maxSets = 1;
	sPool.poolSizeCount = 1;
	sPool.pPoolSizes = &sPoolSize;
	if (mcVulkan.vkCreateDescriptorPool(mhDevice, &sPool, NULL, &psImage->hPool) < 0)
	{
		psImage->hPool = VK_NULL_HANDLE;
		return false;
	}

	memset(&sAllocate, 0, sizeof(sAllocate));
	sAllocate.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
	sAllocate.descriptorPool = psImage->hPool;
	sAllocate.descriptorSetCount = 1;
	sAllocate.pSetLayouts = &mhTextureLayout;
	if (mcVulkan.vkAllocateDescriptorSets(mhDevice, &sAllocate, &psImage->hSet) < 0)
	{
		psImage->hSet = VK_NULL_HANDLE;
		return false;
	}

	sImageInfo.sampler = mhSampler;
	sImageInfo.imageView = psImage->sImage.hView;
	sImageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	memset(&sWrite, 0, sizeof(sWrite));
	sWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
	sWrite.dstSet = psImage->hSet;
	sWrite.descriptorCount = 1;
	sWrite.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	sWrite.pImageInfo = &sImageInfo;
	mcVulkan.vkUpdateDescriptorSets(mhDevice, 1, &sWrite, 0, NULL);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvasPainter::BeginRecording(void)
{
	if (mbRecording)
	{
		return;
	}
	mhCommands = mcSubmitter.Begin();
	mbRecording = true;
	mhBoundPipeline = VK_NULL_HANDLE;
}


//////////////////////////////////////////////////////////////////////////
//
// The access and stages of a layout's use, for barriers.
//
//////////////////////////////////////////////////////////////////////////
static void VulkanCanvasLayoutUse(VkImageLayout eLayout, VkAccessFlags* puiAccess, VkPipelineStageFlags* puiStage)
{
	switch (eLayout)
	{
	case VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL:
		*puiAccess = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
		*puiStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
		return;
	case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL:
		*puiAccess = VK_ACCESS_SHADER_READ_BIT;
		*puiStage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
		return;
	case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL:
		*puiAccess = VK_ACCESS_TRANSFER_WRITE_BIT;
		*puiStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
		return;
	case VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL:
		*puiAccess = VK_ACCESS_TRANSFER_READ_BIT;
		*puiStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
		return;
	case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR:
		*puiAccess = 0;
		*puiStage = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT;
		return;
	default:
		*puiAccess = 0;
		*puiStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
		return;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Moves the image to eLayout once what was done to it before is done: a
// barrier, outside rendering.  None if it's there already and was only
// read there.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvasPainter::Barrier(SVulkanCanvasImage* psImage, VkImageLayout eLayout)
{
	VkAccessFlags			uiFromAccess;
	VkAccessFlags			uiToAccess;
	VkPipelineStageFlags	uiFromStage;
	VkPipelineStageFlags	uiToStage;

	if ((psImage->eLayout == eLayout) && ((eLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) || (eLayout == VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL)))
	{
		return;
	}
	EndRendering();
	BeginRecording();
	VulkanCanvasLayoutUse(psImage->eLayout, &uiFromAccess, &uiFromStage);
	VulkanCanvasLayoutUse(eLayout, &uiToAccess, &uiToStage);
	mpDevice->Barrier(mhCommands, psImage->sImage.hImage, VK_IMAGE_ASPECT_COLOR_BIT, psImage->eLayout, eLayout, uiFromAccess, uiToAccess, uiFromStage, uiToStage);
	psImage->eLayout = eLayout;
}


//////////////////////////////////////////////////////////////////////////
//
// The barrier before a copy: as Barrier, and recording and not rendering
// even when the image needs no barrier (it was read from there already,
// as a canvas read again or presented again is).
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvasPainter::TransferBarrier(SVulkanCanvasImage* psImage, VkImageLayout eLayout)
{
	Barrier(psImage, eLayout);
	EndRendering();
	BeginRecording();
}


//////////////////////////////////////////////////////////////////////////
//
// Draws into psTarget from here, keeping what it holds.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvasPainter::BeginRendering(SVulkanCanvasImage* psTarget)
{
	VkRenderingAttachmentInfo	sAttachment;
	VkRenderingInfo				sRendering;
	VkViewport					sViewport;
	VkRect2D					sScissor;

	if (mpsTarget == psTarget)
	{
		return;
	}
	Barrier(psTarget, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

	memset(&sAttachment, 0, sizeof(sAttachment));
	sAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
	sAttachment.imageView = psTarget->sImage.hView;
	sAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
	sAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
	sAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;

	memset(&sRendering, 0, sizeof(sRendering));
	sRendering.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
	sRendering.renderArea.extent.width = (uint32)psTarget->iWidth;
	sRendering.renderArea.extent.height = (uint32)psTarget->iHeight;
	sRendering.layerCount = 1;
	sRendering.colorAttachmentCount = 1;
	sRendering.pColorAttachments = &sAttachment;
	mcVulkan.vkCmdBeginRendering(mhCommands, &sRendering);

	sViewport.x = 0.0f;
	sViewport.y = 0.0f;
	sViewport.width = (float32)psTarget->iWidth;
	sViewport.height = (float32)psTarget->iHeight;
	sViewport.minDepth = 0.0f;
	sViewport.maxDepth = 1.0f;
	mcVulkan.vkCmdSetViewport(mhCommands, 0, 1, &sViewport);
	sScissor.offset.x = 0;
	sScissor.offset.y = 0;
	sScissor.extent.width = (uint32)psTarget->iWidth;
	sScissor.extent.height = (uint32)psTarget->iHeight;
	mcVulkan.vkCmdSetScissor(mhCommands, 0, 1, &sScissor);
	mpsTarget = psTarget;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvasPainter::EndRendering(void)
{
	if (mpsTarget)
	{
		mcVulkan.vkCmdEndRendering(mhCommands);
		mpsTarget = NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvasPainter::BindPipeline(VkPipeline hPipeline)
{
	if (mhBoundPipeline != hPipeline)
	{
		mcVulkan.vkCmdBindPipeline(mhCommands, VK_PIPELINE_BIND_POINT_GRAPHICS, hPipeline);
		mhBoundPipeline = hPipeline;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Cuts a rectangle to an image's.  False if nothing is left.
//
//////////////////////////////////////////////////////////////////////////
static bool ClipToVulkanImage(int32* paiRect, SVulkanCanvasImage* psImage)
{
	if (paiRect[0] < 0)					paiRect[0] = 0;
	if (paiRect[1] < 0)					paiRect[1] = 0;
	if (paiRect[2] > psImage->iWidth)	paiRect[2] = psImage->iWidth;
	if (paiRect[3] > psImage->iHeight)	paiRect[3] = psImage->iHeight;
	return (paiRect[0] < paiRect[2]) && (paiRect[1] < paiRect[3]);
}


//////////////////////////////////////////////////////////////////////////
//
// pcRect (right and bottom exclusive, cut to the canvas) is set to the
// colour, whatever was there.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvasPainter::DrawSolid(SVulkanCanvasImage* psTarget, CInt32Rect* pcRect, float32 fRed, float32 fGreen, float32 fBlue, float32 fOpacity)
{
	SVulkanCanvasQuad	sQuad;

	memset(&sQuad, 0, sizeof(sQuad));
	sQuad.aiRect[0] = pcRect->GetLeft();
	sQuad.aiRect[1] = pcRect->GetTop();
	sQuad.aiRect[2] = pcRect->GetRight();
	sQuad.aiRect[3] = pcRect->GetBottom();
	if (!mbReady || (psTarget->sImage.hImage == VK_NULL_HANDLE) || !ClipToVulkanImage(sQuad.aiRect, psTarget))
	{
		return;
	}
	sQuad.aiTarget[0] = psTarget->iWidth;
	sQuad.aiTarget[1] = psTarget->iHeight;
	sQuad.afColour[0] = fRed;
	sQuad.afColour[1] = fGreen;
	sQuad.afColour[2] = fBlue;
	sQuad.afColour[3] = fOpacity;

	BeginRendering(psTarget);
	BindPipeline(mhSolidPipeline);
	mcVulkan.vkCmdPushConstants(mhCommands, mhPipelineLayout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(sQuad), &sQuad);
	mcVulkan.vkCmdDraw(mhCommands, 6, 1, 0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The quad's rectangle (cut to the canvas) drawn from psSource's texels
// as psQuad maps them.  The quad's target and colour are filled in here.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvasPainter::DrawTextured(SVulkanCanvasImage* psTarget, SVulkanCanvasImage* psSource, EVulkanCanvasBlend eBlend, SVulkanCanvasQuad* psQuad)
{
	if (!mbReady || (psTarget->sImage.hImage == VK_NULL_HANDLE) || (psSource->sImage.hImage == VK_NULL_HANDLE) || !ClipToVulkanImage(psQuad->aiRect, psTarget))
	{
		return;
	}
	if ((psSource->hSet == VK_NULL_HANDLE) && !CreateDescriptorSet(psSource))
	{
		return;
	}
	psQuad->aiTarget[0] = psTarget->iWidth;
	psQuad->aiTarget[1] = psTarget->iHeight;

	Barrier(psSource, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
	BeginRendering(psTarget);
	BindPipeline(ahTexturedPipelines[eBlend]);
	mcVulkan.vkCmdBindDescriptorSets(mhCommands, VK_PIPELINE_BIND_POINT_GRAPHICS, mhPipelineLayout, 0, 1, &psSource->hSet, 0, NULL);
	mcVulkan.vkCmdPushConstants(mhCommands, mhPipelineLayout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(SVulkanCanvasQuad), psQuad);
	mcVulkan.vkCmdDraw(mhCommands, 6, 1, 0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The image's pixels on the device, uploaded again if its change stamp
// has moved on since.  Found by the image's address, which may be a freed
// image's, so the image found must be this one (the slot's weak entry).
// The pointer lasts only until the next texture is asked for, as that may
// move the textures.  NULL if it can't be made.
//
//////////////////////////////////////////////////////////////////////////
SVulkanCanvasImage* CVulkanCanvasPainter::GetTexture(Ptr<CImage> pImage)
{
	SVulkanCanvasTexture*	psTexture;
	SVulkanCanvasTexture	sTaken;
	CEmbeddedObject*		pcImage;
	size*					puiSlot;
	size					uiSlot;
	int32					iWidth;
	int32					iHeight;

	if (!mbReady || pImage.IsNull())
	{
		return NULL;
	}
	iWidth = (int32)pImage->GetWidth();
	iHeight = (int32)pImage->GetHeight();
	if ((iWidth <= 0) || (iHeight <= 0))
	{
		return NULL;
	}

	pcImage = &pImage;
	puiSlot = mcTextureSlots.Get(pcImage);
	if (puiSlot && (maTextureImages.GetWeak(*puiSlot) != pcImage))
	{
		//A freed image's texture, whose address this image was given.
		RemoveTexture(*puiSlot);
		puiSlot = NULL;
	}

	if ((puiSlot == NULL) || (masTextures.Get(*puiSlot)->sImage.iWidth != iWidth) || (masTextures.Get(*puiSlot)->sImage.iHeight != iHeight))
	{
		//Taking a texture may put freed images' textures by, which moves the slots, so its slot is found again after.
		memset(&sTaken, 0, sizeof(SVulkanCanvasTexture));
		if (!TakeTexture(&sTaken, iWidth, iHeight))
		{
			return NULL;
		}
		sTaken.pcImage = pcImage;
		puiSlot = mcTextureSlots.Get(pcImage);
		if (puiSlot)
		{
			psTexture = masTextures.Get(*puiSlot);
			PutBySpare(psTexture);
			*psTexture = sTaken;
		}
		else
		{
			uiSlot = maTextureImages.Add(pcImage);
			if (uiSlot != masTextures.NumElements())
			{
				gcLogger.Error2(__METHOD__, " The image's weak entry isn't in step with the textures.", NULL);
				PutBySpare(&sTaken);
				return NULL;
			}
			psTexture = masTextures.Add(&sTaken);
			mcTextureSlots.Put(pcImage, &uiSlot);
		}
	}
	else
	{
		psTexture = masTextures.Get(*puiSlot);
	}
	psTexture->uiLastSubmit = mcSubmitter.NumSubmits();

	if (psTexture->uiChangeStamp != pImage->GetChangeStamp())
	{
		psTexture->uiChangeStamp = pImage->GetChangeStamp();
		Upload(&psTexture->sImage, pImage, NULL, 0, 0);
	}
	return &psTexture->sImage;
}


//////////////////////////////////////////////////////////////////////////
//
// After what's recorded has been submitted, as it may draw it.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvasPainter::DestroyTexture(SVulkanCanvasTexture* psTexture)
{
	DestroyCanvasImage(&psTexture->sImage);
	psTexture->uiChangeStamp = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// An image iWidth by iHeight on the device for psTexture: the newest spare
// of that size, else one put by now as its image has been freed, else a
// new one.  Its change stamp is 0, so it's uploaded when it's drawn.  A
// spare may still be drawn by a submit being drawn; the upload into it is
// recorded after, so it waits for it.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanCanvasPainter::TakeTexture(SVulkanCanvasTexture* psTexture, int32 iWidth, int32 iHeight)
{
	size					i;
	size					uiPass;
	SVulkanCanvasTexture*	psSpare;
	VkImageUsageFlags		uiUsage;

	for (uiPass = 0; uiPass < 2; uiPass++)
	{
		for (i = masSpareTextures.NumElements(); i > 0; i--)
		{
			psSpare = masSpareTextures.Get(i - 1);
			if ((psSpare->sImage.iWidth == iWidth) && (psSpare->sImage.iHeight == iHeight))
			{
				psTexture->sImage = psSpare->sImage;
				psTexture->uiChangeStamp = 0;
				masSpareTextures.RemoveAt(i - 1);
				return true;
			}
		}
		if (uiPass == 0)
		{
			RetireFreedTextures();
		}
	}

	memset(&psTexture->sImage, 0, sizeof(SVulkanCanvasImage));
	psTexture->uiChangeStamp = 0;
	uiUsage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
	if (!mpDevice->CreateImage(&psTexture->sImage.sImage, iWidth, iHeight, VULKAN_CANVAS_FORMAT, uiUsage, VK_IMAGE_ASPECT_COLOR_BIT))
	{
		return false;
	}
	psTexture->sImage.eLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	psTexture->sImage.iWidth = iWidth;
	psTexture->sImage.iHeight = iHeight;
	muiTexturesMade++;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Keeps the texture's image on the device for a new image of its size,
// the newest last; the oldest spare is destroyed to make room.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvasPainter::PutBySpare(SVulkanCanvasTexture* psTexture)
{
	if (psTexture->sImage.sImage.hImage == VK_NULL_HANDLE)
	{
		return;
	}
	if (masSpareTextures.NumElements() >= VULKAN_CANVAS_SPARE_TEXTURES)
	{
		DestroyTexture(masSpareTextures.Get(0));
		masSpareTextures.RemoveAt(0);
	}
	psTexture->uiLastSubmit = mcSubmitter.NumSubmits();
	masSpareTextures.Add(psTexture);
	memset(&psTexture->sImage, 0, sizeof(SVulkanCanvasImage));
}


//////////////////////////////////////////////////////////////////////////
//
// The texture in uiSlot put by as a spare and its slot taken out: the
// last slot moves into it, as its weak entry does.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvasPainter::RemoveTexture(size uiSlot)
{
	SVulkanCanvasTexture*	psTexture;
	size*					puiSlot;
	size					uiLast;

	psTexture = masTextures.Get(uiSlot);
	puiSlot = mcTextureSlots.Get(psTexture->pcImage);
	if (puiSlot && (*puiSlot == uiSlot))
	{
		mcTextureSlots.Remove(psTexture->pcImage);
	}
	PutBySpare(psTexture);

	maTextureImages.RemoveAt(uiSlot);
	uiLast = masTextures.NumElements() - 1;
	if (uiSlot != uiLast)
	{
		*psTexture = *masTextures.Get(uiLast);
		puiSlot = mcTextureSlots.Get(psTexture->pcImage);
		if (puiSlot && (*puiSlot == uiLast))
		{
			*puiSlot = uiSlot;
		}
	}
	masTextures.RemoveTail();
}


//////////////////////////////////////////////////////////////////////////
//
// The textures of images that have been freed, put by as spares.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvasPainter::RetireFreedTextures(void)
{
	size	i;

	for (i = masTextures.NumElements(); i > 0; i--)
	{
		if (maTextureImages.GetWeak(i - 1) == NULL)
		{
			RemoveTexture(i - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Room for uiBytes in memory the device copies from, for the submit being
// recorded, kept until it's done.
//
//////////////////////////////////////////////////////////////////////////
void* CVulkanCanvasPainter::StageBytes(VkDeviceSize uiBytes, VkBuffer* phBuffer, VkDeviceSize* puiOffset)
{
	SVulkanMark		sMark;

	sMark = mcSubmitter.GetRecordingMark();
	return mcStaging.Stage(uiBytes, &sMark, phBuffer, puiOffset);
}


//////////////////////////////////////////////////////////////////////////
//
// Copies pcRect of the image (all of it if NULL, cut to it) into psDest
// with its top left at iDestX, iDestY.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanCanvasPainter::Upload(SVulkanCanvasImage* psDest, Ptr<CImage> pSource, CInt32Rect* pcRect, int32 iDestX, int32 iDestY)
{
	CInt32Rect			cRect;
	VkBuffer			hBuffer;
	VkDeviceSize		uiOffset;
	uint8*				puiStaged;
	VkBufferImageCopy	sRegion;

	if (!mbReady || (psDest->sImage.hImage == VK_NULL_HANDLE) || pSource.IsNull())
	{
		return false;
	}
	cRect.Init(0, 0, (int32)pSource->GetWidth(), (int32)pSource->GetHeight());
	if (pcRect)
	{
		cRect.ClipTo(pcRect);
	}
	if ((cRect.GetWidth() <= 0) || (cRect.GetHeight() <= 0))
	{
		return true;
	}

	puiStaged = (uint8*)StageBytes((VkDeviceSize)cRect.GetWidth() * cRect.GetHeight() * 4, &hBuffer, &uiOffset);
	if (puiStaged == NULL)
	{
		return false;
	}
	ConvertToVulkanPixels(pSource, &cRect, puiStaged, (size)cRect.GetWidth() * 4);

	Barrier(psDest, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
	memset(&sRegion, 0, sizeof(sRegion));
	sRegion.bufferOffset = uiOffset;
	sRegion.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	sRegion.imageSubresource.layerCount = 1;
	sRegion.imageOffset.x = iDestX;
	sRegion.imageOffset.y = iDestY;
	sRegion.imageExtent.width = (uint32)cRect.GetWidth();
	sRegion.imageExtent.height = (uint32)cRect.GetHeight();
	sRegion.imageExtent.depth = 1;
	mcVulkan.vkCmdCopyBufferToImage(mhCommands, hBuffer, psDest->sImage.hImage, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &sRegion);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// pcRect of the image (cut to it) once everything recorded is drawn, in
// pcFormat's format: it waits for the device.  NULL if nothing's left.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CVulkanCanvasPainter::ReadBack(SVulkanCanvasImage* psSource, CInt32Rect* pcRect, CColourFormatHelper* pcFormat)
{
	int32				aiRect[4];
	VkDeviceSize		uiBytes;
	VkBufferImageCopy	sRegion;
	Ptr<CImage>			pDest;

	aiRect[0] = pcRect->GetLeft();
	aiRect[1] = pcRect->GetTop();
	aiRect[2] = pcRect->GetRight();
	aiRect[3] = pcRect->GetBottom();
	if (!mbReady || (psSource->sImage.hImage == VK_NULL_HANDLE) || !ClipToVulkanImage(aiRect, psSource))
	{
		return NULL;
	}

	uiBytes = (VkDeviceSize)(aiRect[2] - aiRect[0]) * (aiRect[3] - aiRect[1]) * 4;
	if (msReadBack.uiSize < uiBytes)
	{
		//Nothing reads it between submits, so it can go now.
		mpDevice->DestroyBuffer(&msReadBack);
		if (!mpDevice->CreateBuffer(&msReadBack, uiBytes, VK_BUFFER_USAGE_TRANSFER_DST_BIT))
		{
			return NULL;
		}
	}

	TransferBarrier(psSource, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
	memset(&sRegion, 0, sizeof(sRegion));
	sRegion.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	sRegion.imageSubresource.layerCount = 1;
	sRegion.imageOffset.x = aiRect[0];
	sRegion.imageOffset.y = aiRect[1];
	sRegion.imageExtent.width = (uint32)(aiRect[2] - aiRect[0]);
	sRegion.imageExtent.height = (uint32)(aiRect[3] - aiRect[1]);
	sRegion.imageExtent.depth = 1;
	mcVulkan.vkCmdCopyImageToBuffer(mhCommands, psSource->sImage.hImage, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, msReadBack.hBuffer, 1, &sRegion);
	if (!Submit() || !WaitForDevice())
	{
		return NULL;
	}

	pDest = OTMalloc<CImage>((uint32)(aiRect[2] - aiRect[0]), (uint32)(aiRect[3] - aiRect[1]), pcFormat->meFormat, pcFormat->meOrder, pcFormat->meColourBits, pcFormat->meAlphaBits);
	ConvertFromVulkanPixels((uint8*)msReadBack.pvMapped, (size)(aiRect[2] - aiRect[0]) * 4, pDest);
	return pDest;
}


//////////////////////////////////////////////////////////////////////////
//
// Sends what's recorded to the device, without waiting for it.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanCanvasPainter::Submit(void)
{
	return Submit(VK_NULL_HANDLE, VK_NULL_HANDLE);
}


//////////////////////////////////////////////////////////////////////////
//
// Submits what's recorded once hWait is signalled (if not NULL, before
// anything is copied), signalling hSignal (if not NULL) when it's done.
// Doesn't wait for it.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanCanvasPainter::Submit(VkSemaphore hWait, VkSemaphore hSignal)
{
	bool	bResult;

	if (!mbReady)
	{
		return false;
	}
	if (!mbRecording)
	{
		if ((hWait == VK_NULL_HANDLE) && (hSignal == VK_NULL_HANDLE))
		{
			return true;
		}
		BeginRecording();
	}
	EndRendering();
	bResult = mcSubmitter.Submit(hWait, VK_PIPELINE_STAGE_TRANSFER_BIT, hSignal);
	mbRecording = false;
	mhCommands = VK_NULL_HANDLE;
	mhBoundPipeline = VK_NULL_HANDLE;
	mcStaging.Collect();
	if (!bResult)
	{
		gcLogger.Error2(__METHOD__, " The device couldn't draw the canvases.", NULL);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The mark what's being recorded has once it's submitted, or what's
// recorded next if nothing is.
//
//////////////////////////////////////////////////////////////////////////
SVulkanMark CVulkanCanvasPainter::GetRecordingMark(void) const
{
	return mcSubmitter.GetRecordingMark();
}


//////////////////////////////////////////////////////////////////////////
//
// The command buffer being recorded, recording if it wasn't, out of any
// rendering, for something else on the device to record into (a scene
// drawn into a canvas, CVulkanCanvas::BeginTarget): it goes in this
// painter's next submit.  NULL if the painter isn't ready.
//
//////////////////////////////////////////////////////////////////////////
VkCommandBuffer CVulkanCanvasPainter::BeginTargetCommands(void)
{
	if (!mbReady)
	{
		return VK_NULL_HANDLE;
	}
	BeginRecording();
	EndRendering();
	return mhCommands;
}


//////////////////////////////////////////////////////////////////////////
//
// After what else recorded into the command buffer: it bound its own
// pipelines, so the next draw binds the painter's.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvasPainter::EndTargetCommands(void)
{
	mhBoundPipeline = VK_NULL_HANDLE;
}


//////////////////////////////////////////////////////////////////////////
//
// The last submit's mark.
//
//////////////////////////////////////////////////////////////////////////
SVulkanMark CVulkanCanvasPainter::GetLastMark(void) const
{
	return mcSubmitter.GetLastMark();
}


//////////////////////////////////////////////////////////////////////////
//
// Until everything submitted is drawn: for pixels read back.  False if
// the device is lost.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanCanvasPainter::WaitForDevice(void)
{
	return mcSubmitter.Wait();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint64 CVulkanCanvasPainter::NumSubmits(void) const
{
	return mcSubmitter.NumSubmits();
}


//////////////////////////////////////////////////////////////////////////
//
// Kept for images, freed ones included until the frame's end.
//
//////////////////////////////////////////////////////////////////////////
size CVulkanCanvasPainter::NumTextures(void)
{
	return masTextures.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CVulkanCanvasPainter::NumSpareTextures(void)
{
	return masSpareTextures.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// Images made on the device for textures: not counting spares taken.
//
//////////////////////////////////////////////////////////////////////////
uint64 CVulkanCanvasPainter::NumTexturesMade(void) const
{
	return muiTexturesMade;
}


//////////////////////////////////////////////////////////////////////////
//
// An image at least iWidth by iHeight in the format given, with 8 bit
// channels and opacity, that maps are blitted onto (from its top left)
// then uploaded from into the overlay image to be drawn on a canvas.  One
// for every canvas, so the blitters maps keep for it (their viewport) are
// kept until a bigger canvas or another format wants a new one.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CVulkanCanvasPainter::GetOverlay(int32 iWidth, int32 iHeight, EColourFormat eFormat, EColourOrder eOrder)
{
	if (mpOverlay.IsNotNull() && (mpOverlay->GetColourFormat() == eFormat) && (mpOverlay->GetColourOrder() == eOrder) &&
		((int32)mpOverlay->GetWidth() >= iWidth) && ((int32)mpOverlay->GetHeight() >= iHeight))
	{
		return mpOverlay;
	}
	if (mpOverlay.IsNotNull())
	{
		if ((int32)mpOverlay->GetWidth() > iWidth)		iWidth = (int32)mpOverlay->GetWidth();
		if ((int32)mpOverlay->GetHeight() > iHeight)	iHeight = (int32)mpOverlay->GetHeight();
	}
	DestroyCanvasImage(&msOverlay);
	mpOverlay = OTMalloc<CImage>(iWidth, iHeight, eFormat, eOrder, CRGB_24bit, ARGB_8bit);
	if (!CreateCanvasImage(&msOverlay, iWidth, iHeight))
	{
		mpOverlay = NULL;
	}
	return mpOverlay;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SVulkanCanvasImage* CVulkanCanvasPainter::GetOverlayImage(void)
{
	return &msOverlay;
}


//////////////////////////////////////////////////////////////////////////
//
// Submits, then frees the textures not drawn for a while: a frame's end,
// when nothing holds a texture.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanCanvasPainter::EndFrame(void)
{
	bool	bResult;

	bResult = Submit();
	EvictTextures();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The frame's end in a window: psCanvas, the window's canvas, is copied
// into the swapchain's image hImage (iWidth by iHeight, B8G8R8A8: the
// bytes are copied as they are) once hAcquired says the image is the
// program's, and hRendered is signalled when it's ready to present.  What
// the canvas is bigger than the image by is left out, what the image is
// bigger by isn't drawn.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanCanvasPainter::EndFrame(SVulkanCanvasImage* psCanvas, VkImage hImage, int32 iWidth, int32 iHeight, VkSemaphore hAcquired, VkSemaphore hRendered)
{
	VkImageCopy		sCopy;
	bool			bResult;

	TransferBarrier(psCanvas, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
	mpDevice->Barrier(mhCommands, hImage, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
					  0, VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
	memset(&sCopy, 0, sizeof(sCopy));
	sCopy.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	sCopy.srcSubresource.layerCount = 1;
	sCopy.dstSubresource = sCopy.srcSubresource;
	sCopy.extent.width = (uint32)((psCanvas->iWidth < iWidth) ? psCanvas->iWidth : iWidth);
	sCopy.extent.height = (uint32)((psCanvas->iHeight < iHeight) ? psCanvas->iHeight : iHeight);
	sCopy.extent.depth = 1;
	if ((sCopy.extent.width > 0) && (sCopy.extent.height > 0))
	{
		mcVulkan.vkCmdCopyImage(mhCommands, psCanvas->sImage.hImage, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, hImage, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &sCopy);
	}
	mpDevice->Barrier(mhCommands, hImage, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
					  VK_ACCESS_TRANSFER_WRITE_BIT, 0, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT);

	bResult = Submit(hAcquired, hRendered);
	EvictTextures();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The textures of freed images put by as spares, those of images not
// drawn in the last VULKAN_CANVAS_TEXTURE_AGE submits destroyed, and so
// are spares not taken in VULKAN_CANVAS_SPARE_AGE.  Only between draws,
// as it moves the textures kept.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvasPainter::EvictTextures(void)
{
	size					i;
	SVulkanCanvasTexture*	psTexture;
	uint64					uiSubmits;

	uiSubmits = mcSubmitter.NumSubmits();
	for (i = masTextures.NumElements(); i > 0; i--)
	{
		psTexture = masTextures.Get(i - 1);
		if (maTextureImages.GetWeak(i - 1) == NULL)
		{
			RemoveTexture(i - 1);
		}
		else if (psTexture->uiLastSubmit + VULKAN_CANVAS_TEXTURE_AGE < uiSubmits)
		{
			DestroyTexture(psTexture);
			RemoveTexture(i - 1);
		}
	}

	while ((masSpareTextures.NumElements() > 0) && (masSpareTextures.Get(0)->uiLastSubmit + VULKAN_CANVAS_SPARE_AGE < uiSubmits))
	{
		DestroyTexture(masSpareTextures.Get(0));
		masSpareTextures.RemoveAt(0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanCanvasPainter::IsReady(void) const
{
	return mbReady;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CVulkanDevice> CVulkanCanvasPainter::GetDevice(void)
{
	return mpDevice;
}


//////////////////////////////////////////////////////////////////////////
//
// The byte offsets of an image's red, green, blue and opacity (-1 if it
// has none) and ignored (-1 if none) channels; false unless they're all
// 8 bit, whole bytes.
//
//////////////////////////////////////////////////////////////////////////
static bool GetVulkanByteChannels(CChannels* pcChannels, int32* piRed, int32* piGreen, int32* piBlue, int32* piOpacity, int32* piIgnored)
{
	size		aiChannels[5];
	int32*		apiOffsets[5];
	CChannel*	pcChannel;
	size		i;

	aiChannels[0] = IMAGE_DIFFUSE_RED;
	aiChannels[1] = IMAGE_DIFFUSE_GREEN;
	aiChannels[2] = IMAGE_DIFFUSE_BLUE;
	aiChannels[3] = IMAGE_OPACITY;
	aiChannels[4] = IMAGE_IGNORED;
	apiOffsets[0] = piRed;
	apiOffsets[1] = piGreen;
	apiOffsets[2] = piBlue;
	apiOffsets[3] = piOpacity;
	apiOffsets[4] = piIgnored;
	if ((pcChannels == NULL) || (pcChannels->GetByteStride() == 0))
	{
		return false;
	}
	for (i = 0; i < 5; i++)
	{
		pcChannel = pcChannels->GetChannel(aiChannels[i]);
		if (pcChannel == NULL)
		{
			if (i < 3)
			{
				return false;
			}
			*apiOffsets[i] = -1;
			continue;
		}
		if ((pcChannel->eType != PT_uint8) || !pcChannel->Is8BitAligned())
		{
			return false;
		}
		*apiOffsets[i] = (int32)pcChannel->miByteOffset;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the image's pixels convert to and from the device's without a
// copy: red, green and blue (and opacity if it has it) in whole bytes.
//
//////////////////////////////////////////////////////////////////////////
bool IsVulkanConvertible(Ptr<CImage> pImage)
{
	int32	iRed;
	int32	iGreen;
	int32	iBlue;
	int32	iOpacity;
	int32	iIgnored;

	return GetVulkanByteChannels(pImage->GetChannelsToRead(), &iRed, &iGreen, &iBlue, &iOpacity, &iIgnored);
}


//////////////////////////////////////////////////////////////////////////
//
// pcRect of the image (inside it) as blue, green, red and opacity bytes,
// opacity 255 if it has none.  An image that isn't 8 bits a channel is
// copied into one that is first.
//
//////////////////////////////////////////////////////////////////////////
void ConvertToVulkanPixels(Ptr<CImage> pSource, CInt32Rect* pcRect, uint8* puiDest, size uiDestRowBytes)
{
	int32			iRed;
	int32			iGreen;
	int32			iBlue;
	int32			iOpacity;
	int32			iIgnored;
	const uint8*	puiSource;
	const uint8*	puiPixel;
	uint8*			puiOut;
	size			uiStride;
	size			uiRowBytes;
	int32			x;
	int32			y;
	Ptr<CImage>		pBytes;
	CInt32Rect		cBytesRect;
	bool			bOpacity;

	if (!GetVulkanByteChannels(pSource->GetChannelsToRead(), &iRed, &iGreen, &iBlue, &iOpacity, &iIgnored))
	{
		bOpacity = pSource->HasChannel(IMAGE_OPACITY);
		pBytes = OTMalloc<CImage>((uint32)pcRect->GetWidth(), (uint32)pcRect->GetHeight(), CFT_RGBA, CCO_RGB, CRGB_24bit, ARGB_8bit);
		CImageCopier::Copy(pSource, pBytes, 0, 0, pcRect);
		cBytesRect.Init(0, 0, pcRect->GetWidth(), pcRect->GetHeight());
		if (!GetVulkanByteChannels(pBytes->GetChannelsToRead(), &iRed, &iGreen, &iBlue, &iOpacity, &iIgnored))
		{
			return;
		}
		pSource = pBytes;
		pcRect = &cBytesRect;
		if (!bOpacity)
		{
			iOpacity = -1;
		}
	}

	puiSource = (const uint8*)pSource->GetConstData();
	uiStride = pSource->GetPixelByteStride();
	uiRowBytes = uiStride * pSource->GetWidth();
	for (y = pcRect->GetTop(); y < pcRect->GetBottom(); y++)
	{
		puiPixel = &puiSource[(size)y * uiRowBytes + (size)pcRect->GetLeft() * uiStride];
		puiOut = puiDest;
		for (x = pcRect->GetLeft(); x < pcRect->GetRight(); x++)
		{
			puiOut[0] = puiPixel[iBlue];
			puiOut[1] = puiPixel[iGreen];
			puiOut[2] = puiPixel[iRed];
			puiOut[3] = (iOpacity >= 0) ? puiPixel[iOpacity] : 0xFF;
			puiPixel += uiStride;
			puiOut += 4;
		}
		puiDest += uiDestRowBytes;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Blue, green, red and opacity bytes into all of pDest, which must be 8
// bits a channel.  An ignored channel is zero.
//
//////////////////////////////////////////////////////////////////////////
void ConvertFromVulkanPixels(uint8* puiSource, size uiSourceRowBytes, Ptr<CImage> pDest)
{
	int32		iRed;
	int32		iGreen;
	int32		iBlue;
	int32		iOpacity;
	int32		iIgnored;
	uint8*		puiDest;
	uint8*		puiPixel;
	uint8*		puiIn;
	size		uiStride;
	size		x;
	size		y;

	if (!GetVulkanByteChannels(pDest->GetChannelsToRead(), &iRed, &iGreen, &iBlue, &iOpacity, &iIgnored))
	{
		gcLogger.Error2(__METHOD__, " Only images of 8 bit channels can be read from the device.", NULL);
		return;
	}
	puiDest = (uint8*)pDest->GetData();
	uiStride = pDest->GetPixelByteStride();
	for (y = 0; y < pDest->GetHeight(); y++)
	{
		puiIn = puiSource;
		puiPixel = &puiDest[y * uiStride * pDest->GetWidth()];
		for (x = 0; x < pDest->GetWidth(); x++)
		{
			puiPixel[iBlue] = puiIn[0];
			puiPixel[iGreen] = puiIn[1];
			puiPixel[iRed] = puiIn[2];
			if (iOpacity >= 0)
			{
				puiPixel[iOpacity] = puiIn[3];
			}
			if (iIgnored >= 0)
			{
				puiPixel[iIgnored] = 0;
			}
			puiPixel += uiStride;
			puiIn += 4;
		}
		puiSource += uiSourceRowBytes;
	}
}

