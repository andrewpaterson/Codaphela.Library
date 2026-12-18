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
#include "MeshFaceTree.h"


//A node still to be split as the tree is built: its faces are iCount from iFirst in the face list.
struct SMeshFaceTreeWork
{
	int	iNode;
	int	iFirst;
	int	iCount;
};


//A node still to be looked at as a ray is picked, and how far along the ray it starts.
struct SMeshFaceTreeVisit
{
	int		iNode;
	float32	fNear;
};


//The faces whose centres are in one of a node's bins, and their boxes'.
struct SMeshFaceTreeBin
{
	SFloat32Bounds	sBounds;
	int				iCount;
};


typedef CArrayLargeTemplate<SMeshFaceTreeWork>	CArrayMeshFaceTreeWork;
typedef CArrayLargeTemplate<SMeshFaceTreeVisit>	CArrayMeshFaceTreeVisit;
typedef CArrayLargeTemplate<SFloat32Bounds>		CArrayMeshFaceTreeBounds;
typedef CArrayLargeTemplate<SFloat32Vec3>		CArrayMeshFaceTreeCentres;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float32 MeshFaceTreeAxis(SFloat32Vec3* ps, int iAxis)
{
	if (iAxis == 0)
	{
		return ps->x;
	}
	else if (iAxis == 1)
	{
		return ps->y;
	}
	return ps->z;
}


