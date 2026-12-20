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
#ifndef __SCENE_SHRINK_H__
#define __SCENE_SHRINK_H__
#include "MaterialImage.h"
#include "MeshEditor.h"


//A scene made smaller for a small machine, as Tools/DRGShrink does: its images resampled by a box filter and its meshes
//reduced by edge collapse (CMeshEdgeCollapse) to a count of faces.  The collapse takes an error, not a count, so the
//error is searched for: doubled from SCENE_SHRINK_FIRST_ERROR of the mesh's size until it reaches the count, then the
//bracket halved SCENE_SHRINK_HALVINGS times.
#define SCENE_SHRINK_UV_WEIGHT		0.3f	//MeshEdgeCollapse.h's values to start from.
#define SCENE_SHRINK_NORMAL_WEIGHT	1.0f
#define SCENE_SHRINK_FIRST_ERROR	1e-5f
#define SCENE_SHRINK_HALVINGS		20


//What ShrinkMeshToFaces did: the faces before and after, the collapse's error and the mesh's size it was searched to.
struct SMeshShrink
{
	int		iFacesBefore;
	int		iFacesAfter;
	float32	fError;
	float32	fSize;
};


//A mesh's share of iTriangles, the faces of every mesh being shrunk together, when it has iFaces of their iTotal: at least
//one face, and the mesh's own faces when there are none to share.
int		ShrinkMeshShare(int iTriangles, int iFaces, int iTotal);

//The editor's mesh reduced to no more than iTarget faces: the smallest error found that gets there, the editor's modifiers
//collapsed into its mesh first.  fWeights is how much a corner's skin weights may change where a join is made.  False if no
//error up to the mesh's size gets there: the mesh is reduced as far as it will go.
bool	ShrinkMeshToFaces(Ptr<CMeshEditor> pEditor, int iTarget, float32 fWeights, SMeshShrink* psResult);

//A material's image made no more than iSize across or down, keeping its shape, and its mip levels made again from it if it
//had any.  False if it was that small already.
//noinspection UnusedLibraryFunction: library API: tests and other programs call it, which the analysed solutions don't build.
bool	ShrinkMaterialImage(ELifetime eLifetime, CMaterialImage* pcImage, int iSize);


#endif // __SCENE_SHRINK_H__
