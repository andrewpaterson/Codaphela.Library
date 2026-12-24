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
#include "BaseLib/FloatHelper.h"
#include "BaseLib/Numbers.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshEditor.h"
#include "PlantKinds.h"
#include "Stems.h"
#include "MeshPlant.h"


#define MESH_PLANT_DEGREES			(N_PI / 180.0f)
#define MESH_PLANT_STRAIGHT			0.0001f	//A stem that bends less than this is straight.
#define MESH_PLANT_COARSE			0.5f	//A coarse one's share of the sides,
#define MESH_PLANT_COARSE_LEAVES	0.25f	//and of the leaves' faces.
#define MESH_PLANT_FACE_IN			0.3f	//How far a leaf's face is turned from up towards its stem, so an upright one curls outwards.


//What a random number is for (GeneratorRandom).
enum EMeshPlantRandom
{
	MPR_Around = 3000,
	MPR_Out,
	MPR_Lean,
	MPR_Length,
	MPR_LeafStart,
	MPR_LeafTurn,
	MPR_LeafAngle,
	MPR_LeafSize,
	MPR_LeafDroop,
	MPR_LeafVariant,
	MPR_LeafKept,
};


static const SMeshModifierParameter gasMeshPlantParameters[MPS_NumSettings] =
{
	{ "Size",			MMPK_Float,	MMPU_Length,	MESH_SHAPE_SMALLEST_LENGTH,	MESH_SHAPE_LARGEST_LENGTH,	0.5,	NULL,	0 },
	{ "Stems",			MMPK_Whole,	MMPU_None,		1.0,	400.0,						3.0,	NULL,	0 },
	{ "Spread",			MMPK_Float,	MMPU_None,		0.0,	5.0,						0.08,	NULL,	0 },
	{ "Height",			MMPK_Float,	MMPU_None,		0.0,	5.0,						0.8,	NULL,	0 },
	{ "Thickness",		MMPK_Float,	MMPU_None,		0.001,	0.5,						0.015,	NULL,	0 },
	{ "Lean",			MMPK_Float,	MMPU_Degrees,	0.0,	90.0,						14.0,	NULL,	0 },
	{ "Bend",			MMPK_Float,	MMPU_Degrees,	-90.0,	180.0,						10.0,	NULL,	0 },
	{ "Seed",			MMPK_Whole,	MMPU_Seed,		0.0,	MESH_GENERATOR_LAST_SEED,	1.0,	NULL,	0 },
	{ "Taper",			MMPK_Float,	MMPU_None,		0.05,	1.0,						0.5,	NULL,	0,	true },
	{ "Stem rows",		MMPK_Whole,	MMPU_None,		1.0,	32.0,						6.0,	NULL,	0,	true },
	{ "Sides",			MMPK_Whole,	MMPU_None,		3.0,	24.0,						5.0,	NULL,	0,	true },

	{ "Leaves",			MMPK_Whole,	MMPU_None,		0.0,	80.0,						9.0,	NULL,	0 },
	{ "Leaf size",		MMPK_Float,	MMPU_None,		0.02,	5.0,						0.5,	NULL,	0 },
	{ "Leaf angle",		MMPK_Float,	MMPU_Degrees,	0.0,	150.0,						75.0,	NULL,	0 },
	{ "Top angle",		MMPK_Float,	MMPU_Degrees,	0.0,	150.0,						25.0,	NULL,	0,	true },
	{ "Top size",		MMPK_Float,	MMPU_None,		0.05,	2.0,						0.45,	NULL,	0,	true },
	{ "Leaves from",	MMPK_Float,	MMPU_None,		0.0,	1.0,						0.15,	NULL,	0,	true },
	{ "Leaves together",	MMPK_Whole,	MMPU_None,	1.0,	8.0,						1.0,	NULL,	0,	true },
	{ "Leaf turn",		MMPK_Float,	MMPU_Degrees,	0.0,	180.0,						137.5,	NULL,	0,	true },
	{ "Leaf droop",		MMPK_Float,	MMPU_None,		0.0,	3.0,						0.1,	NULL,	0,	true },
	MESH_LEAF_PARAMETERS
	{ "Leaf faces",		MMPK_Whole,	MMPU_None,		0.0,	1000000.0,					100000.0,	NULL,	0,	true },
};


