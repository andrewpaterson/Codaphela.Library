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
#include <string.h>
#include "BaseLib/Numbers.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshEditor.h"
#include "SolidStems.h"
#include "TreeSpecies.h"
#include "MeshTree.h"


#define MESH_TREE_BLEND			1.0f	//How far a branch blends into what it's from, in its own radius.
#define MESH_TREE_CELL			1.4f	//The solid's smallest cell, in the radius of its thinnest stem.
#define MESH_TREE_ROOT_REACH	4.0f	//How far roots go out, in the trunk's radii.
#define MESH_TREE_COARSE		0.5f	//A coarse one's share of the sides,
#define MESH_TREE_COARSE_LEAVES	0.25f	//and of the leaves' faces.
#define MESH_TREE_BLOSSOM_ANGLE	50.0f
#define MESH_TREE_BLOSSOM_SEED	7919	//Its random numbers aren't the leaves'.
#define MESH_TREE_DEGREES		(N_PI / 180.0f)
#define MESH_TREE_PLACES		12		//How many places are tried for each tree of a stand.


//What a random number is for (GeneratorRandom).
enum EMeshTreeRandom
{
	MTR_PlaceAround = 1200,
	MTR_PlaceOut,
};


static const char* gaszMeshTreeSlots[MTL_NumSlots] = { "Bark", "Leaf", "Petal", "Centre" };
static const int32 gaiMeshTreeSheetSlots[MTH_NumSheets] = { MTL_Bark, MTL_Leaf, MTL_Petal, MTL_Centre };


