/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela MeshLib

Codaphela MeshLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela MeshLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela MeshLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/Logger.h"
#include "BaseLib/LogString.h"
#include "Instance.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInstanceMesh::Init(Ptr<CMeshEditor> pEditor)
{
	PreInit();

	mpEditor = pEditor;
	mapConnections.Init();
	mapMaterials.Init();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInstanceMesh::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInstanceMesh::Class(void)
{
	M_Pointer(mpEditor);
	M_Embedded(mapConnections);
	M_Embedded(mapMaterials);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether its matrices are its skin's bones.  A skin with no bones, as a
// mesh read from an OBJ has, is posed by connections given to it.
//
//////////////////////////////////////////////////////////////////////////
bool CInstanceMesh::IsSkinned(void)
{
	CMesh*	pcMesh;

	if (mpEditor.IsNull() || mpEditor->mpMesh.IsNull())
	{
		return false;
	}
	pcMesh = &mpEditor->mpMesh;
	return pcMesh->mcSkin.InUse() && (pcMesh->mcSkin.mapBones.NumElements() > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The instance's connections for its skin's bones, in the skin's order.  A
// bone the instance hasn't got is NULL, and as the mesh can't be posed then
// it isn't drawn.  That's logged here, once each time it's bound, as it's
// only found again by binding again.
//
//////////////////////////////////////////////////////////////////////////
void CInstanceMesh::BindBones(CInstance* pcInstance)
{
	CArray<CBone>*		papBones;
	Ptr<CConnection>	pConnection;
	Ptr<CBone>			pMissing;
	size				uiNumMissing;
	size				i;

	if (!IsSkinned())
	{
		return;
	}

	mapConnections.RemoveAll();
	papBones = &mpEditor->mpMesh->mcSkin.mapBones;
	uiNumMissing = 0;
	for (i = 0; i < papBones->NumElements(); i++)
	{
		pConnection = pcInstance->GetBoneConnection(papBones->Get(i));
		if (pConnection.IsNull())
		{
			if (uiNumMissing == 0)
			{
				pMissing = papBones->Get(i);
			}
			uiNumMissing++;
		}
		mapConnections.Add(pConnection);
	}
	if (uiNumMissing > 0)
	{
		gcLogger.Error2(__METHOD__, " Instance [", pcInstance->mszName.Text(), "] has no connection for bone [", pMissing->mszName.Text(), "] of mesh [", mpEditor->mszName.Text(), "], nor for ", SizeToString(uiNumMissing - 1), " others, so the mesh isn't drawn.", NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A skinned mesh's matrices: each where its connection puts the mesh from
// where it was bound, its inverse matrix times the connection's world
// matrix.  False if a connection is missing.
//
//////////////////////////////////////////////////////////////////////////
bool CInstanceMesh::GetPalette(CArrayFloat4x4* pasPalette)
{
	CMeshSkin*			pcSkin;
	Ptr<CConnection>	pConnection;
	SFloat4x4*			psMatrix;
	size				uiNumMatrices;
	size				i;

	pasPalette->ReInit();
	if (!IsSkinned())
	{
		return false;
	}
	pcSkin = &mpEditor->mpMesh->mcSkin;
	uiNumMatrices = pcSkin->mcInverseSkinMatricies.NumElements();
	if (mapConnections.NumElements() < uiNumMatrices)
	{
		return false;
	}
	for (i = 0; i < uiNumMatrices; i++)
	{
		pConnection = mapConnections.Get(i);
		psMatrix = pasPalette->Add();
		if (pConnection.IsNull() || (psMatrix == NULL))
		{
			return false;
		}
		Float4x4Multiply(psMatrix, pcSkin->mcInverseSkinMatricies.Get(i), &pConnection->msWorldMatrix);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A renderer found the palette's uiMatrix mirrors the mesh.
//
//////////////////////////////////////////////////////////////////////////
void CInstanceMesh::LogMirrored(CInstance* pcInstance, size uiMatrix)
{
	gcLogger.Error2(__METHOD__, " Instance [", pcInstance->mszName.Text(), "] has mesh [", mpEditor->mszName.Text(), "] posed by [", mapConnections.Get(uiMatrix)->mszName.Text(), "], which mirrors it, so it isn't drawn.", NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Where each of the mesh's positions is in the world, in floats, for what
// needs it in memory rather than drawn: physics, say.  The mesh is what
// its editor's modifiers leave of it, as it's drawn.  A rigid mesh is
// placed by its first connection.  A skinned one is posed by its palette,
// each position moved by each of its weights' matrices by the weight, the
// weights taken as adding up to one.  A position with no weights stays
// where it was bound, as the renderers have it.  False, with no positions,
// if a connection is missing.
//
//////////////////////////////////////////////////////////////////////////
bool CInstanceMesh::Pose(CArrayFloat32Vec3* pasPositions)
{
	CArrayFloat4x4		asPalette;
	Ptr<CMesh>			pMesh;
	CMesh*				pcMesh;
	CMeshSkinVert*		pcVert;
	SSkinWeight*		psWeight;
	SFloat32Vec3*		psBound;
	SFloat32Vec3*		psPosed;
	SFloat32Vec3		sMoved;
	float32				fTotal;
	size				uiNumPositions;
	size				i;
	size				j;
	bool				bPosed;

	pasPositions->ReInit();
	if (mpEditor.IsNull() || mpEditor->mpMesh.IsNull() || (mapConnections.NumElements() == 0))
	{
		return false;
	}
	pMesh = mpEditor->GetOutput();
	pcMesh = &pMesh;
	uiNumPositions = (size)pcMesh->NumCorners();

	asPalette.Init();
	if (IsSkinned())
	{
		bPosed = GetPalette(&asPalette) && (pcMesh->mcSkin.mcSkinVerts.NumElements() >= uiNumPositions);
	}
	else
	{
		bPosed = !mapConnections.Get(0).IsNull();
		if (bPosed)
		{
			asPalette.Add(&mapConnections.Get(0)->msWorldMatrix);
		}
	}

	for (i = 0; bPosed && (i < uiNumPositions); i++)
	{
		psBound = pcMesh->GetPosition((int)i);
		psPosed = pasPositions->Add();
		if (psPosed == NULL)
		{
			bPosed = false;
		}
		else if (!IsSkinned())
		{
			Float32Vec3TransformCoord(psPosed, psBound, asPalette.Get(0));
		}
		else
		{
			pcVert = pcMesh->mcSkin.mcSkinVerts.Get(i);
			psPosed->Init(0.0f, 0.0f, 0.0f);
			fTotal = 0.0f;
			for (j = 0; j < pcVert->mcWeights.NumElements(); j++)
			{
				psWeight = pcVert->mcWeights.Get(j);
				if ((psWeight->iMatrix >= 0) && ((size)psWeight->iMatrix < asPalette.NumElements()))
				{
					Float32Vec3TransformCoord(&sMoved, psBound, asPalette.Get(psWeight->iMatrix));
					psPosed->x += sMoved.x * psWeight->fWeight;
					psPosed->y += sMoved.y * psWeight->fWeight;
					psPosed->z += sMoved.z * psWeight->fWeight;
					fTotal += psWeight->fWeight;
				}
			}
			if (fTotal > 0.0f)
			{
				psPosed->Init(psPosed->x / fTotal, psPosed->y / fTotal, psPosed->z / fTotal);
			}
			else
			{
				*psPosed = *psBound;
			}
		}
	}
	asPalette.Kill();

	if (!bPosed)
	{
		pasPositions->ReInit();
	}
	return bPosed;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInstance::Init(void)
{
	PreInit();

	mszName.Init();
	mpSkeleton = NULL;
	mapConnections.Init();
	mapMeshes.Init();
	mbShown = true;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInstance::Free(void)
{
	mszName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInstance::Class(void)
{
	U_String(mszName);
	M_Pointer(mpSkeleton);
	M_Embedded(mapConnections);
	M_Embedded(mapMeshes);
	U_Bool(mbShown);
}


//////////////////////////////////////////////////////////////////////////
//
// The bones' connections go after those it has.  As a skeleton's parents
// come first, each bone's parent's connection is made before it.
//
//////////////////////////////////////////////////////////////////////////
void CInstance::MakeBones(Ptr<CSkeleton> pSkeleton, Ptr<CConnection> pParent)
{
	Ptr<CConnection>	pConnection;
	Ptr<CBone>			pBone;
	size				uiFirst;
	size				i;

	mpSkeleton = pSkeleton;
	uiFirst = mapConnections.NumElements();
	for (i = 0; i < pSkeleton->NumBones(); i++)
	{
		pBone = pSkeleton->GetBone(i);
		pConnection = OLMalloc<CConnection>(Lifetime());
		pConnection->mszName.Append(pBone->mszName.Text());
		pConnection->mpBone = pBone;
		pConnection->msLocalMatrix = pBone->msLocalMatrix;
		pConnection->mpParent = pBone->mpParent.IsNull() ? pParent : mapConnections.Get(uiFirst + pBone->mpParent->muiIndex);
		mapConnections.Add(pConnection);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if none of its connections plays pBone.  It's only looked for when
// something is bound, so looking through them is fine.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CConnection> CInstance::GetBoneConnection(Ptr<CBone> pBone)
{
	CBone*	pcBone;
	size	i;

	//Plain pointers, and a Ptr made only of the one found: a Ptr made and freed for each connection looked at was most
	//of binding a scene's bones on the W65C816 (HCP65's DRGViewPlan G6 (c)).
	pcBone = &pBone;
	if (pcBone == NULL)
	{
		return NULL;
	}
	for (i = 0; i < mapConnections.NumElements(); i++)
	{
		if (&mapConnections.GetPlain(i)->mpBone == pcBone)
		{
			return mapConnections.Get(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A skinned mesh is bound to the instance's bones.  A rigid one is given its
// connection by the caller.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CInstanceMesh> CInstance::AddMesh(Ptr<CMeshEditor> pEditor)
{
	Ptr<CInstanceMesh>	pInstanceMesh;

	pInstanceMesh = OLMalloc<CInstanceMesh>(Lifetime(), pEditor);
	pInstanceMesh->BindBones(this);
	mapMeshes.Add(pInstanceMesh);
	return pInstanceMesh;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInstance::Show(void) { mbShown = true; }
void CInstance::Hide(void) { mbShown = false; }
bool CInstance::IsShown(void) const { return mbShown; }

