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
#include <math.h>
#include "BaseLib/ArrayInt.h"
#include "BaseLib/Float32Vec2.h"
#include "StandardLib/Objects.h"
#include "MeshUVMeasures.h"
#include "MeshUVConformal.h"
#include "MeshUVRigid.h"
#include "BitmapPacker.h"
#include "SceneFileGeneral.h"
#include "MeshUnwrap.h"


//The names of EMeshUnwrapCharts and EMeshUnwrapFlatten, for CMeshUnwrap's parameters.
static const char* const gaszMeshUnwrapCharts[] =
{
	"Box",
	"Grown",
};
static const char* const gaszMeshUnwrapFlatten[] =
{
	"Projected",
	"Conformal",
	"Rigid",
};


//CMeshUnwrap's parameters, in the order its ReadParameter and WriteParameter take them: a scene's texel density, and the
//header's defaults.  The chart angle is in degrees though it keeps radians.
static const SMeshModifierParameter gasMeshUnwrapParameters[] =
{
	{ "Texels per unit",	MMPK_Float,		MMPU_TexelsPerUnit,	1.0,	1024.0,	SCENE_TEXEL_DENSITY,	NULL,					0 },
	{ "Charts",				MMPK_Choice,	MMPU_None,			0.0,	1.0,	MUC_Grown,				gaszMeshUnwrapCharts,	2 },
	{ "Flatten",			MMPK_Choice,	MMPU_None,			0.0,	2.0,	MUF_Rigid,				gaszMeshUnwrapFlatten,	3 },
	{ "Chart angle",		MMPK_Float,		MMPU_Degrees,		1.0,	90.0,	60.0,					NULL,					0 },
	{ "On pages",			MMPK_Bool,		MMPU_None,			0.0,	1.0,	1.0,					NULL,					0 },
};


//How many times charts that fold or overlap themselves laid flat are grown again, at half the angle each time.  A chart of
//one face can't, which is where halving ends.
#define MESH_UNWRAP_REGROWS	12
#define MESH_UNWRAP_CUTS	16

//How many times a layout over its largest is packed again at fewer texels a unit, and how far under it each aims, as a layout's
//sides are whole pages.
#define MESH_UNWRAP_SHRINKS	8
#define MESH_UNWRAP_SHRINK	0.97f


//Each chart's UVs in texels, while a layout is made: added chart by chart, so a chart's are maiChartStarts[c] to [c + 1].
struct SMeshUnwrapUVs
{
	CArrayLargeFloat32Vec2	masUVs;
	CArrayLargeInt			maiUVCorners;  //The corner each UV is of.
	CArrayLargeInt			maiChartStarts;
	CArrayLargeInt			maiFaceUVs;  //Three for each face.
	CArrayLargeInt			maiSizes;  //Each chart's width and height in texels, once turned.
	CArrayLargeInt			maiPlaces;  //Where its UVs start in the layout, in texels.

