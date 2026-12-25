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
#ifndef __RENDER_SCENE_H__
#define __RENDER_SCENE_H__
#include "BaseLib/HashMapPrimitiveTemplate.h"
#include "StandardLib/Array.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/Scene.h"
#include "CookedMesh.h"
#include "RenderFactory.h"


//The render mesh made for one editor's output, and what the editor's counters were when it was made.  mapOwn is empty for the
//mesh with its editor's materials.  One in its mapLooks is the same output with the materials some of the editor's instances
//have of their own (CInstanceMesh::mapMaterials), which are its mapOwn.
class CRenderSceneMesh : public CObject
{
CONSTRUCTABLE(CRenderSceneMesh);
DESTRUCTABLE(CRenderSceneMesh);
public:
	Ptr<CMeshEditor>	mpEditor;
	Ptr<CRenderMesh>	mpMesh;
	size				muiStructureChanges;
	size				muiShapeChanges;
	size				muiModifierChanges;
	bool				mbUsed;  //By an instance, in this update: an editor's own mesh's record, by one with any materials,
	bool				mbDrawn;  //and this says whether by one with the editor's.
	Ptr<CCookedMesh>	mpCooked;  //The editor's output cooked elsewhere (CRenderScene::SetCooked), until a render mesh is made of it.
	size				muiCookedStructure;  //What the editor's counters were when it was given.
	size				muiCookedShape;
	size				muiCookedModifiers;
	CArrayMaterial		mapOwn;
	CArray<CRenderSceneMesh>	mapLooks;  //One for each other list of materials its instances have.

	void	Init(Ptr<CMeshEditor> pEditor);
	void	Class(void) override;
	void	Free(void) override;

	bool				IsOutOfDate(bool bEdges);  //bEdges says its render mesh is to have them (CRenderScene::WantEdges).
	void				Made(Ptr<CRenderMesh> pMesh);
	void				SetCooked(Ptr<CCookedMesh> pCooked);
	Ptr<CCookedMesh>	GetCooked(void);  //NULL if none was given, or the editor has changed since it was.
	Ptr<CRenderSceneMesh>	FindLook(CArrayMaterial* papOwn);
	Ptr<CRenderSceneMesh>	FindOrAddLook(CArrayMaterial* papOwn);
};


//Each editor's CRenderSceneMesh, by the editor: the mesh holds the editor, so its address isn't reused while it's a key.
typedef CHashMapPrimitiveTemplate<CMeshEditor*, CRenderSceneMesh*>	CHashMapRenderSceneMeshes;


//What a renderer has made for a scene's meshes.  Update, at a frame boundary, makes a render mesh for the output of each editor
//the scene's instances use, hidden ones too (so a mesh whose instances come and go isn't made again each time they come), one for an editor that many share, and makes it again when the editor's counters say its output has
//changed.  Nothing has to tell it, as it looks.  A mesh is never changed in place: a new one replaces it.  A mesh the scene no
//longer uses is let go, and the graph frees it.  The editor's output is let go once its render mesh is made.
//
//Cooking an output, and making a render mesh of it, are done in Update, on the thread that draws: a few milliseconds
//to a few tenths of a second for a large mesh.  Whoever made the output on another thread can do them there too, and
//give what comes of it for the editor as it is then: its output cooked (SetCooked; the render mesh is still made here,
//which for a renderer on a graphics card is the part that must be), or the render mesh itself (SetMesh, made by this
//scene's factory for its renderer).  Either is for an editor one of the scene's instances uses by the next update;
//what's given for another is let go then, as any mesh the scene doesn't use is.  Whoever will give an editor's next
//mesh so can say the one it has stands for the editor as it is meanwhile, changed though it is (KeepMesh), so that
//it isn't made here as well: HCP65-Sculpt's page, whose baker thread makes its meshes.
//
//An instance's own materials, where they aren't the mesh's, are drawn: such instances have another render mesh of the
//editor's output, one for each different list of materials (GetInstanceMesh).  It's made of the same cooked mesh when that can be
//dressed in them (CCookedMesh::Dress), as another colour can, given elsewhere or not, and otherwise of the output cooked
//again.  A material is told from another by its object, so one changed in place isn't seen: give the instance another.  In
//a scene with a virtual texture these are drawn with their materials' own images, not from it.
//
//WantEdges is for a frame that draws its meshes' edges (SRenderShading): from then on every render mesh has them
//(CCookedMesh::FindEdges), and one that hasn't is made again at the next update.  A scene never drawn so finds none.  A mesh made
//of a cooked one whose edges had been found already (SetCooked) isn't made again.
//
//The factory isn't an object in the graph, so the app keeps it for as long as this.
class CRenderScene : public CObject
{
CONSTRUCTABLE(CRenderScene);
DESTRUCTABLE(CRenderScene);
protected:
	Ptr<CScene>					mpScene;
	Ptr<CRenderer>				mpRenderer;
	CRenderFactory*				mpcFactory;
	CArray<CRenderSceneMesh>	mapMeshes;
	CHashMapRenderSceneMeshes	mcByEditor;  //mapMeshes', by their editors: a scene of a thousand editors looked each one up by walking them all, twice a frame.
	bool						mbEdges;  //Render meshes are made with their edges.

public:
	void				Init(Ptr<CScene> pScene, CRenderFactory* pcFactory, Ptr<CRenderer> pRenderer);
	void				Class(void) override;
	void				Free(void) override;

	void				Update(void);
	void				SetCooked(Ptr<CMeshEditor> pEditor, Ptr<CCookedMesh> pCooked);
	void				SetMesh(Ptr<CMeshEditor> pEditor, Ptr<CRenderMesh> pMesh);
	//noinspection UnusedLibraryFunction: called by SceneViewLib's CViewedScene::KeepMesh for HCP65-Sculpt, which the analysed solutions don't build.
	void				KeepMesh(Ptr<CMeshEditor> pEditor);
	CRenderFactory*		GetFactory(void) const;
	void				WantEdges(void);

	Ptr<CRenderMesh>	GetMesh(Ptr<CMeshEditor> pEditor);  //NULL if the scene's instances didn't use it at the last update.
	Ptr<CRenderMesh>	GetInstanceMesh(CInstanceMesh* pcInstanceMesh);  //What an instance's mesh is drawn with: the editor's, or that of its own materials.
	size				NumMeshes(void);  //Editors': NumLooks more have instances' own materials.
	size				NumLooks(void);
	Ptr<CScene>			GetScene(void) const;
	Ptr<CRenderer>		GetRenderer(void) const;

protected:
	static bool				HasOwnMaterials(CInstanceMesh* pcInstanceMesh);
	void					Use(CInstanceMesh* pcInstanceMesh);
	void					UpdateMesh(Ptr<CRenderSceneMesh> pSceneMesh);
	void					Make(Ptr<CRenderSceneMesh> pSceneMesh, Ptr<CRenderSceneMesh> pLook);
	void					UseVirtualTexture(CMeshEditor* pcEditor, CMesh* pcOutput, CCookedMesh* pcCooked);
	Ptr<CRenderSceneMesh>	FindMesh(Ptr<CMeshEditor> pEditor);
	Ptr<CRenderSceneMesh>	FindOrAddMesh(Ptr<CMeshEditor> pEditor);
	void					RemoveUnused(void);
};


#endif // __RENDER_SCENE_H__

