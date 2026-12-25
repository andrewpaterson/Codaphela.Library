/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela RasterRenderLib

Codaphela RasterRenderLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela RasterRenderLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela RasterRenderLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __RASTER_MESH_BUILD_H__
#define __RASTER_MESH_BUILD_H__
#include "BaseLib/PrimitiveTypes.h"
#include "StandardLib/Pointer.h"


class CCookedMesh;
class CMaterialImage;
class CMesh;
class CRasterMesh;
class CRasterRenderer;
class CRasterTexture;


//Makes the integer copy of a cooked mesh that CRasteriser draws, replacing what pcRaster had.  This is where a mesh's floats
//become what RasterLib wants, so that RasterLib knows nothing of meshes.  A vertex is a cooked vertex, and a triangle has its first
//corner's colour if the mesh has vertex colours and its submesh's if not, and is transparent if that colour is.
//
//The first centres the mesh on the origin and scales it so that its largest half width is RASTER_MESH_HALF_EXTENT.  The other
//keeps the mesh where it is at a scale that's given, for meshes that are to be drawn together at their true sizes (see
//SRasterInstance).  Those given a CMesh cook it first, for what has a mesh and no renderer.
//
//They leave out the triangles with no area once their corners are rounded to the raster mesh's units, which depends on the
//scale, so it's done here.  A face with no area in the CMesh is the mesh's to take out (see CMeshRemoveDegenerate).
//
//A skinned mesh's vertices get its weights, in integers that add up to exactly RASTER_SKIN_ONE, most first (see CRasterMesh),
//and it has a matrix for each of its inverse matrices.  The vertices stay where the mesh was bound.
//
//It has the cooked mesh's edges, if they've been found (CCookedMesh::FindEdges).
//
//A submesh whose material has a diffuse image that's bytes is textured by it, and then the mesh has UVs, its cooked mesh's or
//all 0 if it has none, as the Vulkan renderer draws it.  Given a renderer, its textures are the renderer's, shared with every
//other mesh it draws; without one, the mesh has its own.  MakeRasterTexture is a material image as a texture with every mip level
//(CTextureLevels: its own levels where it has them, halved where it hasn't): NULL for one that isn't bytes.
void				BuildRasterMesh(CRasterMesh* pcRaster, CCookedMesh* pcCooked);
void				BuildRasterMesh(CRasterMesh* pcRaster, CCookedMesh* pcCooked, int32 iScale);
void				BuildRasterMesh(CRasterMesh* pcRaster, CCookedMesh* pcCooked, int32 iScale, CRasterRenderer* pcRenderer);
void				BuildRasterMesh(CRasterMesh* pcRaster, CMesh* pcMesh);
void				BuildRasterMesh(CRasterMesh* pcRaster, CMesh* pcMesh, int32 iScale);
Ptr<CRasterTexture>	MakeRasterTexture(CMaterialImage* pcImage);


#endif // __RASTER_MESH_BUILD_H__

