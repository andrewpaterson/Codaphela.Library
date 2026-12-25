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
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/ErrorTypes.h"
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"
#include "MeshConnectivity.h"
#include "MeshEdgeVisibility.h"
#include "MeshNormals.h"
#include "MeshPolygons.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CMeshPolygon::Init(int iName)
{
	maiFaces.Init();
	miName = iName;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CMeshPolygon::Kill(void)
{
	miName = -1;
	maiFaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CMeshPolygon::Save(CFileWriter* pcFile)
{
	size	i;
	size	uiNumFaces;

	uiNumFaces = maiFaces.NumElements();
	ReturnOnFalse(pcFile->WriteInt32(miName));
	ReturnOnFalse(pcFile->WriteSize(uiNumFaces));
	for (i = 0; i < uiNumFaces; i++)
	{
		//Not maiFaces.Write: an int is 4 bytes in a file on every build.
		ReturnOnFalse(pcFile->WriteSInt(maiFaces.GetValue(i)));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CMeshPolygon::Load(CFileReader* pcFile)
{
	size	i;
	size	uiNumFaces;
	int		iFace;

	//First, so that a polygon whose load fails can be killed.
	Init(-1);
	ReturnOnFalse(pcFile->ReadInt32(&miName));
	ReturnOnFalse(pcFile->ReadSize(&uiNumFaces));
	for (i = 0; i < uiNumFaces; i++)
	{
		ReturnOnFalse(pcFile->ReadSInt(&iFace));
		maiFaces.Add(iFace);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CMeshPolygons::Init(void)
{
	PreInit();

	CMeshDetail::Init();
	mcPolygons.Init();
	maiFacesToPolygons.Init();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CMeshPolygons::KillPolygons(void)
{
	lsize			i;
	CMeshPolygon*	pcPolygon;
	lsize			uiNumElements;

	uiNumElements = mcPolygons.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcPolygon = mcPolygons.Get(i);
		pcPolygon->Kill();
	}

	mcPolygons.Kill();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CMeshPolygons::Free(void)
{
	maiFacesToPolygons.Kill();
	KillPolygons();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CMeshPolygons::Class(void)
{
	CMeshDetail::Class();
	U_Unknown(CArrayMeshPolygon, mcPolygons);
	U_Unknown(CArrayInt, maiFacesToPolygons);
}

//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CMeshPolygons::Clear(void)
{
	KillPolygons();
	mcPolygons.Init();

	maiFacesToPolygons.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshPolygons::Copy(CMeshPolygons* pcSource)
{
	CMeshPolygon*	pcFrom;
	CMeshPolygon*	pcTo;
	size			i;
	size			j;

	Clear();
	mbInUse = pcSource->mbInUse;
	for (i = 0; i < pcSource->mcPolygons.NumElements(); i++)
	{
		pcFrom = pcSource->mcPolygons.Get(i);
		pcTo = Add(pcFrom->miName);
		for (j = 0; j < pcFrom->maiFaces.NumElements(); j++)
		{
			pcTo->maiFaces.Add(pcFrom->maiFaces.GetValue(j));
		}
	}
	for (i = 0; i < pcSource->maiFacesToPolygons.NumElements(); i++)
	{
		maiFacesToPolygons.Add(pcSource->maiFacesToPolygons.GetValue(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether each of a face's three edges is on the outside of its polygon,
// which is how CMeshEditor::AddFace is told to make the same polygons
// again.  An edge is hidden when the face on its other side is in the same
// polygon.
//
//////////////////////////////////////////////////////////////////////////
void CMeshPolygons::GetFaceEdges(CMeshConnectivity* pcConn, int iFace, bool* pabVisible)
{
	SAdjFaces	sAdjFaces;
	int			iPolygon;
	int			i;

	for (i = 0; i < NUM_FACE_EDGES; i++)
	{
		pabVisible[i] = true;
	}
	if (!mbInUse || (iFace >= (int)maiFacesToPolygons.NumElements()))
	{
		return;
	}
	iPolygon = maiFacesToPolygons.GetValue(iFace);
	if (iPolygon == -1)
	{
		return;
	}

	pcConn->GenerateConnectivity();
	sAdjFaces = pcConn->GetAdjacentFaces(iFace);
	for (i = 0; i < NUM_FACE_EDGES; i++)
	{
		if ((sAdjFaces.aiFace[i] != -1) && (sAdjFaces.aiFace[i] < (int)maiFacesToPolygons.NumElements()) && (maiFacesToPolygons.GetValue(sAdjFaces.aiFace[i]) == iPolygon))
		{
			pabVisible[i] = false;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CMeshPolygons::Save(CObjectWriter* pcFile)
{
	lsize			i;
	CMeshPolygon*	psPolygon;
	lsize			uiNumElements;

	ReturnOnFalse(mcPolygons.WriteAllocatorAndHeader(pcFile, MESH_POLYGON_FILE_SIZE));

	uiNumElements = mcPolygons.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		psPolygon = mcPolygons.Get(i);
		ReturnOnFalse(psPolygon->Save(pcFile));
	}

	ReturnOnFalse(maiFacesToPolygons.WriteInts(pcFile));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CMeshPolygons::Load(CObjectReader* pcFile)
{
	lsize			i;
	CMeshPolygon*	psPolygon;
	lsize			uiNumElements;

	ReturnOnFalse(mcPolygons.ReadAllocatorAndHeader(pcFile, &uiNumElements));

	for (i = 0; i < uiNumElements; i++)
	{
		psPolygon = mcPolygons.Add();
		if (psPolygon == NULL)
		{
			return false;
		}
		ReturnOnFalse(psPolygon->Load(pcFile));
	}

	ReturnOnFalse(maiFacesToPolygons.ReadInts(pcFile));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
CMeshPolygon* CMeshPolygons::Add(int iName)
{
	CMeshPolygon*		psPolygon;

	psPolygon = mcPolygons.Add();
	psPolygon->Init(iName);
	return psPolygon;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
CMeshPolygon* CMeshPolygons::Get(int iPolygonNum)
{
	return mcPolygons.Get(iPolygonNum);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
CMeshPolygon* CMeshPolygons::GrowToNumPolygons(int iNumPolygons, int iName)
{
	lsize			iOldNum;
	lsize			i;
	CMeshPolygon*	psPolygon;

	iOldNum = mcPolygons.Resize(iNumPolygons);
	for (i = iOldNum; i < (size)iNumPolygons; i++)
	{
		psPolygon = mcPolygons.Get(i);
		psPolygon->Init(iName);
	}

	psPolygon = mcPolygons.Get(iOldNum);
	return psPolygon;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMeshPolygons::GetFirstFaceNotInPolygon(CMeshConnectivity* pcConn, int iStartFaceIndex)
{
	lsize	i;
	lsize	iNumFaces;
	int		iPolygonIndex;

	if (pcConn->mcFaces.NumElements() != maiFacesToPolygons.NumElements())
	{
		return -1;
	}

	iNumFaces = pcConn->mcFaces.NumElements();
	for (i = (size)iStartFaceIndex; i < iNumFaces; i++)
	{
		iPolygonIndex = maiFacesToPolygons.GetValue(i);
		if (iPolygonIndex == -1)
		{
			return (int)i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Each of the polygon's faces (paiPieces in the order of its maiFaces) gets
// the number of the piece it is in: faces that meet across an edge are in
// one piece.  Returns how many pieces there are.
//
//////////////////////////////////////////////////////////////////////////
int CMeshPolygons::FindPieces(CMeshConnectivity* pcConn, int iPolygon, CArrayInt* paiPieces)
{
	CMeshPolygon*	pcPolygon;
	CArrayInt		aiStack;
	SAdjFaces		sAdjFaces;
	size			uiNumFaces;
	size			i;
	size			uiIndex;
	int				iPieces;
	int				iFace;
	int				iAdjFace;
	int				k;

	pcPolygon = mcPolygons.Get(iPolygon);
	uiNumFaces = pcPolygon->maiFaces.NumElements();
	paiPieces->ReInit();
	for (i = 0; i < uiNumFaces; i++)
	{
		paiPieces->Add(-1);
	}

	aiStack.Init();
	iPieces = 0;
	for (i = 0; i < uiNumFaces; i++)
	{
		if (paiPieces->GetValue(i) != -1)
		{
			continue;
		}

		paiPieces->SetValue(i, iPieces);
		aiStack.Push((int)i);
		while (aiStack.NumElements() > 0)
		{
			iFace = pcPolygon->maiFaces.GetValue((size)aiStack.Pop());
			sAdjFaces = pcConn->GetAdjacentFaces(iFace);
			for (k = 0; k < NUM_FACE_EDGES; k++)
			{
				iAdjFace = sAdjFaces.aiFace[k];
				if ((iAdjFace < 0) || (maiFacesToPolygons.SafeGetValue(iAdjFace, -1) != iPolygon))
				{
					continue;
				}
				uiIndex = pcPolygon->maiFaces.Find(iAdjFace);
				if ((uiIndex < uiNumFaces) && (paiPieces->GetValue(uiIndex) == -1))
				{
					paiPieces->SetValue(uiIndex, iPieces);
					aiStack.Push((int)uiIndex);
				}
			}
		}
		iPieces++;
	}
	aiStack.Kill();
	return iPieces;
}


//////////////////////////////////////////////////////////////////////////
//
// A polygon with no faces isn't.
//
//////////////////////////////////////////////////////////////////////////
bool CMeshPolygons::IsPolygonContiguous(CMeshConnectivity* pcConn, int iPolygon)
{
	CArrayInt	aiPieces;
	int			iPieces;

	if ((iPolygon < 0) || ((lsize)iPolygon >= mcPolygons.NumElements()))
	{
		return false;
	}

	aiPieces.Init();
	iPieces = FindPieces(pcConn, iPolygon, &aiPieces);
	aiPieces.Kill();
	return iPieces == 1;
}


//////////////////////////////////////////////////////////////////////////
//
// After faces are removed (paiNewFace as RemoveMeshFaceElements has it):
// each polygon keeps its faces that are left, renumbered, and a polygon
// left with none goes.  SplitPieces then splits those left in pieces, once
// the connectivity knows the faces kept.
//
//////////////////////////////////////////////////////////////////////////
void CMeshPolygons::RemoveFaces(CArrayLargeInt* paiNewFace)
{
	CMeshPolygon*	pcPolygon;
	CArrayInt		aiFaces;
	CArrayInt		aiNewPolygon;
	lsize			uiNumPolygons;
	lsize			uiKept;
	lsize			i;
	size			j;
	int				iFace;
	int				iPolygon;

	if (!mbInUse || (maiFacesToPolygons.NumElements() != paiNewFace->NumElements()))
	{
		return;
	}

	aiFaces.Init();
	aiNewPolygon.Init();
	uiNumPolygons = mcPolygons.NumElements();
	uiKept = 0;
	for (i = 0; i < uiNumPolygons; i++)
	{
		pcPolygon = mcPolygons.Get(i);
		aiFaces.ReInit();
		for (j = 0; j < pcPolygon->maiFaces.NumElements(); j++)
		{
			iFace = paiNewFace->GetValue(pcPolygon->maiFaces.GetValue(j));
			if (iFace >= 0)
			{
				aiFaces.Add(iFace);
			}
		}

		if (aiFaces.NumElements() == 0)
		{
			pcPolygon->Kill();
			aiNewPolygon.Add(-1);
			continue;
		}

		pcPolygon->maiFaces.ReInit();
		for (j = 0; j < aiFaces.NumElements(); j++)
		{
			pcPolygon->maiFaces.Add(aiFaces.GetValue(j));
		}
		if (uiKept != i)
		{
			memcpy(mcPolygons.Get(uiKept), pcPolygon, sizeof(CMeshPolygon));
		}
		aiNewPolygon.Add((int)uiKept);
		uiKept++;
	}
	mcPolygons.RemoveRange(uiKept, uiNumPolygons);

	RemoveMeshFaceElements(&maiFacesToPolygons, paiNewFace);
	for (i = 0; i < maiFacesToPolygons.NumElements(); i++)
	{
		iPolygon = maiFacesToPolygons.GetValue(i);
		if (iPolygon >= 0)
		{
			maiFacesToPolygons.SetValue(i, aiNewPolygon.GetValue(iPolygon));
		}
	}

	aiNewPolygon.Kill();
	aiFaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A polygon whose faces are in more than one piece keeps its first piece,
// and each other piece becomes a polygon of the same name.
//
//////////////////////////////////////////////////////////////////////////
void CMeshPolygons::SplitPieces(CMeshConnectivity* pcConn)
{
	CMeshPolygon*	pcPolygon;
	CArrayInt		aiPieces;
	CArrayInt		aiFirstPiece;
	lsize			uiFirstNew;
	lsize			p;
	size			j;
	int				iPieces;
	int				iPiece;
	int				iFace;
	int				iName;
	int				i;

	if (!mbInUse)
	{
		return;
	}

	aiPieces.Init();
	aiFirstPiece.Init();
	for (p = 0; p < mcPolygons.NumElements(); p++)
	{
		iPieces = FindPieces(pcConn, (int)p, &aiPieces);
		if (iPieces <= 1)
		{
			continue;
		}

		iName = mcPolygons.Get(p)->miName;
		uiFirstNew = mcPolygons.NumElements();
		for (i = 1; i < iPieces; i++)
		{
			Add(iName);
		}

		pcPolygon = mcPolygons.Get(p);
		aiFirstPiece.ReInit();
		for (j = 0; j < pcPolygon->maiFaces.NumElements(); j++)
		{
			iFace = pcPolygon->maiFaces.GetValue(j);
			iPiece = aiPieces.GetValue(j);
			if (iPiece == 0)
			{
				aiFirstPiece.Add(iFace);
			}
			else
			{
				mcPolygons.Get(uiFirstNew + (lsize)iPiece - 1)->maiFaces.Add(iFace);
				maiFacesToPolygons.SetValue(iFace, (int)(uiFirstNew + (lsize)iPiece - 1));
			}
		}
		pcPolygon->maiFaces.ReInit();
		for (j = 0; j < aiFirstPiece.NumElements(); j++)
		{
			pcPolygon->maiFaces.Add(aiFirstPiece.GetValue(j));
		}
	}
	aiFirstPiece.Kill();
	aiPieces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CMeshPolygon* CMeshPolygons::GetPolygonForFace(int iFaceNum)
{
	int*	piPolygon;

	piPolygon = (int*)maiFacesToPolygons.SafeGet(iFaceNum);
	if (piPolygon)
	{
		return mcPolygons.Get(*piPolygon);
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshPolygons::GeneratePolygonsFromEdgeSelection(CMeshConnectivity* pcConn, CMeshEdgeVisibility* pcEdges)
{
	int			iFaceIndex;

	Clear();

	iFaceIndex = 0;
	for (;;)
	{
		iFaceIndex = GetFirstFaceNotInPolygon(pcConn, iFaceIndex);
		if (iFaceIndex == -1)
		{
			break;
		}

		GeneratePolygonFromEdgeSelection(pcConn, iFaceIndex, pcEdges);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshPolygons::GeneratePolygonFromEdgeSelection(CMeshConnectivity* pcConn, int iFaceIndex, CMeshEdgeVisibility* pcEdges)
{
	int				iAdjFaceIndex;
	CMeshPolygon*	pcPolygon;
	size			i;
	CMeshFace*		psFace;
	char*			cEdge;
	int				iEdgeIndex;
	CArrayInt		aiStack;
	int				iPolygonIndex;
	SAdjFaces		sAdjFaces;

	pcPolygon = Add(1);
	iPolygonIndex = (int)mcPolygons.NumElements()-1;
	aiStack.Init();
	aiStack.Push(iFaceIndex);

	for (;;)
	{
		iFaceIndex = aiStack.Pop();
		pcPolygon->maiFaces.Add(iFaceIndex);
		maiFacesToPolygons.SetValue(iFaceIndex, iPolygonIndex);

		psFace = pcConn->GetFace(iFaceIndex);
		sAdjFaces = pcConn->GetAdjacentFaces(iFaceIndex);

		for (i = 0; i < NUM_FACE_EDGES; i++)
		{
			iEdgeIndex = psFace->maiEdge[i];
			cEdge = pcEdges->mcEdges.Get(iEdgeIndex);
			if (!cEdge)
			{
				iAdjFaceIndex = sAdjFaces.aiFace[i];
				if (iAdjFaceIndex != -1)
				{
					if (maiFacesToPolygons.GetValue(iAdjFaceIndex) == -1)
					{
						aiStack.Push(iAdjFaceIndex);
					}
				}
			}
		}

		if (aiStack.NumElements() == 0)
		{
			break;
		}
	}
	aiStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshPolygons::AddFace(CMeshFace* pcFace, int iFace, int iName, CMeshConnectivity* pcConn, bool bEdge12, bool bEdge23, bool bEdge31)
{
	SAdjFaces		sAdjFaces;
	bool			abHidden[NUM_FACE_EDGES];
	int				aiJoined[NUM_FACE_EDGES];
	int				iNumJoined;
	int				iPolygon;
	int				iLastPolygon;
	CMeshPolygon*	pcPolygon;
	bool			bFound;
	int				i;
	int				j;

	if (!mbInUse)
	{
		return;
	}

	//The mesh numbers the faces, and it may have some that were added to it directly.
	while ((int)maiFacesToPolygons.NumElements() <= iFace)
	{
		maiFacesToPolygons.Add(-1);
	}

	sAdjFaces = pcConn->GetAdjacentFaces(iFace);
	abHidden[0] = !bEdge12;
	abHidden[1] = !bEdge23;
	abHidden[2] = !bEdge31;

	//The polygons on the far side of its hidden edges, each once.  A face added directly to the mesh has none.
	iNumJoined = 0;
	for (i = 0; i < NUM_FACE_EDGES; i++)
	{
		if (abHidden[i] && (sAdjFaces.aiFace[i] != -1))
		{
			iPolygon = maiFacesToPolygons.GetValue(sAdjFaces.aiFace[i]);
			bFound = iPolygon == -1;
			for (j = 0; j < iNumJoined; j++)
			{
				bFound |= aiJoined[j] == iPolygon;
			}
			if (!bFound)
			{
				aiJoined[iNumJoined] = iPolygon;
				iNumJoined++;
			}
		}
	}

	if (iNumJoined == 0)
	{
		maiFacesToPolygons.SetValue(iFace, (int)mcPolygons.NumElements());

		pcPolygon = mcPolygons.Add();
		pcPolygon->Init(iName);
		pcPolygon->maiFaces.Add(iFace);
		return;
	}

	maiFacesToPolygons.SetValue(iFace, aiJoined[0]);
	mcPolygons.Get(aiJoined[0])->maiFaces.Add(iFace);

	for (i = iNumJoined - 1; i > 0; i--)
	{
		iLastPolygon = (int)mcPolygons.NumElements() - 1;
		MergePolygon(aiJoined[0], aiJoined[i]);

		//The last polygon has moved to where the merged one was.
		for (j = 0; j < i; j++)
		{
			if (aiJoined[j] == iLastPolygon)
			{
				aiJoined[j] = aiJoined[i];
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshPolygons::GetUniqueNames(CArrayInt* paiNames)
{
	lsize			i;
	lsize			iNumPolygons;
	CMeshPolygon*	pcPolygon;

	iNumPolygons = mcPolygons.NumElements();

	//Generate polygon normals;
	for (i = 0; i < iNumPolygons; i++)
	{
		pcPolygon = mcPolygons.Get(i);
		paiNames->AddIfUnique(pcPolygon->miName);
	}

	paiNames->QuickSort();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMeshPolygons::NumUniqueNames(void)
{
	CArrayInt	cai;
	int			iUnique;

	cai.Init();
	GetUniqueNames(&cai);
	iUnique = (int)cai.NumElements();
	cai.Kill();

	return iUnique;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshPolygons::GetNormals(CArrayLargeFloat32Vec3* pasNormals, CMeshNormals* pcNormals)
{
	lsize			i;
	lsize			iNumPolygons;
	CMeshPolygon*	pcPolygon;
	size			iNumFaces;
	size			j;
	int				iFace;
	SFloat32Vec3*	psNormal;
	SFloat32Vec3*	pasNormalsData;

	iNumPolygons = mcPolygons.NumElements();
	pasNormals->Resize(iNumPolygons);
	pasNormalsData = pasNormals->GetData();

	//Generate polygon normals;
	for (i = 0; i < iNumPolygons; i++)
	{
		pcPolygon = mcPolygons.Get(i);
		iNumFaces = pcPolygon->maiFaces.NumElements();
		pasNormalsData[i].Zero();
		for (j = 0; j < iNumFaces; j++)
		{
			iFace = pcPolygon->maiFaces.GetValue(j);
			psNormal = pcNormals->GetFaceNormal(iFace);
			pasNormalsData[i].Add(psNormal);
		}

		if (iNumFaces > 1)
		{
			pasNormalsData[i].Normalize();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshPolygons::MergePolygon(int iDestPolygon, int iSource)
{
	CMeshPolygon*	pcDestPolygon;
	CMeshPolygon*	pcSourcePolygon;
	lsize			i;
	size			j;
	int*			piPolygon;
	int				iFace;
	int				iLastPolygon;
	lsize			uiNumElements;

	pcDestPolygon = mcPolygons.Get(iDestPolygon);
	pcSourcePolygon = mcPolygons.Get(iSource);

	iLastPolygon = (int)mcPolygons.NumElements()-1;

	uiNumElements = maiFacesToPolygons.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		piPolygon = (int*)maiFacesToPolygons.Get(i);
		if (*piPolygon == iSource)
		{
			*piPolygon = iDestPolygon;
		}
	}

	for (j = 0; j < pcSourcePolygon->maiFaces.NumElements(); j++)
	{
		iFace = pcSourcePolygon->maiFaces.GetValue(j);
		pcDestPolygon->maiFaces.Add(iFace);
	}

	pcSourcePolygon->Kill();

	mcPolygons.RemoveAt(iSource, false);

	if (iLastPolygon != iSource)
	{
		uiNumElements = maiFacesToPolygons.NumElements();
		for (i = 0; i < uiNumElements; i++)
		{
			piPolygon = (int*)maiFacesToPolygons.Get(i);
			if (*piPolygon == iLastPolygon)
			{
				*piPolygon = iSource;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshPolygons::GetAdjacentPolygons(CMeshConnectivity* pcConn, int iPolygon, CArrayInt* paiAdj)
{
	CMeshPolygon*	pcPolygon;
	size			i;
	int				iFace;
	size			j;
	SAdjFaces		sAdjFaces;
	int				iOtherGon;

	pcPolygon = mcPolygons.Get(iPolygon);

	for (i = 0; i < pcPolygon->maiFaces.NumElements(); i++)
	{
		iFace = pcPolygon->maiFaces.GetValue(i);
		sAdjFaces = pcConn->GetAdjacentFaces(iFace);

		for (j = 0; j < NUM_FACE_EDGES; j++)
		{
			if (sAdjFaces.aiFace[j] != -1)
			{
				iOtherGon = maiFacesToPolygons.GetValue(sAdjFaces.aiFace[j]);
				if (iOtherGon != iPolygon)
				{
					paiAdj->AddIfUnique(iOtherGon);
				}
			}
		}
	}
}

