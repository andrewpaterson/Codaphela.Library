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
#include "StandardLib/Objects.h"
#include "Maps.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMaps::Init(void)
{
	PreInit();

	maMaps.Init();
	msViewportPosition.Zero();
	mpCache = NULL;
	mpViewport = NULL;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMaps::Init(Ptr<CImageCelBlitterCache> pCache, Ptr<CImage> pViewport)
{
	ValidatePtr(pCache);
	ValidatePtr(pViewport);

	PreInit();

	maMaps.Init();
	msViewportPosition.Zero();
	mpCache = pCache;
	mpViewport = pViewport;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMaps::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMaps::Class(void)
{
	M_Embedded(maMaps);
	U_2Int32(msViewportPosition);
	//noinspection RepeatedExpression: each map class declares its own fields; a declaration can't be shared.
	M_TransientPointer(mpCache);  //Given back by the owner that shows it (SetCacheAndViewport).
	M_TransientPointer(mpViewport);  //Likewise.
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing of its own: its fields are declared (Class), saved and loaded
// for it.
//
//////////////////////////////////////////////////////////////////////////
bool CMaps::Load(CObjectReader* pcFile)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing of its own: its fields are declared (Class), saved and loaded
// for it.
//
//////////////////////////////////////////////////////////////////////////
bool CMaps::Save(CObjectWriter* pcFile)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMaps::SetCacheAndViewport(Ptr<CImageCelBlitterCache> pCache, Ptr<CImage> pViewport)
{
	ValidatePtr(pCache);
	ValidatePtr(pViewport);

	size			uiNumElements;
	size			ui;
	bool			bChanged;
	Ptr<CBaseMap>	pMap;
	CBlockMap*		pcBlockMap;

	//Blitters are tied to the cache and viewport they were made for so they must be remade if either changes.
	bChanged = (mpCache != pCache) || (mpViewport != pViewport);
	mpCache = pCache;
	mpViewport = pViewport;

	uiNumElements = maMaps.NumElements();
	for (ui = 0; ui < uiNumElements; ui++)
	{
		pMap = maMaps.Get(ui);
		pcBlockMap = pMap->GetBlockMap();
		if (bChanged && pcBlockMap)
		{
			pcBlockMap->ClearCelBlitters();
		}
		pMap->SetViewport(mpViewport);
		if (pcBlockMap)
		{
			pcBlockMap->SetBlitterCache(mpCache);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMaps::AddMap(Ptr<CBaseMap> pMap)
{
	CBlockMap*	pcBlockMap;

	maMaps.Add(pMap);
	pMap->SetViewport(mpViewport);
	pcBlockMap = pMap->GetBlockMap();
	if (pcBlockMap)
	{
		pcBlockMap->SetBlitterCache(mpCache);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CMaps::NumMaps(void)
{
	return maMaps.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// The map at uiIndex, in the order added and drawn; NULL past the last.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CBaseMap> CMaps::GetMap(size uiIndex)
{
	return maMaps.Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMaps::SetViewportPosition(int32 x, int32 y)
{
	msViewportPosition.Init(x, y);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMaps::SetViewportPosition(SInt32Vec2	sViewportPosition)
{
	msViewportPosition.Init(&sViewportPosition);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CMaps::GetViewportPosition(void) const
{
	return msViewportPosition;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMaps::Blit(bool bEnsureBlitters)
{
	return Blit(bEnsureBlitters, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// The active maps blitted onto the viewport in the order they were added,
// the viewport position of each at the viewport's top left.  Only pcClip of
// the viewport (its pixels, right and bottom exclusive) is drawn, if it
// isn't NULL.
//
//////////////////////////////////////////////////////////////////////////
bool CMaps::Blit(bool bEnsureBlitters, CInt32Rect* pcClip)
{
	size			uiNumElements;
	size			ui;
	Ptr<CBaseMap>	pMap;
	CInt32Rect		cRect;
	CInt32Rect		cMapClip;
	CInt32Rect*		pcMapClip;
	SInt32Vec2		sBottomRight;
	bool			bResult;

	sBottomRight.Init(mpViewport->GetWidth() + msViewportPosition.x, mpViewport->GetHeight() + msViewportPosition.y);
	cRect.Init(msViewportPosition, sBottomRight);
	pcMapClip = NULL;
	if (pcClip)
	{
		cMapClip.Init(pcClip->msTopLeft.x + msViewportPosition.x, pcClip->msTopLeft.y + msViewportPosition.y, pcClip->msBottomRight.x + msViewportPosition.x, pcClip->msBottomRight.y + msViewportPosition.y);
		pcMapClip = &cMapClip;
	}
	uiNumElements = maMaps.NumElements();
	for (ui = 0; ui < uiNumElements; ui++)
	{
		pMap = maMaps.Get(ui);
		if (!pMap->IsActive())
		{
			continue;
		}
		bResult = pMap->BlitClipped(&cRect, pcMapClip, bEnsureBlitters);
		if (!bResult)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMaps::HasCelBlitters(void)
{
	size			uiNumElements;
	size			ui;
	CBlockMap*		pcBlockMap;
	bool			bResult;

	uiNumElements = maMaps.NumElements();
	for (ui = 0; ui < uiNumElements; ui++)
	{
		pcBlockMap = maMaps.Get(ui)->GetBlockMap();
		if (pcBlockMap && pcBlockMap->IsActive() && pcBlockMap->UsesCelBlitters())
		{
			bResult = pcBlockMap->HasCelBlitters();
			if (!bResult)
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMaps::CreateCelBlitters(void)
{
	size			uiNumElements;
	size			ui;
	CBlockMap*		pcBlockMap;
	bool			bResult;

	uiNumElements = maMaps.NumElements();
	for (ui = 0; ui < uiNumElements; ui++)
	{
		pcBlockMap = maMaps.Get(ui)->GetBlockMap();
		if (pcBlockMap && pcBlockMap->IsActive() && pcBlockMap->UsesCelBlitters())
		{
			bResult = pcBlockMap->CreateCelBlitters();
			if (!bResult)
			{
				return false;
			}
		}
	}
	return true;
}

