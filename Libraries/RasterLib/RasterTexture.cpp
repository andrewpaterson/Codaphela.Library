/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela RasterLib

Codaphela RasterLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela RasterLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela RasterLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "StandardLib/ClassDefines.h"
#include "RasterArray.h"
#include "RasterTexture.h"


//////////////////////////////////////////////////////////////////////////
//
// Level 0's texels are white, and GetTexels is where they go.  A texture
// is at least one texel each way.  One there isn't the memory for has no
// levels, and GetTexels gives NULL.
//
//////////////////////////////////////////////////////////////////////////
void CRasterTexture::Init(int32 iWidth, int32 iHeight, uint64 uiSource)
{
	PreInit();

	muiSource = uiSource;
	mauiTexels.Init();
	masLevels.Init();
	AddLevel(iWidth, iHeight);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRasterTexture::Free(void)
{
	masLevels.Kill();
	mauiTexels.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRasterTexture::Class(void)
{
	Transient();  //Made from an image for the raster renderer: never saved.
	U_Unknown(CArrayRasterTexel, mauiTexels);
	U_Unknown(CArrayRasterTextureLevel, masLevels);
	U_UInt64(muiSource);
}


//////////////////////////////////////////////////////////////////////////
//
// NULL, adding no level, if there isn't the memory for it.
//
//////////////////////////////////////////////////////////////////////////
uint32* CRasterTexture::AddLevel(int32 iWidth, int32 iHeight)
{
	SRasterTextureLevel*	psLevel;
	size					uiStart;
	size					uiNumTexels;

	iWidth = (iWidth > 0) ? iWidth : 1;
	iHeight = (iHeight > 0) ? iHeight : 1;
	uiStart = mauiTexels.NumElements();
	if (!RasterResize(&mauiTexels, uiStart + ((uint64)iWidth * (uint64)iHeight)))
	{
		return NULL;
	}
	psLevel = masLevels.Add();
	if (psLevel == NULL)
	{
		mauiTexels.Resize(uiStart);
		return NULL;
	}
	psLevel->uiStart = uiStart;
	psLevel->iWidth = iWidth;
	psLevel->iHeight = iHeight;
	psLevel->iMaskX = ((psLevel->iWidth & (psLevel->iWidth - 1)) == 0) ? psLevel->iWidth - 1 : -1;
	psLevel->iMaskY = ((psLevel->iHeight & (psLevel->iHeight - 1)) == 0) ? psLevel->iHeight - 1 : -1;

	uiNumTexels = (size)iWidth * (size)iHeight;
	memset(mauiTexels.GetData() + uiStart, 0xFF, uiNumTexels * sizeof(uint32));
	return mauiTexels.GetData() + uiStart;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CRasterTexture::NumLevels(void) const { return (int32)masLevels.NumElements(); }
uint32* CRasterTexture::GetTexels(int32 iLevel) { return (masLevels.NumElements() > 0) ? mauiTexels.GetData() + Level(iLevel)->uiStart : NULL; }
int32 CRasterTexture::GetWidth(int32 iLevel) { return Level(iLevel)->iWidth; }
int32 CRasterTexture::GetHeight(int32 iLevel) { return Level(iLevel)->iHeight; }
uint64 CRasterTexture::GetSource(void) const { return muiSource; }

