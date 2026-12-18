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
#include <stdlib.h>
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayFloat64.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "BaseLib/HashMapTemplate.h"
#include "BaseLib/Numbers.h"
#include "StandardLib/Objects.h"
#include "MeshCornerMerge.h"


//CMeshCornerMerge's parameter: a cell half a percent of the size.
static const SMeshModifierParameter gasMeshCornerMergeParameters[] =
{
	{ "Cell size",	MMPK_Float,	MMPU_Distance,	0.0,	0.05,	0.005,	NULL,	0 },
};


//A normal's axes are each split into this many divisions, and normals in the same ones merge.
#define MESH_CORNER_MERGE_NORMAL_DIVISIONS	5

//How a cell is found in a 64 bit key: this many bits for each axis and the rest for its colour.
#define MESH_CORNER_MERGE_AXIS_BITS			18
#define MESH_CORNER_MERGE_MAX_AXIS_CELLS	((int32)1 << MESH_CORNER_MERGE_AXIS_BITS)

//Colours that keep to themselves: as many as fit in a cell's key.  Any more share the last.
#define MESH_CORNER_MERGE_MAX_COLOURS		1024


struct SMeshCornerMergeCell
{
	float64	fX;
	float64	fY;
	float64	fZ;
	int		iCount;
};


struct SMeshCornerMergeNormal
{
	float64	fX;
	float64	fY;
	float64	fZ;
};


//A face as it will be compared.  Its corners start from the smallest so it is the same whichever it started from.
struct SMeshCornerMergeFace
{
	int		aiCell[NUM_FACE_CORNERS];
	uint32	uiColour;
	int		iFace;
};


typedef CArrayTemplate<SMeshCornerMergeCell>	CArrayMeshCornerMergeCell;
typedef CArrayTemplate<SMeshCornerMergeNormal>	CArrayMeshCornerMergeNormal;
typedef CArrayTemplate<SMeshCornerMergeFace>	CArrayMeshCornerMergeFace;
typedef CHashMapTemplate<int64, int>			CMapMeshCornerMergeKey;


//What's known about a mesh as its corners are merged.
struct SMeshCornerMerge
{
	CMesh*						pcMesh;
	bool						bNormals;
	bool						bColours;

	SFloat32Vec3				sMin;
	float64						fCellSize;

	CMapMeshCornerMergeKey		cColours;
	CMapMeshCornerMergeKey		cCells;
	CMapMeshCornerMergeKey		cNormals;

	CArrayMeshCornerMergeCell	asCells;
	CArrayMeshCornerMergeNormal	asNormals;
	CArrayInt					aiCornerCells;	//The cell of each of the mesh's corners, -1 if it isn't used.
	CArrayInt					aiFaceNormals;	//The merged normal of each corner of each face.
	CArrayInt					aiKeptFaces;	//Whether each face stays.
	int							iNumKept;

	CArrayFloat32Vec3			asRebuildCorners;	//What BuildFromFaces makes the new mesh of (SMeshRebuild).
	CArrayInt					aiRebuildFaceCorners;
	CArrayLargeFloat32Vec3		asRebuildNormals;
	CArrayMeshFaceNormal		asRebuildNormalFaces;
	CArrayMeshSkinVert			acRebuildSkinVerts;
};


