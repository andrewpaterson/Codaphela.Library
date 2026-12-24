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
#include "BaseLib/Float4x4.h"
#include "ScenePick.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CScenePickMesh::Init(Ptr<CInstanceMesh> pInstanceMesh)
{
	PreInit();

	mpInstanceMesh = pInstanceMesh;
	mcTree.Init();
	masBoneBounds.Init();
	msUnweighted.Init();
	masPosed.Init();
	masPalette.Init();
	muiStructureChanges = 0;
	muiShapeChanges = 0;
	muiModifierChanges = 0;
	mbBuilt = false;
	mbUsed = false;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CScenePickMesh::Class(void)
{
	Transient();  //Made again from its editor's output when it is next asked: never saved.
	M_Pointer(mpInstanceMesh);
	U_Unknown(CMeshFaceTree, mcTree);
	U_Unknown(CArrayScenePickBounds, masBoneBounds);
	U_Data(SFloat32Bounds, msUnweighted);
	U_Unknown(CArrayFloat32Vec3, masPosed);
	U_Unknown(CArrayFloat4x4, masPalette);
	U_Size(muiStructureChanges);
	U_Size(muiShapeChanges);
	U_Size(muiModifierChanges);
	U_Bool(mbBuilt);
	U_Bool(mbUsed);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CScenePickMesh::Free(void)
{
	masPalette.Kill();
	masPosed.Kill();
	masBoneBounds.Kill();
	mcTree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The boxes of the corners each of the skin's matrices moves, in the
// mesh's space.  A corner with no weight on any of them stays where it
// was bound, as CInstanceMesh::Pose leaves it.  Weights are taken as 0 or
// more, as a skin's are.
//
//////////////////////////////////////////////////////////////////////////
void CScenePickMesh::MakeBoneBounds(CMesh* pcOutput)
{
	CMeshSkinVert*	pcVert;
	SSkinWeight*	psWeight;
	SFloat32Vec3*	psPosition;
	size			uiNumMatrices;
	size			uiNumVerts;
	size			i;
	size			j;
	bool			bWeighted;

	uiNumMatrices = mpInstanceMesh->mpEditor->mpMesh->mcSkin.mcInverseSkinMatricies.NumElements();
	masBoneBounds.ReInit();
	masBoneBounds.Resize(uiNumMatrices);
	for (i = 0; i < uiNumMatrices; i++)
	{
		masBoneBounds.Get(i)->Init();
	}
	msUnweighted.Init();

	uiNumVerts = pcOutput->mcSkin.mcSkinVerts.NumElements();
	for (i = 0; i < (size)pcOutput->NumCorners(); i++)
	{
		psPosition = pcOutput->GetPosition((int)i);
		bWeighted = false;
		if (i < uiNumVerts)
		{
			pcVert = pcOutput->mcSkin.mcSkinVerts.Get(i);
			for (j = 0; j < pcVert->mcWeights.NumElements(); j++)
			{
				psWeight = pcVert->mcWeights.Get(j);
				if ((psWeight->iMatrix >= 0) && ((size)psWeight->iMatrix < uiNumMatrices) && (psWeight->fWeight > 0.0f))
				{
					masBoneBounds.Get(psWeight->iMatrix)->Add(psPosition);
					bWeighted = true;
				}
			}
		}
		if (!bWeighted)
		{
			msUnweighted.Add(psPosition);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Built when there's no tree or the output's faces may have changed;
// refitted when only its positions have.  A skinned mesh's boxes are made
// again whenever its positions may have moved: its tree is refitted to its
// pose at each pick anyway.
//
//////////////////////////////////////////////////////////////////////////
void CScenePickMesh::Update(CMesh* pcOutput, bool bSkinned)
{
	CMeshEditor*	pcEditor;

	pcEditor = &mpInstanceMesh->mpEditor;
	if (!mbBuilt || (muiStructureChanges != pcEditor->NumStructureChanges()) || (muiModifierChanges != pcEditor->NumModifierChanges()))
	{
		mcTree.Build(pcOutput, NULL);
		if (bSkinned)
		{
			MakeBoneBounds(pcOutput);
		}
	}
	else if (muiShapeChanges != pcEditor->NumShapeChanges())
	{
		if (bSkinned)
		{
			MakeBoneBounds(pcOutput);
		}
		else
		{
			mcTree.RefitOrRebuild(pcOutput, NULL);
		}
	}
	muiStructureChanges = pcEditor->NumStructureChanges();
	muiShapeChanges = pcEditor->NumShapeChanges();
	muiModifierChanges = pcEditor->NumModifierChanges();
	mbBuilt = true;
}


//////////////////////////////////////////////////////////////////////////
//
// The ray in a rigid mesh's space, its direction moved as its origin is,
// so the distance along it is the same.  Its faces are tested there, with
// the winding they were made with: a mirroring world matrix turns their
// winding round in the world, and the renderers turn it back.  The world matrix is scaled to
// about one before it's inverted (SFloat4x4::Inverse refuses a
// determinant under SMALL_NUMBER, as a mesh scaled to a fiftieth has),
// and the ray with it.  False for a matrix that flattens the mesh.
//
//////////////////////////////////////////////////////////////////////////
static bool ScenePickToMesh(SFloat32Ray* psDest, SFloat32Ray* psRay, SFloat4x4* psWorld)
{
	SFloat4x4		sScaled;
	SFloat4x4		sInverse;
	SFloat32Vec3	sOrigin;
	SFloat32Vec3	sDirection;
	float32			fLargest;
	float32			fScale;
	float32*		pfRow;
	int				i;
	int				j;

	fLargest = 0.0f;
	for (i = 0; i < 3; i++)
	{
		pfRow = (float32*)(&psWorld->x + i);
		for (j = 0; j < 3; j++)
		{
			fLargest = (fabsf(pfRow[j]) > fLargest) ? fabsf(pfRow[j]) : fLargest;
		}
	}
	if (fLargest == 0.0f)
	{
		return false;
	}

	fScale = 1.0f / fLargest;
	sScaled = *psWorld;
	sScaled.x *= fScale;
	sScaled.y *= fScale;
	sScaled.z *= fScale;
	sScaled.pos *= fScale;
	sScaled.pos.w = 1.0f;
	if (!sScaled.Inverse(&sInverse, NULL))
	{
		return false;
	}

	sOrigin = psRay->sOrigin * fScale;
	sDirection = psRay->sDirection * fScale;
	Float32Vec3TransformCoord(&sOrigin, &sOrigin, &sInverse);
	Float32Vec3TransformNormal(&sDirection, &sDirection, &sInverse);
	return psDest->Init(&sOrigin, &sDirection);
}


//////////////////////////////////////////////////////////////////////////
//
// Which of pcMesh's materials are two sided, those pcInstanceMesh has of its
// own in their places.  NULL, and paiTwoSided left empty, if none are.
//
//////////////////////////////////////////////////////////////////////////
static CArrayInt* ScenePickTwoSided(CInstanceMesh* pcInstanceMesh, CMesh* pcMesh, CArrayInt* paiTwoSided)
{
	Ptr<CMaterial>	pMaterial;
	size			i;

	for (i = 0; pcMesh->mcMaterials.InUse() && (i < pcMesh->mcMaterials.mapMaterials.NumElements()); i++)
	{
		pMaterial = (i < pcInstanceMesh->mapMaterials.NumElements()) ? pcInstanceMesh->mapMaterials.Get(i) : Ptr<CMaterial>();
		if (pMaterial.IsNull())
		{
			pMaterial = pcMesh->mcMaterials.mapMaterials.Get(i);
		}
		if (pMaterial.IsNotNull() && pMaterial->msProperties.mbTwoSided)
		{
			while (paiTwoSided->NumElements() < i)
			{
				paiTwoSided->Add(0);
			}
			paiTwoSided->Add(1);
		}
	}
	return (paiTwoSided->NumElements() > 0) ? paiTwoSided : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// pcMesh, whose tree is pcTree, where pcInstanceMesh places it.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DataClump: a ray, how far along it to look and where the hit goes are what every pick is given; a struct would be made only to be taken apart.
static bool ScenePickRigid(CInstanceMesh* pcInstanceMesh, CMeshFaceTree* pcTree, CMesh* pcMesh, SFloat32Ray* psRay, float32 fFar, SMeshFaceTreeHit* psHit)
{
	Ptr<CConnection>	pConnection;
	SFloat32Ray			sMeshRay;
	SMeshFaceTreeQuery	sQuery;
	CArrayInt			aiTwoSided;
	bool				bHit;

	pConnection = pcInstanceMesh->mapConnections.Get(0);
	if (pConnection.IsNull() || !ScenePickToMesh(&sMeshRay, psRay, &pConnection->msWorldMatrix))
	{
		return false;
	}
	sQuery.psRay = &sMeshRay;
	sQuery.fFar = fFar;
	sQuery.bBackFaces = false;
	aiTwoSided.Init();
	sQuery.paiTwoSided = ScenePickTwoSided(pcInstanceMesh, pcMesh, &aiTwoSided);
	bHit = pcTree->Pick(&sQuery, pcMesh, NULL, psHit, NULL);
	aiTwoSided.Kill();
	return bHit;
}


//////////////////////////////////////////////////////////////////////////
//
// Not posed unless the ray meets its box in the world.
//
//////////////////////////////////////////////////////////////////////////
bool CScenePickMesh::PickSkinned(CMesh* pcOutput, SFloat32Ray* psRay, float32 fFar, SMeshFaceTreeHit* psHit)
{
	SFloat32Bounds		sWorld;
	SMeshFaceTreeQuery	sQuery;
	CArrayInt			aiTwoSided;
	float32				fNear;
	size				i;
	bool				bHit;

	if (!mpInstanceMesh->GetPalette(&masPalette) || (masPalette.NumElements() < masBoneBounds.NumElements()))
	{
		return false;
	}
	sWorld = msUnweighted;
	for (i = 0; i < masBoneBounds.NumElements(); i++)
	{
		if (masPalette.Get(i)->Determinant() < 0.0f)
		{
			return false;
		}
		sWorld.AddTransformed(masBoneBounds.Get(i), masPalette.Get(i));
	}
	if (!psRay->MeetBounds(&sWorld, fFar, &fNear) || !mpInstanceMesh->Pose(&masPosed) || (masPosed.NumElements() != (size)pcOutput->NumCorners()))
	{
		return false;
	}

	mcTree.RefitOrRebuild(pcOutput, masPosed.GetData());
	sQuery.psRay = psRay;
	sQuery.fFar = fFar;
	sQuery.bBackFaces = false;
	aiTwoSided.Init();
	sQuery.paiTwoSided = ScenePickTwoSided(&mpInstanceMesh, pcOutput, &aiTwoSided);
	bHit = mcTree.Pick(&sQuery, pcOutput, masPosed.GetData(), psHit, NULL);
	aiTwoSided.Kill();
	return bHit;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CScenePickMesh::Pick(CMesh* pcOutput, bool bSkinned, SFloat32Ray* psRay, float32 fFar, SMeshFaceTreeHit* psHit)
{
	Update(pcOutput, bSkinned);
	if (bSkinned)
	{
		return PickSkinned(pcOutput, psRay, fFar, psHit);
	}
	return ScenePickRigid(&mpInstanceMesh, &mcTree, pcOutput, psRay, fFar, psHit);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CScenePickMade::Init(Ptr<CMesh> pMesh)
{
	PreInit();

	mpMesh = pMesh;
	mcTree.Init();
	msBounds.Init();
	if (mpMesh.IsNotNull() && (mpMesh->NumFaces() > 0))
	{
		mcTree.Build(&mpMesh, NULL);
		mcTree.GetBounds(&msBounds);
	}

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CScenePickMade::Class(void)
{
	Transient();  //Made with its mesh, each run: never saved.
	M_Pointer(mpMesh);
	U_Unknown(CMeshFaceTree, mcTree);
	U_Data(SFloat32Bounds, msBounds);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CScenePickMade::Free(void)
{
	mcTree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CScenePick::Init(Ptr<CScene> pScene)
{
	PreInit();

	mpScene = pScene;
	mapMeshes.Init();
	mapEditors.Init();
	mapMade.Init();
	mcByEditor.Init();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CScenePick::Class(void)
{
	Transient();  //Made again from the scene when it is next asked: never saved.
	M_Pointer(mpScene);
	M_Embedded(mapMeshes);
	M_Embedded(mapEditors);
	M_Embedded(mapMade);
	U_Unknown(CHashMapScenePickMades, mcByEditor);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CScenePick::Free(void)
{
	mcByEditor.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// pEditor's instances are picked by pMade, and it isn't asked for its
// output, until this is called again: NULL for it to be asked.
//
//////////////////////////////////////////////////////////////////////////
void CScenePick::SetMade(Ptr<CMeshEditor> pEditor, Ptr<CScenePickMade> pMade)
{
	CScenePickMade*		pcMade;
	size				i;

	if (mcByEditor.Get(&pEditor) != NULL)
	{
		mcByEditor.Remove(&pEditor);
		for (i = 0; i < mapEditors.NumElements(); i++)
		{
			if (mapEditors.Get(i) == pEditor)
			{
				mapEditors.RemoveAt(i);
				mapMade.RemoveAt(i);
				break;
			}
		}
	}
	if (pMade.IsNotNull())
	{
		mapEditors.Add(pEditor);
		mapMade.Add(pMade);
		pcMade = &pMade;
		mcByEditor.Put(&pEditor, &pcMade);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What pcInstanceMesh's editor was given (SetMade), NULL for nothing or if
// it is skinned.
//
//////////////////////////////////////////////////////////////////////////
CScenePickMade* CScenePick::FindMade(CInstanceMesh* pcInstanceMesh)
{
	CScenePickMade**	ppcMade;

	ppcMade = mcByEditor.Get(&pcInstanceMesh->mpEditor);
	if ((ppcMade == NULL) || pcInstanceMesh->IsSkinned())
	{
		return NULL;
	}
	return *ppcMade;
}


//////////////////////////////////////////////////////////////////////////
//
// Where pcInstanceMesh is in the world is added to psWorld.  False, with
// nothing added, if it has no mesh or isn't placed.
//
//////////////////////////////////////////////////////////////////////////
bool CScenePick::AddBounds(CInstanceMesh* pcInstanceMesh, SFloat32Bounds* psWorld)
{
	CScenePickMade*		pcMade;
	CArrayFloat32Vec3	asPositions;
	size				i;
	bool				bPosed;

	pcMade = FindMade(pcInstanceMesh);
	if (pcMade != NULL)
	{
		if (pcMade->msBounds.IsEmpty() || (pcInstanceMesh->mapConnections.NumElements() == 0) || pcInstanceMesh->mapConnections.Get(0).IsNull())
		{
			return false;
		}
		psWorld->AddTransformed(&pcMade->msBounds, &pcInstanceMesh->mapConnections.Get(0)->msWorldMatrix);
		return true;
	}

	asPositions.Init();
	bPosed = pcInstanceMesh->Pose(&asPositions) && (asPositions.NumElements() > 0);
	for (i = 0; bPosed && (i < asPositions.NumElements()); i++)
	{
		psWorld->Add(asPositions.Get(i));
	}
	asPositions.Kill();
	return bPosed;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CScenePickMesh> CScenePick::FindOrAddMesh(Ptr<CInstanceMesh> pInstanceMesh)
{
	Ptr<CScenePickMesh>	pPickMesh;
	size				i;

	for (i = 0; i < mapMeshes.NumElements(); i++)
	{
		pPickMesh = mapMeshes.Get(i);
		if (pPickMesh.IsNotNull() && (pPickMesh->mpInstanceMesh == pInstanceMesh))
		{
			return pPickMesh;
		}
	}
	pPickMesh = OTMalloc<CScenePickMesh>(pInstanceMesh);
	mapMeshes.Add(pPickMesh);
	return pPickMesh;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CScenePick::RemoveUnused(void)
{
	size	i;

	for (i = mapMeshes.NumElements(); i > 0; i--)
	{
		if (!mapMeshes.Get(i - 1)->mbUsed)
		{
			mapMeshes.RemoveAt(i - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The face of an instance's mesh the ray meets first, if it's drawn: a
// skinned one posed by its connections, a rigid one placed by its first,
// and not one with a skin but no bones.
//
//////////////////////////////////////////////////////////////////////////
bool CScenePick::PickMesh(Ptr<CInstanceMesh> pInstanceMesh, SFloat32Ray* psRay, float32 fFar, SMeshFaceTreeHit* psHit)
{
	Ptr<CScenePickMesh>	pPickMesh;
	Ptr<CMesh>			pOutput;
	CScenePickMade*		pcMade;
	bool				bSkinned;

	if (pInstanceMesh->mpEditor.IsNull() || pInstanceMesh->mpEditor->mpMesh.IsNull() || (pInstanceMesh->mapConnections.NumElements() == 0))
	{
		return false;
	}
	pcMade = FindMade(&pInstanceMesh);
	if (pcMade != NULL)
	{
		return !pcMade->mcTree.IsEmpty() && ScenePickRigid(&pInstanceMesh, &pcMade->mcTree, &pcMade->mpMesh, psRay, fFar, psHit);
	}
	bSkinned = pInstanceMesh->IsSkinned();
	if (!bSkinned && pInstanceMesh->mpEditor->mpMesh->mcSkin.InUse())
	{
		return false;
	}
	pOutput = pInstanceMesh->mpEditor->GetOutput();
	if (pOutput.IsNull() || (pOutput->NumFaces() == 0))
	{
		return false;
	}

	pPickMesh = FindOrAddMesh(pInstanceMesh);
	pPickMesh->mbUsed = true;
	return pPickMesh->Pick(&pOutput, bSkinned, psRay, fFar, psHit);
}


//////////////////////////////////////////////////////////////////////////
//
// Each shown instance's meshes that are drawn (PickMesh), but for those
// fPass passes over, NULL for none.
//
//////////////////////////////////////////////////////////////////////////
bool CScenePick::Pick(SFloat32Ray* psRay, float32 fFar, SScenePickHit* psHit, ScenePickPassFunc fPass, void* pvPass)
{
	Ptr<CInstance>		pInstance;
	Ptr<CInstanceMesh>	pInstanceMesh;
	SMeshFaceTreeHit	sHit;
	float32				fBest;
	size				i;
	size				j;
	bool				bFound;

	for (i = 0; i < mapMeshes.NumElements(); i++)
	{
		mapMeshes.Get(i)->mbUsed = false;
	}

	fBest = fFar;
	bFound = false;
	for (i = 0; i < mpScene->mapInstances.NumElements(); i++)
	{
		pInstance = mpScene->mapInstances.Get(i);
		if (!pInstance->IsShown())
		{
			continue;
		}
		for (j = 0; j < pInstance->mapMeshes.NumElements(); j++)
		{
			pInstanceMesh = pInstance->mapMeshes.Get(j);
			if (PickMesh(pInstanceMesh, psRay, fBest, &sHit) && ((fPass == NULL) || !fPass(&pInstanceMesh, pvPass)))
			{
				fBest = sHit.sHit.fDistance;
				psHit->pcInstance = &pInstance;
				psHit->pcInstanceMesh = &pInstanceMesh;
				psHit->iFace = sHit.iFace;
				psHit->sHit = sHit.sHit;
				bFound = true;
			}
		}
	}
	RemoveUnused();

	if (bFound)
	{
		psRay->GetPoint(&psHit->sPoint, fBest);
	}
	return bFound;
}
