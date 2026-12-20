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
#include "TileMap.h"
#include "TileLayer.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTileLayer::Init(CPointer pTileMap, const char* szTileType, SSizeVec2 sMapSize, SSizeVec2 sCelSize, int iIdentifier, SInt32Vec2 sPosition)
{
	PreInit();

	mpTileMap = pTileMap;
	mszTileType.Init(szTileType);
	msMapSize = sMapSize;
	msCelSize = sCelSize;
	miIdentifier = iIdentifier;
	msPosition = sPosition;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTileLayer::Free(void)
{
	mszTileType.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTileLayer::Class(void)
{
	M_Pointer(mpTileMap);
	U_String(mszTileType);
	U_Data(SSizeVec2, msMapSize);
	U_Data(SSizeVec2, msCelSize);
	U_SInt(miIdentifier);
	U_Data(SInt32Vec2, msPosition);
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing of its own: its fields are declared (Class), saved and loaded
// for it.
//
//////////////////////////////////////////////////////////////////////////
bool CTileLayer::Load(CObjectReader* pcFile)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing of its own: its fields are declared (Class), saved and loaded
// for it.
//
//////////////////////////////////////////////////////////////////////////
bool CTileLayer::Save(CObjectWriter* pcFile)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
int32 CTileLayer::GetLayerSizeX(void) const
{
	return (int32)msMapSize.x;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
int32 CTileLayer::GetLayerSizeY(void) const
{
	return (int32)msMapSize.y;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SSizeVec2 CTileLayer::GetCelSize(void) const
{
	return msCelSize;
}


//////////////////////////////////////////////////////////////////////////
//
// The tiles stay where they are in the grid, a new size apart.
//
//////////////////////////////////////////////////////////////////////////
void CTileLayer::SetCelSize(SSizeVec2 sCelSize)
{
	msCelSize = sCelSize;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CTileLayer::IsIdentifier(int iIdentifier)
{
	return miIdentifier == iIdentifier;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
int CTileLayer::GetIdentifier(void) const
{
	return miIdentifier;
}


//////////////////////////////////////////////////////////////////////////
//
// As CBaseMap::Blit.
//
//////////////////////////////////////////////////////////////////////////
bool CTileLayer::Blit(CInt32Rect* pcViewportRect, bool bEnsureBlitters)
{
	return BlitClipped(pcViewportRect, NULL, bEnsureBlitters);
}

