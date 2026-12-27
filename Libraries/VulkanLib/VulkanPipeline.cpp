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
#include "VulkanPipeline.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SVulkanPipeline::Init(VkShaderModule hVertex, VkShaderModule hFragment, VkFormat eColour)
{
	memset(this, 0, sizeof(SVulkanPipeline));

	asStages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	asStages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
	asStages[0].module = hVertex;
	asStages[0].pName = "main";
	asStages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	asStages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
	asStages[1].module = hFragment;
	asStages[1].pName = "main";

	sVertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

	sAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
	sAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

	sRasterisation.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
	sRasterisation.polygonMode = VK_POLYGON_MODE_FILL;
	sRasterisation.cullMode = VK_CULL_MODE_NONE;
	sRasterisation.lineWidth = 1.0f;

	sDepth.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
	sDepth.depthTestEnable = VK_TRUE;
	sDepth.depthWriteEnable = VK_TRUE;
	sDepth.depthCompareOp = VK_COMPARE_OP_LESS;

	sBlend.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

	AddDynamic(VK_DYNAMIC_STATE_VIEWPORT);
	AddDynamic(VK_DYNAMIC_STATE_SCISSOR);

	eColourFormat = eColour;
	eDepthFormat = VK_FORMAT_UNDEFINED;
}


//////////////////////////////////////////////////////////////////////////
//
// What's drawn times eSource, added to what's there times eDest.  The alpha
// drawn is taken whole, added to what's there times eDestAlpha.
//
//////////////////////////////////////////////////////////////////////////
void SVulkanPipeline::SetBlend(VkBlendFactor eSource, VkBlendFactor eDest, VkBlendFactor eDestAlpha)
{
	sBlend.blendEnable = VK_TRUE;
	sBlend.srcColorBlendFactor = eSource;
	sBlend.dstColorBlendFactor = eDest;
	sBlend.colorBlendOp = VK_BLEND_OP_ADD;
	sBlend.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
	sBlend.dstAlphaBlendFactor = eDestAlpha;
	sBlend.alphaBlendOp = VK_BLEND_OP_ADD;
}


//////////////////////////////////////////////////////////////////////////
//
// eState is set as commands are recorded, not by the pipeline.
//
//////////////////////////////////////////////////////////////////////////
void SVulkanPipeline::AddDynamic(VkDynamicState eState)
{
	aeDynamic[uiNumDynamic] = eState;
	uiNumDynamic++;
}


//////////////////////////////////////////////////////////////////////////
//
// VK_NULL_HANDLE if it can't be made.
//
//////////////////////////////////////////////////////////////////////////
VkPipeline SVulkanPipeline::Create(CVulkanDevice* pcDevice, VkPipelineLayout hLayout)
{
	VkPipelineViewportStateCreateInfo		sViewport;
	VkPipelineMultisampleStateCreateInfo	sMultisample;
	VkPipelineColorBlendStateCreateInfo		sBlending;
	VkPipelineDynamicStateCreateInfo		sDynamic;
	VkPipelineRenderingCreateInfo			sRendering;
	VkGraphicsPipelineCreateInfo			sCreate;
	VkPipeline								hPipeline;

	memset(&sViewport, 0, sizeof(sViewport));
	sViewport.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
	sViewport.viewportCount = 1;
	sViewport.scissorCount = 1;

	memset(&sMultisample, 0, sizeof(sMultisample));
	sMultisample.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
	sMultisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

	memset(&sBlending, 0, sizeof(sBlending));
	sBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
	sBlending.attachmentCount = 1;
	sBlending.pAttachments = &sBlend;

	memset(&sDynamic, 0, sizeof(sDynamic));
	sDynamic.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
	sDynamic.dynamicStateCount = uiNumDynamic;
	sDynamic.pDynamicStates = aeDynamic;

	memset(&sRendering, 0, sizeof(sRendering));
	sRendering.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
	sRendering.colorAttachmentCount = 1;
	sRendering.pColorAttachmentFormats = &eColourFormat;
	sRendering.depthAttachmentFormat = eDepthFormat;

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
	sCreate.pDepthStencilState = (eDepthFormat != VK_FORMAT_UNDEFINED) ? &sDepth : NULL;
	sCreate.pColorBlendState = &sBlending;
	sCreate.pDynamicState = &sDynamic;
	sCreate.layout = hLayout;

	hPipeline = VK_NULL_HANDLE;
	pcDevice->GetFunctions()->vkCreateGraphicsPipelines(pcDevice->GetDevice(), VK_NULL_HANDLE, 1, &sCreate, NULL, &hPipeline);
	return hPipeline;
}

