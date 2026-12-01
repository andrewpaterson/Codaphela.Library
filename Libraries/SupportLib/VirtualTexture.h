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
#ifndef __VIRTUAL_TEXTURE_H__
#define __VIRTUAL_TEXTURE_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayChar.h"
#include "StandardLib/Array.h"
#include "StandardLib/Object.h"
#include "Mesh.h"
#include "MeshEditor.h"
#include "MeshBake.h"
#include "MeshUnwrap.h"
#include "SolidTexture.h"
#include "BC7.h"


//A page: VIRTUAL_PAGE_TEXELS square, its middle VIRTUAL_PAGE_USED texels the virtual texture's and a border of
//VIRTUAL_PAGE_BORDER all round the texels beside them, so filtering at its edge finds what's next to it.
#define VIRTUAL_PAGE_TEXELS		128
#define VIRTUAL_PAGE_BORDER		4
#define VIRTUAL_PAGE_USED		(VIRTUAL_PAGE_TEXELS - (2 * VIRTUAL_PAGE_BORDER))
#define VIRTUAL_PAGE_BLOCKS		((VIRTUAL_PAGE_TEXELS / 4) * (VIRTUAL_PAGE_TEXELS / 4))  //BC7 blocks, 16 bytes each.

//A bake's margin round a page: a texel of a page's whose nearest covered texel is just past its border is still filled from
//it, as it would be in the whole layout's bake.
#define VIRTUAL_BAKE_MARGIN		8


//Where a mesh's layout is in the virtual texture: from (iX, iY), iWidth by iHeight texels, at level 0.
struct SVirtualPlace
{
	int32	iX;
	int32	iY;
	int32	iWidth;
	int32	iHeight;
};


//One page of one level of a virtual texture (CVirtualTexture), named by them when it's stored: its colours and normals as
//BC7 blocks (SupportLib/BC7.h), as baked once and then only read.  GetTexels decodes them to 0xAARRGGBB texels.
//Design page: Docs/libraries/supportlib/unwrapping.md
class CVirtualPage : public CObject
{
CONSTRUCTABLE(CVirtualPage);
DESTRUCTABLE(CVirtualPage);
public:
	int32		miLevel;
	int32		miX;
	int32		miY;
	CArrayChar	macColour;
	CArrayChar	macNormal;

	void	Init(int32 iLevel, int32 iX, int32 iY);
	void	Class(void) override;
	void	Free(void) override;
	bool	Save(CObjectWriter* pcFile) override;
	bool	Load(CObjectReader* pcFile) override;

	void	SetTexels(uint32* puiColours, uint32* puiNormals, CBC7Encoder* pcEncoder);
	void	GetTexels(uint32* puiColours, uint32* puiNormals);
};


//A scene's virtual texture (UnwrapPlan.txt, VirtualTexturePlan.txt; SupportLibPlan.txt Part D): one texture over every
//mesh's layout, each mesh's texels its own, cut into pages of which only those wanted need be baked, stored or in memory.
//
//Add gives it a mesh, unwrapped (its UV layer 0 a layout, CMeshUnwrap), with the solid texture it's baked from, or a mesh
//editor, whose output it keeps (a scene's render scene finds an editor's place by it, Find, and gives it the editor's
//output when it's made again, SetMesh, throwing away the pages it had: the layout's size mustn't change); Layout puts
//every mesh's layout in it, whole pages at a time, in a square of miPages pages a side at level 0 (a power of two).  Each
//level after is half the size, to one page.  A mesh's UVs are its texels at level 0 by its place: x is its iX plus u times
//its iWidth, and so for y (GetUV).  Every instance of a mesh shares its texels.
//
//BakePage bakes one page of one level from the layouts and materials over it, at that level (never shrunk from the level
//above), its border from what's beside it, as CMeshBake would bake the same texels: each mesh's tints, its normals tilted
//by the texture's height, no relief, more samples at coarser levels (twice each way a level, up to miSamples).  GetPage is
//the page as an object: with mbStore (there's a database) a named texture's pages are named by its name, level and place,
//found in the database if they were stored, and stored when first baked (whatever opens the database adds CVirtualPage's
//constructor, gcObjects.AddConstructor); without, it's baked each time it's asked for.
//Changed throws away the stored pages a mesh's layout touches, at every level, so they're baked again.
//Design page: Docs/libraries/supportlib/unwrapping.md
class CVirtualTexture : public CObject
{
CONSTRUCTABLE(CVirtualTexture);
DESTRUCTABLE(CVirtualTexture);
public:
	CArray<CMesh>			mapMeshes;
	CArray<CMeshEditor>		mapEditors;  //NULL for a mesh added alone.
	CArray<CSolidTexture>	mapTextures;
	CArrayInt				maiPlaces;  //Four a mesh: SVirtualPlace's.
	int32					miPages;  //A side, at level 0.
	int32					miLevels;
	int32					miSamples;
	bool					mbStore;
	int32					miPagesBaked;  //By GetPage.

	void			Init(void);
	void			Class(void) override;
	void			Free(void) override;
	bool			Save(CObjectWriter* pcFile) override;
	bool			Load(CObjectReader* pcFile) override;

	int				Add(Ptr<CMesh> pMesh, Ptr<CSolidTexture> pTexture);
	int				Add(Ptr<CMeshEditor> pEditor, Ptr<CSolidTexture> pTexture);
	int				Find(CMeshEditor* pcEditor);
	bool			SetMesh(int iMesh, Ptr<CMesh> pMesh);
	bool			Layout(void);

	int				NumMeshes(void);
	int32			NumPages(int32 iLevel);
	int32			GetSize(void);
	void			GetPlace(int iMesh, SVirtualPlace* psPlace);
	void			GetUV(int iMesh, SFloat32Vec2* psDest, SFloat32Vec2* psUV);

	void			BakePage(int32 iLevel, int32 iX, int32 iY, uint32* puiColours, uint32* puiNormals);
	Ptr<CVirtualPage>	GetPage(int32 iLevel, int32 iX, int32 iY, CBC7Encoder* pcEncoder);
	void			Changed(int iMesh);

protected:
	void			PageName(CChars* psz, int32 iLevel, int32 iX, int32 iY);
};


#endif // __VIRTUAL_TEXTURE_H__

