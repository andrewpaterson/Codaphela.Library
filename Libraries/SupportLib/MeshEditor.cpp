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
#include "Mesh.h"
#include "BaseLib/Logger.h"
#include "StandardLib/Objects.h"
#include "MeshEditor.h"
#include "MeshPolygonCut.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshEditor::Init(Ptr<CMesh> pMesh)
{
	PreInit();

	mszName.Init();
	mpMesh = pMesh;
	if (pMesh.IsNotNull())
	{
		pMesh->mcPolygons.mbInUse = true;
	}

	mcSelections.Init();
	mcEdgeVisibility.Init();

	mcModifiers.Init(pMesh);


	muiStructureChanges = 0;
	muiShapeChanges = 0;
	muiOutputStructure = 0;
	muiOutputShape = 0;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshEditor::Free(void)
{
	mszName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshEditor::Class(void)
{
	U_String(mszName);
	M_Pointer(mpMesh);
	M_Embedded(mcModifiers);
	M_Embedded(mcSelections);
	M_Embedded(mcEdgeVisibility);
	U_Size(muiStructureChanges);
	U_Size(muiShapeChanges);
	U_Size(muiOutputStructure);
	U_Size(muiOutputShape);
}


//////////////////////////////////////////////////////////////////////////
//
// Everything is in Class(): the object system saves the selections and
// edge visibility, which are embedded, with the mesh and the modifiers.
//
//////////////////////////////////////////////////////////////////////////
bool CMeshEditor::Save(CObjectWriter* pcFile)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// As Save.
//
//////////////////////////////////////////////////////////////////////////
bool CMeshEditor::Load(CObjectReader* pcFile)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
// The output is made again here through AddFace, so that the editor's edge
// visibility, selections and polygons are of its faces.
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshEditor::Collapse(void)
{
	Ptr<CMesh>	pOutput;
	int*		piCorners;
	bool		abEdges[NUM_FACE_EDGES];
	int			i;
	int			iNumCorners;
	int			iNumFaces;

	pOutput = GetOutput();
	if (&pOutput != &mpMesh)
	{
		ClearMesh();
		mpMesh->mcNormals.mbInUse |= pOutput->mcNormals.InUse();
		mpMesh->mcColours.mbInUse = pOutput->mcColours.InUse();
		mpMesh->mcSmoothing.mbInUse = false;

		iNumCorners = pOutput->NumCorners();
		for (i = 0; i < iNumCorners; i++)
		{
			AddCorner(pOutput->GetPosition(i));
		}

		iNumFaces = pOutput->NumFaces();
		for (i = 0; i < iNumFaces; i++)
		{
			piCorners = pOutput->GetFaceCorners(i);
			pOutput->mcPolygons.GetFaceEdges(pOutput->GetConnectivity(), i, abEdges);
			AddFace(piCorners[0], piCorners[1], piCorners[2], pOutput->GetFaceName(i), abEdges[0], abEdges[1], abEdges[2]);
		}

		mpMesh->CopyDetailsFrom(&pOutput);
		mpMesh->mcSmoothing.Copy(&pOutput->mcSmoothing);
	}
	RemoveModifiers();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMesh> CMeshEditor::GetOutput(void)
{
	if ((muiOutputStructure != muiStructureChanges) || (muiOutputShape != muiShapeChanges))
	{
		mcModifiers.ClearOutput();
		muiOutputStructure = muiStructureChanges;
		muiOutputShape = muiShapeChanges;
	}
	return mcModifiers.GetOutput();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshEditor::SetOutput(Ptr<CMesh> pOutput)
{
	muiOutputStructure = muiStructureChanges;
	muiOutputShape = muiShapeChanges;
	mcModifiers.SetOutput(pOutput);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshEditor::ClearOutput(void)
{
	mcModifiers.ClearOutput();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CMeshEditor::NumStructureChanges(void) const
{
	return muiStructureChanges;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CMeshEditor::NumShapeChanges(void) const
{
	return muiShapeChanges;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CMeshEditor::NumModifierChanges(void) const
{
	return mcModifiers.NumChanges();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshEditor::ChangedStructure(void)
{
	muiStructureChanges++;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshEditor::ChangedShape(void)
{
	muiShapeChanges++;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshEditor::RemoveModifiers(void)
{
	mcModifiers.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMeshEditor::NumCorners(void)
{
	return mpMesh->NumCorners();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMeshEditor::NumFaces(void)
{
	return mpMesh->NumFaces();
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMeshEditor::NumPolygons(void)
{
	return (int)mpMesh->mcPolygons.mcPolygons.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMeshEditor::NumEdges(void)
{
	return mpMesh->NumEdges();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMeshEditor::NumVisibleEdges(char cEdge)
{
	return (int)mcEdgeVisibility.NumVisibleEdges(cEdge);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshEditor::ClearConnectivity(void)
{
	ClearMesh();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshEditor::ClearMesh(void)
{
	ChangedStructure();
	mpMesh->ClearConnectivity();

	mcSelections.Clear();
	mcEdgeVisibility.Clear();

}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshEditor::AddCorner(float32 x, float32 y, float32 z)
{
	SFloat32Vec3		s;

	s.Init(x, y, z);

	ChangedStructure();
	mpMesh->AddCorner(&s);
	mcSelections.AddCorner();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshEditor::AddCorner(SFloat32Vec3* psPosition)
{
	ChangedStructure();
	mpMesh->AddCorner(psPosition);
	mcSelections.AddCorner();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CMFRet CMeshEditor::AddFace(int iCorner1, int iCorner2, int iCorner3, int iName, bool bEdge12, bool bEdge23, bool bEdge31)
{
	CMFRet				rFace;
	CMeshFace*			pcFace;
	CMeshConnectivity*	pcConn;
	int					iNewEdges;

	//Selections, edge visibility and polygons need this one face's edges, not those of faces added directly to the mesh.
	ChangedStructure();
	pcConn = mpMesh->GetConnectivity();
	pcConn->GenerateConnectivity();

	rFace = mpMesh->AddFace(iCorner1, iCorner2, iCorner3);
	iNewEdges = pcConn->GenerateConnectivity();
	rFace.Pack(rFace.miFirstFace, 0, 1, 2, iNewEdges);
	mpMesh->SetFaceName(rFace.miFirstFace, iName);
	pcFace = mpMesh->GetFace(rFace.miFirstFace);

	mcSelections.AddFace(rFace.NewEdges());
	mcEdgeVisibility.AddFace(pcFace, bEdge12, bEdge23, bEdge31);
	mpMesh->mcPolygons.AddFace(pcFace, rFace.miFirstFace, iName, mpMesh->GetConnectivity(), bEdge12, bEdge23, bEdge31);


	return rFace;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CMFRet CMeshEditor::AddFace(int iCorner1, int iCorner2, int iCorner3, int iName, bool bEdge12, bool bEdge23, bool bEdge31, bool bFlipFaces)
{
	CMFRet	rFace;

	if (!bFlipFaces)
	{
		return AddFace(iCorner1, iCorner2, iCorner3, iName, bEdge12, bEdge23, bEdge31);
	}
	else
	{
		rFace = AddFace(iCorner1, iCorner3, iCorner2, iName, bEdge12, bEdge23, bEdge31);
		rFace.Repack(0, 2, 1);
		return rFace;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Cut as CMesh::AddQuad cuts it, whichever way its faces face.  The edge
// between its faces is hidden.
//
//////////////////////////////////////////////////////////////////////////
CMFRet CMeshEditor::AddQuad(int iCorner1, int iCorner2, int iCorner3, int iCorner4, int iName, bool bFlipFaces)
{
	CMFRet	rFace1;
	CMFRet	rFace2;
	bool	bFirstToThird;

	bFirstToThird = IsMeshQuadCutFirstToThird(&mpMesh, iCorner1, iCorner2, iCorner3, iCorner4);
	if (!bFirstToThird && !bFlipFaces)
	{
		rFace1 = AddFace(iCorner1, iCorner2, iCorner4, iName, true, false, true);
		rFace1.Repack(0, 1, 3);
		rFace2 = AddFace(iCorner2, iCorner3, iCorner4, iName, true, true, false);
		rFace2.Repack(1, 2, 3);
	}
	else if (!bFirstToThird && bFlipFaces)
	{
		rFace1 = AddFace(iCorner1, iCorner4, iCorner2, iName, true, false, true);
		rFace1.Repack(0, 3, 1);
		rFace2 = AddFace(iCorner2, iCorner4, iCorner3, iName, false, true, true);
		rFace2.Repack(1, 3, 2);
	}
	else if (!bFlipFaces)
	{
		rFace1 = AddFace(iCorner1, iCorner2, iCorner3, iName, true, true, false);
		rFace1.Repack(0, 1, 2);
		rFace2 = AddFace(iCorner1, iCorner3, iCorner4, iName, false, true, true);
		rFace2.Repack(0, 2, 3);
	}
	else
	{
		rFace1 = AddFace(iCorner1, iCorner3, iCorner2, iName, false, true, true);
		rFace1.Repack(0, 2, 1);
		rFace2 = AddFace(iCorner1, iCorner4, iCorner3, iName, true, true, false);
		rFace2.Repack(0, 3, 2);
	}
	rFace1.Pack2(rFace2);
	return rFace1;
}


//////////////////////////////////////////////////////////////////////////
//
// More than four corners are cut up by CutMeshPolygon, with the edges inside
// hidden, so the faces are one polygon.  What's returned is overflowed, its
// faces those from miFirstFace on.
//
//////////////////////////////////////////////////////////////////////////
CMFRet CMeshEditor::AddPolygon(CArrayInt* paiCorners, int iName, bool bFlipFaces)
{
	CMFRet						r;
	CArrayMeshPolygonCorners	aiPositions;
	CArrayMeshPolygonCorners	aiFaceCorners;
	size						i;
	size						uiNumCorners;
	int32						iFirstFace;
	int							iA;
	int							iB;
	int							iC;
	bool						bEdgeAB;
	bool						bEdgeBC;
	bool						bEdgeCA;

	if (paiCorners->NumElements() < 3)
	{
		r.PackEmpty();
		return r;
	}
	else if (paiCorners->NumElements() == 3)
	{
		return AddFace(paiCorners->GetValue(0), paiCorners->GetValue(1), paiCorners->GetValue(2), iName, true, true, true, bFlipFaces);
	}
	else if (paiCorners->NumElements() == 4)
	{
		return AddQuad(paiCorners->GetValue(0), paiCorners->GetValue(1), paiCorners->GetValue(2), paiCorners->GetValue(3), iName, bFlipFaces);
	}
	else
	{
		uiNumCorners = paiCorners->NumElements();
		aiPositions.Init();
		for (i = 0; i < uiNumCorners; i++)
		{
			aiPositions.Add(paiCorners->GetValue(i));
		}
		aiFaceCorners.Init();
		CutMeshPolygon(&mpMesh, aiPositions.GetData(), (int32)uiNumCorners, &aiFaceCorners);

		iFirstFace = (int32)mpMesh->NumFaces();
		for (i = 0; i < aiFaceCorners.NumElements(); i += NUM_FACE_CORNERS)
		{
			iA = aiFaceCorners.GetValue(i);
			iB = aiFaceCorners.GetValue(i + 1);
			iC = aiFaceCorners.GetValue(i + 2);
			bEdgeAB = IsMeshPolygonEdge(iA, iB, (int)uiNumCorners);
			bEdgeBC = IsMeshPolygonEdge(iB, iC, (int)uiNumCorners);
			bEdgeCA = IsMeshPolygonEdge(iC, iA, (int)uiNumCorners);
			if (!bFlipFaces)
			{
				AddFace(aiPositions.GetValue((size)iA), aiPositions.GetValue((size)iB), aiPositions.GetValue((size)iC), iName, bEdgeAB, bEdgeBC, bEdgeCA);
			}
			else
			{
				AddFace(aiPositions.GetValue((size)iA), aiPositions.GetValue((size)iC), aiPositions.GetValue((size)iB), iName, bEdgeCA, bEdgeBC, bEdgeAB);
			}
		}
		aiFaceCorners.Kill();
		aiPositions.Kill();

		r.PackOverflow(iFirstFace);
		return r;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each edge's two corners, the smaller first, two to an edge in the order
// of the edges.
//
//////////////////////////////////////////////////////////////////////////
static void GetEdgeCorners(CMeshConnectivity* pcConn, CArrayInt* paiEdges)
{
	CMeshEdge*	pcEdge;
	int			iEdge;
	int			iNumEdges;

	iNumEdges = (int)pcConn->NumEdges();
	for (iEdge = 0; iEdge < iNumEdges; iEdge++)
	{
		pcEdge = pcConn->GetEdge(iEdge);
		if (pcEdge->maiCorner[0] < pcEdge->maiCorner[1])
		{
			paiEdges->Add(pcEdge->maiCorner[0]);
			paiEdges->Add(pcEdge->maiCorner[1]);
		}
		else
		{
			paiEdges->Add(pcEdge->maiCorner[1]);
			paiEdges->Add(pcEdge->maiCorner[0]);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshEditor::RemoveFace(int iFace)
{
	CArrayInt	aiFaces;

	aiFaces.Init();
	aiFaces.Add(iFace);
	RemoveFaces(&aiFaces);
	aiFaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshEditor::RemoveFaces(CArrayInt* paiFaces)
{
	CArrayInt		aiOldEdges;
	CArrayLargeInt	aiNewFace;

	ChangedStructure();
	aiOldEdges.Init();
	aiNewFace.Init();
	GetEdgeCorners(mpMesh->GetConnectivity(), &aiOldEdges);
	mpMesh->RemoveFaces(paiFaces, &aiNewFace);
	RemovedFaces(&aiOldEdges, &aiNewFace, -1);
	aiNewFace.Kill();
	aiOldEdges.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshEditor::RemoveCorner(int iCorner)
{
	CArrayInt		aiOldEdges;
	CArrayLargeInt	aiNewFace;

	if ((iCorner < 0) || (iCorner >= mpMesh->NumCorners()))
	{
		return;
	}

	ChangedStructure();
	aiOldEdges.Init();
	aiNewFace.Init();
	GetEdgeCorners(mpMesh->GetConnectivity(), &aiOldEdges);
	mpMesh->RemoveCorner(iCorner, &aiNewFace);
	RemovedFaces(&aiOldEdges, &aiNewFace, iCorner);
	aiNewFace.Kill();
	aiOldEdges.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The selections and edge visibility after the mesh lost faces (and maybe
// a corner).  paiOldEdges has the edges' corners as they were; each edge
// left is found again by its corners and keeps its visibility and
// selection.  A detail whose length didn't match the mesh's is left alone.
//
//////////////////////////////////////////////////////////////////////////
void CMeshEditor::RemovedFaces(CArrayInt* paiOldEdges, CArrayLargeInt* paiNewFace, int iRemovedCorner)
{
	CMeshConnectivity*	pcConn;
	CCornerEdgesMap*	pcMap;
	CArrayLargeChar		acOldVisibility;
	CArrayBit			abOld;
	lsize				uiOldEdges;
	lsize				uiOldFaces;
	lsize				uiOldCorners;
	lsize				uiNumEdges;
	lsize				i;
	size				uiIndex;
	int					iCorner0;
	int					iCorner1;
	int					iNewEdge;
	bool				bVisibility;
	bool				bEdgeSelection;

	pcConn = mpMesh->GetConnectivity();
	uiNumEdges = pcConn->NumEdges();
	uiOldEdges = paiOldEdges->NumElements() / 2;
	uiOldFaces = paiNewFace->NumElements();

	bVisibility = (mcEdgeVisibility.mcEdges.NumElements() == uiOldEdges);
	bEdgeSelection = (mcSelections.mcEdges.NumElements() == uiOldEdges);

	acOldVisibility.Init();
	abOld.Init();
	if (bVisibility)
	{
		for (i = 0; i < uiOldEdges; i++)
		{
			acOldVisibility.Add(mcEdgeVisibility.mcEdges.GetValue(i));
		}
		mcEdgeVisibility.mcEdges.ReInit();
		for (i = 0; i < uiNumEdges; i++)
		{
			mcEdgeVisibility.mcEdges.Add((char)1);
		}
	}
	if (bEdgeSelection)
	{
		for (i = 0; i < uiOldEdges; i++)
		{
			abOld.Add(mcSelections.mcEdges.Get(i));
		}
		mcSelections.mcEdges.ReInit();
		mcSelections.mcEdges.GrowTo(uiNumEdges);
		mcSelections.mcEdges.Zero();
	}

	if (bVisibility || bEdgeSelection)
	{
		for (i = 0; i < uiOldEdges; i++)
		{
			iCorner0 = paiOldEdges->GetValue(i * 2);
			iCorner1 = paiOldEdges->GetValue(i * 2 + 1);
			if ((iCorner0 == iRemovedCorner) || (iCorner1 == iRemovedCorner))
			{
				continue;
			}
			if ((iRemovedCorner >= 0) && (iCorner0 > iRemovedCorner))
			{
				iCorner0--;
			}
			if ((iRemovedCorner >= 0) && (iCorner1 > iRemovedCorner))
			{
				iCorner1--;
			}

			pcMap = pcConn->GetCornerEdgesMap(iCorner0);
			uiIndex = pcMap->maiLargerCornerIndex.Find(iCorner1);
			if (uiIndex >= pcMap->maiLargerCornerIndex.NumElements())
			{
				continue;
			}
			iNewEdge = pcMap->maiEdgeIndex.GetValue(uiIndex);
			if (bVisibility)
			{
				mcEdgeVisibility.mcEdges.SetValue((lsize)iNewEdge, acOldVisibility.GetValue(i));
			}
			if (bEdgeSelection)
			{
				mcSelections.mcEdges.Set((lsize)iNewEdge, abOld.Get(i));
			}
		}
	}

	if (mcSelections.mcFaces.NumElements() == uiOldFaces)
	{
		abOld.ReInit();
		for (i = 0; i < uiOldFaces; i++)
		{
			abOld.Add(mcSelections.mcFaces.Get(i));
		}
		mcSelections.mcFaces.ReInit();
		for (i = 0; i < uiOldFaces; i++)
		{
			if (paiNewFace->GetValue(i) >= 0)
			{
				mcSelections.mcFaces.Add(abOld.Get(i));
			}
		}
	}

	uiOldCorners = (lsize)mpMesh->NumCorners() + 1;
	if ((iRemovedCorner >= 0) && (mcSelections.mcVerts.NumElements() == uiOldCorners))
	{
		abOld.ReInit();
		for (i = 0; i < uiOldCorners; i++)
		{
			abOld.Add(mcSelections.mcVerts.Get(i));
		}
		mcSelections.mcVerts.ReInit();
		for (i = 0; i < uiOldCorners; i++)
		{
			if (i != (lsize)iRemovedCorner)
			{
				mcSelections.mcVerts.Add(abOld.Get(i));
			}
		}
	}

	abOld.Kill();
	acOldVisibility.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshEditor::SetPosition(int iPosition, SFloat32Vec3* psPosition)
{
	ChangedShape();
	mpMesh->SetPosition(iPosition, psPosition);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshEditor::SetPositions(CArrayInt* paiPositions, SFloat32Vec3* psPosition)
{
	ChangedShape();
	mpMesh->SetPositions(paiPositions, psPosition);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshEditor::MovePosition(int iPosition, SFloat32Vec3* psOffset)
{
	ChangedShape();
	mpMesh->MovePosition(iPosition, psOffset);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshEditor::MovePositions(CArrayInt* paiPositions, SFloat32Vec3* psOffset)
{
	ChangedShape();
	mpMesh->MovePositions(paiPositions, psOffset);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshEditor::Scale(float32 fScale)
{
	ChangedShape();
	mpMesh->Scale(fScale);
}