static const SMeshModifierParameter gasMeshTreeParameters[MTS_NumSettings] =
{
	{ "Age",			MMPK_Whole,	MMPU_None,		1.0,	60.0,						18.0,	NULL,	0 },
	{ "Growth",			MMPK_Float,	MMPU_None,		0.5,	4.0,						2.0,	NULL,	0 },
	{ "Trunk",			MMPK_Float,	MMPU_None,		0.3,	0.7,						0.52,	NULL,	0 },
	{ "Branch angle",	MMPK_Float,	MMPU_Degrees,	10.0,	100.0,						46.0,	NULL,	0 },
	{ "Light pull",		MMPK_Float,	MMPU_None,		0.0,	1.0,						0.3,	NULL,	0,	true },
	{ "Rise",			MMPK_Float,	MMPU_None,		-0.5,	0.5,						0.05,	NULL,	0 },
	{ "Shedding",		MMPK_Float,	MMPU_None,		0.0,	1.0,						0.2,	NULL,	0,	true },
	{ "Crooked",		MMPK_Float,	MMPU_None,		0.0,	1.0,						0.05,	NULL,	0 },
	{ "Thickness",		MMPK_Float,	MMPU_None,		0.2,	4.0,						1.0,	NULL,	0 },
	{ "Seed",			MMPK_Whole,	MMPU_Seed,		0.0,	MESH_GENERATOR_LAST_SEED,	1.0,	NULL,	0 },

	{ "Joint length",	MMPK_Float,	MMPU_Length,	MESH_SHAPE_SMALLEST_LENGTH,	MESH_SHAPE_LARGEST_LENGTH,	0.15,	NULL,	0 },
	{ "Buds",			MMPK_Whole,	MMPU_None,		1.0,	GROWTH_MOST_BUDS,			1.0,	NULL,	0,	true },
	{ "Bud turn",		MMPK_Float,	MMPU_Degrees,	0.0,	180.0,						137.5,	NULL,	0,	true },
	{ "Wander",			MMPK_Float,	MMPU_None,		0.0,	0.5,						0.08,	NULL,	0,	true },
	{ "Shade",			MMPK_Float,	MMPU_None,		0.05,	1.0,						0.2,	NULL,	0,	true },
	{ "Bud years",		MMPK_Whole,	MMPU_None,		1.0,	10.0,						3.0,	NULL,	0,	true },
	{ "Thickening",		MMPK_Float,	MMPU_None,		1.8,	3.5,						2.4,	NULL,	0,	true },
	{ "Roots",			MMPK_Whole,	MMPU_None,		0.0,	10.0,						5.0,	NULL,	0,	true },
	{ "Flare",			MMPK_Float,	MMPU_None,		0.0,	2.0,						0.5,	NULL,	0,	true },
	{ "Solid",			MMPK_Float,	MMPU_None,		0.0,	0.6,						0.25,	NULL,	0,	true },
	{ "Sides",			MMPK_Whole,	MMPU_None,		3.0,	16.0,						6.0,	NULL,	0,	true },

	{ "Trees",			MMPK_Whole,	MMPU_None,		1.0,	20.0,						1.0,	NULL,	0 },
	{ "Spread",			MMPK_Float,	MMPU_None,		1.0,	200.0,						20.0,	NULL,	0,	true },
	{ "Sun",			MMPK_Float,	MMPU_None,		0.0,	1.0,						0.4,	NULL,	0,	true },
	{ "Sun around",		MMPK_Float,	MMPU_Degrees,	0.0,	360.0,						135.0,	NULL,	0,	true },
	{ "Sun height",		MMPK_Float,	MMPU_Degrees,	0.0,	90.0,						50.0,	NULL,	0,	true },

	{ "Leaves",			MMPK_Whole,	MMPU_None,		0.0,	8.0,						3.0,	NULL,	0 },
	{ "Leaf years",		MMPK_Whole,	MMPU_None,		1.0,	8.0,						2.0,	NULL,	0,	true },
	{ "Leaf size",		MMPK_Float,	MMPU_None,		0.1,	10.0,						1.2,	NULL,	0 },
	{ "Leaf angle",		MMPK_Float,	MMPU_Degrees,	0.0,	120.0,						55.0,	NULL,	0,	true },
	{ "Leaf droop",		MMPK_Float,	MMPU_None,		0.0,	3.0,						0.3,	NULL,	0,	true },
	MESH_LEAF_PARAMETERS
	{ "Leaf faces",		MMPK_Whole,	MMPU_None,		0.0,	1000000.0,					100000.0,	NULL,	0,	true },

	{ "Blossom",		MMPK_Whole,	MMPU_None,		0.0,	8.0,						0.0,	NULL,	0 },
	MESH_FLOWER_PARAMETERS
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
	U_Unknown(float64[MTS_Leaves], mafGrown);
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


bool CMeshTree::UsesSurroundings(void) { return true; }
int32 CMeshTree::NumSlots(void) { return MTL_NumSlots; }
const char* CMeshTree::GetSlotName(int32 iSlot) { return gaszMeshTreeSlots[iSlot]; }
const char* CMeshTree::GetPresetsName(void) { return "Species"; }
int32 CMeshTree::NumPresets(void) { return NumTreeSpecies(); }
const char* CMeshTree::GetPresetName(int32 iPreset) { return GetTreeSpecies(iPreset)->szName; }


Ptr<CSolidTexture> CMeshTree::MakePresetMaterial(ELifetime eLifetime, int32 iPreset, int32 iSlot) { return MakePlantMaterial(eLifetime, GetTreeSpecies(iPreset), iSlot, iPreset); }


//////////////////////////////////////////////////////////////////////////
//
// How old it is, how many there are, where the sun is and how much work
// its leaves and blossom may be aren't a species's.
//
//////////////////////////////////////////////////////////////////////////
bool CMeshTree::KeepsSetting(int32 iSetting)
{
	switch (iSetting)
	{
	case MTS_Age:
	case MTS_Seed:
	case MTS_Trees:
	case MTS_Spread:
	case MTS_Sun:
	case MTS_SunAround:
	case MTS_SunHeight:
	case MTS_LeafFaces:
	case MTS_FlowerFaces:
		return true;
	default:
		return false;
	}
}


void CMeshTree::GivePreset(int32 iPreset)
{
	const SPlantSpecies*	psSpecies;

	psSpecies = GetTreeSpecies(iPreset);
	GiveValues(psSpecies->pasShape, psSpecies->iNumShape);
	SetParameterValue(MTS_Shed, psSpecies->sNeeds.fLight);
}


int32 CMeshTree::NumSheets(void) { return MTH_NumSheets; }
int32 CMeshTree::GetSheetSlot(int32 iSheet) { return gaiMeshTreeSheetSlots[iSheet]; }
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
	float32	fHeight;
	float32	fAround;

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
	fHeight = Setting(MTS_SunHeight) * MESH_TREE_DEGREES;
	fAround = Setting(MTS_SunAround) * MESH_TREE_DEGREES;
	psGrowth->sSun.sTowards.Init(cosf(fHeight) * cosf(fAround), sinf(fHeight), cosf(fHeight) * sinf(fAround));
	psGrowth->sSun.fShare = Setting(MTS_Sun);
}


