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
#include "SupportLib/MeshEditor.h"
#include "MeshGrown.h"


#define MESH_GROWN_COARSE			0.5f	//A coarse one's share of the sides,
#define MESH_GROWN_COARSE_LEAVES	0.25f	//and of the leaves' faces.
#define MESH_GROWN_BLOSSOM_ANGLE	50.0f
#define MESH_GROWN_BLOSSOM_SHOOTS	0.4f	//The share of its young shoots, so its leaves show between them.
#define MESH_GROWN_BLOSSOM_SEED		7919	//Its random numbers aren't the leaves'.
#define MESH_GROWN_DEGREES			(N_PI / 180.0f)


static const int32 gaiMeshGrownSheetSlots[MGH_NumSheets] = { PSL_Stem, PSL_Leaf, PSL_Petal, PSL_Centre };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshGrown::Init(void)
{
	PreInit();
	CMeshGenerator::Init();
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
	CMeshGenerator::Class();
	M_Class();
	U_Unknown(CGrowth, mcGrowth);
	U_Unknown(CStems, mcStems);
	U_Unknown(bool, mbGrown);
	U_Unknown(float64[MESH_GROWN_SETTINGS], mafGrown);
}


bool CMeshGrown::Load(CObjectReader* pcFile)
{
	ReturnOnFalse(CMeshGenerator::Load(pcFile));
	InitGrown();
	return true;
}


void CMeshGrown::Free(void)
{
	mcStems.Kill();
	mcGrowth.Kill();
	CMeshGenerator::Free();
}


bool CMeshGrown::UsesSurroundings(void) { return true; }
int32 CMeshGrown::NumSlots(void) { return PSL_NumSlots; }
int32 CMeshGrown::NumSheets(void) { return MGH_NumSheets; }
int32 CMeshGrown::GetSheetSlot(int32 iSheet) { return gaiMeshGrownSheetSlots[iSheet]; }
bool CMeshGrown::IsSheetTwoSided(int32 iSheet) { return (iSheet == MGH_Leaves) || (iSheet == MGH_Petals); }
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