//////////////////////////////////////////////////////////////////////////
//
// The value of iKey, which is iNew if it wasn't in the map.
//
//////////////////////////////////////////////////////////////////////////
static int MeshCornerMergeFind(CMapMeshCornerMergeKey* pcMap, int64 iKey, int iNew)
{
	int*	piValue;
	bool	bAdded;

	piValue = pcMap->FindOrAdd(&iKey, &bAdded);
	if (bAdded)
	{
		*piValue = iNew;
	}
	return *piValue;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MeshCornerMergeInit(SMeshCornerMerge* ps, CMesh* pcMesh, float32 fCellSize)
{
	SFloat32Vec3*	psPosition;
	SFloat32Vec3	sMax;
	float32			fExtent;
	int				i;
	int				iNumCorners;

	ps->pcMesh = pcMesh;
	ps->bNormals = pcMesh->mcNormals.InUse();
	ps->bColours = pcMesh->mcColours.InUse();

	ps->cColours.Init();
	ps->cCells.Init();
	ps->cNormals.Init();
	ps->asCells.Init();
	ps->asNormals.Init();
	ps->aiCornerCells.Init();
	ps->aiFaceNormals.Init();
	ps->aiKeptFaces.Init();
	ps->iNumKept = 0;
	ps->asRebuildCorners.Init();
	ps->aiRebuildFaceCorners.Init();
	ps->asRebuildNormals.Init();
	ps->asRebuildNormalFaces.Init();
	ps->acRebuildSkinVerts.Init();

	iNumCorners = pcMesh->NumCorners();
	ps->aiCornerCells.Resize(iNumCorners);
	ps->aiCornerCells.SetArrayValues(-1);

	ps->sMin = *pcMesh->GetPosition(0);
	sMax = ps->sMin;
	for (i = 1; i < iNumCorners; i++)
	{
		psPosition = pcMesh->GetPosition(i);
		ps->sMin.x = (psPosition->x < ps->sMin.x) ? psPosition->x : ps->sMin.x;
		ps->sMin.y = (psPosition->y < ps->sMin.y) ? psPosition->y : ps->sMin.y;
		ps->sMin.z = (psPosition->z < ps->sMin.z) ? psPosition->z : ps->sMin.z;
		sMax.x = (psPosition->x > sMax.x) ? psPosition->x : sMax.x;
		sMax.y = (psPosition->y > sMax.y) ? psPosition->y : sMax.y;
		sMax.z = (psPosition->z > sMax.z) ? psPosition->z : sMax.z;
	}

	//A mesh too big for its cells to fit in a key gets bigger ones, rather than far apart corners merging.
	fExtent = sMax.x - ps->sMin.x;
	fExtent = (sMax.y - ps->sMin.y > fExtent) ? sMax.y - ps->sMin.y : fExtent;
	fExtent = (sMax.z - ps->sMin.z > fExtent) ? sMax.z - ps->sMin.z : fExtent;
	ps->fCellSize = fCellSize;
	if ((float64)fExtent / ps->fCellSize >= MESH_CORNER_MERGE_MAX_AXIS_CELLS)
	{
		ps->fCellSize = (float64)fExtent / (MESH_CORNER_MERGE_MAX_AXIS_CELLS - 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MeshCornerMergeKill(SMeshCornerMerge* ps)
{
	size	u;

	for (u = 0; u < ps->acRebuildSkinVerts.NumElements(); u++)
	{
		ps->acRebuildSkinVerts.Get(u)->Kill();
	}
	ps->acRebuildSkinVerts.Kill();
	ps->asRebuildNormalFaces.Kill();
	ps->asRebuildNormals.Kill();
	ps->aiRebuildFaceCorners.Kill();
	ps->asRebuildCorners.Kill();
	ps->aiKeptFaces.Kill();
	ps->aiFaceNormals.Kill();
	ps->aiCornerCells.Kill();
	ps->asNormals.Kill();
	ps->asCells.Kill();
	ps->cNormals.Kill();
	ps->cCells.Kill();
	ps->cColours.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A face with no colour isn't the colour of any value of uiColour.
//
//////////////////////////////////////////////////////////////////////////
static int64 MeshCornerMergeFaceColour(SMeshCornerMerge* ps, int iFace)
{
	int	iColour;

	if (!ps->bColours)
	{
		return -1;
	}
	iColour = ps->pcMesh->mcColours.mcFaces.Get(iFace)->aiCornerColours[0];
	if (iColour < 0)
	{
		return -1;
	}
	return (int64)(uint32)ps->pcMesh->mcColours.mcColours.GetValue(iColour);
}


//////////////////////////////////////////////////////////////////////////
//
// The cell of a corner, which takes the colour of the first face to use it:
// a shape's faces have one colour, and don't share corners with another's.
//
//////////////////////////////////////////////////////////////////////////
static int MeshCornerMergeCornerCell(SMeshCornerMerge* ps, int iCorner, int iFace)
{
	SFloat32Vec3*			psPosition;
	SMeshCornerMergeCell*	psCell;
	int*					piCell;
	int						iColour;
	int						iCell;
	int						iNumColours;
	int						iNumCells;
	uint64					uiKey;

	piCell = ps->aiCornerCells.Get(iCorner);
	if (*piCell >= 0)
	{
		return *piCell;
	}

	iNumColours = (int)ps->cColours.NumElements();
	iColour = (iNumColours < MESH_CORNER_MERGE_MAX_COLOURS - 1) ? iNumColours : MESH_CORNER_MERGE_MAX_COLOURS - 1;
	iColour = MeshCornerMergeFind(&ps->cColours, MeshCornerMergeFaceColour(ps, iFace), iColour);

	psPosition = ps->pcMesh->GetPosition(iCorner);
	uiKey = (uint64)(((float64)psPosition->x - ps->sMin.x) / ps->fCellSize);
	uiKey |= (uint64)(((float64)psPosition->y - ps->sMin.y) / ps->fCellSize) << MESH_CORNER_MERGE_AXIS_BITS;
	uiKey |= (uint64)(((float64)psPosition->z - ps->sMin.z) / ps->fCellSize) << (MESH_CORNER_MERGE_AXIS_BITS * 2);
	uiKey |= (uint64)iColour << (MESH_CORNER_MERGE_AXIS_BITS * 3);

	iNumCells = (int)ps->asCells.NumElements();
	iCell = MeshCornerMergeFind(&ps->cCells, (int64)uiKey, iNumCells);
	if (iCell == iNumCells)
	{
		psCell = ps->asCells.Add();
		psCell->fX = 0.0;
		psCell->fY = 0.0;
		psCell->fZ = 0.0;
		psCell->iCount = 0;
	}

	psCell = ps->asCells.Get(iCell);
	psCell->fX += psPosition->x;
	psCell->fY += psPosition->y;
	psCell->fZ += psPosition->z;
	psCell->iCount++;

	*piCell = iCell;
	return iCell;
}


//////////////////////////////////////////////////////////////////////////
//
// Which division a part of a unit normal is in.
//
//////////////////////////////////////////////////////////////////////////
static uint64 MeshCornerMergeNormalDivision(float32 fPart)
{
	int	iDivision;

	iDivision = (int)floorf((fPart + 1.0f) * MESH_CORNER_MERGE_NORMAL_DIVISIONS * 0.5f);
	if (iDivision < 0)
	{
		return 0;
	}
	return (iDivision >= MESH_CORNER_MERGE_NORMAL_DIVISIONS) ? MESH_CORNER_MERGE_NORMAL_DIVISIONS - 1 : (uint64)iDivision;
}


//////////////////////////////////////////////////////////////////////////
//
// The merged normal of one corner of a face.
//
//////////////////////////////////////////////////////////////////////////
static int MeshCornerMergeCornerNormal(SMeshCornerMerge* ps, int iCell, int iFace, int iFaceCorner)
{
	SMeshNormalFace*		psNormalFace;
	SFloat32Vec3*			psNormal;
	SMeshCornerMergeNormal*	psMerged;
	int						iNormal;
	int						iNumNormals;
	int						iMerged;
	uint64					uiKey;

	psNormalFace = ps->pcMesh->mcNormals.mcFaces.Get(iFace);
	iNormal = psNormalFace->aiCornerNormals[iFaceCorner];
	if (iNormal < 0)
	{
		iNormal = psNormalFace->iFaceNormal;
	}
	psNormal = ps->pcMesh->mcNormals.mcNormals.Get(iNormal);

	uiKey = (uint64)(uint32)iCell << 12;
	uiKey |= MeshCornerMergeNormalDivision(psNormal->x);
	uiKey |= MeshCornerMergeNormalDivision(psNormal->y) << 4;
	uiKey |= MeshCornerMergeNormalDivision(psNormal->z) << 8;

	iNumNormals = (int)ps->asNormals.NumElements();
	iMerged = MeshCornerMergeFind(&ps->cNormals, (int64)uiKey, iNumNormals);
	if (iMerged == iNumNormals)
	{
		psMerged = ps->asNormals.Add();
		psMerged->fX = 0.0;
		psMerged->fY = 0.0;
		psMerged->fZ = 0.0;
	}

	psMerged = ps->asNormals.Get(iMerged);
	psMerged->fX += psNormal->x;
	psMerged->fY += psNormal->y;
	psMerged->fZ += psNormal->z;
	return iMerged;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MeshCornerMergeMerge(SMeshCornerMerge* ps)
{
	int*	piCorners;
	int		iNumFaces;
	int		iFace;
	int		i;
	int		iCell;

	iNumFaces = ps->pcMesh->NumFaces();
	for (iFace = 0; iFace < iNumFaces; iFace++)
	{
		piCorners = ps->pcMesh->GetFaceCorners(iFace);
		for (i = 0; i < NUM_FACE_CORNERS; i++)
		{
			iCell = MeshCornerMergeCornerCell(ps, piCorners[i], iFace);
			if (ps->bNormals)
			{
				ps->aiFaceNormals.Add(MeshCornerMergeCornerNormal(ps, iCell, iFace, i));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MeshCornerMergeCellPosition(SMeshCornerMergeCell* psCell, float64* pfX, float64* pfY, float64* pfZ)
{
	*pfX = psCell->fX / psCell->iCount;
	*pfY = psCell->fY / psCell->iCount;
	*pfZ = psCell->fZ / psCell->iCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool MeshCornerMergeHasArea(SMeshCornerMerge* ps, int* piCells)
{
	float64	fAX;
	float64	fAY;
	float64	fAZ;
	float64	fBX;
	float64	fBY;
	float64	fBZ;
	float64	fCX;
	float64	fCY;
	float64	fCZ;

	if ((piCells[0] == piCells[1]) || (piCells[1] == piCells[2]) || (piCells[2] == piCells[0]))
	{
		return false;
	}

	MeshCornerMergeCellPosition(ps->asCells.Get(piCells[0]), &fAX, &fAY, &fAZ);
	MeshCornerMergeCellPosition(ps->asCells.Get(piCells[1]), &fBX, &fBY, &fBZ);
	MeshCornerMergeCellPosition(ps->asCells.Get(piCells[2]), &fCX, &fCY, &fCZ);
	fBX -= fAX;
	fBY -= fAY;
	fBZ -= fAZ;
	fCX -= fAX;
	fCY -= fAY;
	fCZ -= fAZ;
	return (fBY * fCZ != fBZ * fCY) || (fBZ * fCX != fBX * fCZ) || (fBX * fCY != fBY * fCX);
}


//////////////////////////////////////////////////////////////////////////
//
// Faces the same come together, the first of them first.
//
//////////////////////////////////////////////////////////////////////////
static int __cdecl MeshCornerMergeCompareFaces(const void* pv1, const void* pv2)
{
	SMeshCornerMergeFace*	ps1;
	SMeshCornerMergeFace*	ps2;
	int						i;

	ps1 = (SMeshCornerMergeFace*)pv1;
	ps2 = (SMeshCornerMergeFace*)pv2;
	for (i = 0; i < NUM_FACE_CORNERS; i++)
	{
		if (ps1->aiCell[i] != ps2->aiCell[i])
		{
			return (ps1->aiCell[i] < ps2->aiCell[i]) ? -1 : 1;
		}
	}
	if (ps1->uiColour != ps2->uiColour)
	{
		return (ps1->uiColour < ps2->uiColour) ? -1 : 1;
	}
	if (ps1->iFace != ps2->iFace)
	{
		return (ps1->iFace < ps2->iFace) ? -1 : 1;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Faces with no area go, and so do repeats of a face, whichever corner they
// start from.  One wound the other way faces the other way, so it stays.
//
//////////////////////////////////////////////////////////////////////////
static void MeshCornerMergeChooseFaces(SMeshCornerMerge* ps)
{
	CArrayMeshCornerMergeFace	asFaces;
	SMeshCornerMergeFace*		psFace;
	SMeshCornerMergeFace*		psLast;
	int*						piCorners;
	int							aiCells[NUM_FACE_CORNERS];
	int							iNumFaces;
	int							iFace;
	int							iStart;
	int							i;
	size						uiNumElements;
	size						u;

	asFaces.Init();
	iNumFaces = ps->pcMesh->NumFaces();
	ps->aiKeptFaces.Resize(iNumFaces);
	ps->aiKeptFaces.SetArrayValues(0);

	for (iFace = 0; iFace < iNumFaces; iFace++)
	{
		piCorners = ps->pcMesh->GetFaceCorners(iFace);
		for (i = 0; i < NUM_FACE_CORNERS; i++)
		{
			aiCells[i] = ps->aiCornerCells.GetValue(piCorners[i]);
		}
		if (MeshCornerMergeHasArea(ps, aiCells))
		{
			iStart = 0;
			iStart = (aiCells[1] < aiCells[iStart]) ? 1 : iStart;
			iStart = (aiCells[2] < aiCells[iStart]) ? 2 : iStart;

			psFace = asFaces.Add();
			for (i = 0; i < NUM_FACE_CORNERS; i++)
			{
				psFace->aiCell[i] = aiCells[(iStart + i) % NUM_FACE_CORNERS];
			}
			psFace->uiColour = (uint32)MeshCornerMergeFaceColour(ps, iFace);
			psFace->iFace = iFace;
		}
	}

	uiNumElements = asFaces.NumElements();
	if (uiNumElements > 0)
	{
		qsort(asFaces.GetData(), uiNumElements, sizeof(SMeshCornerMergeFace), MeshCornerMergeCompareFaces);
	}

	psLast = NULL;
	for (u = 0; u < uiNumElements; u++)
	{
		psFace = asFaces.Get(u);
		if ((psLast == NULL) || (psFace->uiColour != psLast->uiColour) || (memcmp(psFace->aiCell, psLast->aiCell, sizeof(psFace->aiCell)) != 0))
		{
			ps->aiKeptFaces.SetValue(psFace->iFace, 1);
			ps->iNumKept++;
		}
		psLast = psFace;
	}

	asFaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each cell's weights: its corners' mixed equally, as its position is their
// average.
//
//////////////////////////////////////////////////////////////////////////
static void MeshCornerMergeSkinVerts(SMeshCornerMerge* ps, CArrayMeshSkinVert* pacSkinVerts)
{
	CArrayInt							aiFirstCorner;	//Of each cell, a list of its corners through aiNextCorner, -1 at its end.
	CArrayInt							aiNextCorner;
	CArrayTemplatePtr<CMeshSkinVert>	apcVerts;
	CArrayLargeFloat64					afShares;
	CMeshSkinVert*						pcVert;
	int*								piFirst;
	int									iNumCorners;
	int									iNumCells;
	int									iCorner;
	int									iCell;

	iNumCorners = ps->pcMesh->NumCorners();
	iNumCells = (int)ps->asCells.NumElements();
	aiFirstCorner.Init();
	aiFirstCorner.Resize(iNumCells);
	aiFirstCorner.SetArrayValues(-1);
	aiNextCorner.Init();
	aiNextCorner.Resize(iNumCorners);
	for (iCorner = iNumCorners - 1; iCorner >= 0; iCorner--)
	{
		iCell = ps->aiCornerCells.GetValue(iCorner);
		if (iCell >= 0)
		{
			piFirst = aiFirstCorner.Get(iCell);
			aiNextCorner.SetValue(iCorner, *piFirst);
			*piFirst = iCorner;
		}
	}

	apcVerts.Init();
	afShares.Init();
	for (iCell = 0; iCell < iNumCells; iCell++)
	{
		apcVerts.ReInit();
		afShares.ReInit();
		for (iCorner = aiFirstCorner.GetValue(iCell); iCorner >= 0; iCorner = aiNextCorner.GetValue(iCorner))
		{
			apcVerts.Add(ps->pcMesh->mcSkin.mcSkinVerts.Get(iCorner));
			afShares.Add(1.0);
		}
		pcVert = pacSkinVerts->Add();
		pcVert->Init();
		pcVert->Mix(apcVerts.GetData(), afShares.GetData(), (int)apcVerts.NumElements());
	}

	afShares.Kill();
	apcVerts.Kill();
	aiNextCorner.Kill();
	aiFirstCorner.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What BuildFromFaces makes the new mesh of: a corner for each cell, the
// faces that stay of them (BuildFromFaces keeps only the corners and
// normals they use), each face corner's normal its merged one, and each
// cell's weights.  A face's UVs, colours and material are its own.  The
// arrays psRebuild points into are ps's.
//
//////////////////////////////////////////////////////////////////////////
static void MeshCornerMergeRebuild(SMeshCornerMerge* ps, SMeshRebuild* psRebuild)
{
	CMesh*					pcMesh;
	SFloat32Vec3*			psCorner;
	SMeshCornerMergeNormal*	psMerged;
	SMeshNormalFace*		psNormalFace;
	float64					fX;
	float64					fY;
	float64					fZ;
	float64					fLength;
	int*					piCorners;
	int						iNumFaces;
	int						iFace;
	int						i;
	size					u;

	pcMesh = ps->pcMesh;
	for (u = 0; u < ps->asCells.NumElements(); u++)
	{
		MeshCornerMergeCellPosition(ps->asCells.Get(u), &fX, &fY, &fZ);
		psCorner = ps->asRebuildCorners.Add();
		psCorner->x = (float32)fX;
		psCorner->y = (float32)fY;
		psCorner->z = (float32)fZ;
	}

	iNumFaces = pcMesh->NumFaces();
	for (iFace = 0; iFace < iNumFaces; iFace++)
	{
		piCorners = pcMesh->GetFaceCorners(iFace);
		for (i = 0; i < NUM_FACE_CORNERS; i++)
		{
			ps->aiRebuildFaceCorners.Add((ps->aiKeptFaces.GetValue(iFace) != 0) ? ps->aiCornerCells.GetValue(piCorners[i]) : -1);
		}
	}
	psRebuild->Init(ps->asRebuildCorners.GetData(), (int)ps->asRebuildCorners.NumElements(), ps->aiRebuildFaceCorners.GetData());

	if (ps->bNormals)
	{
		for (u = 0; u < ps->asNormals.NumElements(); u++)
		{
			psMerged = ps->asNormals.Get(u);
			fLength = sqrt(psMerged->fX * psMerged->fX + psMerged->fY * psMerged->fY + psMerged->fZ * psMerged->fZ);
			if (fLength > 0.0)
			{
				ps->asRebuildNormals.Add()->Init((float32)(psMerged->fX / fLength), (float32)(psMerged->fY / fLength), (float32)(psMerged->fZ / fLength));
			}
			else
			{
				ps->asRebuildNormals.Add()->Init(0.0f, 0.0f, 0.0f);
			}
		}
		ps->asRebuildNormalFaces.Resize(iNumFaces);
		for (iFace = 0; iFace < iNumFaces; iFace++)
		{
			psNormalFace = ps->asRebuildNormalFaces.Get(iFace);
			psNormalFace->iFaceNormal = -1;
			for (i = 0; i < NUM_FACE_CORNERS; i++)
			{
				psNormalFace->aiCornerNormals[i] = ps->aiFaceNormals.GetValue(iFace * NUM_FACE_CORNERS + i);
			}
		}
		psRebuild->pasNormals = &ps->asRebuildNormals;
		psRebuild->pasNormalFaces = &ps->asRebuildNormalFaces;
	}

	if (pcMesh->mcSkin.InUse())
	{
		MeshCornerMergeSkinVerts(ps, &ps->acRebuildSkinVerts);
		psRebuild->pacSkinVerts = &ps->acRebuildSkinVerts;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshCornerMerge::Init(float32 fCellSize)
{
	PreInit();

	mfCellSize = fCellSize;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshCornerMerge::Class(void)
{
	CMeshModifier::Class();
	U_Float32(mfCellSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMesh> CMeshCornerMerge::Modify(Ptr<CMesh> pMesh)
{
	SMeshCornerMerge	sMerge;
	SMeshRebuild		sRebuild;
	Ptr<CMesh>			pOutput;

	if ((pMesh->NumFaces() == 0) || (mfCellSize <= 0.0f) || !CanRebuild(&pMesh, MESH_DETAIL_UVCOORDS | MESH_DETAIL_MATERIALS | MESH_DETAIL_SKIN))
	{
		return pMesh;
	}

	MeshCornerMergeInit(&sMerge, &pMesh, mfCellSize);
	MeshCornerMergeMerge(&sMerge);
	MeshCornerMergeChooseFaces(&sMerge);
	MeshCornerMergeRebuild(&sMerge, &sRebuild);
	pOutput = BuildFromFaces(&pMesh, &sRebuild);
	MeshCornerMergeKill(&sMerge);
	return pOutput;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SMeshModifierParameter* CMeshCornerMerge::GetParameters(int32* piNumParameters)
{
	*piNumParameters = (int32)(sizeof(gasMeshCornerMergeParameters) / sizeof(gasMeshCornerMergeParameters[0]));
	return gasMeshCornerMergeParameters;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 CMeshCornerMerge::ReadParameter(int32 iIndex)
{
	return mfCellSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshCornerMerge::WriteParameter(int32 iIndex, float64 fValue)
{
	mfCellSize = (float32)fValue;
}
