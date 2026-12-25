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
#include "StandardLib/ClassDefines.h"
#include "RenderScene.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRenderSceneMesh::Init(Ptr<CMeshEditor> pEditor)
{
	PreInit();

	mpEditor = pEditor;
	mpMesh = NULL;
	muiStructureChanges = 0;
	muiShapeChanges = 0;
	muiModifierChanges = 0;
	mbUsed = false;
	mbDrawn = false;
	mpCooked = NULL;
	muiCookedStructure = 0;
	muiCookedShape = 0;
	muiCookedModifiers = 0;
	mapOwn.Init();
	mapLooks.Init();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRenderSceneMesh::Class(void)
{
	Transient();  //Made again from its editor's output: never saved.
	M_Pointer(mpEditor);
	M_Pointer(mpMesh);
	U_Size(muiStructureChanges);
	U_Size(muiShapeChanges);
	U_Size(muiModifierChanges);
	U_Bool(mbUsed);
	U_Bool(mbDrawn);
	M_Pointer(mpCooked);
	U_Size(muiCookedStructure);
	U_Size(muiCookedShape);
	U_Size(muiCookedModifiers);
	M_Embedded(mapOwn);
	M_Embedded(mapLooks);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRenderSceneMesh::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CRenderSceneMesh::IsOutOfDate(bool bEdges)
{
	return mpMesh.IsNull() || (bEdges && !mpMesh->HasEdges()) ||
		(muiStructureChanges != mpEditor->NumStructureChanges()) ||
		(muiShapeChanges != mpEditor->NumShapeChanges()) ||
		(muiModifierChanges != mpEditor->NumModifierChanges());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRenderSceneMesh::Made(Ptr<CRenderMesh> pMesh)
{
	mpMesh = pMesh;
	muiStructureChanges = mpEditor->NumStructureChanges();
	muiShapeChanges = mpEditor->NumShapeChanges();
	muiModifierChanges = mpEditor->NumModifierChanges();
}


//////////////////////////////////////////////////////////////////////////
//
// pCooked is the editor's output as the editor is now.
//
//////////////////////////////////////////////////////////////////////////
void CRenderSceneMesh::SetCooked(Ptr<CCookedMesh> pCooked)
{
	mpCooked = pCooked;
	muiCookedStructure = mpEditor->NumStructureChanges();
	muiCookedShape = mpEditor->NumShapeChanges();
	muiCookedModifiers = mpEditor->NumModifierChanges();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CCookedMesh> CRenderSceneMesh::GetCooked(void)
{
	if ((muiCookedStructure == mpEditor->NumStructureChanges()) && (muiCookedShape == mpEditor->NumShapeChanges()) && (muiCookedModifiers == mpEditor->NumModifierChanges()))
	{
		return mpCooked;
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The render mesh made with papOwn, an instance's materials, or NULL.
// Instances of one look each have a list of the same materials.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CRenderSceneMesh> CRenderSceneMesh::FindLook(CArrayMaterial* papOwn)
{
	CRenderSceneMesh*	pcLook;
	size				i;
	size				j;

	for (i = 0; i < mapLooks.NumElements(); i++)
	{
		pcLook = mapLooks.GetPlain(i);
		if (pcLook->mapOwn.NumElements() == papOwn->NumElements())
		{
			for (j = 0; (j < papOwn->NumElements()) && (pcLook->mapOwn.GetPlain(j) == papOwn->GetPlain(j)); j++)
			{
			}
			if (j == papOwn->NumElements())
			{
				return mapLooks.Get(i);
			}
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CRenderSceneMesh> CRenderSceneMesh::FindOrAddLook(CArrayMaterial* papOwn)
{
	Ptr<CRenderSceneMesh>	pLook;
	size					i;

	pLook = FindLook(papOwn);
	if (pLook.IsNull())
	{
		pLook = OTMalloc<CRenderSceneMesh>(mpEditor);
		for (i = 0; i < papOwn->NumElements(); i++)
		{
			pLook->mapOwn.Add(papOwn->Get(i));
		}
		mapLooks.Add(pLook);
	}
	return pLook;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRenderScene::Init(Ptr<CScene> pScene, CRenderFactory* pcFactory, Ptr<CRenderer> pRenderer)
{
	PreInit();

	mpScene = pScene;
	mpRenderer = pRenderer;
	mpcFactory = pcFactory;
	mapMeshes.Init();
	mcByEditor.Init();
	mbEdges = false;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRenderScene::Class(void)
{
	Transient();  //What a renderer has made for a scene, made again from it: never saved.
	M_Pointer(mpScene);
	M_Pointer(mpRenderer);
	U_Pointer(mpcFactory);
	M_Embedded(mapMeshes);
	U_Unknown(CHashMapRenderSceneMeshes, mcByEditor);
	U_Bool(mbEdges);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRenderScene::Free(void)
{
	mcByEditor.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRenderScene::Update(void)
{
	Ptr<CInstance>			pInstance;
	Ptr<CRenderSceneMesh>	pSceneMesh;
	size					i;
	size					j;

	for (i = 0; i < mapMeshes.NumElements(); i++)
	{
		pSceneMesh = mapMeshes.Get(i);
		pSceneMesh->mbUsed = false;
		pSceneMesh->mbDrawn = false;
		for (j = 0; j < pSceneMesh->mapLooks.NumElements(); j++)
		{
			pSceneMesh->mapLooks.Get(j)->mbUsed = false;
		}
	}

	for (i = 0; i < mpScene->mapInstances.NumElements(); i++)
	{
		pInstance = mpScene->mapInstances.Get(i);
		for (j = 0; j < pInstance->mapMeshes.NumElements(); j++)
		{
			Use(&pInstance->mapMeshes.Get(j));
		}
	}

	RemoveUnused();
	for (i = 0; i < mapMeshes.NumElements(); i++)
	{
		UpdateMesh(mapMeshes.Get(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an instance's mesh has a material that isn't its mesh's in the
// same slot.  A file writes an instance's whole list, so most have one
// that is their mesh's all through.
//
//////////////////////////////////////////////////////////////////////////
bool CRenderScene::HasOwnMaterials(CInstanceMesh* pcInstanceMesh)
{
	CArrayMaterial*	papMesh;
	CMaterial*		pcOwn;
	size			i;

	if (pcInstanceMesh->mapMaterials.NumElements() == 0)
	{
		return false;
	}
	if (pcInstanceMesh->mpEditor->mpMesh.IsNull())
	{
		return false;
	}
	papMesh = &pcInstanceMesh->mpEditor->mpMesh->mcMaterials.mapMaterials;
	for (i = 0; i < pcInstanceMesh->mapMaterials.NumElements(); i++)
	{
		pcOwn = pcInstanceMesh->mapMaterials.GetPlain(i);
		if ((pcOwn != NULL) && ((i >= papMesh->NumElements()) || (papMesh->GetPlain(i) != pcOwn)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The render mesh an instance's mesh is drawn with is one to keep, made
// after if there isn't one.
//
//////////////////////////////////////////////////////////////////////////
void CRenderScene::Use(CInstanceMesh* pcInstanceMesh)
{
	Ptr<CRenderSceneMesh>	pSceneMesh;

	if (pcInstanceMesh->mpEditor.IsNull())
	{
		return;
	}
	pSceneMesh = FindOrAddMesh(pcInstanceMesh->mpEditor);
	pSceneMesh->mbUsed = true;
	if (HasOwnMaterials(pcInstanceMesh))
	{
		pSceneMesh->FindOrAddLook(&pcInstanceMesh->mapMaterials)->mbUsed = true;
	}
	else
	{
		pSceneMesh->mbDrawn = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An editor in the scene's virtual texture: the texture keeps its output,
// and the cooked mesh's UVs (the layout's, as no image is given another
// layer) become UVs over the whole texture.  Its submeshes are white (their
// alpha kept), as the texture's texels are already tinted by them.
//
//////////////////////////////////////////////////////////////////////////
void CRenderScene::UseVirtualTexture(CMeshEditor* pcEditor, CMesh* pcOutput, CCookedMesh* pcCooked)
{
	Ptr<CVirtualTexture>	pVirtual;
	SCookedSubmesh*			psSubmesh;
	SFloat32Vec2*			psUV;
	int						iMesh;
	size					i;

	pVirtual = mpScene->mpVirtualTexture;
	if (pVirtual.IsNull() || !pcCooked->HasUVs())
	{
		return;
	}
	iMesh = pVirtual->Find(pcEditor);
	if ((iMesh < 0) || !pVirtual->SetMesh(iMesh, pcOutput))
	{
		return;
	}
	for (i = 0; i < pcCooked->masUVs.NumElements(); i++)
	{
		psUV = pcCooked->masUVs.Get(i);
		pVirtual->GetUV(iMesh, psUV, psUV);
	}
	for (i = 0; i < pcCooked->masSubmeshes.NumElements(); i++)
	{
		psSubmesh = pcCooked->masSubmeshes.Get(i);
		psSubmesh->uiColour = (psSubmesh->uiColour & 0xFF000000) | 0x00FFFFFF;
	}
	pcCooked->mbVirtual = true;
}


//////////////////////////////////////////////////////////////////////////
//
// The render meshes of one editor's output its instances are drawn with
// are made where they're out of date, and those they aren't drawn with
// let go.  The output, and what it was cooked to, are kept until the last
// is made, so an editor of many looks applies its modifiers once.
//
//////////////////////////////////////////////////////////////////////////
//noinspection FeatureEnvy: it makes the mesh's render meshes with the scene's factory and renderer (Make), which a CRenderSceneMesh hasn't.
void CRenderScene::UpdateMesh(Ptr<CRenderSceneMesh> pSceneMesh)
{
	Ptr<CRenderSceneMesh>	pLook;
	size					i;
	bool					bMade;

	bMade = false;
	if (!pSceneMesh->mbDrawn)
	{
		pSceneMesh->mpMesh = NULL;
	}
	else if (pSceneMesh->IsOutOfDate(mbEdges))
	{
		Make(pSceneMesh, pSceneMesh);
		bMade = true;
	}
	for (i = pSceneMesh->mapLooks.NumElements(); i > 0; i--)
	{
		pLook = pSceneMesh->mapLooks.Get(i - 1);
		if (!pLook->mbUsed)
		{
			pSceneMesh->mapLooks.RemoveAt(i - 1);
		}
		else if (pLook->IsOutOfDate(mbEdges))
		{
			Make(pSceneMesh, pLook);
			bMade = true;
		}
	}
	if (bMade)
	{
		pSceneMesh->mpEditor->ClearOutput();
		pSceneMesh->mpCooked = NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pLook, pSceneMesh itself or one of its looks, has a render mesh made:
// of the cooked mesh pSceneMesh was given, or made here for another look,
// dressed for it, or of the output cooked with its materials.
//
//////////////////////////////////////////////////////////////////////////
void CRenderScene::Make(Ptr<CRenderSceneMesh> pSceneMesh, Ptr<CRenderSceneMesh> pLook)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMesh>			pOutput;
	Ptr<CCookedMesh>	pCooked;

	pEditor = pSceneMesh->mpEditor;
	pCooked = pSceneMesh->GetCooked();
	if (pCooked.IsNull() || !pCooked->Dress(&pLook->mapOwn))
	{
		pOutput = pEditor->GetOutput();
		pCooked = OTMalloc<CCookedMesh>();
		if (pLook == pSceneMesh)
		{
			pCooked->Cook(&pOutput);
			UseVirtualTexture(&pEditor, &pOutput, &pCooked);
			pSceneMesh->SetCooked(pCooked);
		}
		else
		{
			pCooked->Cook(&pOutput, true, NULL, &pLook->mapOwn);
		}
	}
	if (mbEdges && !pCooked->HasEdges())
	{
		pCooked->FindEdges();
	}
	if (pSceneMesh->mapLooks.NumElements() == 0)
	{
		pOutput = NULL;  //Nothing else is made of it: it goes before the render mesh is made, which is its size again.
		pEditor->ClearOutput();
	}
	pLook->Made(mpcFactory->CreateMesh(mpRenderer, &pCooked));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRenderScene::WantEdges(void)
{
	mbEdges = true;
}


//////////////////////////////////////////////////////////////////////////
//
// pCooked is the editor's output as the editor is now, cooked elsewhere:
// the editor's next render mesh is made of it, if the editor hasn't
// changed again by then.
//
//////////////////////////////////////////////////////////////////////////
void CRenderScene::SetCooked(Ptr<CMeshEditor> pEditor, Ptr<CCookedMesh> pCooked)
{
	FindOrAddMesh(pEditor)->SetCooked(pCooked);
}


//////////////////////////////////////////////////////////////////////////
//
// pMesh is the render mesh of the editor's output as the editor is now,
// made elsewhere by this scene's factory for its renderer: it is the
// editor's until the editor changes.
//
//////////////////////////////////////////////////////////////////////////
void CRenderScene::SetMesh(Ptr<CMeshEditor> pEditor, Ptr<CRenderMesh> pMesh)
{
	Ptr<CRenderSceneMesh>	pSceneMesh;

	pSceneMesh = FindOrAddMesh(pEditor);
	pSceneMesh->Made(pMesh);
	pSceneMesh->mpCooked = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The editor's render mesh, and each look of it, stands for the editor as it is now
// until it changes again: whoever changed it gives its next mesh made
// elsewhere (SetCooked or SetMesh).  An editor that has no render mesh
// yet has one made at the next update, as it would.
//
//////////////////////////////////////////////////////////////////////////
void CRenderScene::KeepMesh(Ptr<CMeshEditor> pEditor)
{
	Ptr<CRenderSceneMesh>	pSceneMesh;
	Ptr<CRenderSceneMesh>	pLook;
	size					i;

	pSceneMesh = FindOrAddMesh(pEditor);
	pSceneMesh->mpCooked = NULL;
	if (pSceneMesh->mpMesh.IsNotNull())
	{
		pSceneMesh->Made(pSceneMesh->mpMesh);
	}
	for (i = 0; i < pSceneMesh->mapLooks.NumElements(); i++)
	{
		pLook = pSceneMesh->mapLooks.Get(i);
		if (pLook->mpMesh.IsNotNull())
		{
			pLook->Made(pLook->mpMesh);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CRenderSceneMesh> CRenderScene::FindOrAddMesh(Ptr<CMeshEditor> pEditor)
{
	Ptr<CRenderSceneMesh>	pSceneMesh;

	CRenderSceneMesh*		pcSceneMesh;

	pSceneMesh = FindMesh(pEditor);
	if (pSceneMesh.IsNull())
	{
		pSceneMesh = OTMalloc<CRenderSceneMesh>(pEditor);
		mapMeshes.Add(pSceneMesh);
		pcSceneMesh = &pSceneMesh;
		mcByEditor.Put(&pEditor, &pcSceneMesh);
	}
	return pSceneMesh;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CRenderSceneMesh> CRenderScene::FindMesh(Ptr<CMeshEditor> pEditor)
{
	CRenderSceneMesh**	ppcSceneMesh;

	ppcSceneMesh = mcByEditor.Get(&pEditor);
	if (ppcSceneMesh == NULL)
	{
		return NULL;
	}
	return Ptr<CRenderSceneMesh>(*ppcSceneMesh);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRenderScene::RemoveUnused(void)
{
	size	i;

	for (i = mapMeshes.NumElements(); i > 0; i--)
	{
		if (!mapMeshes.Get(i - 1)->mbUsed)
		{
			mcByEditor.Remove(&mapMeshes.Get(i - 1)->mpEditor);
			mapMeshes.RemoveAt(i - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CRenderMesh> CRenderScene::GetMesh(Ptr<CMeshEditor> pEditor)
{
	Ptr<CRenderSceneMesh>	pSceneMesh;

	pSceneMesh = FindMesh(pEditor);
	if (pSceneMesh.IsNull())
	{
		return NULL;
	}
	return pSceneMesh->mpMesh;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CRenderMesh> CRenderScene::GetInstanceMesh(CInstanceMesh* pcInstanceMesh)
{
	Ptr<CRenderSceneMesh>	pSceneMesh;

	pSceneMesh = FindMesh(pcInstanceMesh->mpEditor);
	if (pSceneMesh.IsNotNull() && HasOwnMaterials(pcInstanceMesh))
	{
		pSceneMesh = pSceneMesh->FindLook(&pcInstanceMesh->mapMaterials);
	}
	return pSceneMesh.IsNull() ? Ptr<CRenderMesh>() : pSceneMesh->mpMesh;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CRenderScene::NumMeshes(void)
{
	return mapMeshes.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CRenderScene::NumLooks(void)
{
	size	uiLooks;
	size	i;

	uiLooks = 0;
	for (i = 0; i < mapMeshes.NumElements(); i++)
	{
		uiLooks += mapMeshes.Get(i)->mapLooks.NumElements();
	}
	return uiLooks;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CScene> CRenderScene::GetScene(void) const
{
	return mpScene;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CRenderer> CRenderScene::GetRenderer(void) const
{
	return mpRenderer;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CRenderFactory* CRenderScene::GetFactory(void) const
{
	return mpcFactory;
}

