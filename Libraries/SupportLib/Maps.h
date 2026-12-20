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
#ifndef __MAPS_H__
#define __MAPS_H__
#include "StandardLib/Object.h"
#include "StandardLib/Array.h"
#include "BaseMap.h"
#include "TileMap.h"
#include "SpriteMap.h"


class CMaps : public CObject
{
CONSTRUCTABLE(CMaps);
DESTRUCTABLE(CMaps);
protected:
	CArrayBaseMap				maMaps;
	SInt32Vec2					msViewportPosition;
	Ptr<CImageCelBlitterCache>	mpCache;
	Ptr<CImage>					mpViewport;

public:
	void			Init(void);
	void			Init(Ptr<CImageCelBlitterCache> pCache, Ptr<CImage> pViewport);
	void			Free(void) override;
	void			Class(void) override;

	bool			Save(CObjectWriter* pcFile) override;
	bool			Load(CObjectReader* pcFile) override;

	void			SetCacheAndViewport(Ptr<CImageCelBlitterCache> pCache, Ptr<CImage> pViewport);
	SInt32Vec2		GetViewportPosition(void) const;

	void			AddMap(Ptr<CBaseMap> pMap);
	//noinspection UnusedLibraryFunction: used by TestSupportLib's TestMaps, which the analysed solutions don't build.
	size			NumMaps(void);
	Ptr<CBaseMap>	GetMap(size uiIndex);

	bool			Blit(bool bEnsureBlitters);
	bool			Blit(bool bEnsureBlitters, CInt32Rect* pcClip);
	bool			CreateCelBlitters(void);
	bool			HasCelBlitters(void);

	void			SetViewportPosition(int32 x, int32 y);
	void			SetViewportPosition(SInt32Vec2	sViewportPosition);
};


#endif // __MAPS_H__

