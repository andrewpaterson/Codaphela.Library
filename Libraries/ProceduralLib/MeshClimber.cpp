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
#include "BaseLib/Numbers.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "ClimberKinds.h"
#include "MeshClimber.h"


#define MESH_CLIMBER_TWIG		0.02f	//A thinnest stem's radius, in joints.
#define MESH_CLIMBER_DEGREES	(N_PI / 180.0f)


static const char* gaszMeshClimberSlots[PSL_NumSlots] = { "Stem", "Leaf", "Petal", "Centre" };
static const SMeshGrown gsMeshClimberGrown = { MCS_Age, MCS_Seed, MCS_Joint, MCS_Sides, MCS_Leaves };


static const SMeshModifierParameter gasMeshClimberParameters[] =
{
	{ "Age",			MMPK_Whole,	MMPU_None,		1.0,	40.0,						8.0,	NULL,	0 },
	{ "Growth",			MMPK_Float,	MMPU_None,		0.5,	8.0,						3.5,	NULL,	0 },
	{ "Cling",			MMPK_Float,	MMPU_None,		0.0,	1.0,						0.9,	NULL,	0 },
	{ "Climb",			MMPK_Float,	MMPU_None,		-1.0,	1.0,						0.3,	NULL,	0 },
	{ "Spread",			MMPK_Float,	MMPU_Degrees,	5.0,	100.0,						50.0,	NULL,	0 },
	{ "Hang",			MMPK_Float,	MMPU_None,		0.0,	1.0,						0.3,	NULL,	0 },
	{ "Thickness",		MMPK_Float,	MMPU_None,		0.2,	4.0,						1.0,	NULL,	0 },
	{ "Seed",			MMPK_Whole,	MMPU_Seed,		0.0,	MESH_GENERATOR_LAST_SEED,	1.0,	NULL,	0 },

	{ "Joint length",	MMPK_Float,	MMPU_Length,	MESH_SHAPE_SMALLEST_LENGTH,	MESH_SHAPE_LARGEST_LENGTH,	0.08,	NULL,	0 },
	{ "Stems",			MMPK_Whole,	MMPU_None,		1.0,	20.0,						4.0,	NULL,	0 },
	{ "Reach",			MMPK_Float,	MMPU_None,		0.0,	40.0,						10.0,	NULL,	0,	true },
	{ "Stem",			MMPK_Float,	MMPU_None,		0.3,	0.7,						0.55,	NULL,	0,	true },
	{ "Light pull",		MMPK_Float,	MMPU_None,		0.0,	1.0,						0.25,	NULL,	0,	true },
	{ "Wander",			MMPK_Float,	MMPU_None,		0.0,	0.5,						0.2,	NULL,	0,	true },
	{ "Shade",			MMPK_Float,	MMPU_None,		0.05,	1.0,						0.15,	NULL,	0,	true },
	{ "Shedding",		MMPK_Float,	MMPU_None,		0.0,	1.0,						0.05,	NULL,	0,	true },
	{ "Bud years",		MMPK_Whole,	MMPU_None,		1.0,	10.0,						5.0,	NULL,	0,	true },
	{ "Thickening",		MMPK_Float,	MMPU_None,		1.8,	3.5,						2.6,	NULL,	0,	true },
	{ "Sides",			MMPK_Whole,	MMPU_None,		3.0,	16.0,						4.0,	NULL,	0,	true },
	{ "Sun",			MMPK_Float,	MMPU_None,		0.0,	1.0,						0.2,	NULL,	0,	true },
	{ "Sun around",		MMPK_Float,	MMPU_Degrees,	0.0,	360.0,						135.0,	NULL,	0,	true },
	{ "Sun height",		MMPK_Float,	MMPU_Degrees,	0.0,	90.0,						50.0,	NULL,	0,	true },

	{ "Leaves",			MMPK_Whole,	MMPU_None,		0.0,	8.0,						1.0,	NULL,	0 },
	{ "Leaf years",		MMPK_Whole,	MMPU_None,		1.0,	8.0,						4.0,	NULL,	0,	true },
	{ "Leaf size",		MMPK_Float,	MMPU_None,		0.1,	10.0,						1.1,	NULL,	0 },
	{ "Leaf angle",		MMPK_Float,	MMPU_Degrees,	0.0,	120.0,						70.0,	NULL,	0,	true },
	{ "Leaf droop",		MMPK_Float,	MMPU_None,		0.0,	3.0,						0.6,	NULL,	0,	true },
	MESH_LEAF_PARAMETERS
	{ "Leaf faces",		MMPK_Whole,	MMPU_None,		0.0,	1000000.0,					50000.0,	NULL,	0,	true },

	{ "Blossom",		MMPK_Whole,	MMPU_None,		0.0,	8.0,						0.0,	NULL,	0 },
	MESH_FLOWER_PARAMETERS
};
GENERATOR_TABLE(gasMeshClimberParameters, MCS_NumSettings);
MESH_GROWN_TABLE(MCS_Leaves, MCS_FlowerFaces, MCS_NumSettings);


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshClimber::Init(void)
{
	PreInit();
	CMeshGrown::Init();
	PostInit();
}


