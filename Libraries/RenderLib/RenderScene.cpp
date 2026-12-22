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
	mpCooked = NULL;
	muiCookedStructure = 0;
	muiCookedShape = 0;
	muiCookedModifiers = 0;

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
	M_Pointer(mpCooked);
	U_Size(muiCookedStructure);
	U_Size(muiCookedShape);
	U_Size(muiCookedModifiers);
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
bool CRenderSceneMesh::IsOutOfDate(void)
{
	return mpMesh.IsNull() ||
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
	mpCooked = NULL;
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
Ptr<CCookedMesh> CRenderSceneMesh::TakeCooked(void)
{
	Ptr<CCookedMesh>	pCooked;

	if ((muiCookedStructure == mpEditor->NumStructureChanges()) && (muiCookedShape == mpEditor->NumShapeChanges()) && (muiCookedModifiers == mpEditor->NumModifierChanges()))
	{
		pCooked = mpCooked;
	}
	mpCooked = NULL;
	return pCooked;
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
	Ptr<CInstance>	pInstance;
	size			i;
	size			j;

	for (i = 0; i < mapMeshes.NumElements(); i++)
	{
		mapMeshes.Get(i)->mbUsed = false;
	}

	for (i = 0; i < mpScene->mapInstances.NumElements(); i++)
	{
		pInstance = mpScene->mapInstances.Get(i);
		for (j = 0; j < pInstance->mapMeshes.NumElements(); j++)
		{
			UpdateEditor(pInstance->mapMeshes.Get(j)->mpEditor);
		}
	}

	RemoveUnused();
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
//
//////////////////////////////////////////////////////////////////////////
void CRenderScene::UpdateEditor(Ptr<CMeshEditor> pEditor)
{
	Ptr<CRenderSceneMesh>	pSceneMesh;
	Ptr<CMesh>				pOutput;
	Ptr<CCookedMesh>		pCooked;

	if (pEditor.IsNull())
	{
		return;
	}

	pSceneMesh = FindOrAddMesh(pEditor);
	if (pSceneMesh->mbUsed)
	{
		return;
	}

	pSceneMesh->mbUsed = true;
	if (pSceneMesh->IsOutOfDate())
	{
		pCooked = pSceneMesh->TakeCooked();
		if (pCooked.IsNull())
		{
			pOutput = pEditor->GetOutput();
			pCooked = OTMalloc<CCookedMesh>();
			pCooked->Cook(&pOutput);
			UseVirtualTexture(&pEditor, &pOutput, &pCooked);
			pOutput = NULL;
		}
		pEditor->ClearOutput();
		pSceneMesh->Made(mpcFactory->CreateMesh(mpRenderer, &pCooked));
	}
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
	FindOrAddMesh(pEditor)->Made(pMesh);
}


//////////////////////////////////////////////////////////////////////////
//
// The editor's render mesh, as it is, stands for the editor as it is now
// until it changes again: whoever changed it gives its next mesh made
// elsewhere (SetCooked or SetMesh).  An editor that has no render mesh
// yet has one made at the next update, as it would.
//
//////////////////////////////////////////////////////////////////////////
void CRenderScene::KeepMesh(Ptr<CMeshEditor> pEditor)
{
	Ptr<CRenderSceneMesh>	pSceneMesh;

	pSceneMesh = FindOrAddMesh(pEditor);
	if (pSceneMesh->mpMesh.IsNotNull())
	{
		pSceneMesh->Made(pSceneMesh->mpMesh);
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
size CRenderScene::NumMeshes(void)
{
	return mapMeshes.NumElements();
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