	void	Init(void);
	void	Kill(void);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SMeshUnwrapUVs::Init(void)
{
	masUVs.Init();
	maiUVCorners.Init();
	maiChartStarts.Init();
	maiFaceUVs.Init();
	maiSizes.Init();
	maiPlaces.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SMeshUnwrapUVs::Kill(void)
{
	maiPlaces.Kill();
	maiSizes.Kill();
	maiFaceUVs.Kill();
	maiChartStarts.Kill();
	maiUVCorners.Kill();
	masUVs.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshUnwrap::Init(float32 fTexelsPerUnit, EMeshUnwrapCharts eCharts, EMeshUnwrapFlatten eFlatten)
{
	PreInit();
	CMeshModifier::Init();
	mfTexelsPerUnit = fTexelsPerUnit;
	meCharts = eCharts;
	meFlatten = eFlatten;
	mfChartAngle = MESH_CHARTS_ANGLE;
	miPageSize = MESH_UNWRAP_PAGE;
	miGutter = MESH_UNWRAP_GUTTER;
	mbOnPages = true;
	miLayoutWidth = 0;
	miLayoutHeight = 0;
	miNumCharts = 0;
	miLargestLayout = 0;
	mfLargestShare = 1.0f;
	mfLayoutTexels = 0.0f;
	maiChartRects.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshUnwrap::Class(void)
{
	CMeshModifier::Class();
	U_Float32(mfTexelsPerUnit);
	U_Enum(meCharts);
	U_Enum(meFlatten);
	U_Float32(mfChartAngle);
	U_SInt(miPageSize);
	U_SInt(miGutter);
	U_Bool(mbOnPages);
	U_SInt(miLayoutWidth);
	U_SInt(miLayoutHeight);
	U_SInt(miNumCharts);
	U_Unknown(int, miLargestLayout);  //Given by whoever makes the mesh: not saved.
	U_Unknown(float32, mfLargestShare);
	U_Unknown(float32, mfLayoutTexels);
	U_Unknown(CArrayInt, maiChartRects);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshUnwrap::Free(void)
{
	maiChartRects.Kill();
	CMeshModifier::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// The charts' rectangles aren't fields the object system saves.
//
//////////////////////////////////////////////////////////////////////////
bool CMeshUnwrap::Save(CObjectWriter* pcFile)
{
	ReturnOnFalse(CMeshModifier::Save(pcFile));
	return maiChartRects.WriteInts(pcFile);
}


bool CMeshUnwrap::Load(CObjectReader* pcFile)
{
	ReturnOnFalse(CMeshModifier::Load(pcFile));
	return maiChartRects.ReadInts(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
// For the next mesh made, and those after it.  0 for a layout of any size.
//
//////////////////////////////////////////////////////////////////////////
void CMeshUnwrap::SetLargestLayout(int iLargest, float32 fShare)
{
	miLargestLayout = iLargest;
	mfLargestShare = fShare;
}


float32 CMeshUnwrap::GetLayoutTexelsPerUnit(void) const { return mfLayoutTexels; }


//////////////////////////////////////////////////////////////////////////
//
// How many charts are on pages, as last made: within one page, or from a
// page's corner for one bigger than a page.
//
//////////////////////////////////////////////////////////////////////////
int CMeshUnwrap::NumChartsOnPages(void)
{
	int		i;
	int		iCount;
	int*	piRect;

	iCount = 0;
	for (i = 0; i < (int)maiChartRects.NumElements() / 4; i++)
	{
		piRect = maiChartRects.Get((size)i * 4);
		if (((piRect[0] % miPageSize) + piRect[2] <= miPageSize) && ((piRect[1] % miPageSize) + piRect[3] <= miPageSize))
		{
			iCount++;
		}
		else if (((piRect[2] > miPageSize) || (piRect[3] > miPageSize)) && ((piRect[0] % miPageSize) == 0) && ((piRect[1] % miPageSize) == 0))
		{
			iCount++;
		}
	}
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
// Two units across psNormal, with it right handed (u, v, n), so a face
// anticlockwise seen from the normal's side is anticlockwise in u and v.
//
//////////////////////////////////////////////////////////////////////////
static void MeshUnwrapBasis(SFloat32Vec3* psNormal, SFloat32Vec3* psU, SFloat32Vec3* psV)
{
	SFloat32Vec3	sAxis;
	float32			fX;
	float32			fY;
	float32			fZ;

	fX = fabsf(psNormal->x);
	fY = fabsf(psNormal->y);
	fZ = fabsf(psNormal->z);
	if ((fX <= fY) && (fX <= fZ))
	{
		sAxis.Init(1, 0, 0);
	}
	else if (fY <= fZ)
	{
		sAxis.Init(0, 1, 0);
	}
	else
	{
		sAxis.Init(0, 0, 1);
	}
	Float32Vec3Cross(psU, &sAxis, psNormal);
	psU->Normalize();
	Float32Vec3Cross(psV, psNormal, psU);
}


//////////////////////////////////////////////////////////////////////////
//
// Each chart's corners laid flat across its normal, in texels: a UV for
// each corner in each chart it's in.
//
//////////////////////////////////////////////////////////////////////////
static void MeshUnwrapFlatten(SMeshUnwrapUVs* psUVs, CMesh* pcMesh, CMeshCharts* pcCharts, float32 fTexelsPerUnit)
{
	CArrayLargeInt	aiCornerChart;  //The chart a corner last had a UV in,
	CArrayLargeInt	aiCornerUV;  //and that UV.
	SFloat32Vec3	sU;
	SFloat32Vec3	sV;
	SFloat32Vec3*	psPosition;
	int*			piCorners;
	int				iChart;
	int				iFace;
	int				iCorner;
	int				i;
	int				k;

	aiCornerChart.Init();
	aiCornerChart.Resize((lsize)pcMesh->NumCorners());
	aiCornerChart.SetArrayValues(-1);
	aiCornerUV.Init();
	aiCornerUV.Resize((lsize)pcMesh->NumCorners());
	psUVs->maiFaceUVs.Resize((lsize)pcMesh->NumFaces() * NUM_FACE_CORNERS);
	psUVs->maiChartStarts.ReInit();
	psUVs->masUVs.ReInit();
	psUVs->maiUVCorners.ReInit();

	for (iChart = 0; iChart < pcCharts->NumCharts(); iChart++)
	{
		psUVs->maiChartStarts.Add((int)psUVs->masUVs.NumElements());
		MeshUnwrapBasis(pcCharts->masNormals.Get((lsize)iChart), &sU, &sV);
		for (i = 0; i < pcCharts->NumFaces(iChart); i++)
		{
			iFace = pcCharts->GetFace(iChart, i);
			piCorners = pcMesh->GetFaceCorners(iFace);
			for (k = 0; k < NUM_FACE_CORNERS; k++)
			{
				iCorner = piCorners[k];
				if (aiCornerChart.GetValue((lsize)iCorner) != iChart)
				{
					psPosition = pcMesh->GetPosition(iCorner);
					aiCornerChart.SetValue((lsize)iCorner, iChart);
					aiCornerUV.SetValue((lsize)iCorner, (int)psUVs->masUVs.NumElements());
					psUVs->maiUVCorners.Add(iCorner);
					psUVs->masUVs.Add()->Init(Float32Vec3Dot(psPosition, &sU) * fTexelsPerUnit, Float32Vec3Dot(psPosition, &sV) * fTexelsPerUnit);
				}
				psUVs->maiFaceUVs.SetValue(((lsize)iFace * NUM_FACE_CORNERS) + (lsize)k, aiCornerUV.GetValue((lsize)iCorner));
			}
		}
	}
	psUVs->maiChartStarts.Add((int)psUVs->masUVs.NumElements());

	aiCornerUV.Kill();
	aiCornerChart.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A chart's faces' corners, three for each, as indices into its own UVs.
//
//////////////////////////////////////////////////////////////////////////
static void MeshUnwrapChartCorners(CArrayLargeInt* paiDest, SMeshUnwrapUVs* psUVs, CMeshCharts* pcCharts, int iChart)
{
	int		iFirst;
	int		iFace;
	int		i;
	int		k;

	paiDest->ReInit();
	iFirst = psUVs->maiChartStarts.GetValue((lsize)iChart);
	for (i = 0; i < pcCharts->NumFaces(iChart); i++)
	{
		iFace = pcCharts->GetFace(iChart, i);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			paiDest->Add(psUVs->maiFaceUVs.GetValue(((lsize)iFace * NUM_FACE_CORNERS) + (lsize)k) - iFirst);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each chart laid flat again by LSCM from where it's laid across its
// normal, and by ARAP from there for MUF_Rigid.
//
//////////////////////////////////////////////////////////////////////////
static void MeshUnwrapConformal(SMeshUnwrapUVs* psUVs, CMesh* pcMesh, CMeshCharts* pcCharts, float32 fTexelsPerUnit, EMeshUnwrapFlatten eFlatten)
{
	CArrayLargeInt			aiCorners;
	CArrayLargeFloat32Vec3	asPositions;
	int						iChart;
	int						iFirst;
	int						iLast;
	int						i;

	aiCorners.Init();
	asPositions.Init();
	for (iChart = 0; iChart < pcCharts->NumCharts(); iChart++)
	{
		iFirst = psUVs->maiChartStarts.GetValue((lsize)iChart);
		iLast = psUVs->maiChartStarts.GetValue((lsize)iChart + 1);
		asPositions.ReInit();
		for (i = iFirst; i < iLast; i++)
		{
			asPositions.Add(pcMesh->GetPosition(psUVs->maiUVCorners.GetValue((lsize)i)));
		}
		MeshUnwrapChartCorners(&aiCorners, psUVs, pcCharts, iChart);
		if (FlattenConformal(psUVs->masUVs.Get((lsize)iFirst), asPositions.Get(0), iLast - iFirst, aiCorners.Get(0), pcCharts->NumFaces(iChart), fTexelsPerUnit) && (eFlatten == MUF_Rigid))
		{
			FlattenRigid(psUVs->masUVs.Get((lsize)iFirst), asPositions.Get(0), iLast - iFirst, aiCorners.Get(0), pcCharts->NumFaces(iChart), fTexelsPerUnit);
		}
	}
	asPositions.Kill();
	aiCorners.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The charts with faces turned over or overlapping each other laid flat.
//
//////////////////////////////////////////////////////////////////////////
static void MeshUnwrapFolded(CArrayInt* paiDest, SMeshUnwrapUVs* psUVs, CMeshCharts* pcCharts)
{
	CArrayLargeInt	aiCorners;
	SFloat32Vec2*	pasUVs;
	int				iChart;
	int				iNumFaces;

	paiDest->ReInit();
	aiCorners.Init();
	for (iChart = 0; iChart < pcCharts->NumCharts(); iChart++)
	{
		MeshUnwrapChartCorners(&aiCorners, psUVs, pcCharts, iChart);
		pasUVs = psUVs->masUVs.Get((lsize)psUVs->maiChartStarts.GetValue((lsize)iChart));
		iNumFaces = pcCharts->NumFaces(iChart);
		if ((CountUVTrianglesTurned(pasUVs, aiCorners.Get(0), iNumFaces) > 0) || (CountUVTriangleOverlaps(pasUVs, aiCorners.Get(0), iNumFaces) > 0))
		{
			paiDest->Add(iChart);
		}
	}
	aiCorners.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// UVs by u, then v.
//
//////////////////////////////////////////////////////////////////////////
static int MeshUnwrapCompareUVs(const void* pvLeft, const void* pvRight)
{
	SFloat32Vec2*	psLeft;
	SFloat32Vec2*	psRight;

	psLeft = (SFloat32Vec2*)pvLeft;
	psRight = (SFloat32Vec2*)pvRight;
	if (psLeft->x != psRight->x)
	{
		return (psLeft->x < psRight->x) ? -1 : 1;
	}
	if (psLeft->y != psRight->y)
	{
		return (psLeft->y < psRight->y) ? -1 : 1;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether going from A to B to C turns left (anticlockwise).
//
//////////////////////////////////////////////////////////////////////////
static bool MeshUnwrapTurnsLeft(SFloat32Vec2* psA, SFloat32Vec2* psB, SFloat32Vec2* psC)
{
	return (((float64)psB->x - psA->x) * ((float64)psC->y - psA->y)) - (((float64)psB->y - psA->y) * ((float64)psC->x - psA->x)) > 0.0;
}


//////////////////////////////////////////////////////////////////////////
//
// The convex hull of iNumUVs UVs, anticlockwise, by Andrew's monotone
// chain: sorted by u, the lower chain left to right then the upper right
// to left, each point dropping those before it that don't turn left.
//
//////////////////////////////////////////////////////////////////////////
static void MeshUnwrapHull(CArrayLargeFloat32Vec2* pasHull, SFloat32Vec2* pasUVs, int iNumUVs)
{
	CArrayLargeFloat32Vec2	asSorted;
	SFloat32Vec2*			psUV;
	lsize					uiLower;
	int						i;
	int						iPass;

	asSorted.Init();
	for (i = 0; i < iNumUVs; i++)
	{
		asSorted.Add(&pasUVs[i]);
	}
	asSorted.QuickSort(&MeshUnwrapCompareUVs);

	pasHull->ReInit();
	for (iPass = 0; iPass < 2; iPass++)
	{
		uiLower = pasHull->NumElements();
		for (i = 0; i < iNumUVs; i++)
		{
			psUV = asSorted.Get((lsize)((iPass == 0) ? i : (iNumUVs - 1 - i)));
			while ((pasHull->NumElements() >= uiLower + 2) && !MeshUnwrapTurnsLeft(pasHull->Get(pasHull->NumElements() - 2), pasHull->Get(pasHull->NumElements() - 1), psUV))
			{
				pasHull->RemoveTail();
			}
			pasHull->Add(psUV);
		}
		pasHull->RemoveTail();  //Each chain's last point is the other's first.
	}
	asSorted.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each chart turned so its bounding rectangle is smallest, moved to start
// at 0, 0, and its size rounded up to whole texels.  The smallest
// rectangle round a shape has a side along an edge of its convex hull
// (Freeman and Shapira), so only those directions are tried.
//
//////////////////////////////////////////////////////////////////////////
static void MeshUnwrapOrient(SMeshUnwrapUVs* psUVs, int iNumCharts)
{
	CArrayLargeFloat32Vec2	asHull;
	SFloat32Vec2*			psUV;
	SFloat32Vec2			sSide;
	SFloat32Vec2			sBest;
	float32					fBestArea;
	float32					fArea;
	float32					fLength;
	float32					fU;
	float32					fV;
	float32					fMinU;
	float32					fMinV;
	float32					fMaxU;
	float32					fMaxV;
	int						iChart;
	int						iFirst;
	int						iLast;
	int						iSide;
	int						iNumSides;
	int						i;

	asHull.Init();
	psUVs->maiSizes.Resize((lsize)iNumCharts * 2);
	for (iChart = 0; iChart < iNumCharts; iChart++)
	{
		iFirst = psUVs->maiChartStarts.GetValue((lsize)iChart);
		iLast = psUVs->maiChartStarts.GetValue((lsize)iChart + 1);
		if (iLast == iFirst)
		{
			//A chart with no faces (a cut can leave one) has no UVs to turn or measure: one texel, as the smallest chart has.
			psUVs->maiSizes.SetValue((lsize)iChart * 2, 1);
			psUVs->maiSizes.SetValue(((lsize)iChart * 2) + 1, 1);
			continue;
		}
		MeshUnwrapHull(&asHull, psUVs->masUVs.Get((lsize)iFirst), iLast - iFirst);
		fMinU = 0.0f;
		fMinV = 0.0f;
		fMaxU = 0.0f;
		fMaxV = 0.0f;

		//sBest is the unit along the chosen side: a UV's turned u is along it, its v across it.
		sBest.Init(1.0f, 0.0f);
		fBestArea = -1.0f;
		iNumSides = (int)asHull.NumElements();
		for (iSide = 0; iSide < iNumSides; iSide++)
		{
			sSide = *asHull.Get((lsize)((iSide + 1) % iNumSides)) - *asHull.Get((lsize)iSide);
			fLength = sSide.Magnitude();
			if (fLength <= 0.0f)
			{
				continue;
			}
			sSide /= fLength;
			for (i = 0; i < iNumSides; i++)
			{
				psUV = asHull.Get((lsize)i);
				fU = (psUV->x * sSide.x) + (psUV->y * sSide.y);
				fV = (psUV->y * sSide.x) - (psUV->x * sSide.y);
				fMinU = ((i == 0) || (fU < fMinU)) ? fU : fMinU;
				fMaxU = ((i == 0) || (fU > fMaxU)) ? fU : fMaxU;
				fMinV = ((i == 0) || (fV < fMinV)) ? fV : fMinV;
				fMaxV = ((i == 0) || (fV > fMaxV)) ? fV : fMaxV;
			}
			fArea = (fMaxU - fMinU) * (fMaxV - fMinV);
			if ((fBestArea < 0.0f) || (fArea < fBestArea))
			{
				fBestArea = fArea;
				sBest = sSide;
			}
		}

		for (i = iFirst; i < iLast; i++)
		{
			psUV = psUVs->masUVs.Get((lsize)i);
			fU = (psUV->x * sBest.x) + (psUV->y * sBest.y);
			fV = (psUV->y * sBest.x) - (psUV->x * sBest.y);
			psUV->Init(fU, fV);
			fMinU = ((i == iFirst) || (fU < fMinU)) ? fU : fMinU;
			fMaxU = ((i == iFirst) || (fU > fMaxU)) ? fU : fMaxU;
			fMinV = ((i == iFirst) || (fV < fMinV)) ? fV : fMinV;
			fMaxV = ((i == iFirst) || (fV > fMaxV)) ? fV : fMaxV;
		}
		for (i = iFirst; i < iLast; i++)
		{
			psUV = psUVs->masUVs.Get((lsize)i);
			psUV->Init(psUV->x - fMinU, psUV->y - fMinV);
		}
		psUVs->maiSizes.SetValue((lsize)iChart * 2, (int)ceilf(fMaxU - fMinU));
		psUVs->maiSizes.SetValue(((lsize)iChart * 2) + 1, (int)ceilf(fMaxV - fMinV));
		if (psUVs->maiSizes.GetValue((lsize)iChart * 2) < 1)
		{
			psUVs->maiSizes.SetValue((lsize)iChart * 2, 1);
		}
		if (psUVs->maiSizes.GetValue(((lsize)iChart * 2) + 1) < 1)
		{
			psUVs->maiSizes.SetValue(((lsize)iChart * 2) + 1, 1);
		}
	}
	asHull.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many cells iCell texels across iTexels take, at least one.
//
//////////////////////////////////////////////////////////////////////////
static int MeshUnwrapCells(int iTexels, int iCell)
{
	return (iTexels > iCell) ? (iTexels + iCell - 1) / iCell : 1;
}


//////////////////////////////////////////////////////////////////////////
//
// fU into the range pfMin to pfMax (empty until pbAny).
//
//////////////////////////////////////////////////////////////////////////
static void MeshUnwrapInclude(float32 fU, float32* pfMin, float32* pfMax, bool* pbAny)
{
	if (!*pbAny || (fU < *pfMin))
	{
		*pfMin = fU;
	}
	if (!*pbAny || (fU > *pfMax))
	{
		*pfMax = fU;
	}
	*pbAny = true;
}


//////////////////////////////////////////////////////////////////////////
//
// The cells iCell texels square a UV triangle covers any of: in each row
// of cells, from the least to the most u of its corners in the row's band
// of v and of where its sides cross the band's edges.
//
//////////////////////////////////////////////////////////////////////////
static void MeshUnwrapCoverCells(CBitRows* pcCells, SFloat32Vec2* pasCorners, int iCell)
{
	SFloat32Vec2*	psA;
	SFloat32Vec2*	psB;
	float32			afEdges[2];
	float32			afSlopes[NUM_FACE_CORNERS];  //Each side's u across its v, for where it crosses a row's edge.
	float32			fMinV;
	float32			fMaxV;
	float32			fMinU;
	float32			fMaxU;
	int				iRow;
	int				iLastRow;
	int				iLastColumn;
	int				x;
	int				k;
	int				e;
	bool			bAny;

	fMinV = 0.0f;
	fMaxV = 0.0f;
	fMinU = 0.0f;
	fMaxU = 0.0f;
	bAny = false;
	for (k = 0; k < NUM_FACE_CORNERS; k++)
	{
		MeshUnwrapInclude(pasCorners[k].y, &fMinV, &fMaxV, &bAny);
		psA = &pasCorners[k];
		psB = &pasCorners[(k + 1) % NUM_FACE_CORNERS];
		afSlopes[k] = (psB->y != psA->y) ? ((psB->x - psA->x) / (psB->y - psA->y)) : 0.0f;
	}
	iLastRow = (int)(fMaxV / iCell);
	iLastRow = (iLastRow < pcCells->miHeight) ? iLastRow : pcCells->miHeight - 1;
	for (iRow = (int)(fMinV / iCell); iRow <= iLastRow; iRow++)
	{
		afEdges[0] = (float32)(iRow * iCell);
		afEdges[1] = (float32)((iRow + 1) * iCell);
		bAny = false;
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			psA = &pasCorners[k];
			psB = &pasCorners[(k + 1) % NUM_FACE_CORNERS];
			if ((psA->y >= afEdges[0]) && (psA->y <= afEdges[1]))
			{
				MeshUnwrapInclude(psA->x, &fMinU, &fMaxU, &bAny);
			}
			for (e = 0; e < 2; e++)
			{
				if (((psA->y < afEdges[e]) && (psB->y > afEdges[e])) || ((psA->y > afEdges[e]) && (psB->y < afEdges[e])))
				{
					MeshUnwrapInclude(psA->x + (afSlopes[k] * (afEdges[e] - psA->y)), &fMinU, &fMaxU, &bAny);
				}
			}
		}
		if (bAny)
		{
			iLastColumn = (int)(fMaxU / iCell);
			iLastColumn = (iLastColumn < pcCells->miWidth) ? iLastColumn : pcCells->miWidth - 1;
			for (x = (int)(fMinU / iCell); x <= iLastColumn; x++)
			{
				pcCells->Set(x, iRow);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A UV of a chart fWidth by fHeight (from 0, 0) turned iTurn quarters
// anticlockwise, still from 0, 0.
//
//////////////////////////////////////////////////////////////////////////
static void MeshUnwrapTurned(SFloat32Vec2* psDest, SFloat32Vec2* psUV, int iTurn, float32 fWidth, float32 fHeight)
{
	if (iTurn == 1)
	{
		psDest->Init(fHeight - psUV->y, psUV->x);
	}
	else if (iTurn == 2)
	{
		psDest->Init(fWidth - psUV->x, fHeight - psUV->y);
	}
	else if (iTurn == 3)
	{
		psDest->Init(psUV->y, fWidth - psUV->x);
	}
	else
	{
		*psDest = *psUV;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The cells iCell texels square a chart's triangles cover, grown by a
// cell all round for its gutter: the chart's UVs (from 0, 0) start a cell
// in.
//
//////////////////////////////////////////////////////////////////////////
static void MeshUnwrapChartCells(CBitRows* pcDest, SMeshUnwrapUVs* psUVs, CMeshCharts* pcCharts, int iChart, int iCell)
{
	CArrayLargeInt	aiCorners;
	CBitRows		cCovered;
	SFloat32Vec2*	pasUVs;
	SFloat32Vec2	asCorners[NUM_FACE_CORNERS];
	int				iTriangle;
	int				k;

	cCovered.Init(MeshUnwrapCells(psUVs->maiSizes.GetValue((lsize)iChart * 2), iCell), MeshUnwrapCells(psUVs->maiSizes.GetValue(((lsize)iChart * 2) + 1), iCell));
	aiCorners.Init();
	MeshUnwrapChartCorners(&aiCorners, psUVs, pcCharts, iChart);
	pasUVs = psUVs->masUVs.Get((lsize)psUVs->maiChartStarts.GetValue((lsize)iChart));
	for (iTriangle = 0; iTriangle < pcCharts->NumFaces(iChart); iTriangle++)
	{
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			asCorners[k] = pasUVs[aiCorners.GetValue(((lsize)iTriangle * NUM_FACE_CORNERS) + (lsize)k)];
		}
		MeshUnwrapCoverCells(&cCovered, asCorners, iCell);
	}
	aiCorners.Kill();

	cCovered.Grow(pcDest);
	cCovered.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A chart's UVs turned iTurn quarters anticlockwise within its whole
// cells, as its cells were turned, and its size with them.
//
//////////////////////////////////////////////////////////////////////////
static void MeshUnwrapTurn(SMeshUnwrapUVs* psUVs, int iChart, int iTurn, int iCell)
{
	SFloat32Vec2*	psUV;
	int				iWidth;
	int				iHeight;
	int				i;

	iWidth = MeshUnwrapCells(psUVs->maiSizes.GetValue((lsize)iChart * 2), iCell) * iCell;
	iHeight = MeshUnwrapCells(psUVs->maiSizes.GetValue(((lsize)iChart * 2) + 1), iCell) * iCell;
	for (i = psUVs->maiChartStarts.GetValue((lsize)iChart); i < psUVs->maiChartStarts.GetValue((lsize)iChart + 1); i++)
	{
		psUV = psUVs->masUVs.Get((lsize)i);
		MeshUnwrapTurned(psUV, psUV, iTurn, (float32)iWidth, (float32)iHeight);
	}
	if ((iTurn % 2) == 1)
	{
		psUVs->maiSizes.SetValue((lsize)iChart * 2, iHeight);
		psUVs->maiSizes.SetValue(((lsize)iChart * 2) + 1, iWidth);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each chart's cells (the cells its triangles cover, a gutter round
// them) at each quarter turn, biggest first, where they first fit
// (CBitmapPacker) across a layout as wide as the square root of their
// area (or the narrowest way of the widest), its sides in whole pages;
// the turn that reaches least high is kept, so each turn after the first
// is only looked for below where it would reach as high.  With bOnPages a
// place on pages (within one, or from a corner for a chart bigger than a
// page) is taken instead if one takes the layout no more than a quarter
// of a page higher than the best place would.  Places are where each chart's UVs start, in
// texels; paiRects each chart's cells' rectangle, in texels.
//
//////////////////////////////////////////////////////////////////////////
static void MeshUnwrapPack(SMeshUnwrapUVs* psUVs, CMeshCharts* pcCharts, int iCell, int iPageSize, bool bOnPages, int* piWidth, int* piHeight, CArrayInt* paiRects)
{
	CArrayLargeTemplate<CBitRows>	acCells;  //Each chart's, at each of four turns.
	CBitRows*		pacCells;
	CArrayLargeInt	aiOrder;
	CArrayLargeInt	aiCounts;
	CBitmapPacker	cPacker;
	CBitRows*		pcCells;
	float64			fArea;
	int				iNumCharts;
	int				iNarrowest;
	int				iWidth;
	int				iChart;
	int				iTurn;
	int				iBest;
	int				aiX[4];
	int				aiY[4];
	int				iMostY;  //How high a turn may go and still reach less high than the best so far.
	int				iTop;  //The highest the best place off the page grid takes the layout.
	int				iPageCells;
	int				iPageX;
	int				iPageY;
	int				iPageTop;
	int				iPageTurn;
	bool			bSmall;
	int				i;
	int				j;
	int				x;

	iNumCharts = pcCharts->NumCharts();
	acCells.Init();
	acCells.Resize((lsize)iNumCharts * 4);
	pacCells = acCells.GetData();
	aiCounts.Init();
	fArea = 0.0;
	iNarrowest = 1;
	for (iChart = 0; iChart < iNumCharts; iChart++)
	{
		pcCells = &pacCells[iChart * 4];
		MeshUnwrapChartCells(pcCells, psUVs, pcCharts, iChart, iCell);
		for (iTurn = 1; iTurn < 4; iTurn++)
		{
			pcCells[iTurn - 1].Turn(&pcCells[iTurn]);
		}
		aiCounts.Add(pcCells->Count());
		fArea += aiCounts.GetValue((lsize)iChart);
		x = (pcCells->miWidth < pcCells->miHeight) ? pcCells->miWidth : pcCells->miHeight;
		iNarrowest = (x > iNarrowest) ? x : iNarrowest;
	}
	iWidth = (int)ceil(sqrt(fArea) * iCell);
	iWidth = ((iNarrowest * iCell) > iWidth) ? (iNarrowest * iCell) : iWidth;
	iWidth = ((iWidth + iPageSize - 1) / iPageSize) * iPageSize;

	aiOrder.Init();
	for (i = 0; i < iNumCharts; i++)
	{
		iChart = i;
		j = i - 1;
		while ((j >= 0) && (aiCounts.GetValue((lsize)aiOrder.GetValue((lsize)j)) < aiCounts.GetValue((lsize)iChart)))
		{
			j--;
		}
		aiOrder.InsertAt(iChart, (lsize)(j + 1));
	}

	psUVs->maiPlaces.Resize((lsize)iNumCharts * 2);
	paiRects->ReInit();
	paiRects->Resize((size)iNumCharts * 4);
	iPageCells = iPageSize / iCell;
	cPacker.Init(iWidth / iCell);
	for (i = 0; i < iNumCharts; i++)
	{
		iChart = aiOrder.GetValue((lsize)i);
		iBest = -1;
		for (iTurn = 0; iTurn < 4; iTurn++)
		{
			pcCells = &pacCells[(iChart * 4) + iTurn];
			iMostY = (iBest < 0) ? -1 : (aiY[iBest] + pacCells[(iChart * 4) + iBest].miHeight - pcCells->miHeight - 1);
			if (((iBest < 0) || (iMostY >= 0)) && cPacker.Find(pcCells, &aiX[iTurn], &aiY[iTurn], iMostY))
			{
				iBest = iTurn;
			}
		}

		//On pages: a chart no bigger than a page within one, a bigger one from a page's corner, at whichever turn reaches
		//least high, if that takes the layout no more than a quarter of a page higher than the best place would.
		if (bOnPages && ((iPageSize % iCell) == 0))
		{
			iTop = aiY[iBest] + pacCells[(iChart * 4) + iBest].miHeight;
			iTop = (cPacker.GetHeight() > iTop) ? cPacker.GetHeight() : iTop;
			iPageTurn = -1;
			iPageTop = iTop + (iPageCells / 4) + 1;
			for (iTurn = 0; iTurn < 4; iTurn++)
			{
				pcCells = &pacCells[(iChart * 4) + iTurn];
				iMostY = iTop + (iPageCells / 4) - pcCells->miHeight;
				bSmall = (pcCells->miWidth <= iPageCells) && (pcCells->miHeight <= iPageCells);
				if ((iMostY >= 0) && cPacker.Find(pcCells, &iPageX, &iPageY, iMostY, bSmall ? 1 : iPageCells, bSmall ? iPageCells : 0) && (iPageY + pcCells->miHeight < iPageTop))
				{
					iPageTurn = iTurn;
					iPageTop = iPageY + pcCells->miHeight;
					aiX[iTurn] = iPageX;
					aiY[iTurn] = iPageY;
				}
			}
			if (iPageTurn >= 0)
			{
				iBest = iPageTurn;
			}
		}

		MeshUnwrapTurn(psUVs, iChart, iBest, iCell);
		cPacker.Add(&pacCells[(iChart * 4) + iBest], aiX[iBest], aiY[iBest]);
		paiRects->SetValue((size)iChart * 4, aiX[iBest] * iCell);
		paiRects->SetValue((size)iChart * 4 + 1, aiY[iBest] * iCell);
		paiRects->SetValue((size)iChart * 4 + 2, pacCells[(iChart * 4) + iBest].miWidth * iCell);
		paiRects->SetValue((size)iChart * 4 + 3, pacCells[(iChart * 4) + iBest].miHeight * iCell);
		psUVs->maiPlaces.SetValue((lsize)iChart * 2, (aiX[iBest] + 1) * iCell);
		psUVs->maiPlaces.SetValue(((lsize)iChart * 2) + 1, (aiY[iBest] + 1) * iCell);
	}
	*piWidth = iWidth;
	*piHeight = (((cPacker.GetHeight() * iCell) + iPageSize - 1) / iPageSize) * iPageSize;

	cPacker.Kill();
	aiOrder.Kill();
	aiCounts.Kill();
	for (i = 0; i < iNumCharts * 4; i++)
	{
		pacCells[i].Kill();
	}
	acCells.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The charts whose UVs' bounds, in texels, cover less than
// MESH_UNWRAP_SMALLEST gutter cells (each iGutter texels square): smaller
// than the gutters round them.
//
//////////////////////////////////////////////////////////////////////////
static void MeshUnwrapSmall(CArrayInt* paiSmall, SMeshUnwrapUVs* psUVs, int iNumCharts, int iGutter)
{
	SFloat32Vec2*	psUV;
	float32			fMinX;
	float32			fMinY;
	float32			fMaxX;
	float32			fMaxY;
	int				iChart;
	int				i;

	paiSmall->ReInit();
	for (iChart = 0; iChart < iNumCharts; iChart++)
	{
		fMinX = 0.0f;
		fMinY = 0.0f;
		fMaxX = 0.0f;
		fMaxY = 0.0f;
		for (i = psUVs->maiChartStarts.GetValue((lsize)iChart); i < psUVs->maiChartStarts.GetValue((lsize)iChart + 1); i++)
		{
			psUV = psUVs->masUVs.Get((lsize)i);
			if (i == psUVs->maiChartStarts.GetValue((lsize)iChart))
			{
				fMinX = psUV->x;
				fMaxX = psUV->x;
				fMinY = psUV->y;
				fMaxY = psUV->y;
			}
			fMinX = (psUV->x < fMinX) ? psUV->x : fMinX;
			fMaxX = (psUV->x > fMaxX) ? psUV->x : fMaxX;
			fMinY = (psUV->y < fMinY) ? psUV->y : fMinY;
			fMaxY = (psUV->y > fMaxY) ? psUV->y : fMaxY;
		}
		if ((fMaxX - fMinX) * (fMaxY - fMinY) < (float32)(MESH_UNWRAP_SMALLEST * iGutter * iGutter))
		{
			paiSmall->Add(iChart);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The charts whose UVs, in texels, reach further than MESH_UNWRAP_LARGEST
// across or down.
//
//////////////////////////////////////////////////////////////////////////
static void MeshUnwrapLarge(CArrayInt* paiLarge, SMeshUnwrapUVs* psUVs, int iNumCharts)
{
	SFloat32Vec2*	psUV;
	float32			fMinX;
	float32			fMinY;
	float32			fMaxX;
	float32			fMaxY;
	int				iChart;
	int				i;

	paiLarge->ReInit();
	for (iChart = 0; iChart < iNumCharts; iChart++)
	{
		fMinX = 0.0f;
		fMinY = 0.0f;
		fMaxX = 0.0f;
		fMaxY = 0.0f;
		for (i = psUVs->maiChartStarts.GetValue((lsize)iChart); i < psUVs->maiChartStarts.GetValue((lsize)iChart + 1); i++)
		{
			psUV = psUVs->masUVs.Get((lsize)i);
			if (i == psUVs->maiChartStarts.GetValue((lsize)iChart))
			{
				fMinX = psUV->x;
				fMaxX = psUV->x;
				fMinY = psUV->y;
				fMaxY = psUV->y;
			}
			fMinX = (psUV->x < fMinX) ? psUV->x : fMinX;
			fMaxX = (psUV->x > fMaxX) ? psUV->x : fMaxX;
			fMinY = (psUV->y < fMinY) ? psUV->y : fMinY;
			fMaxY = (psUV->y > fMaxY) ? psUV->y : fMaxY;
		}
		if (((fMaxX - fMinX) > MESH_UNWRAP_LARGEST) || ((fMaxY - fMinY) > MESH_UNWRAP_LARGEST))
		{
			paiLarge->Add(iChart);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The area of a mesh's faces.
//
//////////////////////////////////////////////////////////////////////////
static float64 MeshUnwrapArea(CMesh* pcMesh)
{
	SFloat32Vec3	sAcross;
	SFloat32Vec3	sUp;
	SFloat32Vec3	sNormal;
	int*			piCorners;
	float64			fArea;
	int				iFace;

	fArea = 0.0;
	for (iFace = 0; iFace < pcMesh->NumFaces(); iFace++)
	{
		piCorners = pcMesh->GetFaceCorners(iFace);
		sAcross = *pcMesh->GetPosition(piCorners[1]) - *pcMesh->GetPosition(piCorners[0]);
		sUp = *pcMesh->GetPosition(piCorners[2]) - *pcMesh->GetPosition(piCorners[0]);
		Float32Vec3Cross(&sNormal, &sAcross, &sUp);
		fArea += sqrt((float64)Float32Vec3Dot(&sNormal, &sNormal)) * 0.5;
	}
	return fArea;
}


//////////////////////////////////////////////////////////////////////////
//
// Every chart fScale times the size it was, turned and measured again.
//
//////////////////////////////////////////////////////////////////////////
static void MeshUnwrapScale(SMeshUnwrapUVs* psUVs, int iNumCharts, float32 fScale)
{
	SFloat32Vec2*	psUV;
	lsize			i;

	for (i = 0; i < psUVs->masUVs.NumElements(); i++)
	{
		psUV = psUVs->masUVs.Get(i);
		psUV->Init(psUV->x * fScale, psUV->y * fScale);
	}
	MeshUnwrapOrient(psUVs, iNumCharts);
}


//////////////////////////////////////////////////////////////////////////
//
// A copy of the mesh with UV layer 0 made again: charts, laid flat (and
// those that fold or overlap themselves grown again smaller until none
// do), turned, packed, and each UV its place across the layout.
//
// A layout over the largest there may be is packed again at fewer texels
// a unit until it isn't.  It starts from no more than would fit with
// nothing wasted, so the charts are cut for about the size they end at.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMesh> CMeshUnwrap::Modify(ELifetime eLifetime, Ptr<CMesh> pMesh)
{
	Ptr<CMesh>		pOutput;
	CMeshCharts		cCharts;
	SMeshUnwrapUVs	sUVs;
	CMeshUVLayer*	pcLayer;
	SMeshUVFace*	psUVFace;
	SFloat32Vec2*	psUV;
	CArrayInt		aiFolded;
	CArrayInt		aiLarge;
	CArrayInt		aiSmall;
	float32			fAngle;
	int				iRegrow;
	int				iCut;
	bool			bMerged;
	int				iNumCharts;
	int				iChart;
	int				iFace;
	int				i;
	int				k;
	float32			fX;
	float32			fY;
	float32			fTexels;
	float32			fScale;
	float64			fSide;
	int				iShrink;

	if ((pMesh->NumFaces() == 0) || (mfTexelsPerUnit <= 0.0f))
	{
		return pMesh;
	}

	fTexels = mfTexelsPerUnit;
	if (miLargestLayout > 0)
	{
		fSide = sqrt(MeshUnwrapArea(&pMesh));
		if (fSide * fTexels > miLargestLayout * mfLargestShare)
		{
			fTexels = (float32)(miLargestLayout * mfLargestShare / fSide);
		}
	}

	cCharts.Init();
	if (meCharts == MUC_Grown)
	{
		cCharts.Grow(&pMesh, mfChartAngle);
	}
	else
	{
		cCharts.MakeBox(&pMesh);
	}
	sUVs.Init();
	aiFolded.Init();
	aiLarge.Init();
	aiSmall.Init();
	fAngle = mfChartAngle;
	iRegrow = 0;
	iCut = 0;
	bMerged = (meCharts != MUC_Grown);
	for (;;)
	{
		MeshUnwrapFlatten(&sUVs, &pMesh, &cCharts, fTexels);
		if (meFlatten != MUF_Projected)
		{
			MeshUnwrapConformal(&sUVs, &pMesh, &cCharts, fTexels, meFlatten);
		}

		//A chart that folds or overlaps itself is grown again at a smaller angle; then one larger than MESH_UNWRAP_LARGEST
		//is cut in two (unwrapping.md, decision 8).
		MeshUnwrapFolded(&aiFolded, &sUVs, &cCharts);
		if ((aiFolded.NumElements() > 0) && (iRegrow < MESH_UNWRAP_REGROWS))
		{
			fAngle *= 0.5f;
			cCharts.Regrow(&pMesh, &aiFolded, fAngle);
			iRegrow++;
			continue;
		}

		//Once, charts too small to be worth their gutters join a neighbour (a chart that then folds is grown again above).
		if (!bMerged)
		{
			bMerged = true;
			MeshUnwrapSmall(&aiSmall, &sUVs, cCharts.NumCharts(), (miGutter > 0) ? miGutter : 1);
			if ((aiSmall.NumElements() > 0) && cCharts.Merge(&pMesh, &aiSmall))
			{
				continue;
			}
		}
		MeshUnwrapLarge(&aiLarge, &sUVs, cCharts.NumCharts());
		if ((aiLarge.NumElements() > 0) && (iCut < MESH_UNWRAP_CUTS))
		{
			cCharts.Cut(&pMesh, &aiLarge);
			iCut++;
			continue;
		}
		break;
	}
	aiSmall.Kill();
	aiLarge.Kill();
	aiFolded.Kill();
	iNumCharts = cCharts.NumCharts();
	MeshUnwrapOrient(&sUVs, iNumCharts);
	MeshUnwrapPack(&sUVs, &cCharts, (miGutter > 0) ? miGutter : 1, miPageSize, mbOnPages, &miLayoutWidth, &miLayoutHeight, &maiChartRects);
	for (iShrink = 0; (miLargestLayout > 0) && (iShrink < MESH_UNWRAP_SHRINKS) && ((miLayoutWidth > miLargestLayout) || (miLayoutHeight > miLargestLayout)); iShrink++)
	{
		fScale = MESH_UNWRAP_SHRINK * (float32)miLargestLayout / (float32)((miLayoutWidth > miLayoutHeight) ? miLayoutWidth : miLayoutHeight);
		fTexels *= fScale;
		MeshUnwrapScale(&sUVs, iNumCharts, fScale);
		MeshUnwrapPack(&sUVs, &cCharts, (miGutter > 0) ? miGutter : 1, miPageSize, mbOnPages, &miLayoutWidth, &miLayoutHeight, &maiChartRects);
	}
	mfLayoutTexels = fTexels;
	miNumCharts = iNumCharts;

	pOutput = OLMalloc<CMesh>(eLifetime);
	pOutput->CopyFrom(&pMesh);
	pOutput->mcUVs.mbInUse = true;
	pcLayer = pOutput->mcUVs.EnsureLayerExists(0, pOutput->GetConnectivity());
	pcLayer->mcUVs.ReInit();
	pcLayer->miLayoutWidth = miLayoutWidth;
	pcLayer->miLayoutHeight = miLayoutHeight;
	for (iChart = 0; iChart < iNumCharts; iChart++)
	{
		fX = (float32)sUVs.maiPlaces.GetValue((lsize)iChart * 2);
		fY = (float32)sUVs.maiPlaces.GetValue(((lsize)iChart * 2) + 1);
		for (i = sUVs.maiChartStarts.GetValue((lsize)iChart); i < sUVs.maiChartStarts.GetValue((lsize)iChart + 1); i++)
		{
			psUV = sUVs.masUVs.Get((lsize)i);
			pcLayer->mcUVs.Add()->Init((psUV->x + fX) / (float32)miLayoutWidth, (psUV->y + fY) / (float32)miLayoutHeight);
		}
	}
	for (iFace = 0; iFace < pMesh->NumFaces(); iFace++)
	{
		psUVFace = pcLayer->mcFaces.Get((lsize)iFace);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			psUVFace->aiUVs[k] = sUVs.maiFaceUVs.GetValue(((lsize)iFace * NUM_FACE_CORNERS) + (lsize)k);
		}
	}

	sUVs.Kill();
	cCharts.Kill();
	return pOutput;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SMeshModifierParameter* CMeshUnwrap::GetParameters(int32* piNumParameters)
{
	*piNumParameters = (int32)(sizeof(gasMeshUnwrapParameters) / sizeof(gasMeshUnwrapParameters[0]));
	return gasMeshUnwrapParameters;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 CMeshUnwrap::ReadParameter(int32 iIndex)
{
	switch (iIndex)
	{
	case 0:
		return mfTexelsPerUnit;
	case 1:
		return meCharts;
	case 2:
		return meFlatten;
	case 3:
		return mfChartAngle * MESH_MODIFIER_DEGREES;
	default:
		return mbOnPages ? 1 : 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshUnwrap::WriteParameter(int32 iIndex, float64 fValue)
{
	switch (iIndex)
	{
	case 0:
		mfTexelsPerUnit = (float32)fValue;
		break;
	case 1:
		meCharts = (EMeshUnwrapCharts)(int32)fValue;
		break;
	case 2:
		meFlatten = (EMeshUnwrapFlatten)(int32)fValue;
		break;
	case 3:
		mfChartAngle = (float32)(fValue / MESH_MODIFIER_DEGREES);
		break;
	default:
		mbOnPages = fValue != 0;
		break;
	}
}
