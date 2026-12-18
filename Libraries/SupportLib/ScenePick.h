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
#ifndef __SCENE_PICK_H__
#define __SCENE_PICK_H__
#include "StandardLib/Array.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "MeshFaceTree.h"
#include "Scene.h"


typedef CArrayTemplate<SFloat32Bounds>	CArrayScenePickBounds;


//The face a pick met first: the instance and its mesh, the face of the mesh's editor's output, where on the face (its fU and fV
//are of the face's second and third corners), the distance along the ray and the point in the world.  The pointers are the
//scene's, for as long as it isn't changed.
struct SScenePickHit
{
	//noinspection UnusedField: TestScenePick reads it, which the analysed solutions don't build.
	CInstance*		pcInstance;
	//noinspection UnusedField: SceneViewLib's CSceneCanvasDraw::PickAt reads it, which the analysed solutions don't build.
	CInstanceMesh*	pcInstanceMesh;
	//noinspection UnusedField: TestScenePick reads it, which the analysed solutions don't build.
	int				iFace;
	//noinspection UnusedField: TestScenePick reads it, which the analysed solutions don't build.
	SFloat32RayHit	sHit;
	SFloat32Vec3	sPoint;
};


//What a pick keeps for one instance mesh: the tree over its editor's output and what the editor's counters were when it was
//built, and for a skinned one a box for each of its skin's matrices, in the mesh's space, of the corners weighted to it, and a
//box of those weighted to none.
class CScenePickMesh : public CObject
{
CONSTRUCTABLE(CScenePickMesh);
DESTRUCTABLE(CScenePickMesh);
public:
	Ptr<CInstanceMesh>		mpInstanceMesh;
	CMeshFaceTree			mcTree;
	CArrayScenePickBounds	masBoneBounds;
	SFloat32Bounds			msUnweighted;
	CArrayFloat32Vec3		masPosed;
	CArrayFloat4x4			masPalette;
	size					muiStructureChanges;
	size					muiShapeChanges;
	size					muiModifierChanges;
	bool					mbBuilt;
	bool					mbUsed;  //By a shown instance, in this pick.

	void	Init(Ptr<CInstanceMesh> pInstanceMesh);
	void	Class(void) override;
	void	Free(void) override;

	bool	Pick(CMesh* pcOutput, bool bSkinned, SFloat32Ray* psRay, float32 fFar, SMeshFaceTreeHit* psHit);

protected:
	void	Update(CMesh* pcOutput, bool bSkinned);
	void	MakeBoneBounds(CMesh* pcOutput);
	bool	PickRigid(CMesh* pcOutput, SFloat32Ray* psRay, float32 fFar, SMeshFaceTreeHit* psHit);
	bool	PickSkinned(CMesh* pcOutput, SFloat32Ray* psRay, float32 fFar, SMeshFaceTreeHit* psHit);
};


//Picks the face of a scene's shown instances that a ray in the world meets first, as they're drawn: front faces only, a mirrored
//rigid mesh's front still its outside (as the renderers turn its faces round), and a skinned mesh posed, but not one a matrix
//mirrors, which isn't drawn.  Two levels: each instance mesh's box in the world, then a tree over its faces (CMeshFaceTree) for one the ray reaches.
//
//A rigid mesh's tree is in its own space, and the ray is taken into it by the inverse of the world matrix of its connection,
//which keeps the distance along it.  A skinned mesh's tree is built in the bind pose and refitted to its pose at a pick, and only
//for a mesh whose box in the world the ray meets: the union of its matrices' boxes, each moved by its matrix of the palette,
//which holds the posed mesh because a posed corner is a weighted average of its matrices' moves of it.
//
//A tree is kept from pick to pick for each instance mesh, rebuilt when its editor's structure or modifier counters say its output
//has changed and refitted when its shape counter does; one whose instance mesh wasn't among the shown instances at a pick is let
//go.  A pick asks each editor for its output, so an editor whose output a renderer let go makes it again.
//Design page: Docs/libraries/supportlib/scenes.md
class CScenePick : public CObject
{
CONSTRUCTABLE(CScenePick);
DESTRUCTABLE(CScenePick);
protected:
	Ptr<CScene>				mpScene;
	CArray<CScenePickMesh>	mapMeshes;

public:
	void	Init(Ptr<CScene> pScene);
	void	Class(void) override;
	void	Free(void) override;

	bool	Pick(SFloat32Ray* psRay, float32 fFar, SScenePickHit* psHit);

protected:
	Ptr<CScenePickMesh>	FindOrAddMesh(Ptr<CInstanceMesh> pInstanceMesh);
	void				RemoveUnused(void);
};


#endif // __SCENE_PICK_H__