//////////////////////////////////////////////////////////////////////////
//
// By the thickest trunk: those planted are the first points.
//
//////////////////////////////////////////////////////////////////////////
float32 CMeshTree::LeastSolid(void)
{
	float32	fThickest;
	lsize	u;

	fThickest = 0.0f;
	for (u = 0; (u < mcGrowth.NumPoints()) && (mcGrowth.GetPoint(u)->iParent == -1); u++)
	{
		fThickest = (mcGrowth.GetPoint(u)->fRadius > fThickest) ? mcGrowth.GetPoint(u)->fRadius : fThickest;
	}
	return Setting(MTS_Solid) * fThickest;
}


//////////////////////////////////////////////////////////////////////////
//
// The first tree is where the object is.  Each after it has, of a few
// places chosen at random in the stand's circle, the one furthest from the
// trees there are, so they're apart without being in rows.
//
//////////////////////////////////////////////////////////////////////////
void CMeshTree::PlantAll(void)
{
	SFloat32Vec3	sPosition;
	int32			i;

	sPosition.Zero();
	mcGrowth.Plant(&sPosition);
	for (i = 1; i < WholeSetting(MTS_Trees); i++)
	{
		if (FindPlace(i, &sPosition))
		{
			mcGrowth.Plant(&sPosition);
		}
	}
}


//Not up against what's about it, nor inside it, where there's no light.
bool CMeshTree::CanPlant(SFloat32Vec3* psPosition)
{
	SSurroundingsLight	sLight;
	SFloat32Vec3		sAbove;
	SFloat32Vec3		sOn;

	if (mpSurroundings.IsNull())
	{
		return true;
	}
	sAbove = *psPosition;
	sAbove.y += Setting(MTS_Joint);
	mpSurroundings->GetLight(&sAbove, 0.0f, &mcGrowth.GetGrowth()->sSun, &sLight);
	return (sLight.fOpen > 0.0f) && !mpSurroundings->Nearest(&sAbove, Setting(MTS_Joint) * 0.5f, &sOn);
}


