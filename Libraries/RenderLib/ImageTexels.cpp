/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela RenderLib

Codaphela RenderLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela RenderLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela RenderLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "SupportLib/Image.h"
#include "ImageTexels.h"


//////////////////////////////////////////////////////////////////////////
//
// Where a channel goes in a texel: a colour's red, green and blue, or a
// normal's x, y and z (a bump image) in the same places, and opacity in
// alpha.  -1 for one that goes nowhere.
//
//////////////////////////////////////////////////////////////////////////
static int RenderTexelShift(int iChannel)
{
	if ((iChannel == IMAGE_DIFFUSE_RED) || (iChannel == IMAGE_NORMAL_X))
	{
		return 16;
	}
	if ((iChannel == IMAGE_DIFFUSE_GREEN) || (iChannel == IMAGE_NORMAL_Y))
	{
		return 8;
	}
	if ((iChannel == IMAGE_DIFFUSE_BLUE) || (iChannel == IMAGE_NORMAL_Z))
	{
		return 0;
	}
	if (iChannel == IMAGE_OPACITY)
	{
		return 24;
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool GetImageTexels(CImage* pcImage, uint32* puiTexels)
{
	CChannel*	pcChannel;
	uint8*		puiImage;
	size		uiNumChannels;
	size		uiNumPixels;
	size		i;
	size		j;
	int			aiShift[16];
	uint32		uiTexel;

	if ((pcImage->GetPrimitiveType() != PT_uint8) || (pcImage->NumChannels() == 0) || (pcImage->NumChannels() > 16))
	{
		return false;
	}
	uiNumChannels = pcImage->NumChannels();
	for (j = 0; j < uiNumChannels; j++)
	{
		pcChannel = pcImage->GetChannelAtIndex(j);
		aiShift[j] = RenderTexelShift((int)pcChannel->iChannel);
	}

	uiNumPixels = (size)pcImage->GetWidth() * pcImage->GetHeight();
	puiImage = (uint8*)pcImage->GetData();
	for (i = 0; i < uiNumPixels; i++)
	{
		uiTexel = 0xFFFFFFFF;
		for (j = 0; j < uiNumChannels; j++)
		{
			if (aiShift[j] >= 0)
			{
				uiTexel = (uiTexel & ~((uint32)0xFF << aiShift[j])) | ((uint32)puiImage[i * uiNumChannels + j] << aiShift[j]);
			}
		}
		puiTexels[i] = uiTexel;
	}
	return true;
}

