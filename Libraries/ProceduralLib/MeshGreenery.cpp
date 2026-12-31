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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshEditor.h"
#include "MeshGreenery.h"


#define MESH_GREENERY_COARSE		0.5f	//A coarse one's share of the sides,
#define MESH_GREENERY_COARSE_LEAVES	0.25f	//and of the leaves' faces.
#define MESH_GREENERY_FLOWER_SEED	7919	//The flowers' random numbers aren't the leaves'.


static const char* gaszMeshGreenerySlots[PSL_NumSlots] = { NULL, "Leaf", "Petal", "Centre" };  //The stems' name is the plant's own.
static const int32 gaiMeshGreenerySheetSlots[MGH_NumSheets] = { PSL_Stem, PSL_Leaf, PSL_Petal, PSL_Centre };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshGreenery::Init(void)
{
	PreInit();
	CMeshGenerator::Init();
	PostInit();
}


void CMeshGreenery::Class(void)
{
	CMeshGenerator::Class();
	M_Class();
}


int32 CMeshGreenery::NumSlots(void) { return PSL_NumSlots; }
const char* CMeshGreenery::GetSlotName(int32 iSlot) { return (iSlot == PSL_Stem) ? GetGreenery()->szStem : gaszMeshGreenerySlots[iSlot]; }
int32 CMeshGreenery::NumSheets(void) { return MGH_NumSheets; }
int32 CMeshGreenery::GetSheetSlot(int32 iSheet) { return gaiMeshGreenerySheetSlots[iSheet]; }
bool CMeshGreenery::IsSheetTwoSided(int32 iSheet) { return (iSheet == MGH_Leaves) || (iSheet == MGH_Petals); }
const char* CMeshGreenery::GetPresetsName(void) { return GetGreenery()->szPresets; }
int32 CMeshGreenery::NumPresets(void) { return NumPlantSpecies(GetGreenery()->eGenerator); }
const char* CMeshGreenery::GetPresetName(int32 iPreset) { return GetPlantSpecies(GetGreenery()->eGenerator, iPreset)->szName; }
Ptr<CSolidTexture> CMeshGreenery::MakePresetMaterial(ELifetime eLifetime, int32 iPreset, int32 iSlot) { return MakePlantMaterial(eLifetime, GetPlantSpecies(GetGreenery()->eGenerator, iPreset), iSlot, iPreset); }
uint32 CMeshGreenery::GetSeed(void) { return (uint32)WholeSetting(GetGreenery()->iSeed); }
uint32 CMeshGreenery::GetFlowerSeed(void) { return GetSeed() + MESH_GREENERY_FLOWER_SEED; }
bool CMeshGreenery::Prepare(void) { return true; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshGreenery::GivePreset(int32 iPreset)
{
	const SPlantSpecies*	psSpecies;

	psSpecies = GetPlantSpecies(GetGreenery()->eGenerator, iPreset);
	GiveValues(psSpecies->pasShape, psSpecies->iNumShape);
	if (GetGreenery()->iLight != -1)
	{
		SetParameterValue(GetGreenery()->iLight, psSpecies->sNeeds.fLight);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshGreenery::Generate(CMeshEditor* pcMeshEditor)
{
	CMeshPart	cPart;
	CMeshWood	cWood;
	SMeshWood	sWood;

	if (!Prepare())
	{
		return;
	}
	sWood.fTwig = GetTwig();
	sWood.iSides = (int32)(WholeSetting(GetGreenery()->iSides) * (IsCoarse() ? MESH_GREENERY_COARSE : 1.0f));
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
//
//////////////////////////////////////////////////////////////////////////
void CMeshGreenery::AddLeaves(CMeshPart* pcPart)
{
	const SMeshGreenery*	psGreenery;
	CMeshLeaves				cLeaves;
	SLeaf					sLeaf;
	int						iFace;

	psGreenery = GetGreenery();
	GetMeshLeafSettings(&sLeaf, this, psGreenery->iLeaf);
	iFace = pcPart->GetMesh()->NumFaces();
	cLeaves.Init(pcPart, &sLeaf, GetSeed());
	PlaceLeaves(&cLeaves, (int32)(WholeSetting(psGreenery->iLeaf + MLS_Faces) * (IsCoarse() ? MESH_GREENERY_COARSE_LEAVES : 1.0f)));
	cLeaves.Kill();
	GiveSlot(pcPart->GetEditor(), iFace, PSL_NumSlots + MGH_Leaves);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshGreenery::AddFlowers(CMeshPart* pcPart)
{
	const SMeshGreenery*	psGreenery;
	CMeshFlowers			cFlowers;
	SFlower					sFlower;

	psGreenery = GetGreenery();
	if (WholeSetting(psGreenery->iFlowers) == 0)
	{
		return;
	}
	GetMeshFlowerSettings(&sFlower, this, psGreenery->iFlower);
	cFlowers.Init(pcPart, &sFlower, GetFlowerSeed(), PSL_NumSlots + MGH_Petals, PSL_NumSlots + MGH_Centres);
	PlaceFlowers(&cFlowers, GetMostFlowerFaces());
	cFlowers.Kill();
}


int32 CMeshGreenery::GetMostFlowerFaces(void) { return (int32)(WholeSetting(GetGreenery()->iFlower + MFS_Faces) * (IsCoarse() ? MESH_GREENERY_COARSE_LEAVES : 1.0f)); }
float32 CMeshGreenery::GetFlowersKept(int64 iAll)
{
	SFlower	sFlower;
	float32	fLarger;

	GetMeshFlowerSettings(&sFlower, this, GetGreenery()->iFlower);
	return CMeshFlowers::ShareFaces(iAll, CMeshFlowers::NumFlowerFaces(&sFlower, GetFlowerSeed()), GetMostFlowerFaces(), &fLarger);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMeshSheet> CMeshGreenery::MakeSheet(ELifetime eLifetime, int32 iSheet)
{
	SLeaf	sLeaf;
	SFlower	sFlower;

	switch (iSheet)
	{
	case MGH_Leaves:
		GetMeshLeafSettings(&sLeaf, this, GetGreenery()->iLeaf);
		return CMeshLeaves::MakeSheet(eLifetime, &sLeaf, GetSeed());
	case MGH_Petals:
		GetMeshFlowerSettings(&sFlower, this, GetGreenery()->iFlower);
		return CMeshLeaves::MakeSheet(eLifetime, &sFlower.sPetal, GetFlowerSeed());
	case MGH_Centres:
		return CMeshFlowers::MakeCentreSheet(eLifetime);
	default:
		return CMeshWood::MakeSheet(eLifetime, GetTwig());
	}
}