//False if there's no place for it.
bool CMeshTree::FindPlace(int32 iTree, SFloat32Vec3* psPosition)
{
	SFloat32Vec3	sTry;
	SFloat32Vec3	sOffset;
	uint32			uiSeed;
	float32			fOut;
	float32			fAround;
	float32			fNearest;
	float32			fBest;
	lsize			u;
	int32			i;

	uiSeed = (uint32)WholeSetting(MTS_Seed);
	fBest = -1.0f;
	for (i = 0; i < MESH_TREE_PLACES; i++)
	{
		fOut = Setting(MTS_Spread) * Setting(MTS_Joint) * sqrtf(GeneratorRandom(uiSeed, MTR_PlaceOut, iTree, i));
		fAround = 2.0f * N_PI * GeneratorRandom(uiSeed, MTR_PlaceAround, iTree, i);
		sTry.Init(fOut * cosf(fAround), 0.0f, fOut * sinf(fAround));
		if (!CanPlant(&sTry))
		{
			continue;
		}
		fNearest = FLOAT32_BOUNDS_LARGEST;
		for (u = 0; u < mcGrowth.NumPoints(); u++)
		{
			sOffset = mcGrowth.GetPoint(u)->sPosition - sTry;
			fNearest = ((float32)sOffset.SquareMagnitude() < fNearest) ? (float32)sOffset.SquareMagnitude() : fNearest;
		}
		if (fNearest > fBest)
		{
			fBest = fNearest;
			*psPosition = sTry;
		}
	}
	return fBest >= 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMeshTree::Grow(void)
{
	SGrowth		sGrowth;
	SStemRoots	sRoots;

	if (mbGrown && (memcmp(mafGrown, mafSettings, sizeof(mafGrown)) == 0))
	{
		return true;
	}
	mbGrown = false;
	mpSolid = NULL;
	GetGrowthSettings(&sGrowth);
	mcGrowth.Kill();
	mcGrowth.Init(&sGrowth);
	mcGrowth.SetSurroundings(mpSurroundings.IsNull() ? NULL : &mpSurroundings);
	PlantAll();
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
	CMeshPart	cPart;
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
	cPart.Init(pcMeshEditor);
	cWood.Init(&cPart, &sWood);
	if (bSolid)
	{
		cWood.AddSolid(&mpSolid, LeastSolid() * MESH_TREE_CELL, mpiStop);
	}
	cWood.AddTubes(&mcStems, bSolid ? LeastSolid() : 0.0f);
	AddLeaves(&cPart);
	AddFlowers(&cPart);
	cPart.Finish();
	cPart.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A leaf's size is in joints, so a tree with longer joints has larger
// leaves and is the same shape.
//
//////////////////////////////////////////////////////////////////////////
void CMeshTree::AddLeaves(CMeshPart* pcPart)
{
	CMeshLeaves		cLeaves;
	SMeshFoliage	sFoliage;
	SLeaf			sLeaf;
	int				iFace;

	GetMeshLeafSettings(&sLeaf, this, MTS_LeafWidth);
	sFoliage.iPerJoint = WholeSetting(MTS_Leaves);
	sFoliage.iYears = WholeSetting(MTS_LeafYears);
	sFoliage.fSize = Setting(MTS_LeafSize) * Setting(MTS_Joint);
	sFoliage.fAngle = Setting(MTS_LeafAngle) * MESH_TREE_DEGREES;
	sFoliage.fDroop = Setting(MTS_LeafDroop);
	sFoliage.iMostFaces = (int32)(WholeSetting(MTS_LeafFaces) * (IsCoarse() ? MESH_TREE_COARSE_LEAVES : 1.0f));
	sFoliage.uiSeed = (uint32)WholeSetting(MTS_Seed);
	iFace = pcPart->GetMesh()->NumFaces();
	cLeaves.Init(pcPart, &sLeaf, sFoliage.uiSeed);
	cLeaves.AddFoliage(&mcGrowth, &sFoliage, mpiStop);
	cLeaves.Kill();
	GiveSlot(pcPart->GetEditor(), iFace, MTL_NumSlots + MTH_Leaves);
}


//////////////////////////////////////////////////////////////////////////
//
// Blossom is where leaves are, on stems as young.
//
//////////////////////////////////////////////////////////////////////////
void CMeshTree::AddFlowers(CMeshPart* pcPart)
{
	CMeshFlowers	cFlowers;
	SMeshFoliage	sFoliage;
	SFlower			sFlower;

	if (WholeSetting(MTS_Flowers) == 0)
	{
		return;
	}
	GetMeshFlowerSettings(&sFlower, this, MTS_FlowerSize);
	sFoliage.iPerJoint = WholeSetting(MTS_Flowers);
	sFoliage.iYears = WholeSetting(MTS_LeafYears);
	sFoliage.fSize = Setting(MTS_FlowerSize) * Setting(MTS_Joint);
	sFoliage.fAngle = MESH_TREE_BLOSSOM_ANGLE * MESH_TREE_DEGREES;
	sFoliage.fDroop = 0.0f;
	sFoliage.iMostFaces = (int32)(WholeSetting(MTS_FlowerFaces) * (IsCoarse() ? MESH_TREE_COARSE_LEAVES : 1.0f));
	sFoliage.uiSeed = (uint32)WholeSetting(MTS_Seed) + MESH_TREE_BLOSSOM_SEED;
	cFlowers.Init(pcPart, &sFlower, sFoliage.uiSeed, MTL_NumSlots + MTH_Petals, MTL_NumSlots + MTH_Centres);
	cFlowers.AddFoliage(&mcGrowth, &sFoliage, mpiStop);
	cFlowers.Kill();
}


//The strips' thinnest is the wood's own.
Ptr<CMeshSheet> CMeshTree::MakeSheet(ELifetime eLifetime, int32 iSheet)
{
	SGrowth	sGrowth;
	SLeaf	sLeaf;
	SFlower	sFlower;

	switch (iSheet)
	{
	case MTH_Leaves:
		GetMeshLeafSettings(&sLeaf, this, MTS_LeafWidth);
		return CMeshLeaves::MakeSheet(eLifetime, &sLeaf, (uint32)WholeSetting(MTS_Seed));
	case MTH_Petals:
		GetMeshFlowerSettings(&sFlower, this, MTS_FlowerSize);
		return CMeshLeaves::MakeSheet(eLifetime, &sFlower.sPetal, (uint32)WholeSetting(MTS_Seed) + MESH_TREE_BLOSSOM_SEED);
	case MTH_Centres:
		return CMeshFlowers::MakeCentreSheet(eLifetime);
	default:
		GetGrowthSettings(&sGrowth);
		return CMeshWood::MakeSheet(eLifetime, sGrowth.fTwig);
	}
}


Ptr<CSolidTexture> CMeshTree::PlaceTexture(ELifetime eLifetime, int32 iSlot, Ptr<CSolidTexture> pTexture)
{
	if ((iSlot != MTL_Bark) || pTexture.IsNull() || !Grow() || mpSolid.IsNull())
	{
		return pTexture;
	}
	return OLMalloc<CSolidStems>(eLifetime, pTexture, mpSolid);
}
