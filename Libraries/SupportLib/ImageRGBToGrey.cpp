/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SupportLib

Codaphela SupportLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SupportLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SupportLib.  If not, see <http://www.gnu.org/licenses/>.

libpng is Copyright Glenn Randers-Pehrson
zlib is Copyright Jean-loup Gailly and Mark Adler

** ------------------------------------------------------------------------ **/
#include "StandardLib/ClassDefines.h"
#include "ImageAccessorCreator.h"
#include "ImageRGBToGrey.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageRGBToGrey::Init(ERGBToGreyStyle eStyle)
{
	PreInit();

	meStyle = eStyle;

	PostInit();
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageRGBToGrey::Class(void)
{
	CImageModifier::Class();
	U_Enum(meStyle);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CImageRGBToGrey::Modify(ELifetime eLifetime, Ptr<CImage> pImage)
{
	bool				bDiffuseChannelsSame;
	ERGBToGreyStyle		eStyle;
	bool				bSuccess;

	//This will preserve opacity.
	eStyle = meStyle;
	if (pImage->HasChannels(IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP))
	{
		if (eStyle == RGBTGS_OnlyIfChannelsSame)
		{
			bDiffuseChannelsSame = AreChannelsSame(&pImage, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE);
			if (bDiffuseChannelsSame)
			{
				eStyle = RGBTGS_UseRed;
			}
		}

		if (eStyle == RGBTGS_UseRed)
		{
			bSuccess = true;

			pImage->BeginChange();
			bSuccess &= pImage->RemoveChannel(IMAGE_DIFFUSE_GREEN);
			bSuccess &= pImage->RemoveChannel(IMAGE_DIFFUSE_BLUE);
			bSuccess &= pImage->EndChange();
			bSuccess &= pImage->RenameChannel(IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREY);
			return bSuccess ? pImage : Ptr<CImage>();
		}

		if (eStyle == RGBTGS_UseAll)
		{
			gcLogger.Error2(__METHOD__, " Implement this.");
			return NULL;
		}

		return NULL;
	}
	else if (pImage->HasChannels(IMAGE_DIFFUSE_GREY, CHANNEL_STOP))
	{
		return pImage;
	}
	else
	{
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageRGBToGrey::AreChannelsSame(CImage* pcImage, EChannel eChannel1, EChannel eChannel2, EChannel eChannel3)
{
	size					x;
	size					y;
	CImageAccessor*			pcAccessor1;
	CImageAccessor*			pcAccessor2;
	CImageAccessor*			pcAccessor3;
	int						iWidth;
	int						iSize;
	SImageColour*			psColour1;
	SImageColour*			psColour2;
	SImageColour*			psColour3;

	pcAccessor1 = CImageAccessorCreator::Create(pcImage, eChannel1, CHANNEL_STOP);
	pcAccessor2 = CImageAccessorCreator::Create(pcImage, eChannel2, CHANNEL_STOP);
	pcAccessor3 = CImageAccessorCreator::Create(pcImage, eChannel3, CHANNEL_STOP);
	if ((pcAccessor1->GetBitSize() != pcAccessor2->GetBitSize()) && (pcAccessor1->GetBitSize() != pcAccessor3->GetBitSize()))
	{
		return false;
	}

	iSize = (int)pcAccessor1->GetByteSize();

	iWidth = pcImage->GetWidth();
	for (y = 0; y < (size)iWidth; y++)
	{
		for (x = 0; x < (size)iWidth; x++)
		{
			psColour1 = (SImageColour*)pcAccessor1->Get((int32)x, (int32)y);
			psColour2 = (SImageColour*)pcAccessor2->Get((int32)x, (int32)y);
			psColour3 = (SImageColour*)pcAccessor3->Get((int32)x, (int32)y);

			if ((!psColour1->Equals(psColour2, iSize)) || (!psColour1->Equals(psColour3, iSize)))
			{
				pcAccessor1->Kill();
				pcAccessor2->Kill();
				pcAccessor3->Kill();
				return false;
			}
		}
	}
	pcAccessor1->Kill();
	pcAccessor2->Kill();
	pcAccessor3->Kill();
	return true;
}

