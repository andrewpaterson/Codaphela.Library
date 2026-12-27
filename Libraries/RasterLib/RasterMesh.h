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
#ifndef __RASTER_MESH_H__
#define __RASTER_MESH_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayTemplatePrimitive.h"
#include "BaseLib/FixedPoint.h"
#include "BaseLib/Int32Vec2.h"
#include "BaseLib/Int32Vec3.h"
#include "BaseLib/Vec3.h"
#include "StandardLib/Array.h"
#include "StandardLib/Object.h"
#include "RasterTexture.h"


//A part of a unit normal.
typedef SFixed<int16, int32, 14>	SRasterUnit;
typedef SVec3<SRasterUnit, int32>	SRasterUnitVec3;

//The mesh is centred and scaled so that its largest half width is this many units.
#define RASTER_MESH_HALF_EXTENT	(1 << 20)


struct SRasterVertex
{
	SInt32Vec3		sPosition;
	SRasterUnitVec3	sNormal;
};


//A vertex's tangent space, which a tangent space bump image's normals are in: sTangent along its U, at right angles to its
//normal, and sDown down its image (the way V grows), at right angles to both.  A normal's x, y and z there are along sTangent,
//sDown and the vertex's normal.
struct SRasterTangent
{
	SRasterUnitVec3	sTangent;
	SRasterUnitVec3	sDown;
};


//A triangle has one colour, 0xAARRGGBB.  The colour of its first corner if the source mesh had more than one.
struct SRasterTriangle
{
	int32	aiVertex[3];
	uint32	uiColour;
};


//How much of a skinned vertex a matrix moves: RASTER_SKIN_ONE is all of it.
#define RASTER_SKIN_WEIGHT_BITS	15
#define RASTER_SKIN_ONE			(1 << RASTER_SKIN_WEIGHT_BITS)


//One of a skinned vertex's matrices, and how much of it that moves.
struct SRasterSkinWeight
{
	uint16	uiMatrix;
	uint16	uiWeight;
};


//A skinned vertex's weights: uiCount of them in the mesh's masSkinWeights from uiFirst.
struct SRasterSkinVertex
{
	uint32	uiFirst;
	uint32	uiCount;
};


//A mesh's muiFirstUnlit when none of its vertices are unlit.
#define RASTER_ALL_LIT	0xFFFFFFFF


//A texture run's iTexture for triangles with none.
#define RASTER_NO_TEXTURE	-1


//The spaces a texture run's bump's normals can be in.
#define RASTER_BUMP_MESH	0
#define RASTER_BUMP_TANGENT	1


//uiNumTriangles of a list's triangles from uiFirst, all textured by the mesh's texture iTexture, or by none, and lit per pixel
//by the normals in the mesh's texture iBump, x, y and z as red, green and blue, or by none.  iBumpSpace says the space they're
//in: the mesh's (RASTER_BUMP_MESH, as a bake makes them) or its vertices' tangent spaces (RASTER_BUMP_TANGENT, see
//SRasterTangent).  iTwoSided is 1 if they're drawn from behind too, lit there by the opposite of their normals, and 0 if not.
struct SRasterTextureRun
{
	uint32	uiFirst;
	uint32	uiNumTriangles;
	int32	iTexture;
	int32	iBump;
	int32	iBumpSpace;
	int32	iTwoSided;
};


typedef CArrayTemplate<SRasterVertex>		CArrayRasterVertex;
typedef CArrayTemplate<SRasterTangent>		CArrayRasterTangent;
typedef CArrayTemplate<SRasterTriangle>		CArrayRasterTriangle;
typedef CArrayTemplate<SRasterSkinVertex>	CArrayRasterSkinVertex;
typedef CArrayTemplate<SRasterSkinWeight>	CArrayRasterSkinWeight;
typedef CArrayTemplate<SRasterTextureRun>	CArrayRasterTextureRun;
typedef CArrayTemplatePrimitive<uint32>		CArrayRasterEdge;
typedef CArray<CRasterTexture>				CArrayRasterTexture;


