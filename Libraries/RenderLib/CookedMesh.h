/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela RenderLib

Codaphela RenderLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela RenderLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela RenderLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __COOKED_MESH_H__
#define __COOKED_MESH_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayTemplatePrimitive.h"
#include "BaseLib/Float32Vec2.h"
#include "BaseLib/Float32Vec4.h"
#include "BaseLib/GeometricTypes.h"
#include "BaseLib/WorkProgress.h"
#include "StandardLib/Object.h"
#include "SupportLib/ColourARGB32.h"
#include "SupportLib/Material.h"


class CMesh;


//The triangles of a mesh drawn with one material, opaque, transparent (blended by alpha) or additive (added to what's behind): uiNumIndices of the cooked mesh's indices from
//uiFirstIndex, three to a triangle.  iSlot is the mesh's material slot, SCENE_FILE_NONE's -1 for none, and uiColour the colour
//a triangle is with no vertex colours, 0xAARRGGBB: the material's diffuse colour, or a grey with none.  bUnlit is the
//material's mbUnlit: its triangles are drawn as particles are, their colour their own whatever the lights.  bTangentBump is a
//material with a bump image in tangent space (CMaterialProperties' meBumpSpace) on a mesh with UVs: its vertices have tangents.
//bTwoSided is the material's mbTwoSided: its triangles are drawn from behind too, lit there by the opposite of their normals.
struct SCookedSubmesh
{
	int32	iSlot;
	uint32	uiColour;
	uint32	uiFirstIndex;
	uint32	uiNumIndices;
	bool	bTransparent;
	bool	bAdditive;
	bool	bUnlit;
	bool	bTangentBump;
	bool	bTwoSided;
};


//A skinned vertex's weights: uiCount of them from uiFirst in the cooked mesh's weights.
struct SCookedSkinVertex
{
	uint32	uiFirst;
	uint32	uiCount;
};


//How much of a vertex a matrix moves.  A vertex's add up to one, most first.
struct SCookedSkinWeight
{
	uint32	uiMatrix;
	float32	fWeight;
};


typedef CArrayTemplate<SFloat32Vec3>			CArrayCookedVec3;
typedef CArrayTemplate<SFloat32Vec2>			CArrayCookedVec2;
typedef CArrayTemplate<SFloat32Vec4>			CArrayCookedVec4;
typedef CArrayTemplatePrimitive<uint32>			CArrayCookedUint;
typedef CArrayTemplatePrimitive<int32>			CArrayCookedInt;
typedef CArrayTemplate<SCookedSubmesh>			CArrayCookedSubmesh;
typedef CArrayTemplate<SCookedSkinVertex>		CArrayCookedSkinVertex;
typedef CArrayTemplate<SCookedSkinWeight>		CArrayCookedSkinWeight;


