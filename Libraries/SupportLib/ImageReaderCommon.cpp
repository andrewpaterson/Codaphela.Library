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
#include "ImageCopier.h"
#include "ImageReaderHelper.h"
#include "ImageReaderCommon.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CopyRGBAIntoImage(uint8* puiRGBA, bool bGrey, Ptr<CImage> pImage)
{
	CImage			cImageImport;
	CImageCopier	cCopier;
	bool			bResult;

	if (bGrey)
	{
		cImageImport.Init(pImage->GetWidth(), pImage->GetHeight(), puiRGBA, PT_uint8, IMAGE_DIFFUSE_GREY, IMAGE_IGNORED, IMAGE_IGNORED, IMAGE_OPACITY, CHANNEL_STOP);
	}
	else
	{
		cImageImport.Init(pImage->GetWidth(), pImage->GetHeight(), puiRGBA, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, IMAGE_OPACITY, CHANNEL_STOP);
	}

	bResult = cCopier.Init(&cImageImport, pImage);
	if (bResult)
	{
		cCopier.Copy(0, 0);
	}
	cCopier.Kill();
	cImageImport.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CreateImageFromRGBA(ELifetime eLifetime, const char* szObjectName, int iWidth, int iHeight, uint8* puiRGBA, bool bGrey, bool bAlpha)
{
	Ptr<CImage>	pImage;

	if (bGrey && bAlpha)
	{
		pImage = ImageMalloc(eLifetime, szObjectName, iWidth, iHeight, PT_uint8, IMAGE_OPACITY, IMAGE_DIFFUSE_GREY, CHANNEL_STOP);
	}
	else if (bGrey)
	{
		pImage = ImageMalloc(eLifetime, szObjectName, iWidth, iHeight, PT_uint8, IMAGE_DIFFUSE_GREY, CHANNEL_STOP);
	}
	else if (bAlpha)
	{
		pImage = ImageMalloc(eLifetime, szObjectName, iWidth, iHeight, PT_uint8, IMAGE_OPACITY, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
	}
	else
	{
		pImage = ImageMalloc(eLifetime, szObjectName, iWidth, iHeight, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
	}

	if ((pImage->GetData() == NULL) || !CopyRGBAIntoImage(puiRGBA, bGrey, pImage))
	{
		return NULL;
	}
	return pImage;
}
