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
#ifndef __MESH_UNWRAP_H__
#define __MESH_UNWRAP_H__
#include "MeshModifier.h"
#include "MeshCharts.h"


#define MESH_UNWRAP_PAGE		120		//A virtual texture page's texels less its border (128 less 4 each side): a layout's sides are whole pages.
#define MESH_UNWRAP_GUTTER		4		//Texels between a chart and its neighbours, at the finest level.
#define MESH_UNWRAP_LARGEST		1024	//Texels across or down: a chart larger is cut in two until it isn't (8 pages).
#define MESH_UNWRAP_SMALLEST	16		//Gutter cells: a grown chart covering fewer joins a neighbour.


//How a mesh is cut into charts (CMeshCharts).
enum EMeshUnwrapCharts
{
	MUC_Box,	//By the axis direction each face is nearest.
	MUC_Grown,	//Grown across edges while faces stay within mfChartAngle of a chart's average normal; the default.
};


//How a chart is laid flat.
enum EMeshUnwrapFlatten
{
	MUF_Projected,	//Across its normal.
	MUF_Conformal,	//By LSCM (FlattenConformal), from there: angles kept.
	MUF_Rigid,		//By ARAP (FlattenRigid) from LSCM's: areas kept too, so texel density is even; the default.
};


//Gives a mesh UV layer 0: its faces cut into charts (meCharts), each laid flat (meFlatten), turned to its
//smallest bounding rectangle, and the charts packed into a layout of texels at mfTexelsPerUnit texels to a unit of the mesh,
//its sides whole pages; the layer keeps the layout's size (miLayoutWidth and miLayoutHeight) as its texture's.  The UVs are
//each corner's place in the layout, 0 to 1 across it; a face anticlockwise seen from outside is anticlockwise in UV, u to the
//right and v up.  Corners of one chart share their UVs, and a corner on a seam has one for each chart it's in.
//
//Laid flat across its normal, a chart is stretched where its faces slope from it (by 1 / cos of the angle along the slope), and
//can't fold, as no face is a right angle from it.  LSCM then keeps its faces' angles, but can fold one that's very curved or
//isn't a disc, and lets its texels per area spread; ARAP from there keeps areas too.  A chart that folds or overlaps itself (round a torus's inside) has its faces grown again at half the angle,
//until no chart does.  Charts are packed as the cells (miGutter texels square) their triangles cover, a cell of gutter round
//them, each at whichever quarter turn reaches least high where it first fits (CBitmapPacker), so charts fit into each other's
//hollows.  With mbOnPages (the default) a chart no bigger than a page is placed within one page, not across two or four, and a
//bigger one from a page's corner, where that takes the layout no more than a quarter of a page higher than the best place off
//the page grid would.  A box, a sphere and a torus at 64 texels a unit: 16 of their 24 charts on pages, against 4 by chance,
//in a layout no larger (TestMeshUnwrapOnPages).  A layout's size, how many charts
//it has and each chart's rectangle (maiChartRects: x, y, width and height in texels at level 0, its gutter round it) are
//kept once it has been made, and saved with it, for a bake and for the pages a change touches.  Everything else the mesh has
//is kept, and its other UV layers.
//
//SetLargestLayout holds a layout to so many texels a side: a mesh too large for it at mfTexelsPerUnit has as many texels a unit as fit
//(GetLayoutTexelsPerUnit), so an image baked of something a hundred units across isn't a gigabyte.  It isn't a setting of the
//modifier's, and isn't saved: whoever makes the mesh gives it, as a bake is given what stops it.  Charts keep their gutters, so one of
//very many charts may still be larger.  mfTexelsPerUnit may be a share of the density wanted in the end, for a quick look: given that
//share, a mesh too large has about the same share of what fits.
class CMeshUnwrap : public CMeshModifier
{
CONSTRUCTABLE(CMeshUnwrap);
DESTRUCTABLE(CMeshUnwrap);
public:
	float32				mfTexelsPerUnit;
	EMeshUnwrapCharts	meCharts;
	EMeshUnwrapFlatten	meFlatten;
	float32				mfChartAngle;  //Radians, for MUC_Grown.
	int					miPageSize;
	int					miGutter;
	bool				mbOnPages;

	int					miLayoutWidth;  //In texels, as last made.
	int					miLayoutHeight;
	int					miNumCharts;
	CArrayInt			maiChartRects;  //Four a chart, as last made.

protected:
	int					miLargestLayout;  //Texels a side; 0 for any size.  Not saved, nor are
	float32				mfLargestShare;  //how much of what fits it is made at, or
	float32				mfLayoutTexels;  //the texels a unit it was last made at.

public:

	void		Init(float32 fTexelsPerUnit, EMeshUnwrapCharts eCharts = MUC_Grown, EMeshUnwrapFlatten eFlatten = MUF_Rigid);
	void		Class(void) override;
	void		Free(void) override;
	bool		Save(CObjectWriter* pcFile) override;
	bool		Load(CObjectReader* pcFile) override;

	int			NumChartsOnPages(void);
	void		SetLargestLayout(int iLargest, float32 fShare = 1.0f);
	float32		GetLayoutTexelsPerUnit(void) const;

	Ptr<CMesh>	Modify(ELifetime eLifetime, Ptr<CMesh> pMesh) override;

protected:
	const SMeshModifierParameter*	GetParameters(int32* piNumParameters) override;
	float64							ReadParameter(int32 iIndex) override;
	void							WriteParameter(int32 iIndex, float64 fValue) override;
};


#endif // __MESH_UNWRAP_H__