//A mesh as any renderer wants it, made once by Cook from a CMesh, in floats: its vertices unique, each a corner of the mesh with
//one normal, one UV (of the layer its face's material's diffuse image reads: the first unless it says) and one colour, and its
//triangles in submeshes by material and by how they're blended.  A renderer builds what it draws from it, and it's let go.
//
//Positions and normals are streams of their own, so that a change of shape or pose need only touch them.  maiCorners is the
//mesh's corner each vertex is, for updating it in place.  A stream the mesh has nothing for is empty: no UVs, no colours, no skin.
//A vertex with no normal has a zero one.
//
//A mesh with a submesh whose bump image is in tangent space (bTangentBump) has a tangent for each vertex, as a tangent space
//normal's x, y and z are along the tangent, down its image and the normal.  A tangent's xyz is the way U grows across the
//surface, at right angles to the vertex's normal, and its w is 1 or -1: down the image (the way V grows, as UV 0, 0 is its top
//left) is w times the normal crossed with the tangent.  A vertex is only on faces whose UVs are the same way round, so a mesh with mirrored UVs has
//the vertices on the mirror line twice, one with each w.  A mesh with none has no tangents, nor does one cooked without them (Cook's
//bTangents false, for a renderer that draws no bumps).
//
//A triangle is transparent if its first corner's colour is, or its material's diffuse colour is.  A skinned mesh's vertices are
//where it was bound, each with its position's weights, made to add up to one, most first, and none of nothing.
//
//An instance's own materials (CInstanceMesh::mapMaterials) are cooked in place of the mesh's by giving them to Cook.  Those
//that need no other vertices, as one of another colour doesn't, can be put on a mesh already cooked by Dress, which is a
//walk of its submeshes: one cooked mesh is dressed for each look its instances have, and a render mesh made of each.
//
//FindEdges finds the edges a wireframe of it has, for whoever will draw one (SRenderShading): two of its vertices each in
//mauiEdges.  Vertices in one place are one corner there, whatever their normals and UVs.  An edge between two triangles in one
//plane isn't one of them, so a box has twelve and not eighteen, and one with a triangle on one side only is.
//
//Cook is false, and it is empty, if there isn't the memory for it.  Where size is 16 bits an array holds no more than 64KB, so
//that is a mesh of more than 4,374 vertices (fewer with tangents) or triangles too.
//
//It holds its materials, in submesh order, so it's an object.
class CCookedMesh : public CObject
{
CONSTRUCTABLE(CCookedMesh);
DESTRUCTABLE(CCookedMesh);
public:
	CArrayCookedVec3		masPositions;
	CArrayCookedVec3		masNormals;
	CArrayCookedVec2		masUVs;
	CArrayCookedVec4		masTangents;
	CArrayCookedUint		mauiColours;
	CArrayCookedInt			maiCorners;
	CArrayCookedSkinVertex	masSkinVertices;
	CArrayCookedSkinWeight	masSkinWeights;
	uint32					muiNumMatrices;
	CArrayCookedUint		mauiIndices;
	CArrayCookedSubmesh		masSubmeshes;
	CArrayMaterial			mapMaterials;  //One for each submesh, NULL for none.
	CArrayMaterial			mapMade;  //Those it was cooked with, once Dress has put others on it; empty until then.
	SFloat32Vec3			msMin;
	SFloat32Vec3			msMax;
	bool					mbVirtual;  //Textured by its scene's virtual texture: its UVs are over the whole of it (CRenderScene).
	CArrayCookedUint		mauiEdges;  //Two vertices for each edge, once FindEdges has found them.
	bool					mbEdges;  //It has.

	void	Init(void);
	void	Free(void) override;
	void	Class(void) override;

	bool	Cook(CMesh* pcMesh, bool bTangents = true, CWorkProgress* pcProgress = NULL, CArrayMaterial* papOwn = NULL);
	bool	Dress(CArrayMaterial* papOwn);
	void	FindEdges(void);

	size	NumVertices(void) const;
	size	NumTriangles(void) const;
	bool	IsSkinned(void) const;
	bool	HasColours(void) const;
	bool	HasUVs(void) const;
	bool	HasTangents(void) const;
	bool	HasEdges(void) const;
	size	NumEdges(void) const;

protected:
	void	Empty(void);
	bool	CookVertices(CMesh* pcMesh, CArrayMaterial* papMaterials, bool bTangents, CArrayCookedInt* paiFaceVertices, CArrayCookedInt* paiFaceSubmeshes, CWorkProgress* pcProgress);
	bool	CookIndices(CArrayCookedInt* paiFaceVertices, CArrayCookedInt* paiFaceSubmeshes);
	void	CookTangents(void);
	void	CookBounds(void);
	void	WeldPositions(CArrayCookedUint* pauiCorners);
	void	FindFaceNormals(CArrayCookedVec3* pasNormals);
};


//A mesh's colour as a cooked vertex's: 0xAARRGGBB.
uint32	CookedVertexColour(ARGB32 uiColour);


#endif // __COOKED_MESH_H__

