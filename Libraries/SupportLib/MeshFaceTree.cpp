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
#include "BaseLib/Float32Triangle.h"
#include "MeshFaceTree.h"


//A node still to be split as the tree is built: its faces are iCount from iFirst in the face list.
struct SMeshFaceTreeWork
{
	int	iNode;
	int	iFirst;
	int	iCount;
};


//A node still to be looked at as a ray is picked, and how far along the ray it starts; or as the nearest place is found, and how far its
//box is.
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


//What building a tree works from: each face's box and its centre, by face, and the tree's face list as it is ordered; and the
//node being split, its faces' box and their centres'.
struct SMeshFaceTreeBuild
{
	CArrayMeshFaceTreeBounds	asFaceBounds;
	CArrayMeshFaceTreeCentres	asCentres;
	int*						piFaces;
	SMeshFaceTreeWork			sWork;
	SFloat32Bounds				sNodeBounds;
	SFloat32Bounds				sCentreBounds;
};


//Where a node's faces split best: along iAxis, those whose centres are in a bin before iSplit to the left, costing fCost.  An
//iAxis of -1 is no split that puts faces on both sides.
struct SMeshFaceTreeSplit
{
	int		iAxis;
	int		iSplit;
	float32	fCost;
};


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
// Each face's box and centre, and the face list in the faces' order.
//
//////////////////////////////////////////////////////////////////////////
static void MeshFaceTreeStartBuild(SMeshFaceTreeBuild* psBuild, CArrayLargeInt* paiFaces, CMesh* pcMesh, SFloat32Vec3* pasCorners)
{
	SFloat32Bounds*	psFaceBounds;
	int				iNumFaces;
	int				iFace;

	iNumFaces = pcMesh->NumFaces();
	psBuild->asFaceBounds.Init();
	psBuild->asCentres.Init();
	psBuild->asFaceBounds.Resize(iNumFaces);
	psBuild->asCentres.Resize(iNumFaces);
	paiFaces->Resize(iNumFaces);
	for (iFace = 0; iFace < iNumFaces; iFace++)
	{
		psFaceBounds = psBuild->asFaceBounds.Get(iFace);
		MeshFaceTreeFaceBounds(psFaceBounds, pcMesh, pasCorners, iFace);
		psFaceBounds->GetCenter(psBuild->asCentres.Get(iFace));
		paiFaces->SetValue(iFace, iFace);
	}
	psBuild->piFaces = paiFaces->GetData();
}