void CMeshClimber::Class(void)
{
	CMeshGrown::Class();
	M_Class();
}


const SMeshModifierParameter* CMeshClimber::GetParameters(int32* piNumParameters)
{
	*piNumParameters = MCS_NumSettings;
	return gasMeshClimberParameters;
}


const SMeshGrown* CMeshClimber::GetGrown(void) { return &gsMeshClimberGrown; }
const char* CMeshClimber::GetSlotName(int32 iSlot) { return gaszMeshClimberSlots[iSlot]; }
const char* CMeshClimber::GetPresetsName(void) { return "Kind"; }
int32 CMeshClimber::NumPresets(void) { return NumClimberKinds(); }
const char* CMeshClimber::GetPresetName(int32 iPreset) { return GetClimberKind(iPreset)->szName; }
Ptr<CSolidTexture> CMeshClimber::MakePresetMaterial(ELifetime eLifetime, int32 iPreset, int32 iSlot) { return MakePlantMaterial(eLifetime, GetClimberKind(iPreset), iSlot, iPreset); }


//////////////////////////////////////////////////////////////////////////
//
// How old it is, where the sun is and how much work its leaves and flowers
// may be aren't a kind's.
//
//////////////////////////////////////////////////////////////////////////
bool CMeshClimber::KeepsSetting(int32 iSetting)
{
	switch (iSetting)
	{
	case MCS_Age:
	case MCS_Seed:
	case MCS_Sun:
	case MCS_SunAround:
	case MCS_SunHeight:
	case MCS_LeafFaces:
	case MCS_FlowerFaces:
		return true;
	default:
		return false;
	}
}


void CMeshClimber::GivePreset(int32 iPreset)
{
	const SPlantSpecies*	psKind;

	psKind = GetClimberKind(iPreset);
	GiveValues(psKind->pasShape, psKind->iNumShape);
	SetParameterValue(MCS_Shed, psKind->sNeeds.fLight);
}


//////////////////////////////////////////////////////////////////////////
//
// As a tree's, a joint's length is what it's all measured by.
//
//////////////////////////////////////////////////////////////////////////
void CMeshClimber::GetGrowthSettings(SGrowth* psGrowth)
{
	psGrowth->Init();
	psGrowth->uiSeed = (uint32)WholeSetting(MCS_Seed);
	psGrowth->fLength = Setting(MCS_Joint);
	psGrowth->fTwig = Setting(MCS_Thickness) * Setting(MCS_Joint) * MESH_CLIMBER_TWIG;
	psGrowth->fThicken = Setting(MCS_Thicken);
	psGrowth->fVigour = Setting(MCS_Growth);
	psGrowth->fTrunk = Setting(MCS_Stem);
	psGrowth->fAngle = Setting(MCS_Spread) * MESH_CLIMBER_DEGREES;
	psGrowth->fLight = Setting(MCS_Light);
	psGrowth->fWander = Setting(MCS_Wander);
	psGrowth->fShade = Setting(MCS_Shade);
	psGrowth->fShed = Setting(MCS_Shed);
	psGrowth->iBudYears = WholeSetting(MCS_BudYears);
	psGrowth->sSun.Point(Setting(MCS_SunAround) * MESH_CLIMBER_DEGREES, Setting(MCS_SunHeight) * MESH_CLIMBER_DEGREES, Setting(MCS_Sun));
	psGrowth->sClimb.bClimbs = true;
	psGrowth->sClimb.fCling = Setting(MCS_Cling);
	psGrowth->sClimb.fRise = Setting(MCS_Climb);
	psGrowth->sClimb.fHang = Setting(MCS_Hang);
	psGrowth->sClimb.fReach = Setting(MCS_Reach);
}


//All from the one place, each its own way.
void CMeshClimber::PlantAll(void)
{
	SFloat32Vec3	sPosition;
	int32			i;

	sPosition.Zero();
	for (i = 0; i < WholeSetting(MCS_Stems); i++)
	{
		mcGrowth.Plant(&sPosition);
	}
}

