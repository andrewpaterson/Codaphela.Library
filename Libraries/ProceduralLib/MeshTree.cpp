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
#include "SolidStems.h"
#include "MeshTree.h"


#define MESH_TREE_BLEND			1.0f	//How far a branch blends into what it's from, in its own radius.
#define MESH_TREE_CELL			1.4f	//The solid's smallest cell, in the radius of its thinnest stem.
#define MESH_TREE_ROOT_REACH	4.0f	//How far roots go out, in the trunk's radii.
#define MESH_TREE_COARSE		0.5f	//A coarse one's share of the sides.
#define MESH_TREE_DEGREES		(N_PI / 180.0f)


static const SMeshModifierParameter gasMeshTreeParameters[MTS_NumSettings] =
{
	{ "Age",			MMPK_Whole,	MMPU_None,		1.0,	60.0,						18.0,	NULL,	0 },
	{ "Growth",			MMPK_Float,	MMPU_None,		0.5,	4.0,						2.0,	NULL,	0 },
	{ "Trunk",			MMPK_Float,	MMPU_None,		0.3,	0.7,						0.52,	NULL,	0 },
	{ "Branch angle",	MMPK_Float,	MMPU_Degrees,	10.0,	100.0,						46.0,	NULL,	0 },
	{ "Light pull",		MMPK_Float,	MMPU_None,		0.0,	1.0,						0.3,	NULL,	0 },
	{ "Rise",			MMPK_Float,	MMPU_None,		-0.5,	0.5,						0.05,	NULL,	0 },
	{ "Shedding",		MMPK_Float,	MMPU_None,		0.0,	1.0,						0.2,	NULL,	0 },
	{ "Crooked",		MMPK_Float,	MMPU_None,		0.0,	1.0,						0.05,	NULL,	0 },
	{ "Thickness",		MMPK_Float,	MMPU_None,		0.2,	4.0,						1.0,	NULL,	0 },
	{ "Seed",			MMPK_Whole,	MMPU_Seed,		0.0,	MESH_GENERATOR_LAST_SEED,	1.0,	NULL,	0 },

	{ "Joint length",	MMPK_Float,	MMPU_Length,	MESH_SHAPE_SMALLEST_LENGTH,	MESH_SHAPE_LARGEST_LENGTH,	0.15,	NULL,	0 },
	{ "Buds",			MMPK_Whole,	MMPU_None,		1.0,	GROWTH_MOST_BUDS,			1.0,	NULL,	0 },
	{ "Bud turn",		MMPK_Float,	MMPU_Degrees,	0.0,	180.0,						137.5,	NULL,	0 },
	{ "Wander",			MMPK_Float,	MMPU_None,		0.0,	0.5,						0.08,	NULL,	0 },
	{ "Shade",			MMPK_Float,	MMPU_None,		0.05,	1.0,						0.2,	NULL,	0 },
	{ "Bud years",		MMPK_Whole,	MMPU_None,		1.0,	10.0,						3.0,	NULL,	0 },
	{ "Thickening",		MMPK_Float,	MMPU_None,		1.8,	3.5,						2.4,	NULL,	0 },
	{ "Roots",			MMPK_Whole,	MMPU_None,		0.0,	10.0,						5.0,	NULL,	0 },
	{ "Flare",			MMPK_Float,	MMPU_None,		0.0,	2.0,						0.5,	NULL,	0 },
	{ "Solid",			MMPK_Float,	MMPU_None,		0.0,	0.6,						0.25,	NULL,	0 },
	{ "Sides",			MMPK_Whole,	MMPU_None,		3.0,	16.0,						6.0,	NULL,	0 },
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshTree::Init(void)
{
	SGrowth	sGrowth;

	PreInit();
	CMeshGenerator::Init();
	sGrowth.Init();
	mcGrowth.Init(&sGrowth);
	mcStems.Init();
	mbGrown = false;
	memset(mafGrown, 0, sizeof(mafGrown));
	PostInit();
}


void CMeshTree::Class(void)
{
	CMeshGenerator::Class();
	M_Class();
	U_Unknown(CGrowth, mcGrowth);
	U_Unknown(CStems, mcStems);
	M_Pointer(mpSolid);
	U_Bool(mbGrown);
	U_Unknown(float64[MESH_GENERATOR_SETTINGS], mafGrown);
}


void CMeshTree::Free(void)
{
	mcStems.Kill();
	mcGrowth.Kill();
	CMeshGenerator::Free();
}


const SMeshModifierParameter* CMeshTree::GetParameters(int32* piNumParameters)
{
	*piNumParameters = MTS_NumSettings;
	return gasMeshTreeParameters;
}


int32 CMeshTree::NumSlots(void) { return MTL_NumSlots; }
const char* CMeshTree::GetSlotName(int32 iSlot) { return "Bark"; }
int32 CMeshTree::NumSheets(void) { return MTH_NumSheets; }
int32 CMeshTree::GetSheetSlot(int32 iSheet) { return MTL_Bark; }
CGrowth* CMeshTree::GetGrowth(void) { return &mcGrowth; }
CStems* CMeshTree::GetStems(void) { return &mcStems; }


//////////////////////////////////////////////////////////////////////////
//
// A joint's length is what it's all measured by: a tree with longer
// joints is a larger one of the same shape.
//
//////////////////////////////////////////////////////////////////////////
void CMeshTree::GetGrowthSettings(SGrowth* psGrowth)
{
	psGrowth->Init();
	psGrowth->uiSeed = (uint32)WholeSetting(MTS_Seed);
	psGrowth->fTwig *= Setting(MTS_Thickness) * Setting(MTS_Joint) / psGrowth->fLength;
	psGrowth->fLength = Setting(MTS_Joint);
	psGrowth->fThicken = Setting(MTS_Thicken);
	psGrowth->fVigour = Setting(MTS_Growth);
	psGrowth->fTrunk = Setting(MTS_Trunk);
	psGrowth->iBuds = WholeSetting(MTS_Buds);
	psGrowth->fTurn = Setting(MTS_Turn) * MESH_TREE_DEGREES;
	psGrowth->fAngle = Setting(MTS_Angle) * MESH_TREE_DEGREES;
	psGrowth->fLight = Setting(MTS_Light);
	psGrowth->fRise = Setting(MTS_Rise);
	psGrowth->fWander = Setting(MTS_Wander);
	psGrowth->fForks = Setting(MTS_Forks);
	psGrowth->fShade = Setting(MTS_Shade);
	psGrowth->fShed = Setting(MTS_Shed);
	psGrowth->iBudYears = WholeSetting(MTS_BudYears);
}


float32 CMeshTree::LeastSolid(void) { return Setting(MTS_Solid) * mcGrowth.GetPoint(0)->fRadius; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMeshTree::Grow(void)
{
	SGrowth			sGrowth;
	SStemRoots		sRoots;
	SFloat32Vec3	sPosition;

	if (mbGrown && (memcmp(mafGrown, mafSettings, sizeof(mafGrown)) == 0))
	{
		return true;
	}
	mbGrown = false;
	mpSolid = NULL;
	GetGrowthSettings(&sGrowth);
	mcGrowth.Kill();
	mcGrowth.Init(&sGrowth);
	sPosition.Zero();
	mcGrowth.Plant(&sPosition);
	if (!mcGrowth.Grow(WholeSetting(MTS_Age), mpiStop))
	{
		return false;
	}
	sRoots.iRoots = WholeSetting(MTS_Roots);
	sRoots.fFlare = Setting(MTS_Flare);
	sRoots.fReach = MESH_TREE_ROOT_REACH;
	sRoots.uiSeed = sGrowth.uiSeed;
	mcStems.Make(&mcGrowth, &sRoots);
	if (Setting(MTS_Solid) > 0.0f)
	{
		mpSolid = OLMalloc<CShapeStems>(LT_Transient, &mcStems, LeastSolid(), MESH_TREE_BLEND);
	}
	memcpy(mafGrown, mafSettings, sizeof(mafGrown));
	mbGrown = true;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshTree::Generate(CMeshEditor* pcMeshEditor)
{
	CMeshWood	cWood;
	SMeshWood	sWood;
	bool		bSolid;

	if (!Grow())
	{
		return;
	}
	bSolid = mpSolid.IsNotNull() && (mpSolid->NumLengths() > 0) && !IsCoarse();
	sWood.fTwig = mcGrowth.GetGrowth()->fTwig;
	sWood.iSides = (int32)(WholeSetting(MTS_Sides) * (IsCoarse() ? MESH_TREE_COARSE : 1.0f));
	sWood.iSolidSlot = MTL_Bark;
	sWood.iTubeSlot = MTL_NumSlots + MTH_Twigs;
	cWood.Init(pcMeshEditor, &sWood);
	if (bSolid)
	{
		cWood.AddSolid(&mpSolid, LeastSolid() * MESH_TREE_CELL, mpiStop);
	}
	cWood.AddTubes(&mcStems, bSolid ? LeastSolid() : 0.0f);
	cWood.Finish();
	cWood.Kill();
}


//The strips' thinnest is the wood's own.
Ptr<CMeshSheet> CMeshTree::MakeSheet(ELifetime eLifetime, int32 iSheet)
{
	SGrowth	sGrowth;

	GetGrowthSettings(&sGrowth);
	return CMeshWood::MakeSheet(eLifetime, sGrowth.fTwig);
}


Ptr<CSolidTexture> CMeshTree::PlaceTexture(ELifetime eLifetime, int32 iSlot, Ptr<CSolidTexture> pTexture)
{
	if (pTexture.IsNull() || !Grow() || mpSolid.IsNull())
	{
		return pTexture;
	}
	return OLMalloc<CSolidStems>(eLifetime, pTexture, mpSolid);
}