//////////////////////////////////////////////////////////////////////////
//
// Half a box's surface area, which is all a cost compares; nothing for an
// empty one.
//
//////////////////////////////////////////////////////////////////////////
static float32 MeshFaceTreeArea(SFloat32Bounds* psBounds)
{
	SFloat32Vec3	sSize;

	if (psBounds->IsEmpty())
	{
		return 0.0f;
	}
	psBounds->GetSize(&sSize);
	return (sSize.x * sSize.y) + (sSize.y * sSize.z) + (sSize.z * sSize.x);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MeshFaceTreeFaceBounds(SFloat32Bounds* psDest, CMesh* pcMesh, SFloat32Vec3* pasPositions, int iFace)
{
	int*	piCorners;

	piCorners = pcMesh->GetFaceCorners(iFace);
	psDest->Init();
	psDest->Add(&pasPositions[piCorners[0]]);
	psDest->Add(&pasPositions[piCorners[1]]);
	psDest->Add(&pasPositions[piCorners[2]]);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SFloat32Vec3* MeshFaceTreePositions(CMesh* pcMesh, SFloat32Vec3* pasPositions)
{
	if (pasPositions != NULL)
	{
		return pasPositions;
	}
	return pcMesh->GetPosition(0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshFaceTree::Init(void)
{
	masNodes.Init();
	maiFaces.Init();
	mfBuiltArea = 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshFaceTree::Kill(void)
{
	maiFaces.Kill();
	masNodes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where along iAxis a node's faces split best, as the bin their centres
// go left of, and what that costs: one for the visit and each side's
// faces weighted by its box's share of the node's.  -1 if no place along
// the axis puts faces on both sides.
//
//////////////////////////////////////////////////////////////////////////
static int MeshFaceTreeBestSplit(SMeshFaceTreeBin* pasBins, float32 fNodeArea, float32* pfCost)
{
	SFloat32Bounds	asRightBounds[MESH_FACE_TREE_BINS];
	int				aiRightCounts[MESH_FACE_TREE_BINS];
	SFloat32Bounds	sLeft;
	float32			fCost;
	int				iLeft;
	int				i;
	int				iBest;

	asRightBounds[MESH_FACE_TREE_BINS - 1] = pasBins[MESH_FACE_TREE_BINS - 1].sBounds;
	aiRightCounts[MESH_FACE_TREE_BINS - 1] = pasBins[MESH_FACE_TREE_BINS - 1].iCount;
	for (i = MESH_FACE_TREE_BINS - 2; i >= 0; i--)
	{
		asRightBounds[i] = asRightBounds[i + 1];
		asRightBounds[i].Add(&pasBins[i].sBounds);
		aiRightCounts[i] = aiRightCounts[i + 1] + pasBins[i].iCount;
	}

	iBest = -1;
	sLeft.Init();
	iLeft = 0;
	for (i = 1; i < MESH_FACE_TREE_BINS; i++)
	{
		sLeft.Add(&pasBins[i - 1].sBounds);
		iLeft += pasBins[i - 1].iCount;
		if ((iLeft == 0) || (aiRightCounts[i] == 0))
		{
			continue;
		}
		fCost = 1.0f + (((MeshFaceTreeArea(&sLeft) * (float32)iLeft) + (MeshFaceTreeArea(&asRightBounds[i]) * (float32)aiRightCounts[i])) / fNodeArea);
		if ((iBest < 0) || (fCost < *pfCost))
		{
			iBest = i;
			*pfCost = fCost;
		}
	}
	return iBest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int MeshFaceTreeBin(float32 fCentre, float32 fMinimum, float32 fScale)
{
	int	iBin;

	iBin = (int)((fCentre - fMinimum) * fScale);
	if (iBin < 0)
	{
		return 0;
	}
	return (iBin >= MESH_FACE_TREE_BINS) ? MESH_FACE_TREE_BINS - 1 : iBin;
}


//////////////////////////////////////////////////////////////////////////
//
// From the root down: a node's faces become a leaf when there are few
// enough and no split costs less than testing them all; otherwise they
// split where it costs least, or in two halves of the list when their
// centres are all in one place.
//
//////////////////////////////////////////////////////////////////////////
void CMeshFaceTree::Build(CMesh* pcMesh, SFloat32Vec3* pasPositions)
{
	CArrayMeshFaceTreeWork		asWork;
	CArrayMeshFaceTreeBounds	asFaceBounds;
	CArrayMeshFaceTreeCentres	asCentres;
	SMeshFaceTreeBin			asBins[MESH_FACE_TREE_BINS];
	SMeshFaceTreeWork			sWork;
	SMeshFaceTreeWork*			psChild;
	SMeshFaceTreeNode*			psNode;
	SFloat32Bounds				sNodeBounds;
	SFloat32Bounds				sCentreBounds;
	SFloat32Bounds*				psFaceBounds;
	SFloat32Vec3*				psCentre;
	SFloat32Vec3*				pasCorners;
	float32						fNodeArea;
	float32						fCost;
	float32						fBestCost;
	float32						fMinimum;
	float32						fExtent;
	float32						fScale;
	int							iNumFaces;
	int							iFace;
	int							i;
	int							iAxis;
	int							iBestAxis;
	int							iBestSplit;
	int							iSplit;
	int							iMiddle;
	int							iSwap;
	int							iLeftNode;
	int*						piFaces;

	masNodes.ReInit();
	maiFaces.ReInit();
	mfBuiltArea = 0.0f;
	iNumFaces = pcMesh->NumFaces();
	if (iNumFaces == 0)
	{
		return;
	}
	pasCorners = MeshFaceTreePositions(pcMesh, pasPositions);

	asFaceBounds.Init();
	asCentres.Init();
	asFaceBounds.Resize(iNumFaces);
	asCentres.Resize(iNumFaces);
	maiFaces.Resize(iNumFaces);
	for (iFace = 0; iFace < iNumFaces; iFace++)
	{
		psFaceBounds = asFaceBounds.Get(iFace);
		MeshFaceTreeFaceBounds(psFaceBounds, pcMesh, pasCorners, iFace);
		psFaceBounds->GetCenter(asCentres.Get(iFace));
		maiFaces.SetValue(iFace, iFace);
	}
	piFaces = maiFaces.GetData();

	asWork.Init();
	masNodes.Add();
	sWork.iNode = 0;
	sWork.iFirst = 0;
	sWork.iCount = iNumFaces;
	asWork.Add(&sWork);
	while (asWork.NumElements() > 0)
	{
		asWork.Pop(&sWork);

		sNodeBounds.Init();
		sCentreBounds.Init();
		for (i = sWork.iFirst; i < sWork.iFirst + sWork.iCount; i++)
		{
			sNodeBounds.Add(asFaceBounds.Get(piFaces[i]));
			sCentreBounds.Add(asCentres.Get(piFaces[i]));
		}
		psNode = masNodes.Get(sWork.iNode);
		psNode->sBounds = sNodeBounds;
		psNode->iFirst = sWork.iFirst;
		psNode->iCount = sWork.iCount;
		if (sWork.iCount == 1)
		{
			continue;
		}

		fNodeArea = MeshFaceTreeArea(&sNodeBounds);
		iBestAxis = -1;
		iBestSplit = -1;
		fBestCost = 0.0f;
		for (iAxis = 0; (iAxis < 3) && (fNodeArea > 0.0f); iAxis++)
		{
			fMinimum = MeshFaceTreeAxis(&sCentreBounds.sMinimum, iAxis);
			fExtent = MeshFaceTreeAxis(&sCentreBounds.sMaximum, iAxis) - fMinimum;
			if (fExtent <= 0.0f)
			{
				continue;
			}
			fScale = (float32)MESH_FACE_TREE_BINS / fExtent;
			for (i = 0; i < MESH_FACE_TREE_BINS; i++)
			{
				asBins[i].sBounds.Init();
				asBins[i].iCount = 0;
			}
			for (i = sWork.iFirst; i < sWork.iFirst + sWork.iCount; i++)
			{
				psCentre = asCentres.Get(piFaces[i]);
				iSplit = MeshFaceTreeBin(MeshFaceTreeAxis(psCentre, iAxis), fMinimum, fScale);
				asBins[iSplit].sBounds.Add(asFaceBounds.Get(piFaces[i]));
				asBins[iSplit].iCount++;
			}
			iSplit = MeshFaceTreeBestSplit(asBins, fNodeArea, &fCost);
			if ((iSplit >= 0) && ((iBestAxis < 0) || (fCost < fBestCost)))
			{
				iBestAxis = iAxis;
				iBestSplit = iSplit;
				fBestCost = fCost;
			}
		}

		if ((sWork.iCount <= MESH_FACE_TREE_LEAF_FACES) && ((iBestAxis < 0) || (fBestCost >= (float32)sWork.iCount)))
		{
			continue;
		}

		iMiddle = sWork.iFirst + (sWork.iCount / 2);
		if (iBestAxis >= 0)
		{
			fMinimum = MeshFaceTreeAxis(&sCentreBounds.sMinimum, iBestAxis);
			fScale = (float32)MESH_FACE_TREE_BINS / (MeshFaceTreeAxis(&sCentreBounds.sMaximum, iBestAxis) - fMinimum);
			iMiddle = sWork.iFirst;
			for (i = sWork.iFirst; i < sWork.iFirst + sWork.iCount; i++)
			{
				if (MeshFaceTreeBin(MeshFaceTreeAxis(asCentres.Get(piFaces[i]), iBestAxis), fMinimum, fScale) < iBestSplit)
				{
					iSwap = piFaces[i];
					piFaces[i] = piFaces[iMiddle];
					piFaces[iMiddle] = iSwap;
					iMiddle++;
				}
			}
		}

		iLeftNode = (int)masNodes.NumElements();
		masNodes.Add();
		masNodes.Add();
		psNode = masNodes.Get(sWork.iNode);
		psNode->iFirst = iLeftNode;
		psNode->iCount = 0;

		psChild = asWork.Add();
		psChild->iNode = iLeftNode + 1;
		psChild->iFirst = iMiddle;
		psChild->iCount = sWork.iFirst + sWork.iCount - iMiddle;
		psChild = asWork.Add();
		psChild->iNode = iLeftNode;
		psChild->iFirst = sWork.iFirst;
		psChild->iCount = iMiddle - sWork.iFirst;
	}

	asWork.Kill();
	asCentres.Kill();
	asFaceBounds.Kill();
	mfBuiltArea = SummedArea();
}


//////////////////////////////////////////////////////////////////////////
//
// Children come after their parent, so going down the nodes from the last
// refits every child before its parent.  Returns the summed area.
//
//////////////////////////////////////////////////////////////////////////
float32 CMeshFaceTree::Refit(CMesh* pcMesh, SFloat32Vec3* pasPositions)
{
	SMeshFaceTreeNode*	psNode;
	SFloat32Bounds		sFace;
	SFloat32Vec3*		pasCorners;
	int*				piFaces;
	int					iNode;
	int					i;

	if (masNodes.NumElements() == 0)
	{
		return 0.0f;
	}
	pasCorners = MeshFaceTreePositions(pcMesh, pasPositions);
	piFaces = maiFaces.GetData();
	for (iNode = (int)masNodes.NumElements() - 1; iNode >= 0; iNode--)
	{
		psNode = masNodes.Get(iNode);
		psNode->sBounds.Init();
		if (psNode->iCount > 0)
		{
			for (i = psNode->iFirst; i < psNode->iFirst + psNode->iCount; i++)
			{
				MeshFaceTreeFaceBounds(&sFace, pcMesh, pasCorners, piFaces[i]);
				psNode->sBounds.Add(&sFace);
			}
		}
		else
		{
			psNode->sBounds.Add(&masNodes.Get(psNode->iFirst)->sBounds);
			psNode->sBounds.Add(&masNodes.Get(psNode->iFirst + 1)->sBounds);
		}
	}
	return SummedArea();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMeshFaceTree::Pick(SFloat32Ray* psRay, CMesh* pcMesh, SFloat32Vec3* pasPositions, float32 fFar, bool bBackFaces, bool bMirrored, SMeshFaceTreeHit* psHit, SMeshFaceTreeCounts* psCounts)
{
	CArrayMeshFaceTreeVisit	asVisits;
	SMeshFaceTreeVisit		sVisit;
	SMeshFaceTreeVisit		sNearer;
	SMeshFaceTreeVisit		sFurther;
	SMeshFaceTreeNode*		psNode;
	SFloat32RayHit			sHit;
	SFloat32Vec3*			pasCorners;
	int*					piFaces;
	int*					piCorners;
	float32					fBest;
	float32					fSwap;
	float32					fNear;
	bool					bFound;
	bool					bMet;
	bool					bNearer;
	bool					bFurther;
	int						i;
	int						iFace;

	if ((masNodes.NumElements() == 0) || !psRay->MeetBounds(&masNodes.Get(0)->sBounds, fFar, &fNear))
	{
		return false;
	}
	pasCorners = MeshFaceTreePositions(pcMesh, pasPositions);
	piFaces = maiFaces.GetData();
	fBest = fFar;
	bFound = false;

	asVisits.Init();
	sVisit.iNode = 0;
	sVisit.fNear = fNear;
	asVisits.Add(&sVisit);
	while (asVisits.NumElements() > 0)
	{
		asVisits.Pop(&sVisit);
		if (sVisit.fNear > fBest)
		{
			continue;
		}
		if (psCounts)
		{
			psCounts->uiNodes++;
		}

		psNode = masNodes.Get(sVisit.iNode);
		if (psNode->iCount > 0)
		{
			for (i = psNode->iFirst; i < psNode->iFirst + psNode->iCount; i++)
			{
				iFace = piFaces[i];
				piCorners = pcMesh->GetFaceCorners(iFace);
				if (psCounts)
				{
					psCounts->uiFaces++;
				}
				if (bMirrored)
				{
					bMet = psRay->MeetTriangle(&pasCorners[piCorners[0]], &pasCorners[piCorners[2]], &pasCorners[piCorners[1]], fBest, bBackFaces, &sHit);
					fSwap = sHit.fU;
					sHit.fU = sHit.fV;
					sHit.fV = fSwap;
				}
				else
				{
					bMet = psRay->MeetTriangle(&pasCorners[piCorners[0]], &pasCorners[piCorners[1]], &pasCorners[piCorners[2]], fBest, bBackFaces, &sHit);
				}
				if (bMet && (!bFound || (sHit.fDistance < fBest)))
				{
					fBest = sHit.fDistance;
					psHit->sHit = sHit;
					psHit->iFace = iFace;
					bFound = true;
				}
			}
		}
		else
		{
			sNearer.iNode = psNode->iFirst;
			sFurther.iNode = psNode->iFirst + 1;
			bNearer = psRay->MeetBounds(&masNodes.Get(sNearer.iNode)->sBounds, fBest, &sNearer.fNear);
			bFurther = psRay->MeetBounds(&masNodes.Get(sFurther.iNode)->sBounds, fBest, &sFurther.fNear);
			if (bNearer && bFurther)
			{
				if (sFurther.fNear < sNearer.fNear)
				{
					sVisit = sNearer;
					sNearer = sFurther;
					sFurther = sVisit;
				}
				asVisits.Add(&sFurther);
				asVisits.Add(&sNearer);
			}
			else if (bNearer)
			{
				asVisits.Add(&sNearer);
			}
			else if (bFurther)
			{
				asVisits.Add(&sFurther);
			}
		}
	}
	asVisits.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMeshFaceTree::IsEmpty(void)
{
	return masNodes.NumElements() == 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CMeshFaceTree::NumNodes(void)
{
	return masNodes.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float32 CMeshFaceTree::BuiltArea(void)
{
	return mfBuiltArea;
}


//////////////////////////////////////////////////////////////////////////
//
// The nodes' boxes' surface areas added up (halved, as a cost compares).
//
//////////////////////////////////////////////////////////////////////////
float32 CMeshFaceTree::SummedArea(void)
{
	float32	fArea;
	size	u;

	fArea = 0.0f;
	for (u = 0; u < masNodes.NumElements(); u++)
	{
		fArea += MeshFaceTreeArea(&masNodes.Get(u)->sBounds);
	}
	return fArea;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshFaceTree::GetBounds(SFloat32Bounds* psDest)
{
	if (masNodes.NumElements() == 0)
	{
		psDest->Init();
		return;
	}
	*psDest = masNodes.Get(0)->sBounds;
}
