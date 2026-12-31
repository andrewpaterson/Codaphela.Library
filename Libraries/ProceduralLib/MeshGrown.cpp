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
#include <string.h>
#include "BaseLib/Numbers.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "MeshGrown.h"


#define MESH_GROWN_BLOSSOM_ANGLE	50.0f
#define MESH_GROWN_BLOSSOM_SHOOTS	0.4f	//The share of its young shoots, so its leaves show between them.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshGrown::Init(void)
{
	PreInit();
	CMeshGreenery::Init();
	InitGrown();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing's grown yet, whether it's new or has been loaded.
//
//////////////////////////////////////////////////////////////////////////
void CMeshGrown::InitGrown(void)
{
	SGrowth	sGrowth;

	sGrowth.Init();
	mcGrowth.Init(&sGrowth);
	mcStems.Init();
	mbGrown = false;
	memset(mafGrown, 0, sizeof(mafGrown));
}


//noinspection RepeatedPattern: the fields described, as each class describes its own.
void CMeshGrown::Class(void)
{
	CMeshGreenery::Class();
	M_Class();
	U_Unknown(CGrowth, mcGrowth);
	U_Unknown(CStems, mcStems);
	U_Unknown(bool, mbGrown);
	U_Unknown(float64[MESH_GROWN_SETTINGS], mafGrown);
}


bool CMeshGrown::Load(CObjectReader* pcFile)
{
	ReturnOnFalse(CMeshGreenery::Load(pcFile));
	InitGrown();
	return true;
}


void CMeshGrown::Free(void)
{
	mcStems.Kill();
	mcGrowth.Kill();
	CMeshGreenery::Free();
}


bool CMeshGrown::UsesSurroundings(void) { return true; }
void CMeshGrown::SetSurroundings(Ptr<CSurroundings> pSurroundings)
{
	mbGrown = mbGrown && mpSurroundings.IsNull() && pSurroundings.IsNull();
	CMeshGenerator::SetSurroundings(pSurroundings);
}
CGrowth* CMeshGrown::GetGrowth(void) { return &mcGrowth; }
CStems* CMeshGrown::GetStems(void) { return &mcStems; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMeshGrown::Grow(void)
{
	SGrowth	sGrowth;
	float64	afSettings[MESH_GROWN_SETTINGS];
	size	uiSize;

	uiSize = GetWoodSettings(afSettings) * sizeof(float64);
	if (mbGrown && (memcmp(mafGrown, afSettings, uiSize) == 0))
	{
		return true;
	}
	mbGrown = false;
	GetGrowthSettings(&sGrowth);
	mcGrowth.Kill();
	mcGrowth.Init(&sGrowth);
	mcGrowth.SetSurroundings(mpSurroundings.IsNull() ? NULL : &mpSurroundings);
	PlantAll();
	if (!mcGrowth.Grow(WholeSetting(GetGrown()->iAge), mpiStop))
	{
		return false;
	}
	MakeStems();
	memcpy(mafGrown, afSettings, uiSize);
	mbGrown = true;
	return true;
}


int32 CMeshGrown::GetWoodSettings(float64* pafDest)
{
	int32	iNumSettings;
	int32	iLeaves;
	int32	iNum;
	int32	i;

	GetParameters(&iNumSettings);
	iLeaves = GetGrown()->iLeaves;
	iNum = 0;
	for (i = 0; i < iNumSettings; i++)
	{
		if ((i < iLeaves) || (i >= iLeaves + MGS_NumSettings))
		{
			pafDest[iNum] = mafSettings[i];
			iNum++;
		}
	}
	return iNum;
}


//With no roots.
void CMeshGrown::MakeStems(void)
{
	SStemRoots	sRoots;

	memset(&sRoots, 0, sizeof(sRoots));
	mcStems.Make(&mcGrowth, &sRoots);
}


bool CMeshGrown::Prepare(void) { return Grow(); }
void CMeshGrown::AddWood(CMeshWood* pcWood) { pcWood->AddTubes(&mcStems, 0.0f); }


float32 CMeshGrown::GetTwig(void)
{
	SGrowth	sGrowth;

	GetGrowthSettings(&sGrowth);
	return sGrowth.fTwig;
}


//////////////////////////////////////////////////////////////////////////
//
// A leaf's size is in joints, so a plant with longer joints has larger
// leaves and is the same shape.
//
//////////////////////////////////////////////////////////////////////////
void CMeshGrown::PlaceLeaves(CMeshLeaves* pcLeaves, int32 iMostFaces)
{
	const SMeshGrown*	psGrown;
	SMeshFoliage		sFoliage;

	psGrown = GetGrown();
	sFoliage.iPerJoint = WholeSetting(psGrown->iLeaves);
	sFoliage.iYears = WholeSetting(psGrown->iLeaves + MGS_LeafYears);
	sFoliage.fShoots = 1.0f;
	sFoliage.fSize = Setting(psGrown->iLeaves + MGS_LeafSize) * Setting(psGrown->iJoint);
	sFoliage.fAngle = Setting(psGrown->iLeaves + MGS_LeafAngle) * GENERATOR_RADIANS;
	sFoliage.fDroop = Setting(psGrown->iLeaves + MGS_LeafDroop);
	sFoliage.iMostFaces = iMostFaces;
	sFoliage.uiSeed = GetSeed();
	pcLeaves->AddFoliage(&mcGrowth, &sFoliage, mpiStop);
}


//////////////////////////////////////////////////////////////////////////
//
// Blossom is where leaves are, on some of the shoots as young: it's in
// clusters with leaves between.
//
//////////////////////////////////////////////////////////////////////////
void CMeshGrown::PlaceFlowers(CMeshFlowers* pcFlowers, int32 iMostFaces)
{
	const SMeshGrown*	psGrown;
	SMeshFoliage		sFoliage;

	psGrown = GetGrown();
	sFoliage.iPerJoint = WholeSetting(psGrown->iLeaves + MGS_Flowers);
	sFoliage.iYears = WholeSetting(psGrown->iLeaves + MGS_LeafYears);
	sFoliage.fShoots = MESH_GROWN_BLOSSOM_SHOOTS;
	sFoliage.fSize = Setting(psGrown->iLeaves + MGS_FlowerSize) * Setting(psGrown->iJoint);
	sFoliage.fAngle = MESH_GROWN_BLOSSOM_ANGLE * GENERATOR_RADIANS;
	sFoliage.fDroop = 0.0f;
	sFoliage.iMostFaces = iMostFaces;
	sFoliage.uiSeed = GetFlowerSeed();
	pcFlowers->AddFoliage(&mcGrowth, &sFoliage, mpiStop);
}