//////////////////////////////////////////////////////////////////////////
//
// The box of the node's faces and the box of their centres.
//
//////////////////////////////////////////////////////////////////////////
static void MeshFaceTreeNodeBounds(SMeshFaceTreeBuild* psBuild)
{
	int	i;

	psBuild->sNodeBounds.Init();
	psBuild->sCentreBounds.Init();
	for (i = psBuild->sWork.iFirst; i < psBuild->sWork.iFirst + psBuild->sWork.iCount; i++)
	{
		psBuild->sNodeBounds.Add(psBuild->asFaceBounds.Get(psBuild->piFaces[i]));
		psBuild->sCentreBounds.Add(psBuild->asCentres.Get(psBuild->piFaces[i]));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The bin along iAxis that a node's face's centre is in, its centres'
// box cut into MESH_FACE_TREE_BINS.  fScale is the bins over the box's
// length.
//
//////////////////////////////////////////////////////////////////////////
static int MeshFaceTreeFaceBin(SMeshFaceTreeBuild* psBuild, int iFace, int iAxis, float32 fScale)
{
	return MeshFaceTreeBin(Float32Vec3Axis(psBuild->asCentres.Get(iFace), iAxis), Float32Vec3Axis(&psBuild->sCentreBounds.sMinimum, iAxis), fScale);
}


//////////////////////////////////////////////////////////////////////////
//
// The cheapest split of the node's faces along any axis, their centres
// binned along each.  None for a node with no area, or whose centres are
// all in one place.
//
//////////////////////////////////////////////////////////////////////////
static void MeshFaceTreeChooseSplit(SMeshFaceTreeBuild* psBuild, SMeshFaceTreeSplit* psSplit)
{
	SMeshFaceTreeBin	asBins[MESH_FACE_TREE_BINS];
	float32				fNodeArea;
	float32				fExtent;
	float32				fScale;
	float32				fCost;
	int					iAxis;
	int					iSplit;
	int					iFace;
	int					i;

	psSplit->iAxis = -1;
	psSplit->iSplit = -1;
	psSplit->fCost = 0.0f;
	fNodeArea = MeshFaceTreeArea(&psBuild->sNodeBounds);
	for (iAxis = 0; (iAxis < 3) && (fNodeArea > 0.0f); iAxis++)
	{
		fExtent = Float32Vec3Axis(&psBuild->sCentreBounds.sMaximum, iAxis) - Float32Vec3Axis(&psBuild->sCentreBounds.sMinimum, iAxis);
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
		for (i = psBuild->sWork.iFirst; i < psBuild->sWork.iFirst + psBuild->sWork.iCount; i++)
		{
			iFace = psBuild->piFaces[i];
			iSplit = MeshFaceTreeFaceBin(psBuild, iFace, iAxis, fScale);
			asBins[iSplit].sBounds.Add(psBuild->asFaceBounds.Get(iFace));
			asBins[iSplit].iCount++;
		}
		iSplit = MeshFaceTreeBestSplit(asBins, fNodeArea, &fCost);
		if ((iSplit >= 0) && ((psSplit->iAxis < 0) || (fCost < psSplit->fCost)))
		{
			psSplit->iAxis = iAxis;
			psSplit->iSplit = iSplit;
			psSplit->fCost = fCost;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Orders the node's faces with those left of the split first, and returns
// where the right ones start; halves the list for no split.
//
//////////////////////////////////////////////////////////////////////////
static int MeshFaceTreePartition(SMeshFaceTreeBuild* psBuild, SMeshFaceTreeSplit* psSplit)
{
	float32	fScale;
	int		iMiddle;
	int		iSwap;
	int		i;
	int*	piFaces;

	if (psSplit->iAxis < 0)
	{
		return psBuild->sWork.iFirst + (psBuild->sWork.iCount / 2);
	}

	piFaces = psBuild->piFaces;
	fScale = (float32)MESH_FACE_TREE_BINS / (Float32Vec3Axis(&psBuild->sCentreBounds.sMaximum, psSplit->iAxis) - Float32Vec3Axis(&psBuild->sCentreBounds.sMinimum, psSplit->iAxis));
	iMiddle = psBuild->sWork.iFirst;
	for (i = psBuild->sWork.iFirst; i < psBuild->sWork.iFirst + psBuild->sWork.iCount; i++)
	{
		if (MeshFaceTreeFaceBin(psBuild, piFaces[i], psSplit->iAxis, fScale) < psSplit->iSplit)
		{
			iSwap = piFaces[i];
			piFaces[i] = piFaces[iMiddle];
			piFaces[iMiddle] = iSwap;
			iMiddle++;
		}
	}
	return iMiddle;
}


//////////////////////////////////////////////////////////////////////////
//
// From the root down: a node's faces become a leaf when there are few
// enough and no split costs less than testing them all; otherwise they
// split where it costs least, or in two halves of the list when their
// centres are all in one place.  The two children are added to the work
// left last, so the left is split next.
//
//////////////////////////////////////////////////////////////////////////
void CMeshFaceTree::Build(CMesh* pcMesh, SFloat32Vec3* pasPositions)
{
	CArrayMeshFaceTreeWork	asWork;
	SMeshFaceTreeBuild		sBuild;
	SMeshFaceTreeSplit		sSplit;
	SMeshFaceTreeWork*		psChild;
	SMeshFaceTreeNode*		psNode;
	int						iMiddle;
	int						iLeftNode;

	masNodes.ReInit();
	maiFaces.ReInit();
	mfBuiltArea = 0.0f;
	if (pcMesh->NumFaces() == 0)
	{
		return;
	}
	MeshFaceTreeStartBuild(&sBuild, &maiFaces, pcMesh, MeshFaceTreePositions(pcMesh, pasPositions));

	asWork.Init();
	masNodes.Add();
	psChild = asWork.Add();
	psChild->iNode = 0;
	psChild->iFirst = 0;
	psChild->iCount = pcMesh->NumFaces();
	while (asWork.NumElements() > 0)
	{
		asWork.Pop(&sBuild.sWork);
		MeshFaceTreeNodeBounds(&sBuild);
		psNode = masNodes.Get(sBuild.sWork.iNode);
		psNode->sBounds = sBuild.sNodeBounds;
		psNode->iFirst = sBuild.sWork.iFirst;
		psNode->iCount = sBuild.sWork.iCount;
		if (sBuild.sWork.iCount == 1)
		{
			continue;
		}

		MeshFaceTreeChooseSplit(&sBuild, &sSplit);
		if ((sBuild.sWork.iCount <= MESH_FACE_TREE_LEAF_FACES) && ((sSplit.iAxis < 0) || (sSplit.fCost >= (float32)sBuild.sWork.iCount)))
		{
			continue;
		}
		iMiddle = MeshFaceTreePartition(&sBuild, &sSplit);

		iLeftNode = (int)masNodes.NumElements();
		masNodes.Add();
		masNodes.Add();
		psNode = masNodes.Get(sBuild.sWork.iNode);
		psNode->iFirst = iLeftNode;
		psNode->iCount = 0;

		psChild = asWork.Add();
		psChild->iNode = iLeftNode + 1;
		psChild->iFirst = iMiddle;
		psChild->iCount = sBuild.sWork.iFirst + sBuild.sWork.iCount - iMiddle;
		psChild = asWork.Add();
		psChild->iNode = iLeftNode;
		psChild->iFirst = sBuild.sWork.iFirst;
		psChild->iCount = iMiddle - sBuild.sWork.iFirst;
	}

	asWork.Kill();
	sBuild.asCentres.Kill();
	sBuild.asFaceBounds.Kill();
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

	if (IsEmpty())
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
bool CMeshFaceTree::RefitOrRebuild(CMesh* pcMesh, SFloat32Vec3* pasPositions)
{
	if (Refit(pcMesh, pasPositions) <= mfBuiltArea * MESH_FACE_TREE_REBUILD)
	{
		return false;
	}
	Build(pcMesh, pasPositions);
	return true;
}


static bool MeshFaceTreeTwoSided(SMeshFaceTreeQuery* psQuery, CMesh* pcMesh, int iFace)
{
	int		iMaterial;

	if ((psQuery->paiTwoSided == NULL) || !pcMesh->mcMaterials.InUse())
	{
		return false;
	}
	iMaterial = pcMesh->mcMaterials.mcFaces.GetValue(iFace);
	return (iMaterial >= 0) && ((size)iMaterial < psQuery->paiTwoSided->NumElements()) && (psQuery->paiTwoSided->GetValue(iMaterial) != 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMeshFaceTree::Pick(SMeshFaceTreeQuery* psQuery, CMesh* pcMesh, SFloat32Vec3* pasPositions, SMeshFaceTreeHit* psHit, SMeshFaceTreeCounts* psCounts)
{
	CArrayMeshFaceTreeVisit	asVisits;
	SMeshFaceTreeVisit		sVisit;
	SMeshFaceTreeVisit		sNearer;
	SMeshFaceTreeVisit		sFurther;
	SMeshFaceTreeNode*		psNode;
	SFloat32RayHit			sHit;
	SFloat32Ray*			psRay;
	SFloat32Vec3*			pasCorners;
	int*					piFaces;
	int*					piCorners;
	float32					fBest;
	float32					fNear;
	bool					bFound;
	bool					bNearer;
	bool					bFurther;
	int						i;
	int						iFace;

	psRay = psQuery->psRay;
	if (IsEmpty() || !psRay->MeetBounds(&masNodes.Get(0)->sBounds, psQuery->fFar, &fNear))
	{
		return false;
	}
	pasCorners = MeshFaceTreePositions(pcMesh, pasPositions);
	piFaces = maiFaces.GetData();
	fBest = psQuery->fFar;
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
				if (psRay->MeetTriangle(&pasCorners[piCorners[0]], &pasCorners[piCorners[1]], &pasCorners[piCorners[2]], fBest, psQuery->bBackFaces || MeshFaceTreeTwoSided(psQuery, pcMesh, iFace), &sHit) && (!bFound || (sHit.fDistance < fBest)))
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
// A node further from the point than the best place so far is passed over,
// and the nearer child is looked at first, as a pick does.
//
//////////////////////////////////////////////////////////////////////////
bool CMeshFaceTree::Nearest(SFloat32Vec3* psPoint, float32 fWithin, CMesh* pcMesh, SFloat32Vec3* pasPositions, SMeshFaceTreeNearest* psNearest, SMeshFaceTreeCounts* psCounts)
{
	CArrayMeshFaceTreeVisit	asVisits;
	SMeshFaceTreeVisit		sVisit;
	SMeshFaceTreeVisit		sOther;
	SMeshFaceTreeNode*		psNode;
	SFloat32Triangle		sTriangle;
	SFloat32Vec3			sOn;
	SFloat32Vec3			sOffset;
	SFloat32Vec3*			pasCorners;
	int*					piCorners;
	float32					fDistance;
	int						i;
	bool					bFound;

	if (IsEmpty())
	{
		return false;
	}
	pasCorners = MeshFaceTreePositions(pcMesh, pasPositions);
	psNearest->fDistance = fWithin;
	bFound = false;

	asVisits.Init();
	sVisit.iNode = 0;
	sVisit.fNear = masNodes.Get(0)->sBounds.Distance(psPoint);
	asVisits.Add(&sVisit);
	while (asVisits.NumElements() > 0)
	{
		asVisits.Pop(&sVisit);
		if (sVisit.fNear > psNearest->fDistance)
		{
			continue;
		}
		if (psCounts)
		{
			psCounts->uiNodes++;
		}

		psNode = masNodes.Get(sVisit.iNode);
		for (i = psNode->iFirst; i < psNode->iFirst + psNode->iCount; i++)
		{
			piCorners = pcMesh->GetFaceCorners(maiFaces.GetValue(i));
			if (psCounts)
			{
				psCounts->uiFaces++;
			}
			sTriangle.Init(&pasCorners[piCorners[0]], &pasCorners[piCorners[1]], &pasCorners[piCorners[2]]);
			sTriangle.ClosestPoint(&sOn, psPoint);
			Float32Vec3Subtract(&sOffset, psPoint, &sOn);
			fDistance = (float32)sOffset.Magnitude();
			if ((fDistance < psNearest->fDistance) || (!bFound && (fDistance == psNearest->fDistance)))
			{
				psNearest->sPoint = sOn;
				psNearest->fDistance = fDistance;
				psNearest->iFace = maiFaces.GetValue(i);
				bFound = true;
			}
		}
		if (psNode->iCount == 0)
		{
			sVisit.iNode = psNode->iFirst;
			sVisit.fNear = masNodes.Get(sVisit.iNode)->sBounds.Distance(psPoint);
			sOther.iNode = psNode->iFirst + 1;
			sOther.fNear = masNodes.Get(sOther.iNode)->sBounds.Distance(psPoint);
			asVisits.Add((sOther.fNear < sVisit.fNear) ? &sVisit : &sOther);
			asVisits.Add((sOther.fNear < sVisit.fNear) ? &sOther : &sVisit);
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
	if (IsEmpty())
	{
		psDest->Init();
		return;
	}
	*psDest = masNodes.Get(0)->sBounds;
}
