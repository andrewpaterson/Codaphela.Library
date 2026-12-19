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
#ifndef __TILE_MAP_H__
#define __TILE_MAP_H__
#include "StandardLib/ArrayUnknownTemplate.h"
#include "BaseLib/Int32Vec2.h"
#include "TileLayer.h"
#include "BlockMap.h"


//Design page: Docs/libraries/supportlib/images.md
//A map of tile layers, drawn one over another in the order they were added.
class CTileMap : public CBlockMap
{
CONSTRUCTABLE(CTileMap);
DESTRUCTABLE(CTileMap);
protected:
	CArrayTileLayer				maTileLayers;
	Ptr<CImageCelBlitterCache>	mpCache;
	Ptr<CImage>					mpViewport;

public:
	void				Init(void);
	void				Free(void) override;
	void				Class(void) override;

	bool				Save(CObjectWriter* pcFile) override;
	bool				Load(CObjectReader* pcFile) override;

	void				AddLayer(Ptr<CTileLayer> pLayer);

	bool				BlitClipped(CInt32Rect* pcViewportRect, CInt32Rect* pcClip, bool bEnsureBlitters) override;
	bool				CreateCelBlitters(void) override;
	bool				HasCelBlitters(void) override;
	bool				UsesCelBlitters(void) override;
	void				ClearCelBlitters(void) override;

	void				SetBlitterCache(Ptr<CImageCelBlitterCache> pCache) override;
	void				SetViewport(Ptr<CImage> pViewport) override;

	Ptr<CTileLayer>		GetTileLayer(int iIdentifier);
};


#endif // __TILE_MAP_H__

