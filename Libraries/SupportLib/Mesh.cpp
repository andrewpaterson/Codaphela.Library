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
#include "BaseLib/Numbers.h"
#include "StandardLib/ObjectReader.h"
#include "Mesh.h"
#include "MeshPolygonCut.h"
#include "MeshSmoothGroups.h"


class CObjectWriter;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMesh::Init(void)
{
	PreInit();

	PrivateInit();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMesh::PrivateInit(void)
{
	mcPositions.Init();
	mcConnectivity.Init();
	mcNormals.Init();
	mcUVs.Init();
	mcSkin.Init();
	mcMaterials.Init();
	mcColours.Init();
	mcPolygons.Init();
	mcSmoothing.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMesh::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMesh::Class(void)
{
	M_Embedded(mcPositions);
	M_Embedded(mcConnectivity);
	M_Embedded(mcNormals);
	M_Embedded(mcUVs);
	M_Embedded(mcMaterials);
	M_Embedded(mcColours);
	M_Embedded(mcSkin);
	M_Embedded(mcPolygons);
	M_Embedded(mcSmoothing);
}


//////////////////////////////////////////////////////////////////////////
//
// The details are embedded objects Class() declares, so the object system
// loads each (its own Load) before this.  Loading them here as well read
// each twice, and a detail's Init a second time.
//
//////////////////////////////////////////////////////////////////////////
bool CMesh::Load(CObjectReader* pcFile)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// As Load: the object system saves each detail.
//
//////////////////////////////////////////////////////////////////////////
bool CMesh::Save(CObjectWriter* pcFile)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMesh::NumCorners(void) const
{
	return (int)mcConnectivity.NumCorners();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMesh::NumFaces(void) const
{
	return (int)mcConnectivity.NumFaces();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMesh::NumEdges(void)
{
	return (int)mcConnectivity.NumEdges();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMesh::TestNumPositions(void)
{
	return (int)mcPositions.mcPositions.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMesh::FaceChunkSize(void)
{
	return (int)mcConnectivity.FaceChunkSize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMesh::CornerChunkSize(void)
{
	return (int)mcConnectivity.CornerChunkSize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMesh::TestPositionChunkSize(void)
{
	return (int)mcPositions.mcPositions.ChunkSize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec3* CMesh::GetPosition(int iIndex)
{
	return mcPositions.mcPositions.Get(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CMeshCorner* CMesh::GetCorner(int iIndex)
{
	return mcConnectivity.GetCorner(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CMeshEdge* CMesh::GetEdge(int iIndex)
{
	return mcConnectivity.GetEdge(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CMeshFace* CMesh::GetFace(int iIndex)
{
	return mcConnectivity.GetFace(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int* CMesh::GetFaceCorners(int iIndex)
{
	return mcConnectivity.GetFaceCorners(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// The differences of two positions are exact in 64 bits, so that only a face
// that really is a line has a cross product of zero.
//
//////////////////////////////////////////////////////////////////////////
void CMesh::GetFaceCross(int iIndex, SFloat64Vec3* psCross)
{
	SFloat32Vec3*	psA;
	SFloat32Vec3*	psB;
	SFloat32Vec3*	psC;
	int*			piCorners;
	float64			fBX;
	float64			fBY;
	float64			fBZ;
	float64			fCX;
	float64			fCY;
	float64			fCZ;

	piCorners = GetFaceCorners(iIndex);
	psA = GetPosition(piCorners[0]);
	psB = GetPosition(piCorners[1]);
	psC = GetPosition(piCorners[2]);
	fBX = (float64)psB->x - psA->x;
	fBY = (float64)psB->y - psA->y;
	fBZ = (float64)psB->z - psA->z;
	fCX = (float64)psC->x - psA->x;
	fCY = (float64)psC->y - psA->y;
	fCZ = (float64)psC->z - psA->z;
	psCross->x = fBY * fCZ - fBZ * fCY;
	psCross->y = fBZ * fCX - fBX * fCZ;
	psCross->z = fBX * fCY - fBY * fCX;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMesh::GetFaceName(int iIndex)
{
	return mcConnectivity.mcFaces.Get(iIndex)->miName;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMesh::SetFaceName(int iIndex, int iName)
{
	mcConnectivity.mcFaces.Get(iIndex)->miName = iName;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMesh::ClearConnectivity(void)
{
	mcConnectivity.Clear();
	mcPositions.Clear();

	mcNormals.Clear();
	mcUVs.Clear();
	mcSkin.Clear();
	mcMaterials.Clear();
	mcColours.Clear();
	mcPolygons.Clear();
	mcSmoothing.Clear();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMesh::CopyFrom(CMesh* pcSource)
{
	int*	piCorners;
	int		i;
	int		iNumCorners;
	int		iNumFaces;

	mcNormals.mbInUse |= pcSource->mcNormals.InUse();
	mcColours.mbInUse = pcSource->mcColours.InUse();

	iNumCorners = pcSource->NumCorners();
	for (i = 0; i < iNumCorners; i++)
	{
		AddCorner(pcSource->GetPosition(i));
	}

	iNumFaces = pcSource->NumFaces();
	for (i = 0; i < iNumFaces; i++)
	{
		piCorners = pcSource->GetFaceCorners(i);
		AddFace(piCorners[0], piCorners[1], piCorners[2]);
		SetFaceName(i, pcSource->GetFaceName(i));
	}

	CopyDetailsFrom(pcSource);
	mcPolygons.Copy(&pcSource->mcPolygons);
	mcSmoothing.Copy(&pcSource->mcSmoothing);
}


//////////////////////////////////////////////////////////////////////////
//
// Its faces make the same flat normals, so its corner normals have the same
// indices.
//
//////////////////////////////////////////////////////////////////////////
void CMesh::CopyDetailsFrom(CMesh* pcSource)
{
	SFloat32Vec3*	psNormal;
	int				i;
	int				k;
	int				iNumFaces;
	int				iNumNormals;

	iNumFaces = pcSource->NumFaces();

	for (i = 0; i < (int)pcSource->mcColours.mcColours.NumElements(); i++)
	{
		mcColours.mcColours.Add(pcSource->mcColours.mcColours.GetValue(i));
	}
	if (pcSource->mcColours.InUse())
	{
		for (i = 0; i < iNumFaces; i++)
		{
			for (k = 0; k < NUM_FACE_CORNERS; k++)
			{
				mcColours.mcFaces.Get(i)->aiCornerColours[k] = pcSource->mcColours.mcFaces.Get(i)->aiCornerColours[k];
			}
		}
	}

	if (pcSource->mcNormals.InUse())
	{
		for (i = 0; i < iNumFaces; i++)
		{
			for (k = 0; k < NUM_FACE_CORNERS; k++)
			{
				mcNormals.mcFaces.Get(i)->aiCornerNormals[k] = pcSource->mcNormals.mcFaces.Get(i)->aiCornerNormals[k];
			}
		}

		iNumNormals = (int)pcSource->mcNormals.mcNormals.NumElements();
		for (i = iNumFaces; i < iNumNormals; i++)
		{
			psNormal = pcSource->mcNormals.mcNormals.Get(i);
			AddNormal(psNormal->x, psNormal->y, psNormal->z);
		}
	}

	CopyUVsFrom(pcSource);
	CopyMaterialsFrom(pcSource);
	CopySkinFrom(pcSource);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMesh::CopyUVsFrom(CMesh* pcSource)
{
	CMeshUVLayer*	pcFrom;
	CMeshUVLayer*	pcTo;
	size			uiLayer;
	size			i;

	if (!pcSource->mcUVs.InUse())
	{
		return;
	}

	mcUVs.mbInUse = true;
	for (uiLayer = 0; uiLayer < pcSource->mcUVs.mcLayers.NumElements(); uiLayer++)
	{
		pcFrom = pcSource->mcUVs.mcLayers.Get(uiLayer);
		pcTo = mcUVs.EnsureLayerExists(uiLayer, &mcConnectivity);
		pcTo->miLayoutWidth = pcFrom->miLayoutWidth;
		pcTo->miLayoutHeight = pcFrom->miLayoutHeight;
		for (i = 0; i < pcFrom->mcUVs.NumElements(); i++)
		{
			pcTo->mcUVs.Add(pcFrom->mcUVs.Get(i));
		}
		for (i = 0; i < (size)pcSource->NumFaces(); i++)
		{
			*pcTo->mcFaces.Get(i) = *pcFrom->mcFaces.Get(i);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The same materials, not copies of them.
//
//////////////////////////////////////////////////////////////////////////
void CMesh::CopyMaterialsFrom(CMesh* pcSource)
{
	size	i;

	if (!pcSource->mcMaterials.InUse())
	{
		return;
	}

	mcMaterials.mbInUse = true;
	mcMaterials.mapMaterials.RemoveAll();
	for (i = 0; i < pcSource->mcMaterials.mapMaterials.NumElements(); i++)
	{
		mcMaterials.mapMaterials.Add(pcSource->mcMaterials.mapMaterials.Get(i));
	}
	for (i = 0; i < (size)pcSource->NumFaces(); i++)
	{
		mcMaterials.mcFaces.SetValue(i, pcSource->mcMaterials.mcFaces.GetValue(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A corner added while the skin was in use already has an empty vert.
//
//////////////////////////////////////////////////////////////////////////
void CMesh::CopySkinFrom(CMesh* pcSource)
{
	CMeshSkinVert*	pcFrom;
	CMeshSkinVert*	pcTo;
	size			i;

	if (!pcSource->mcSkin.InUse())
	{
		return;
	}

	mcSkin.mbInUse = true;
	for (i = 0; i < pcSource->mcSkin.mcSkinVerts.NumElements(); i++)
	{
		pcFrom = pcSource->mcSkin.mcSkinVerts.Get(i);
		if (i < mcSkin.mcSkinVerts.NumElements())
		{
			pcTo = mcSkin.mcSkinVerts.Get(i);
			pcTo->Kill();
		}
		else
		{
			pcTo = mcSkin.mcSkinVerts.Add();
		}
		pcTo->Init();
		pcTo->Copy(pcFrom);
	}

	while (mcSkin.mcSkinVerts.NumElements() < (size)NumCorners())
	{
		mcSkin.mcSkinVerts.Add()->Init();
	}

	mcSkin.mcInverseSkinMatricies.ReInit();
	for (i = 0; i < pcSource->mcSkin.mcInverseSkinMatricies.NumElements(); i++)
	{
		mcSkin.mcInverseSkinMatricies.Add(pcSource->mcSkin.mcInverseSkinMatricies.Get(i));
	}
	mcSkin.mapBones.RemoveAll();
	for (i = 0; i < pcSource->mcSkin.mapBones.NumElements(); i++)
	{
		mcSkin.mapBones.Add(pcSource->mcSkin.mapBones.Get(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMesh::AddCorner(float32 x, float32 y, float32 z)
{
	mcPositions.AddPosition(x, y, z);
	mcConnectivity.AddCorner();
	mcSkin.AddCorner();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMesh::AddCorner(SFloat32Vec3* psPosition)
{
	mcPositions.AddPosition(psPosition);
	mcConnectivity.AddCorner();
	mcSkin.AddCorner();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CMFRet CMesh::AddFace(int iCorner1, int iCorner2, int iCorner3)
{
	CMFRet	r;

	r = mcConnectivity.AddFace(iCorner1, iCorner2, iCorner3);
	mcNormals.AddFace(r.miFirstFace, &mcPositions, &mcConnectivity);
	mcUVs.AddFace();
	mcMaterials.AddFace();
	mcColours.AddFace();
	mcSmoothing.AddFace();
	return r;
}


//////////////////////////////////////////////////////////////////////////
//
// Cut between corners 2 and 4, or between 1 and 3 where that's better
// (IsMeshQuadCutFirstToThird).  What's returned says which.
//
//////////////////////////////////////////////////////////////////////////
CMFRet CMesh::AddQuad(int iCorner1, int iCorner2, int iCorner3, int iCorner4)
{
	CMFRet	r1;
	CMFRet	r2;

	if (!IsMeshQuadCutFirstToThird(this, iCorner1, iCorner2, iCorner3, iCorner4))
	{
		r1 = AddFace(iCorner1, iCorner2, iCorner4);
		r1.Repack(0, 1, 3);
		r2 = AddFace(iCorner2, iCorner3, iCorner4);
		r2.Repack(1, 2, 3);
	}
	else
	{
		r1 = AddFace(iCorner1, iCorner2, iCorner3);
		r1.Repack(0, 1, 2);
		r2 = AddFace(iCorner1, iCorner3, iCorner4);
		r2.Repack(0, 2, 3);
	}

	r1.Pack2(r2);
	return r1;
}


//////////////////////////////////////////////////////////////////////////
//
// More than four corners are cut up by CutMeshPolygon, and what's returned
// is overflowed, its faces those from miFirstFace on.
//
//////////////////////////////////////////////////////////////////////////
CMFRet CMesh::AddPolygon(CArrayInt* paiCorners)
{
	CMFRet						r;
	CArrayMeshPolygonCorners	aiPositions;
	CArrayMeshPolygonCorners	aiFaceCorners;
	size						i;
	size						uiNumCorners;
	int32						iFirstFace;

	if (paiCorners->NumElements() < 3)
	{
		r.PackEmpty();
		return r;
	}
	else if (paiCorners->NumElements() == 3)
	{
		return AddFace(paiCorners->GetValue(0), paiCorners->GetValue(1), paiCorners->GetValue(2));
	}
	else if (paiCorners->NumElements() == 4)
	{
		return AddQuad(paiCorners->GetValue(0), paiCorners->GetValue(1), paiCorners->GetValue(2), paiCorners->GetValue(3));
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
		CutMeshPolygon(this, aiPositions.GetData(), (int32)uiNumCorners, &aiFaceCorners);

		iFirstFace = (int32)NumFaces();
		for (i = 0; i < aiFaceCorners.NumElements(); i += NUM_FACE_CORNERS)
		{
			AddFace(aiPositions.GetValue(aiFaceCorners.GetValue(i)), aiPositions.GetValue(aiFaceCorners.GetValue(i + 1)), aiPositions.GetValue(aiFaceCorners.GetValue(i + 2)));
		}
		aiFaceCorners.Kill();
		aiPositions.Kill();

		r.PackOverflow(iFirstFace);
		return r;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each of iNumFaces faces gets its new index, or -1 if it's in paiFaces.
// Returns how many are removed.
//
//////////////////////////////////////////////////////////////////////////
static int MakeNewFaces(CArrayLargeInt* paiNewFace, int iNumFaces, CArrayInt* paiFaces)
{
	size	i;
	int		iFace;
	int		iKept;
	int		iRemoved;

	paiNewFace->ReInit();
	for (iFace = 0; iFace < iNumFaces; iFace++)
	{
		paiNewFace->Add(0);
	}
	for (i = 0; i < paiFaces->NumElements(); i++)
	{
		iFace = paiFaces->GetValue(i);
		if ((iFace >= 0) && (iFace < iNumFaces))
		{
			paiNewFace->SetValue(iFace, -1);
		}
	}

	iKept = 0;
	iRemoved = 0;
	for (iFace = 0; iFace < iNumFaces; iFace++)
	{
		if (paiNewFace->GetValue(iFace) == -1)
		{
			iRemoved++;
		}
		else
		{
			paiNewFace->SetValue(iFace, iKept);
			iKept++;
		}
	}
	return iRemoved;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMesh::RemoveFace(int iFace, CArrayLargeInt* paiNewFace)
{
	CArrayInt	aiFaces;

	aiFaces.Init();
	aiFaces.Add(iFace);
	RemoveFaces(&aiFaces, paiNewFace);
	aiFaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMesh::RemoveFaces(CArrayInt* paiFaces, CArrayLargeInt* paiNewFace)
{
	CArrayLargeInt	aiNewFace;
	CArrayLargeInt*	paiMap;

	aiNewFace.Init();
	paiMap = (paiNewFace != NULL) ? paiNewFace : &aiNewFace;
	if (MakeNewFaces(paiMap, NumFaces(), paiFaces) > 0)
	{
		RemoveFacesAndCorner(paiMap, -1);
	}
	aiNewFace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMesh::RemoveCorner(int iCorner, CArrayLargeInt* paiNewFace)
{
	CArrayLargeInt	aiNewFace;
	CArrayLargeInt*	paiMap;
	CArrayInt		aiFaces;
	int*			piCorners;
	int				iFace;
	int				iNumFaces;

	if ((iCorner < 0) || (iCorner >= NumCorners()))
	{
		return;
	}

	aiFaces.Init();
	iNumFaces = NumFaces();
	for (iFace = 0; iFace < iNumFaces; iFace++)
	{
		piCorners = GetFaceCorners(iFace);
		if ((piCorners[0] == iCorner) || (piCorners[1] == iCorner) || (piCorners[2] == iCorner))
		{
			aiFaces.Add(iFace);
		}
	}

	aiNewFace.Init();
	paiMap = (paiNewFace != NULL) ? paiNewFace : &aiNewFace;
	MakeNewFaces(paiMap, iNumFaces, &aiFaces);
	RemoveFacesAndCorner(paiMap, iCorner);
	aiNewFace.Kill();
	aiFaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every per face detail first, then the connectivity made again from the
// faces kept, then the corner's position and skin, then polygons left in
// pieces split (which needs the new connectivity).
//
//////////////////////////////////////////////////////////////////////////
void CMesh::RemoveFacesAndCorner(CArrayLargeInt* paiNewFace, int iRemovedCorner)
{
	mcNormals.RemoveFaces(paiNewFace);
	mcUVs.RemoveFaces(paiNewFace);
	mcMaterials.RemoveFaces(paiNewFace);
	mcColours.RemoveFaces(paiNewFace);
	mcSmoothing.RemoveFaces(paiNewFace);
	mcPolygons.RemoveFaces(paiNewFace);

	mcConnectivity.Rebuild(paiNewFace, iRemovedCorner);
	if (iRemovedCorner >= 0)
	{
		mcPositions.mcPositions.RemoveAt(iRemovedCorner);
		mcSkin.RemoveCorner(iRemovedCorner);
	}

	mcPolygons.SplitPieces(&mcConnectivity);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMesh::SetPosition(int iPosition, SFloat32Vec3* psPosition)
{
	SFloat32Vec3	sOffset;

	if ((iPosition < 0) || (iPosition >= NumCorners()))
	{
		return;
	}

	sOffset = *psPosition - *GetPosition(iPosition);
	MovePosition(iPosition, &sOffset);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMesh::SetPositions(CArrayInt* paiPositions, SFloat32Vec3* psPosition)
{
	SFloat32Vec3	sOffset;
	int				iFirst;

	if (paiPositions->NumElements() == 0)
	{
		return;
	}
	iFirst = paiPositions->GetValue(0);
	if ((iFirst < 0) || (iFirst >= NumCorners()))
	{
		return;
	}

	sOffset = *psPosition - *GetPosition(iFirst);
	MovePositions(paiPositions, &sOffset);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMesh::MovePosition(int iPosition, SFloat32Vec3* psOffset)
{
	CArrayInt	aiPositions;

	aiPositions.Init();
	aiPositions.Add(iPosition);
	MovePositions(&aiPositions, psOffset);
	aiPositions.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMesh::MovePositions(CArrayInt* paiPositions, SFloat32Vec3* psOffset)
{
	CArrayBit		abMoved;
	SFloat32Vec3*	psPosition;
	size			i;
	int				iPosition;
	int				iNumCorners;

	iNumCorners = NumCorners();
	abMoved.Init();
	abMoved.GrowTo((lsize)iNumCorners);
	abMoved.Zero();
	for (i = 0; i < paiPositions->NumElements(); i++)
	{
		iPosition = paiPositions->GetValue(i);
		if ((iPosition >= 0) && (iPosition < iNumCorners) && !abMoved.Get((lsize)iPosition))
		{
			abMoved.Set((lsize)iPosition, true);
			psPosition = GetPosition(iPosition);
			*psPosition += *psOffset;
		}
	}
	PositionsMoved(&abMoved);
	abMoved.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Puts every position where pasPositions has it, so that each can move by
// its own offset with the faces' normals made again once.  Only the faces of
// those that move change.
//
//////////////////////////////////////////////////////////////////////////
void CMesh::SetAllPositions(SFloat32Vec3* pasPositions)
{
	CArrayBit		abMoved;
	SFloat32Vec3*	psPosition;
	int				i;
	int				iNumCorners;

	iNumCorners = NumCorners();
	abMoved.Init();
	abMoved.GrowTo((lsize)iNumCorners);
	abMoved.Zero();
	for (i = 0; i < iNumCorners; i++)
	{
		psPosition = GetPosition(i);
		if ((psPosition->x != pasPositions[i].x) || (psPosition->y != pasPositions[i].y) || (psPosition->z != pasPositions[i].z))
		{
			abMoved.Set((lsize)i, true);
			*psPosition = pasPositions[i];
		}
	}
	PositionsMoved(&abMoved);
	abMoved.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The flat normals of the faces touching a moved position, and the corner
// normals made from smoothing groups.  Corner normals that came from
// elsewhere (a file) are left as they are.
//
//////////////////////////////////////////////////////////////////////////
void CMesh::PositionsMoved(CArrayBit* pabMoved)
{
	int*	piCorners;
	int		iFace;
	int		iNumFaces;

	if (!mcNormals.InUse())
	{
		return;
	}

	iNumFaces = NumFaces();
	for (iFace = 0; iFace < iNumFaces; iFace++)
	{
		piCorners = GetFaceCorners(iFace);
		if (pabMoved->Get((lsize)piCorners[0]) || pabMoved->Get((lsize)piCorners[1]) || pabMoved->Get((lsize)piCorners[2]))
		{
			mcNormals.UpdateFaceNormal(iFace, &mcPositions, &mcConnectivity);
		}
	}

	if (mcSmoothing.InUse())
	{
		CMeshSmoothGroups::GenerateNormals(this);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The same scale every way leaves each face's normal facing as it did.
//
//////////////////////////////////////////////////////////////////////////
void CMesh::Scale(float32 fScale)
{
	SFloat32Vec3*	psPosition;
	int				i;
	int				iNumCorners;

	iNumCorners = NumCorners();
	for (i = 0; i < iNumCorners; i++)
	{
		psPosition = GetPosition(i);
		psPosition->x *= fScale;
		psPosition->y *= fScale;
		psPosition->z *= fScale;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMesh::AddUV(float32 u, float32 v, size iLayer)
{
	CMeshUVLayer*		pcUVLayer;
	SFloat32Vec2*		psUV;

	pcUVLayer = mcUVs.EnsureLayerExists(iLayer, &mcConnectivity);
	psUV = pcUVLayer->mcUVs.Add();
	psUV->Init(u, v);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMesh::AddNormal(float32 x, float32 y, float32 z)
{
	SFloat32Vec3*	psNormal;

	psNormal = mcNormals.mcNormals.Add();
	psNormal->Init(x, y, z);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMesh::Dump(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CMeshConnectivity* CMesh::GetConnectivity(void) { return &mcConnectivity; }