//The integer copy of a mesh that CRasteriser draws.  RasterRenderLib's BuildRasterMesh makes one from a CMesh, as RasterLib
//knows nothing of the scene.  Clear empties it, and UpdateBounds sets msMin and msMax from its vertices.  It's a CObject so
//that anything can share one through a Ptr, with or without a scene.  SRasterInstance points at one, and whatever builds
//the instances holds the Ptrs, which keeps the meshes alive while they're drawn.
//
//RemoveDegenerate takes out triangles with no area, which BuildRasterMesh does.  What's exported from CAD is cleaned up and made
//simpler for how big it will be drawn by modifiers on the CMesh it's built from (see CMeshFixReversed, CMeshWeldCorners and
//CMeshEdgeCollapse).
//
//Building one from a big mesh takes seconds and WriteFile and ReadFile take none: uiSource is whatever says which source it
//was built from, and ReadFile refuses a file built from another, or one that isn't as long as it says it is.
//
//A skinned mesh's vertices are where it was bound, and each has its weights in masSkinVertices: most first, adding up to
//exactly RASTER_SKIN_ONE.  muiNumMatrices is how many matrices pose it (see CRasterPosed).  A rigid mesh has none of these.
//
//A textured mesh has a UV for each vertex, RASTER_UV_BITS of fraction, and its triangles in runs (masOpaqueRuns,
//masTransparentRuns and masAdditiveRuns), each textured by one of mapTextures or by none, that cover every triangle of their list in order.  A mesh
//with no textures has no UVs, and runs only if some of its triangles are drawn from both sides.  A triangle's colour is multiplied by its texture's, as the Vulkan renderer does.  Its
//textures aren't in its file: they're given again after ReadFile, and a run of a texture it hasn't got is drawn with none.
//
//A mesh with a run whose bump is in tangent space has each vertex's tangent space in masTangents, and one with none has none.
//
//One made to have its edges drawn (SRasterInstance's bEdges) has them in mauiEdges, two of its vertices each.  They aren't in its
//file either.
//
//Its vertices from muiFirstUnlit on are shaded the most whatever the lights, as an unlit instance's are (particles): they're
//an unlit material's (CMaterialProperties' mbUnlit), whose triangles BuildRasterMesh gives their own copies of the vertices
//they'd share with the rest, put after them.
//How a triangle is drawn over what's behind it: solid, writing its depth; blended by its colour's alpha; or added to it.  The
//last two don't write their depth.
enum ERasterBlend
{
	RB_Opaque,
	RB_Alpha,
	RB_Additive,
};


class CRasterMesh : public CObject
{
CONSTRUCTABLE(CRasterMesh);
DESTRUCTABLE(CRasterMesh);
public:
	CArrayRasterVertex		masVertices;
	CArrayRasterTriangle	masOpaque;
	CArrayRasterTriangle	masTransparent;
	CArrayRasterTriangle	masAdditive;  //Added to what's behind them, after the transparent ones.
	CArrayRasterSkinVertex	masSkinVertices;  //One for each vertex if it's skinned.
	CArrayRasterSkinWeight	masSkinWeights;
	uint32					muiNumMatrices;
	uint32					muiFirstUnlit;  //Its vertices from this one on are drawn unlit (RASTER_ALL_LIT for none).
	SInt32Vec3				msMin;  //The bounds of its vertices.
	SInt32Vec3				msMax;
	CArrayInt32Vec2			masUVs;  //One for each vertex if it's textured.
	CArrayRasterTangent		masTangents;  //One for each vertex if a run's bump is in tangent space.
	CArrayRasterTextureRun	masOpaqueRuns;
	CArrayRasterTextureRun	masTransparentRuns;
	CArrayRasterTextureRun	masAdditiveRuns;
	CArrayRasterTexture		mapTextures;
	bool					mbVirtual;  //Every triangle textured by the rasteriser's virtual texture (CRasteriser::SetVirtual), its UVs over the whole of it.
	CArrayRasterEdge		mauiEdges;  //Two vertices for each edge, or none.

	void	Init(void);
	void	Free(void) override;
	void	Class(void) override;

	void	Clear(void);
	void	UpdateBounds(void);

	size	RemoveDegenerate(void);

	bool	WriteFile(const char* szFilename, uint64 uiSource);
	bool	ReadFile(const char* szFilename, uint64 uiSource);

	size			NumTriangles(void) const;
	size			NumEdges(void) const;
	bool			IsSkinned(void) const;
	bool			IsTextured(void) const;
	int32			AddTexture(Ptr<CRasterTexture> pTexture);
	void	AddRun(CArrayRasterTextureRun* pasRuns, uint32 uiTriangle, int32 iTexture, int32 iBump = RASTER_NO_TEXTURE, int32 iBumpSpace = RASTER_BUMP_MESH, bool bTwoSided = false);
	bool	HasBumps(void);  //A bump image on a textured run, or the virtual texture's normals.
	bool	IsTwoSided(void);  //Whether any run is.
	size	NumScreenVertices(void);  //How many CRasteriser projects: its vertices, twice if it's two sided, the second time lit for their backs.
	CRasterTexture*	GetTexture(int32 iTexture);
};


#endif // __RASTER_MESH_H__