//////////////////////////////////////////////////////////////////////////
//
// Its direction leans steadily further as it goes, so it's part of a
// circle, and where it has got to is that direction added up.
//
//////////////////////////////////////////////////////////////////////////
void SMeshPlantStem::GetPlace(float32 fAlong, SFloat32Vec3* psPosition, SFloat32Vec3* psDirection)
{
	float32	fAngle;
	float32	fUp;
	float32	fAcross;

	fAngle = fLean + fBend * fAlong;
	if (fabsf(fBend) < MESH_PLANT_STRAIGHT)
	{
		fUp = cosf(fLean) * fAlong;
		fAcross = sinf(fLean) * fAlong;
	}
	else
	{
		fUp = (sinf(fAngle) - sinf(fLean)) / fBend;
		fAcross = (cosf(fLean) - cosf(fAngle)) / fBend;
	}
	*psPosition = sFoot + sOut * (fAcross * fLength);
	psPosition->y += fUp * fLength;
	*psDirection = sOut * sinf(fAngle);
	psDirection->y += cosf(fAngle);
}


void CMeshPlant::Init(void)
{
	PreInit();
	CMeshGenerator::Init();
	PostInit();
}


void CMeshPlant::Class(void)
{
	CMeshGenerator::Class();
	M_Class();
}


void CMeshPlant::Free(void) { CMeshGenerator::Free(); }


const SMeshModifierParameter* CMeshPlant::GetParameters(int32* piNumParameters)
{
	*piNumParameters = MPS_NumSettings;
	return gasMeshPlantParameters;
}


