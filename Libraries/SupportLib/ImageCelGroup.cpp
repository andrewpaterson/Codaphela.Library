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
#include "ImageCelGroup.h"

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCelGroup::Init(void)
{
	PreInit();

	maImageCels.Init();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCelGroup::Free(void)
{
	maImageCels.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCelGroup::Class(void)
{
	CObject::ClassNotImplemented();
	M_Class();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageCelGroup::Load(CObjectReader* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageCelGroup::Save(CObjectWriter* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCelGroup::AddCel(Ptr<CImageCel> pCel)
{
	maImageCels.Add(pCel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCelGroup::AddCels(Ptr<CArrayImageCel> pCels)
{
	maImageCels.AddAll(pCels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CImageCelGroup::NumCels(void)
{
	return (int)maImageCels.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CImageCelGroup::GetCel(size iIndex)
{
	return maImageCels.Get(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CImageCelGroup::GetImage(void)
{
	size				i;
	size				uiNumElements;
	Ptr < CImageCel>	pCel;
	Ptr<CImage>			pImage;

	//If there is only one image in use by the group (the normal case) then return it, otherwise NULL.
	pImage = NULL;
	uiNumElements = maImageCels.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pCel = maImageCels.Get(i);
		if (pImage == NULL)
		{
			pImage = pCel->GetSourceImage();
		}
		else if (pImage != pCel->GetSourceImage())
		{
			return NULL;
		}
	}
	return &pImage;
}

