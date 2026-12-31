/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela ProceduralLib

Codaphela ProceduralLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela ProceduralLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela ProceduralLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <math.h>
#include "BaseLib/Float32Vec3.h"
#include "BaseLib/HashMapPrimitiveTemplate.h"
#include "BaseLib/Noise.h"
#include "BaseLib/Numbers.h"
#include "StandardLib/ClassDefines.h"
#include "SupportLib/MeshEditor.h"
#include "MeshScatter.h"


#define MESH_SCATTER_THROWS		60			//The most points thrown for each copy asked for.
#define MESH_SCATTER_LOOK		256			//How many are thrown between looks at whether it's to stop.
#define MESH_SCATTER_WIDTH		0.01f		//How wide a place the texture is read over.
#define MESH_SCATTER_FURTHEST	100000.0	//The highest and lowest a limit goes.
#define MESH_SCATTER_CLUMP_EDGE	0.35f		//The noise is about -0.7 to 0.7: a clump thickens from 0 to this.
#define MESH_SCATTER_CELLS		(1 << 20)	//Cells of the points kept each way from the middle: 21 bits of a key.


//What a random number is for (GeneratorRandom).
enum EMeshScatterRandom
{
	MSR_Face = 1,
	MSR_Across,
	MSR_Clump,
	MSR_Texture,
	MSR_Which,
	MSR_Size,
	MSR_Turn,
	MSR_Lean,
};


static const SMeshModifierParameter gasMeshScatterParameters[] =
{
	{ "Number",			MMPK_Whole,	MMPU_None,		0.0,	20000.0,					100.0,	NULL,	0 },
	{ "Seed",			MMPK_Whole,	MMPU_Seed,		0.0,	MESH_GENERATOR_LAST_SEED,	1.0,	NULL,	0 },
	{ "Least apart",	MMPK_Float,	MMPU_Length,	0.0,	1000.0,						0.0,	NULL,	0 },
	{ "Size",			MMPK_Float,	MMPU_None,		0.01,	100.0,						1.0,	NULL,	0 },
	{ "Size varies",	MMPK_Float,	MMPU_None,		0.0,	3.0,						0.25,	NULL,	0 },
	{ "Turn",			MMPK_Float,	MMPU_Degrees,	0.0,	360.0,						360.0,	NULL,	0 },
	{ "Lean",			MMPK_Float,	MMPU_Degrees,	0.0,	90.0,						3.0,	NULL,	0 },
	{ "Along surface",	MMPK_Float,	MMPU_None,		0.0,	1.0,						0.0,	NULL,	0 },
	{ "Flattest",		MMPK_Float,	MMPU_Degrees,	0.0,	180.0,						0.0,	NULL,	0 },
	{ "Steepest",		MMPK_Float,	MMPU_Degrees,	0.0,	180.0,						60.0,	NULL,	0 },
	{ "Lowest",			MMPK_Float,	MMPU_Length,	-MESH_SCATTER_FURTHEST,	MESH_SCATTER_FURTHEST,	-MESH_SCATTER_FURTHEST,	NULL,	0,	true },
	{ "Highest",		MMPK_Float,	MMPU_Length,	-MESH_SCATTER_FURTHEST,	MESH_SCATTER_FURTHEST,	MESH_SCATTER_FURTHEST,	NULL,	0,	true },
	{ "Clump",			MMPK_Float,	MMPU_None,		0.0,	1.0,						0.0,	NULL,	0 },
	{ "Clump size",		MMPK_Float,	MMPU_Length,	0.01,	10000.0,					5.0,	NULL,	0 },
};
GENERATOR_TABLE(gasMeshScatterParameters, MSS_NumSettings);


//A face of the surface that isn't too flat or too steep.
struct SScatterFace
{
	SFloat32Vec3	asCorners[3];  //Where the scatter has them.
	SFloat32Vec3	sNormal;
	float64			fUpTo;  //Its area and all those before it.
	int				iFace;
};


typedef CArrayLargeTemplate<SScatterFace>	CArrayScatterFaces;


//The points kept, each in a list of those in its cell, whose side is the least distance: any too near one is in its cell or one
//that touches it.
class CScatterPoints
{
protected:
	float32							mfApart;  //0 for any distance, and none are kept.
	CHashMapLongTemplate<int32>		mcCells;  //The last point put in each cell.
	CArrayTemplate<SFloat32Vec3>	masPoints;
	CArrayInt						maiNext;  //The one put in its cell before each, -1 for none.

public:
	void	Init(float32 fApart);
	void	Kill(void);

	bool	IsNear(SFloat32Vec3* psPoint);
	void	Add(SFloat32Vec3* psPoint);

protected:
	int64	CellOf(float32 fPosition);
	int64	KeyOf(int64 x, int64 y, int64 z);
};


