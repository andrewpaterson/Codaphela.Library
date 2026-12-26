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

** ------------------------------------------------------------------------ **/

#include <stdlib.h>
#include "ImageResampleChannel.h"
#include "ImageResampleBox.h"


//////////////////////////////////////////////////////////////////////////
//
// One line of uiSourceSize values, uiSourceStride apart, to uiDestSize
// values, uiDestStride apart: each the average of the source span it
// covers.
//
//////////////////////////////////////////////////////////////////////////
static void ResampleBoxLine(float64* pafSource, size uiSourceSize, size uiSourceStride, float64* pafDest, size uiDestSize, size uiDestStride)
{
	float64	fScale;
	float64	fStart;
	float64	fEnd;
	float64	fLeft;
	float64	fRight;
	float64	fSum;
	size	uiDest;
	size	uiSource;
	size	uiLast;

	fScale = (float64)uiSourceSize / (float64)uiDestSize;
	for (uiDest = 0; uiDest < uiDestSize; uiDest++)
	{
		fStart = (float64)uiDest * fScale;
		fEnd = (float64)(uiDest + 1) * fScale;
		uiSource = (size)fStart;
		uiLast = (size)fEnd;
		if ((float64)uiLast == fEnd)
		{
			uiLast--;
		}
		if (uiLast >= uiSourceSize)
		{
			uiLast = uiSourceSize - 1;
		}
		fSum = 0.0;
		for (; uiSource <= uiLast; uiSource++)
		{
			fLeft = ((float64)uiSource > fStart) ? (float64)uiSource : fStart;
			fRight = ((float64)(uiSource + 1) < fEnd) ? (float64)(uiSource + 1) : fEnd;
			fSum += pafSource[(lsize)uiSource * uiSourceStride] * (fRight - fLeft);
		}
		pafDest[(lsize)uiDest * uiDestStride] = fSum / fScale;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ResampleBox(Ptr<CImage> pSource, Ptr<CImage> pDest)
{
	CImageResampleChannel	cSourceChannel;
	CImageResampleChannel	cDestChannel;
	size					uiChannel;
	size					uiNumChannels;
	size					uiSourceWidth;
	size					uiSourceHeight;
	size					uiDestWidth;
	size					uiDestHeight;
	size					x;
	size					y;
	float64*				pafSource;
	float64*				pafRows;
	float64*				pafDest;
	bool					bResult;

	//noinspection DuplicatedCode: each filter takes the sizes it works with; the check it starts with is CanResample's.
	if (!CImageResampleChannel::CanResample(pSource, pDest))
	{
		return false;
	}

	uiSourceWidth = pSource->GetWidth();
	uiSourceHeight = pSource->GetHeight();
	uiDestWidth = pDest->GetWidth();
	uiDestHeight = pDest->GetHeight();
	if ((uiSourceWidth == 0) || (uiSourceHeight == 0) || (uiDestWidth == 0) || (uiDestHeight == 0))
	{
		return true;
	}

	pafSource = (float64*)malloc(sizeof(float64) * (lsize)uiSourceWidth * uiSourceHeight);
	pafRows = (float64*)malloc(sizeof(float64) * (lsize)uiDestWidth * uiSourceHeight);
	pafDest = (float64*)malloc(sizeof(float64) * (lsize)uiDestWidth * uiDestHeight);
	bResult = (pafSource != NULL) && (pafRows != NULL) && (pafDest != NULL);
	uiNumChannels = pSource->NumChannels();
	for (uiChannel = 0; bResult && (uiChannel < uiNumChannels); uiChannel++)
	{
		cSourceChannel.Init(pSource, uiChannel);
		bResult = cDestChannel.Init(pDest, uiChannel);
		if (bResult)
		{
			cSourceChannel.GetFloats(pafSource);
			for (y = 0; y < uiSourceHeight; y++)
			{
				ResampleBoxLine(&pafSource[(lsize)y * uiSourceWidth], uiSourceWidth, 1, &pafRows[(lsize)y * uiDestWidth], uiDestWidth, 1);
			}
			for (x = 0; x < uiDestWidth; x++)
			{
				ResampleBoxLine(&pafRows[x], uiSourceHeight, uiDestWidth, &pafDest[x], uiDestHeight, uiDestWidth);
			}
			cDestChannel.SetFloats(pafDest);
		}
		cDestChannel.Kill();
		cSourceChannel.Kill();
	}
	free(pafDest);
	free(pafRows);
	free(pafSource);
	return bResult;
}
