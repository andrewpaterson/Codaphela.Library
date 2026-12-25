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
#include "MeshFaceReturn.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMFRet::PackEmpty(void)
{
	mauiCorners[1] = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMFRet::PackOverflow(void)
{
	mauiCorners[1] = 3 << 4;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMFRet::PackOverflow(int32 iFirstFace)
{
	miFirstFace = iFirstFace;
	mauiCorners[0] = 0;
	mauiCorners[1] = 3 << 4;
	mauiCorners[2] = 0;
	mauiCorners[3] = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMFRet::Pack(int32 iFirstFace, int iCorner1, int iCorner2, int iCorner3, int iNewEdges)
{
	miFirstFace = iFirstFace;
	mauiCorners[0] = (uint8)(iCorner1 | iCorner2 << 4);
	mauiCorners[1] = (uint8)(iCorner3 | 1 << 4);
	mauiCorners[3] = (uint8)(iNewEdges << 4);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMFRet::Pack(int32 iFirstFace, int iCorner1, int iCorner2, int iCorner3, int iCorner4, int iCorner5, int iCorner6, int iNewEdges)
{
	miFirstFace = iFirstFace;
	mauiCorners[0] = (uint8)(iCorner1 | iCorner2 << 4);
	mauiCorners[1] = (uint8)(iCorner3 | 2 << 4);
	mauiCorners[2] = (uint8)(iCorner4 | iCorner5 << 4);
	mauiCorners[3] = (uint8)(iCorner6 | iNewEdges << 4);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMFRet::Pack2(CMFRet c2)
{
	mauiCorners[1] |= 2 << 4;
	mauiCorners[1] &= 0xef;
	mauiCorners[2] = c2.mauiCorners[0];
	mauiCorners[3] = ((mauiCorners[3] & 0xf0) + (c2.mauiCorners[3] & 0xf0)) | (c2.mauiCorners[1] & 0xf);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMFRet::Repack(int iCorner1, int iCorner2, int iCorner3, int iCorner4, int iCorner5, int iCorner6)
{
	mauiCorners[0] = (uint8)(iCorner1 | iCorner2 << 4);
	mauiCorners[1] = (mauiCorners[1] & 0xf0) | (uint8)(iCorner3);
	mauiCorners[2] = (uint8)(iCorner4 | iCorner5 << 4);
	mauiCorners[3] = (mauiCorners[3] & 0xf0) | (uint8)(iCorner6);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMFRet::Repack(int iCorner1, int iCorner2, int iCorner3)
{
	mauiCorners[0] = (uint8)(iCorner1 | iCorner2 << 4);
	mauiCorners[1] = (mauiCorners[1] & 0xf0) | (uint8)(iCorner3);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMFRet::NumFaces(void)
{
	return mauiCorners[1] >> 4;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMFRet::NewEdges(void)
{
	return mauiCorners[3] >> 4;
}


//////////////////////////////////////////////////////////////////////////
//
// Three corners of the four bits each from a byte's start.
//
//////////////////////////////////////////////////////////////////////////
static void UnpackCorners(const uint8* puiCorners, int* piCorner1, int* piCorner2, int* piCorner3)
{
	*piCorner1 = puiCorners[0] & 0xf;
	*piCorner2 = puiCorners[0] >> 4;
	*piCorner3 = puiCorners[1] & 0xf;
}


void CMFRet::Unpack1(int* piCorner1, int* piCorner2, int* piCorner3) { UnpackCorners(&mauiCorners[0], piCorner1, piCorner2, piCorner3); }


void CMFRet::Unpack2(int* piCorner4, int* piCorner5, int* piCorner6) { UnpackCorners(&mauiCorners[2], piCorner4, piCorner5, piCorner6); }