int32 CMeshPlant::NumSlots(void) { return MPL_NumSlots; }
const char* CMeshPlant::GetSlotName(int32 iSlot) { return (iSlot == MPL_Leaf) ? "Leaf" : "Stem"; }
int32 CMeshPlant::NumSheets(void) { return MPH_NumSheets; }
int32 CMeshPlant::GetSheetSlot(int32 iSheet) { return (iSheet == MPH_Leaves) ? MPL_Leaf : MPL_Stem; }
const char* CMeshPlant::GetPresetsName(void) { return "Kind"; }
int32 CMeshPlant::NumPresets(void) { return NumPlantKinds(); }
const char* CMeshPlant::GetPresetName(int32 iPreset) { return GetPlantKind(iPreset)->szName; }
bool CMeshPlant::KeepsSetting(int32 iSetting) { return (iSetting == MPS_Seed) || (iSetting == MPS_LeafFaces); }
void CMeshPlant::GivePreset(int32 iPreset) { GiveValues(GetPlantKind(iPreset)->pasShape, GetPlantKind(iPreset)->iNumShape); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSolidTexture> CMeshPlant::MakePresetMaterial(ELifetime eLifetime, int32 iPreset, int32 iSlot)
{
	const SPlantSpecies*	psKind;

	psKind = GetPlantKind(iPreset);
	return (iSlot == MPL_Leaf) ? MakeSolidLeaf(eLifetime, &psKind->sLeaf, iPreset) : MakeSolidBark(eLifetime, &psKind->sStem, iPreset);
}


//////////////////////////////////////////////////////////////////////////
//
// Stems are spread evenly over a circle, and lean out from its middle, the
// more the further out they are.  One alone is at the middle.
//
//////////////////////////////////////////////////////////////////////////
void CMeshPlant::GetStem(SMeshPlantStem* psStem, int32 iStem)
{
	uint32	uiSeed;
	float32	fAround;
	float32	fOut;

	uiSeed = (uint32)WholeSetting(MPS_Seed);
	fAround = 2.0f * N_PI * GeneratorRandom(uiSeed, MPR_Around, iStem);
	psStem->iNumber = iStem;
	psStem->sOut.Init(cosf(fAround), 0.0f, sinf(fAround));
	psStem->sFoot.Zero();
	psStem->fLean = Setting(MPS_Lean) * MESH_PLANT_DEGREES;
	psStem->fBend = Setting(MPS_Bend) * MESH_PLANT_DEGREES;
	psStem->fLength = Setting(MPS_Height) * Setting(MPS_Size);
	if (WholeSetting(MPS_Stems) > 1)
	{
		fOut = sqrtf(GeneratorRandom(uiSeed, MPR_Out, iStem));
		psStem->sFoot = psStem->sOut * (fOut * Setting(MPS_Spread) * Setting(MPS_Size));
		psStem->fLean *= (0.25f + 0.75f * fOut) * GeneratorRandomBetween(0.7f, 1.2f, uiSeed, MPR_Lean, iStem);
		psStem->fLength *= GeneratorRandomBetween(0.7f, 1.1f, uiSeed, MPR_Length, iStem);
	}
}


float32 CMeshPlant::StemRadius(float32 fAlong) { return Setting(MPS_Thickness) * Setting(MPS_Size) * (1.0f + (Setting(MPS_Taper) - 1.0f) * fAlong); }
float32 CMeshPlant::ThinnestStrip(void) { return StemRadius(0.0f) / (float32)(1 << (MESH_WOOD_STRIPS - 1)); }  //So the widest is a foot's.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshPlant::AddStems(CMeshPart* pcPart)
{
	CStems			cStems;
	CMeshWood		cWood;
	SMeshWood		sWood;
	SMeshPlantStem	sStem;
	SStem*			psStem;
	SFloat32Vec3	sPosition;
	SFloat32Vec3	sDirection;
	float32			fAlong;
	int32			iRows;
	int32			iRow;
	int32			i;

	cStems.Init();
	iRows = WholeSetting(MPS_Steps);
	for (i = 0; (Setting(MPS_Height) > 0.0f) && (i < WholeSetting(MPS_Stems)); i++)
	{
		GetStem(&sStem, i);
		psStem = cStems.AddStem(-1, i);
		for (iRow = 0; iRow <= iRows; iRow++)
		{
			fAlong = (float32)iRow / iRows;
			sStem.GetPlace(fAlong, &sPosition, &sDirection);
			cStems.AddJoint(psStem, &sPosition, StemRadius(fAlong));
		}
	}
	sWood.fTwig = ThinnestStrip();
	sWood.iSides = (int32)(WholeSetting(MPS_Sides) * (IsCoarse() ? MESH_PLANT_COARSE : 1.0f));
	sWood.iSides = (sWood.iSides < 3) ? 3 : sWood.iSides;
	sWood.iSolidSlot = MPL_Stem;
	sWood.iTubeSlot = MPL_NumSlots + MPH_Stems;
	cWood.Init(pcPart, &sWood);
	cWood.AddTubes(&cStems, 0.0f);
	cStems.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Leaves are at joints from MPS_LeavesFrom up to the stem's end, so many
// at each, a joint's turned from the last's.  From the first joint's to the
// last's their angle and size go from the leaf's to the top's.  A stem with
// one joint of them has the top's.
//
//////////////////////////////////////////////////////////////////////////
void CMeshPlant::PlaceLeaf(SMeshLeaf* psDest, SMeshPlantStem* psStem, int32 iLeaf)
{
	SFloat32Vec3	sPosition;
	SFloat32Vec3	sDirection;
	SFloat32Vec3	sUp;
	SFloat32Vec3	sAside;
	SFloat32Vec3	sSide;
	uint32			uiSeed;
	float32			fUp;
	float32			fAlong;
	float32			fTurn;
	float32			fAngle;
	int32			iTogether;
	int32			iJoints;
	int32			iJoint;

	uiSeed = (uint32)WholeSetting(MPS_Seed);
	iTogether = WholeSetting(MPS_Together);
	iJoints = (WholeSetting(MPS_Leaves) + iTogether - 1) / iTogether;
	iJoint = iLeaf / iTogether;
	fUp = (iJoints == 1) ? 1.0f : (float32)iJoint / (iJoints - 1);
	fAlong = Setting(MPS_LeavesFrom) + (1.0f - Setting(MPS_LeavesFrom)) * fUp;
	psStem->GetPlace(fAlong, &sPosition, &sDirection);

	fTurn = 2.0f * N_PI * GeneratorRandom(uiSeed, MPR_LeafStart, psStem->iNumber) + iJoint * Setting(MPS_LeafTurn) * MESH_PLANT_DEGREES;
	fTurn += 2.0f * N_PI * (iLeaf % iTogether) / iTogether + GeneratorRandomBetween(-0.2f, 0.2f, uiSeed, MPR_LeafTurn, psStem->iNumber, iLeaf);
	sUp.Init(0.0f, 1.0f, 0.0f);
	Float32Vec3Cross(&sAside, &sUp, &psStem->sOut);  //Across the plane the stem bends in, so across the stem all along it.
	Float32Vec3RotateAboutNormalisedAxis(&sSide, sAside, fTurn, sDirection);

	fAngle = Setting(MPS_LeafAngle) + (Setting(MPS_TopAngle) - Setting(MPS_LeafAngle)) * fUp;
	fAngle *= MESH_PLANT_DEGREES * GeneratorRandomBetween(0.85f, 1.15f, uiSeed, MPR_LeafAngle, psStem->iNumber, iLeaf);
	psDest->sFoot = sPosition;
	if (psStem->fLength > 0.0f)
	{
		psDest->sFoot += sSide * StemRadius(fAlong);
	}
	psDest->sAlong = sDirection * cosf(fAngle) + sSide * sinf(fAngle);
	psDest->sAlong.y -= Setting(MPS_LeafDroop) * GeneratorRandomBetween(0.5f, 1.5f, uiSeed, MPR_LeafDroop, psStem->iNumber, iLeaf);
	psDest->sAlong.Normalize();
	psDest->sFace.Init(-psDest->sAlong.x * MESH_PLANT_FACE_IN, 1.0f, -psDest->sAlong.z * MESH_PLANT_FACE_IN);
	psDest->fSize = Setting(MPS_LeafSize) * Setting(MPS_Size) * (1.0f + (Setting(MPS_TopSize) - 1.0f) * ((iJoints == 1) ? 0.0f : fUp));
	psDest->fSize *= GeneratorRandomBetween(0.75f, 1.1f, uiSeed, MPR_LeafSize, psStem->iNumber, iLeaf);
	psDest->iVariant = (int32)(GeneratorRandom(uiSeed, MPR_LeafVariant, psStem->iNumber, iLeaf) * LEAF_VARIANTS);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshPlant::AddLeaves(CMeshPart* pcPart)
{
	CMeshLeaves		cLeaves;
	SLeaf			sLeaf;
	SMeshLeaf		sPlace;
	SMeshPlantStem	sStem;
	uint32			uiSeed;
	float32			fKept;
	float32			fLarger;
	int32			iMostFaces;
	int32			iStem;
	int32			iLeaf;
	int				iFace;

	uiSeed = (uint32)WholeSetting(MPS_Seed);
	GetMeshLeafSettings(&sLeaf, this, MPS_LeafWidth);
	iFace = pcPart->GetMesh()->NumFaces();
	cLeaves.Init(pcPart, &sLeaf, uiSeed);
	iMostFaces = (int32)(WholeSetting(MPS_LeafFaces) * (IsCoarse() ? MESH_PLANT_COARSE_LEAVES : 1.0f));
	fKept = cLeaves.ShareKept((int64)WholeSetting(MPS_Stems) * WholeSetting(MPS_Leaves), iMostFaces, &fLarger);
	for (iStem = 0; (iStem < WholeSetting(MPS_Stems)) && !IsStopped(); iStem++)
	{
		GetStem(&sStem, iStem);
		for (iLeaf = 0; iLeaf < WholeSetting(MPS_Leaves); iLeaf++)
		{
			if (GeneratorRandom(uiSeed, MPR_LeafKept, iStem, iLeaf) < fKept)
			{
				PlaceLeaf(&sPlace, &sStem, iLeaf);
				sPlace.fSize *= fLarger;
				cLeaves.AddLeaf(&sPlace);
			}
		}
	}
	cLeaves.Kill();
	GiveSlot(pcPart->GetEditor(), iFace, MPL_NumSlots + MPH_Leaves);
}


void CMeshPlant::Generate(CMeshEditor* pcMeshEditor)
{
	CMeshPart	cPart;

	cPart.Init(pcMeshEditor);
	AddStems(&cPart);
	AddLeaves(&cPart);
	cPart.Finish();
	cPart.Kill();
}


Ptr<CMeshSheet> CMeshPlant::MakeSheet(ELifetime eLifetime, int32 iSheet)
{
	SLeaf	sLeaf;

	if (iSheet == MPH_Leaves)
	{
		GetMeshLeafSettings(&sLeaf, this, MPS_LeafWidth);
		return CMeshLeaves::MakeSheet(eLifetime, &sLeaf, (uint32)WholeSetting(MPS_Seed));
	}
	return CMeshWood::MakeSheet(eLifetime, ThinnestStrip());
}

