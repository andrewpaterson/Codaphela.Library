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
#ifndef __MESH_FACE_TREE_H__
#define __MESH_FACE_TREE_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/Float32Ray.h"
#include "Mesh.h"


#define MESH_FACE_TREE_LEAF_FACES	4	//The most faces a leaf holds.
#define MESH_FACE_TREE_BINS			12	//The places a node's split is chosen among, along each axis.
#define MESH_FACE_TREE_REBUILD		2.0f	//How many times its built summed area a refitted tree's boxes may grow before it's rebuilt.


//A node of the tree: a leaf holds iCount faces from iFirst in the tree's face list; another holds none, and its two children
//are nodes iFirst and iFirst + 1, which come after it.
struct SMeshFaceTreeNode
{
	SFloat32Bounds	sBounds;
	int				iFirst;
	int				iCount;
};


//What a pick asks: the face psRay meets first, nearer than fFar; front faces only unless bBackFaces.  paiTwoSided says which of the
//mesh's materials' faces are met from behind all the same, 1 for each that is, as they're drawn; NULL for none.
struct SMeshFaceTreeQuery
{
	SFloat32Ray*	psRay;
	float32			fFar;
	bool			bBackFaces;
	CArrayInt*		paiTwoSided;
};


//The face a ray met first: which, and where on it (its fU and fV are of the face's second and third corners).
struct SMeshFaceTreeHit
{
	SFloat32RayHit	sHit;
	int				iFace;
};


//The place on a mesh's surface nearest to a point, and the face it's on.
struct SMeshFaceTreeNearest
{
	SFloat32Vec3	sPoint;
	float32			fDistance;
	int				iFace;
};


//How much a pick looked at, to measure the tree by.
struct SMeshFaceTreeCounts
{
	//noinspection UnusedField: TestMeshFaceTree measures the tree by it, which the analysed solutions don't build.
	size	uiNodes;
	//noinspection UnusedField: TestMeshFaceTree measures the tree by it, which the analysed solutions don't build.
	size	uiFaces;
};


typedef CArrayLargeTemplate<SMeshFaceTreeNode>	CArrayMeshFaceTreeNode;


//A bounding volume hierarchy over a mesh's faces: boxes along the axes, each node's split chosen where its surface area cost is
//least among MESH_FACE_TREE_BINS places along each axis (binned SAH), with up to MESH_FACE_TREE_LEAF_FACES faces in a leaf.
//Area cost keeps a sliver's box thin across it and keeps slivers out of compact faces' boxes.  It holds arrays of its own and
//nothing of the mesh's: the mesh and the positions are given to each call, the mesh's own when pasPositions is NULL, or posed
//ones (CInstanceMesh::Pose), one for each of its corners.
//
//Refit makes the boxes hold the faces at other positions, the same faces under the same nodes, from the leaves up: exact, as a
//skinned mesh's posed faces need, but a tree refitted far from where it was built has boxes larger than a new one's.
//BuiltArea and SummedArea say how far: the boxes' summed surface area as built and as they are.  RefitOrRebuild refits, and
//rebuilds when the boxes have grown past MESH_FACE_TREE_REBUILD times their built summed area, true when it rebuilt: a
//skinned mesh's tree follows its pose with it.
//
//Pick finds the face a query's ray meets first.  It visits the nearer child first and skips a node further than the best face
//so far.  psCounts, when given, adds up the nodes and faces it looked at.
//
//Nearest finds the place on the surface nearest to a point, if it's no further than fWithin.  Either side of a face will do.
//Design page: Docs/libraries/supportlib/scenes.md
class CMeshFaceTree
{
protected:
	CArrayMeshFaceTreeNode	masNodes;
	CArrayLargeInt			maiFaces;  //The faces in the leaves' order.
	float32					mfBuiltArea;

public:
	void	Init(void);
	void	Kill(void);

	void	Build(CMesh* pcMesh, SFloat32Vec3* pasPositions);
	float32	Refit(CMesh* pcMesh, SFloat32Vec3* pasPositions);
	bool	RefitOrRebuild(CMesh* pcMesh, SFloat32Vec3* pasPositions);
	bool	Pick(SMeshFaceTreeQuery* psQuery, CMesh* pcMesh, SFloat32Vec3* pasPositions, SMeshFaceTreeHit* psHit, SMeshFaceTreeCounts* psCounts);
	bool	Nearest(SFloat32Vec3* psPoint, float32 fWithin, CMesh* pcMesh, SFloat32Vec3* pasPositions, SMeshFaceTreeNearest* psNearest, SMeshFaceTreeCounts* psCounts);

	bool	IsEmpty(void);
	size	NumNodes(void);
	//noinspection UnusedLibraryFunction: TestMeshFaceTree measures the refit by it, which the analysed solutions don't build.
	float32	BuiltArea(void);
	float32	SummedArea(void);
	void	GetBounds(SFloat32Bounds* psDest);
};


#endif // __MESH_FACE_TREE_H__
