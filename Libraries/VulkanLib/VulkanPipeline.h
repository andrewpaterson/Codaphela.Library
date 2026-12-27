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
#ifndef __VULKAN_PIPELINE_H__
#define __VULKAN_PIPELINE_H__
#include "VulkanDevice.h"


#define VULKAN_PIPELINE_MAX_DYNAMIC		8


//What a pipeline is made from.  Init gives what every pipeline here has: a vertex and a fragment shader, each run from main,
//filled triangles, both faces of them, one viewport and one scissor, both set for each draw, one sample a pixel, and one colour
//image, all of its channels written over with no blending and no depth.  Whatever makes a pipeline changes what its own has
//different, then calls Create.  Depths are tested, as sDepth says, once eDepthFormat is set.
struct SVulkanPipeline
{
	VkPipelineShaderStageCreateInfo				asStages[2];  //The vertex shader's, then the fragment shader's.
	VkPipelineVertexInputStateCreateInfo		sVertexInput;  //No vertex buffers.
	VkPipelineInputAssemblyStateCreateInfo		sAssembly;
	VkPipelineRasterizationStateCreateInfo		sRasterisation;
	VkPipelineDepthStencilStateCreateInfo		sDepth;
	VkPipelineColorBlendAttachmentState			sBlend;
	VkDynamicState								aeDynamic[VULKAN_PIPELINE_MAX_DYNAMIC];
	uint32										uiNumDynamic;
	VkFormat									eColourFormat;
	VkFormat									eDepthFormat;  //VK_FORMAT_UNDEFINED for no depths.

	void		Init(VkShaderModule hVertex, VkShaderModule hFragment, VkFormat eColour);
	void		SetBlend(VkBlendFactor eSource, VkBlendFactor eDest, VkBlendFactor eDestAlpha);
	void		AddDynamic(VkDynamicState eState);
	VkPipeline	Create(CVulkanDevice* pcDevice, VkPipelineLayout hLayout);
};


#endif // __VULKAN_PIPELINE_H__