void CMeshGrown::AddWood(CMeshWood* pcWood) { pcWood->AddTubes(&mcStems, 0.0f); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshGrown::Generate(CMeshEditor* pcMeshEditor)
{
	CMeshPart	cPart;
	CMeshWood	cWood;
	SMeshWood	sWood;

	if (!Grow())
	{
		return;
	}
	sWood.fTwig = mcGrowth.GetGrowth()->fTwig;
	sWood.iSides = (int32)(WholeSetting(GetGrown()->iSides) * (IsCoarse() ? MESH_GROWN_COARSE : 1.0f));
	sWood.iSolidSlot = PSL_Stem;
	sWood.iTubeSlot = PSL_NumSlots + MGH_Twigs;
	cPart.Init(pcMeshEditor);
	cWood.Init(&cPart, &sWood);
	AddWood(&cWood);
	AddLeaves(&cPart);
	AddFlowers(&cPart);
	cPart.Finish();
	cPart.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A leaf's size is in joints, so a plant with longer joints has larger
// leaves and is the same shape.
//
//////////////////////////////////////////////////////////////////////////
void CMeshGrown::AddLeaves(CMeshPart* pcPart)
{
	const SMeshGrown*	psGrown;
	CMeshLeaves			cLeaves;
	SMeshFoliage		sFoliage;
	SLeaf				sLeaf;
	int					iFace;

	psGrown = GetGrown();
	GetMeshLeafSettings(&sLeaf, this, psGrown->iLeaves + MGS_LeafWidth);
	sFoliage.iPerJoint = WholeSetting(psGrown->iLeaves);
	sFoliage.iYears = WholeSetting(psGrown->iLeaves + MGS_LeafYears);
	sFoliage.fShoots = 1.0f;
	sFoliage.fSize = Setting(psGrown->iLeaves + MGS_LeafSize) * Setting(psGrown->iJoint);
	sFoliage.fAngle = Setting(psGrown->iLeaves + MGS_LeafAngle) * MESH_GROWN_DEGREES;
	sFoliage.fDroop = Setting(psGrown->iLeaves + MGS_LeafDroop);
	sFoliage.iMostFaces = (int32)(WholeSetting(psGrown->iLeaves + MGS_LeafFaces) * (IsCoarse() ? MESH_GROWN_COARSE_LEAVES : 1.0f));
	sFoliage.uiSeed = (uint32)WholeSetting(psGrown->iSeed);
	iFace = pcPart->GetMesh()->NumFaces();
	cLeaves.Init(pcPart, &sLeaf, sFoliage.uiSeed);
	cLeaves.AddFoliage(&mcGrowth, &sFoliage, mpiStop);
	cLeaves.Kill();
	GiveSlot(pcPart->GetEditor(), iFace, PSL_NumSlots + MGH_Leaves);
}


//////////////////////////////////////////////////////////////////////////
//
// Blossom is where leaves are, on some of the shoots as young: it's in
// clusters with leaves between.
//
//////////////////////////////////////////////////////////////////////////
void CMeshGrown::AddFlowers(CMeshPart* pcPart)
{
	const SMeshGrown*	psGrown;
	CMeshFlowers		cFlowers;
	SMeshFoliage		sFoliage;
	SFlower				sFlower;

	psGrown = GetGrown();
	if (WholeSetting(psGrown->iLeaves + MGS_Flowers) == 0)
	{
		return;
	}
	GetMeshFlowerSettings(&sFlower, this, psGrown->iLeaves + MGS_FlowerSize);
	sFoliage.iPerJoint = WholeSetting(psGrown->iLeaves + MGS_Flowers);
	sFoliage.iYears = WholeSetting(psGrown->iLeaves + MGS_LeafYears);
	sFoliage.fShoots = MESH_GROWN_BLOSSOM_SHOOTS;
	sFoliage.fSize = Setting(psGrown->iLeaves + MGS_FlowerSize) * Setting(psGrown->iJoint);
	sFoliage.fAngle = MESH_GROWN_BLOSSOM_ANGLE * MESH_GROWN_DEGREES;
	sFoliage.fDroop = 0.0f;
	sFoliage.iMostFaces = (int32)(WholeSetting(psGrown->iLeaves + MGS_FlowerFaces) * (IsCoarse() ? MESH_GROWN_COARSE_LEAVES : 1.0f));
	sFoliage.uiSeed = (uint32)WholeSetting(psGrown->iSeed) + MESH_GROWN_BLOSSOM_SEED;
	cFlowers.Init(pcPart, &sFlower, sFoliage.uiSeed, PSL_NumSlots + MGH_Petals, PSL_NumSlots + MGH_Centres);
	cFlowers.AddFoliage(&mcGrowth, &sFoliage, mpiStop);
	cFlowers.Kill();
}


//The strips' thinnest is the wood's own.
Ptr<CMeshSheet> CMeshGrown::MakeSheet(ELifetime eLifetime, int32 iSheet)
{
	const SMeshGrown*	psGrown;
	SGrowth				sGrowth;
	SLeaf				sLeaf;
	SFlower				sFlower;

	psGrown = GetGrown();
	switch (iSheet)
	{
	case MGH_Leaves:
		GetMeshLeafSettings(&sLeaf, this, psGrown->iLeaves + MGS_LeafWidth);
		return CMeshLeaves::MakeSheet(eLifetime, &sLeaf, (uint32)WholeSetting(psGrown->iSeed));
	case MGH_Petals:
		GetMeshFlowerSettings(&sFlower, this, psGrown->iLeaves + MGS_FlowerSize);
		return CMeshLeaves::MakeSheet(eLifetime, &sFlower.sPetal, (uint32)WholeSetting(psGrown->iSeed) + MESH_GROWN_BLOSSOM_SEED);
	case MGH_Centres:
		return CMeshFlowers::MakeCentreSheet(eLifetime);
	default:
		GetGrowthSettings(&sGrowth);
		return CMeshWood::MakeSheet(eLifetime, sGrowth.fTwig);
	}
}