void CScatterPoints::Init(float32 fApart)
{
	mfApart = fApart;
	mcCells.Init();
	masPoints.Init();
	maiNext.Init();
}


void CScatterPoints::Kill(void)
{
	maiNext.Kill();
	masPoints.Kill();
	mcCells.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Points further out than the cells reach share the last, which only
// makes that one's list longer.
//
//////////////////////////////////////////////////////////////////////////
int64 CScatterPoints::CellOf(float32 fPosition)
{
	float32		fCell;
	float32		fLast;

	fLast = (float32)(MESH_SCATTER_CELLS - 2);
	fCell = floorf(fPosition / mfApart);
	return (int64)fmaxf(-fLast, fminf(fLast, fCell)) + MESH_SCATTER_CELLS;
}


int64 CScatterPoints::KeyOf(int64 x, int64 y, int64 z) { return (x * (2 * (int64)MESH_SCATTER_CELLS) + y) * (2 * (int64)MESH_SCATTER_CELLS) + z; }


bool CScatterPoints::IsNear(SFloat32Vec3* psPoint)
{
	SFloat32Vec3	sAway;
	int64			iX;
	int64			iY;
	int64			iZ;
	int32*			piLast;
	int				iPoint;
	int32			i;

	if (mfApart <= 0.0f)
	{
		return false;
	}
	iX = CellOf(psPoint->x);
	iY = CellOf(psPoint->y);
	iZ = CellOf(psPoint->z);
	for (i = 0; i < 27; i++)
	{
		piLast = mcCells.Get(KeyOf(iX + i % 3 - 1, iY + (i / 3) % 3 - 1, iZ + i / 9 - 1));
		for (iPoint = (piLast != NULL) ? *piLast : -1; iPoint != -1; iPoint = maiNext.GetValue(iPoint))
		{
			sAway = *masPoints.Get(iPoint) - *psPoint;
			if (Float32Vec3Dot(&sAway, &sAway) < mfApart * mfApart)
			{
				return true;
			}
		}
	}
	return false;
}


void CScatterPoints::Add(SFloat32Vec3* psPoint)
{
	int32*	piLast;
	bool	bAdded;

	if (mfApart <= 0.0f)
	{
		return;
	}
	piLast = mcCells.FindOrAdd(KeyOf(CellOf(psPoint->x), CellOf(psPoint->y), CellOf(psPoint->z)), &bAdded);
	maiNext.Add(bAdded ? -1 : *piLast);
	*piLast = (int32)masPoints.NumElements();
	masPoints.Add(psPoint);
}


void CMeshScatter::Class(void)
{
	CMeshGenerator::Class();
	M_Class();
}


const SMeshModifierParameter* CMeshScatter::GetParameters(int32* piNumParameters)
{
	*piNumParameters = MSS_NumSettings;
	return gasMeshScatterParameters;
}


void CMeshScatter::Generate(CMeshEditor* pcMeshEditor) {}


//////////////////////////////////////////////////////////////////////////
//
// The faces a copy may be on, and where they are.  psPlace takes the
// surface to the scatter's space: one that mirrors it turns its faces
// round, whose outside is still the outside.
//
//////////////////////////////////////////////////////////////////////////
static void FindScatterFaces(CMesh* pcSurface, SFloat4x4* psPlace, float32 fFlattest, float32 fSteepest, CArrayScatterFaces* pasFaces)
{
	SScatterFace	sFace;
	SFloat32Vec3	sAlong;
	SFloat32Vec3	sAcross;
	int*			piCorners;
	float32			fLength;
	float32			fSlope;
	float64			fArea;
	bool			bMirrored;
	int				i;

	bMirrored = psPlace->Determinant() < 0.0f;
	fArea = 0.0;
	for (sFace.iFace = 0; sFace.iFace < pcSurface->NumFaces(); sFace.iFace++)
	{
		piCorners = pcSurface->GetFaceCorners(sFace.iFace);
		for (i = 0; i < 3; i++)
		{
			Float32Vec3TransformCoord(&sFace.asCorners[i], pcSurface->GetPosition(piCorners[i]), psPlace);
		}
		sAlong = sFace.asCorners[1] - sFace.asCorners[0];
		sAcross = sFace.asCorners[2] - sFace.asCorners[0];
		Float32Vec3Cross(&sFace.sNormal, &sAlong, &sAcross);
		fLength = (float32)sFace.sNormal.Magnitude();
		if (fLength == 0.0f)
		{
			continue;
		}
		sFace.sNormal /= bMirrored ? -fLength : fLength;
		fSlope = acosf(fmaxf(-1.0f, fminf(1.0f, sFace.sNormal.y)));
		if ((fSlope >= fFlattest) && (fSlope <= fSteepest))
		{
			fArea += 0.5 * fLength;
			sFace.fUpTo = fArea;
			pasFaces->Add(&sFace);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The face that has the fArea'th unit of all their area.
//
//////////////////////////////////////////////////////////////////////////
static SScatterFace* FindScatterFace(CArrayScatterFaces* pasFaces, float64 fArea)
{
	lsize	uiFirst;
	lsize	uiLast;
	lsize	uiMiddle;

	uiFirst = 0;
	uiLast = pasFaces->NumElements() - 1;
	while (uiFirst < uiLast)
	{
		uiMiddle = (uiFirst + uiLast) / 2;
		if (pasFaces->Get(uiMiddle)->fUpTo > fArea)
		{
			uiLast = uiMiddle;
		}
		else
		{
			uiFirst = uiMiddle + 1;
		}
	}
	return pasFaces->Get(uiFirst);
}


//////////////////////////////////////////////////////////////////////////
//
// How bright the texture is at a point of a face, in the surface's own
// space.
//
//////////////////////////////////////////////////////////////////////////
static float32 ReadScatterTexture(CMesh* pcSurface, int iFace, float32 fSecond, float32 fThird, CSolidTexture* pcTexture)
{
	SSolidSample	sSample;
	SFloat32Vec3	sPoint;
	SFloat32Vec3	sNormal;
	SFloat32Vec3	sFirst;
	SFloat32Vec3	sAlong;
	SFloat32Vec3	sAcross;
	int*			piCorners;

	piCorners = pcSurface->GetFaceCorners(iFace);
	sFirst = *pcSurface->GetPosition(piCorners[0]);
	sAlong = *pcSurface->GetPosition(piCorners[1]) - sFirst;
	sAcross = *pcSurface->GetPosition(piCorners[2]) - sFirst;
	sPoint = sFirst + sAlong * fSecond + sAcross * fThird;
	Float32Vec3Cross(&sNormal, &sAlong, &sAcross);
	Float32Vec3Normalise(&sNormal, &sNormal);
	pcTexture->Sample(&sPoint, &sNormal, MESH_SCATTER_WIDTH, &sSample);
	return sSample.Value();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the settings have a copy at a point of the surface: it's between
// the limits of height, and in a clump, if they clump, as likely as the
// clump is thick there.
//
//////////////////////////////////////////////////////////////////////////
bool CMeshScatter::IsAllowed(SFloat32Vec3* psPosition, int32 iThrow)
{
	SFloat32Vec3	sNoise;
	float32			fClump;
	float32			fThick;
	uint32			uiSeed;

	if ((psPosition->y < Setting(MSS_Lowest)) || (psPosition->y > Setting(MSS_Highest)))
	{
		return false;
	}
	fClump = Setting(MSS_Clump);
	if (fClump <= 0.0f)
	{
		return true;
	}
	uiSeed = (uint32)WholeSetting(MSS_Seed);
	sNoise = *psPosition / Setting(MSS_ClumpSize);
	fThick = fmaxf(0.0f, fminf(1.0f, GradientNoise(&sNoise, uiSeed) / MESH_SCATTER_CLUMP_EDGE));
	fThick = fThick * fThick * (3.0f - 2.0f * fThick);
	return GeneratorRandom(uiSeed, MSR_Clump, iThrow) < 1.0f - fClump * (1.0f - fThick);
}


//////////////////////////////////////////////////////////////////////////
//
// The copy is turned about its own up, then leant to a side, then stood
// up, or out of the surface, or between.
//
//////////////////////////////////////////////////////////////////////////
void CMeshScatter::PlaceAt(SFloat32Vec3* psPosition, SFloat32Vec3* psNormal, int32 iThrow, SScatterPlace* psDest)
{
	SFloat32Vec3	sUp;
	SFloat32Vec3	sSide;
	SFloat32Vec3	sAhead;
	SFloat32Vec3	sLeant;
	SFloat32Vec3	sTowards;
	float32			fAlong;
	float32			fLean;
	float32			fTurn;
	float32			fSize;
	uint32			uiSeed;

	uiSeed = (uint32)WholeSetting(MSS_Seed);
	fAlong = Setting(MSS_Along);
	sUp = *psNormal * fAlong;
	sUp.y += 1.0f - fAlong;
	if (sUp.Magnitude() < 0.001f)
	{
		sUp = *psNormal;  //Halfway from up to straight down.
	}
	Float32Vec3Normalise(&sUp, &sUp);
	sTowards.Init((fabsf(sUp.x) < 0.9f) ? 1.0f : 0.0f, 0.0f, (fabsf(sUp.x) < 0.9f) ? 0.0f : 1.0f);
	Float32Vec3Cross(&sAhead, &sTowards, &sUp);
	Float32Vec3Normalise(&sAhead, &sAhead);
	Float32Vec3Cross(&sSide, &sUp, &sAhead);

	fLean = Setting(MSS_Lean) * N_PI / 180.0f * GeneratorRandom(uiSeed, MSR_Lean, iThrow);
	fTurn = 2.0f * N_PI * GeneratorRandom(uiSeed, MSR_Lean, iThrow, 1);
	sTowards = sSide * cosf(fTurn) + sAhead * sinf(fTurn);
	sLeant = sUp * cosf(fLean) + sTowards * sinf(fLean);
	Float32Vec3Cross(&sTowards, &sSide, &sLeant);
	if (sTowards.Magnitude() > 0.01f)  //Unless it lies along the side.
	{
		Float32Vec3Normalise(&sAhead, &sTowards);
	}
	Float32Vec3Cross(&sSide, &sLeant, &sAhead);

	fTurn = Setting(MSS_Turn) * N_PI / 180.0f * GeneratorRandom(uiSeed, MSR_Turn, iThrow);
	fSize = Setting(MSS_Size) * powf(1.0f + Setting(MSS_SizeVaries), 2.0f * GeneratorRandom(uiSeed, MSR_Size, iThrow) - 1.0f);
	psDest->sPlace.Identity();
	sTowards = (sSide * cosf(fTurn) - sAhead * sinf(fTurn)) * fSize;
	psDest->sPlace.x.Init(sTowards.x, sTowards.y, sTowards.z, 0.0f);
	sTowards = sLeant * fSize;
	psDest->sPlace.y.Init(sTowards.x, sTowards.y, sTowards.z, 0.0f);
	sTowards = (sSide * sinf(fTurn) + sAhead * cosf(fTurn)) * fSize;
	psDest->sPlace.z.Init(sTowards.x, sTowards.y, sTowards.z, 0.0f);
	psDest->sPlace.pos.Init(psPosition->x, psPosition->y, psPosition->z, 1.0f);
	psDest->fWhich = GeneratorRandom(uiSeed, MSR_Which, iThrow);
}


//////////////////////////////////////////////////////////////////////////
//
// Added to pasDest: where the copies are on pcSurface, which psPlace puts
// in the scatter's space.  pcTexture, NULL for none, is read where the
// surface has it, in the surface's own space: a point is as likely to be
// kept as it's bright there.
//
//////////////////////////////////////////////////////////////////////////
bool CMeshScatter::Scatter(CMesh* pcSurface, SFloat4x4* psPlace, CSolidTexture* pcTexture, CArrayScatterPlaces* pasDest)
{
	CArrayScatterFaces	asFaces;
	CScatterPoints		cPoints;
	SScatterFace*		psFace;
	SScatterPlace		sPlace;
	SFloat32Vec3		sPoint;
	float32				fSecond;
	float32				fThird;
	uint32				uiSeed;
	int32				iNumber;
	int32				iKept;
	int32				iThrow;

	uiSeed = (uint32)WholeSetting(MSS_Seed);
	iNumber = WholeSetting(MSS_Number);
	asFaces.Init();
	FindScatterFaces(pcSurface, psPlace, Setting(MSS_Flattest) * N_PI / 180.0f, Setting(MSS_Steepest) * N_PI / 180.0f, &asFaces);
	cPoints.Init(Setting(MSS_Apart));
	iKept = 0;
	for (iThrow = 0; (asFaces.NumElements() > 0) && (iKept < iNumber) && (iThrow < iNumber * MESH_SCATTER_THROWS); iThrow++)
	{
		if (((iThrow % MESH_SCATTER_LOOK) == 0) && IsStopped())
		{
			break;
		}
		psFace = FindScatterFace(&asFaces, asFaces.Get(asFaces.NumElements() - 1)->fUpTo * GeneratorRandom(uiSeed, MSR_Face, iThrow));
		fSecond = GeneratorRandom(uiSeed, MSR_Across, iThrow);
		fThird = GeneratorRandom(uiSeed, MSR_Across, iThrow, 1);
		if (fSecond + fThird > 1.0f)
		{
			fSecond = 1.0f - fSecond;
			fThird = 1.0f - fThird;
		}
		sPoint = psFace->asCorners[0] * (1.0f - fSecond - fThird) + psFace->asCorners[1] * fSecond + psFace->asCorners[2] * fThird;
		if (!IsAllowed(&sPoint, iThrow) || cPoints.IsNear(&sPoint))
		{
			continue;
		}
		if ((pcTexture != NULL) && (GeneratorRandom(uiSeed, MSR_Texture, iThrow) >= ReadScatterTexture(pcSurface, psFace->iFace, fSecond, fThird, pcTexture)))
		{
			continue;
		}
		cPoints.Add(&sPoint);
		PlaceAt(&sPoint, &psFace->sNormal, iThrow, &sPlace);
		pasDest->Add(&sPlace);
		iKept++;
	}
	cPoints.Kill();
	asFaces.Kill();
	return !IsStopped();
}

