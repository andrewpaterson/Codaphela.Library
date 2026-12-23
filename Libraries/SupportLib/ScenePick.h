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
#include "BaseLib/HashMapPrimitiveTemplate.h"
#include "StandardLib/Array.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "MeshFaceTree.h"
#include "Scene.h"


typedef CArrayTemplate<SFloat32Bounds>	CArrayScenePickBounds;


//The face a pick met first: the instance and its mesh, the face of the mesh's editor's output (or of the mesh CScenePick was
//given for the editor, SetMade), where on the face (its fU and fV are of the face's second and third corners), the distance along
//the ray and the point in the world.  The pointers are the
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


//Whether a pick passes an instance mesh over, as if it weren't there, though it's drawn: pvData is whoever picks' own.
typedef bool (*ScenePickPassFunc)(CInstanceMesh* pcInstanceMesh, void* pvData);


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
	bool	PickSkinned(CMesh* pcOutput, SFloat32Ray* psRay, float32 fFar, SMeshFaceTreeHit* psHit);
};


//A mesh made elsewhere than by its editor, ready to be picked: the mesh, the tree over its faces and its bounds, all in its own
//space.  Making one builds the tree, so it's made where the mesh is, on a worker thread if that's where (the main object system
//then adopts it, as it does the mesh), and is given to CScenePick::SetMade for each editor it's the output of: one that's a copy of
//another has the same.  The mesh isn't changed afterwards.
class CScenePickMade : public CObject
{
CONSTRUCTABLE(CScenePickMade);
DESTRUCTABLE(CScenePickMade);
public:
	Ptr<CMesh>			mpMesh;
	CMeshFaceTree		mcTree;
	SFloat32Bounds		msBounds;

	void	Init(Ptr<CMesh> pMesh);
	void	Class(void) override;
	void	Free(void) override;
};


//CScenePick's CScenePickMades, by the editor each was given for, which CScenePick holds, so its address isn't reused while it's a key.
typedef CHashMapPrimitiveTemplate<CMeshEditor*, CScenePickMade*>	CHashMapScenePickMades;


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
//
//Not an editor given a mesh made elsewhere (SetMade): what is given is picked, whatever the editor's counters say, until another is
//given or NULL is, and the editor is never asked.  So whoever makes a scene's meshes elsewhere and has the renderer keep one until the
//next is made (CRenderScene::KeepMesh) gives each here beside giving it to the renderer, and what's picked is what's drawn.  Its one
//tree serves every instance of the editor.  A skinned instance's mesh is posed, so its editor is asked all the same.
//
//A pick given a ScenePickPassFunc asks it only of a mesh the ray meets nearer than any before, so it may be slow.
//
//AddBounds adds where an instance's mesh is in the world to a box, of a mesh given from the corners of its bounds moved, which
//hold it but may be larger, and of another from each of its positions as posed.
//Design page: Docs/libraries/supportlib/scenes.md
class CScenePick : public CObject
{
CONSTRUCTABLE(CScenePick);
DESTRUCTABLE(CScenePick);
protected:
	Ptr<CScene>				mpScene;
	CArray<CScenePickMesh>	mapMeshes;
	CArray<CMeshEditor>		mapEditors;  //Those given a mesh made elsewhere,
	CArray<CScenePickMade>	mapMade;  //and what each was given: at the same index.
	CHashMapScenePickMades	mcByEditor;  //The same.

public:
	void	Init(Ptr<CScene> pScene);
	void	Class(void) override;
	void	Free(void) override;

	void	SetMade(Ptr<CMeshEditor> pEditor, Ptr<CScenePickMade> pMade);  //NULL for none: the editor is asked again.
	bool	Pick(SFloat32Ray* psRay, float32 fFar, SScenePickHit* psHit, ScenePickPassFunc fPass = NULL, void* pvPass = NULL);
	//noinspection UnusedResult: a view adds every mesh's and needn't know which had none; whoever asks of one does, as TestScenePick.
	bool	AddBounds(CInstanceMesh* pcInstanceMesh, SFloat32Bounds* psWorld);

protected:
	CScenePickMade*		FindMade(CInstanceMesh* pcInstanceMesh);
	bool				PickMesh(Ptr<CInstanceMesh> pInstanceMesh, SFloat32Ray* psRay, float32 fFar, SMeshFaceTreeHit* psHit);
	Ptr<CScenePickMesh>	FindOrAddMesh(Ptr<CInstanceMesh> pInstanceMesh);
	void				RemoveUnused(void);
};


#endif // __SCENE_PICK_H__
