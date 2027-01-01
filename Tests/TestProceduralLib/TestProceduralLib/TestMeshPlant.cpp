#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/Numbers.h"
#include "StandardLib/Objects.h"
#include "ProceduralLib/MeshPlant.h"
#include "ProceduralLib/PlantKinds.h"
#include "TestLib/Assert.h"
#include "MeshMeasures.h"


#define TEST_MESH_PLANT_KINDS	28
#define TEST_MESH_PLANT_HYDRANGEA	11
#define TEST_MESH_PLANT_NEAR	0.15f	//How far from what they were, as a share, a kind's measures may be.


static Ptr<CMeshPlant> TestMeshPlantKind(int32 iKind)
{
	Ptr<CMeshPlant>	pPlant;

	pPlant = OPMalloc<CMeshPlant>();
	pPlant->UsePreset(iKind);
	return pPlant;
}


//What's measured of a plant's mesh.
struct STestMeshPlant
{
	float32	fHeight;
	float32	fSpread;  //The furthest from its foot, along the ground.
	int32	iStems;  //Faces of its stems,
	int32	iLeaves;  //its leaves,
	int32	iFlowers;  //and its flowers.
	float64	fSum;  //Of every corner, which two that differ don't have the same.
};


static STestMeshPlant TestMeshPlantMeasure(Ptr<CMeshPlant> pPlant)
{
	STestMeshPlant	sMeasure;
	Ptr<CMesh>		pMesh;
	SFloat32Vec3*	psCorner;
	float32			fOut;
	int32			iSheet;
	int				i;

	pMesh = MakeGeneratedMesh(pPlant);
	sMeasure.fHeight = 0.0f;
	sMeasure.fSpread = 0.0f;
	sMeasure.iStems = 0;
	sMeasure.iLeaves = 0;
	sMeasure.iFlowers = 0;
	sMeasure.fSum = 0.0;
	for (i = 0; i < pMesh->NumCorners(); i++)
	{
		psCorner = pMesh->GetPosition(i);
		fOut = sqrtf(psCorner->x * psCorner->x + psCorner->z * psCorner->z);
		sMeasure.fHeight = (psCorner->y > sMeasure.fHeight) ? psCorner->y : sMeasure.fHeight;
		sMeasure.fSpread = (fOut > sMeasure.fSpread) ? fOut : sMeasure.fSpread;
		sMeasure.fSum += psCorner->x + 3.0 * psCorner->y + 7.0 * psCorner->z;
	}
	for (i = 0; i < pMesh->NumFaces(); i++)
	{
		iSheet = pMesh->mcMaterials.mcFaces.GetValue(i) - PSL_NumSlots;
		AssertTrue((iSheet >= 0) && (iSheet < MGH_NumSheets));
		sMeasure.iStems += (iSheet == MGH_Twigs) ? 1 : 0;
		sMeasure.iLeaves += (iSheet == MGH_Leaves) ? 1 : 0;
		sMeasure.iFlowers += (iSheet >= MGH_Petals) ? 1 : 0;
	}
	return sMeasure;
}


//////////////////////////////////////////////////////////////////////////
//
// Each kind is about the size and has about the leaves it had, by which a
// change that makes one another kind of plant is seen.  PLANT_REPORT=1
// prints them.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshPlantKinds(void)
{
	static const STestMeshPlant	gasAbout[TEST_MESH_PLANT_KINDS] =
	{
		{ 0.23f, 0.45f, 0, 1120, 0, 0.0 },  //Grass.
		{ 2.01f, 1.01f, 1632, 2592, 11520, 0.0 },  //Reeds.
		{ 0.35f, 0.70f, 0, 1106, 0, 0.0 },  //Fern.
		{ 0.46f, 0.33f, 204, 324, 0, 0.0 },  //Leafy.
		{ 4.84f, 2.65f, 262, 2490, 0, 0.0 },  //Palm.
		{ 0.35f, 0.20f, 810, 360, 1584, 0.0 },  //Daisy.
		{ 1.17f, 0.46f, 1280, 192, 3744, 0.0 },  //Foxglove.
		{ 0.81f, 0.95f, 1980, 8930, 5984, 0.0 },  //Rose.
		{ 5.87f, 2.63f, 358, 2714, 0, 0.0 },  //Coconut palm.
		{ 5.33f, 2.11f, 310, 5712, 0, 0.0 },  //Date palm.
		{ 0.52f, 0.50f, 34320, 5280, 26400, 0.0 },  //Lavender.
		{ 0.78f, 0.86f, 47268, 12168, 33280, 0.0 },  //Hydrangea.
		{ 1.16f, 0.97f, 880, 1408, 5984, 0.0 },  //King protea.
		{ 2.76f, 1.83f, 1768, 49920, 58240, 0.0 },  //Pampas grass.
		{ 5.07f, 3.33f, 7140, 47464, 0, 0.0 },  //Moso bamboo.
		{ 0.97f, 0.48f, 4060, 3360, 36960, 0.0 },  //Wheat.
		{ 0.68f, 0.90f, 3128, 18400, 55200, 0.0 },  //Fountain grass.
		{ 2.40f, 1.54f, 1360, 33600, 0, 0.0 },  //Papyrus.
		{ 0.18f, 0.35f, 0, 4800, 0, 0.0 },  //Blue fescue.
		{ 2.32f, 0.88f, 218, 468, 336, 0.0 },  //Maize.
		{ 1.10f, 0.73f, 8096, 22080, 10304, 0.0 },  //Red grass.
		{ 1.08f, 0.81f, 14760, 14400, 6480, 0.0 },  //Spinifex.
		{ 1.05f, 0.62f, 4760, 29120, 5880, 0.0 },  //Feather grass.
		{ 0.07f, 0.30f, 7200, 48000, 0, 0.0 },  //Kentucky bluegrass.
		{ 0.22f, 0.34f, 15080, 29120, 15600, 0.0 },  //Bermuda grass.
		{ 0.15f, 0.36f, 5700, 14400, 0, 0.0 },  //St Augustine grass.
		{ 1.70f, 0.54f, 106, 240, 0, 0.0 },  //Rubber plant.
		{ 0.36f, 0.82f, 0, 4678, 0, 0.0 },  //Boston fern.
	};
	Ptr<CMeshPlant>	pPlant;
	STestMeshPlant	sMeasure;
	STestMeshPlant	sSame;
	int32			i;

	AssertInt(TEST_MESH_PLANT_KINDS, NumPlantKinds());
	AssertNull((void*)GetPlantKind(TEST_MESH_PLANT_KINDS));
	AssertNull((void*)GetPlantKind(-1));
	for (i = 0; i < NumPlantKinds(); i++)
	{
		pPlant = TestMeshPlantKind(i);
		AssertString(GetPlantKind(i)->szName, pPlant->GetPresetName(i));
		AssertTrue(pPlant->MakePresetMaterial(LT_Persistent, i, PSL_Stem).IsNotNull());
		AssertTrue(pPlant->MakePresetMaterial(LT_Persistent, i, PSL_Leaf).IsNotNull());
		sMeasure = TestMeshPlantMeasure(pPlant);
		if (getenv("PLANT_REPORT") != NULL)
		{
			printf("%-8s height %5.2f  spread %5.2f  stems %5d  leaves %5d  flowers %5d\n", GetPlantKind(i)->szName, sMeasure.fHeight, sMeasure.fSpread, sMeasure.iStems, sMeasure.iLeaves, sMeasure.iFlowers);
		}
		AssertTrue(fabsf(sMeasure.fHeight - gasAbout[i].fHeight) < gasAbout[i].fHeight * TEST_MESH_PLANT_NEAR);
		AssertTrue(fabsf(sMeasure.fSpread - gasAbout[i].fSpread) < gasAbout[i].fSpread * TEST_MESH_PLANT_NEAR);
		AssertInt(gasAbout[i].iStems, sMeasure.iStems);
		AssertInt(gasAbout[i].iLeaves, sMeasure.iLeaves);
		AssertInt(gasAbout[i].iFlowers, sMeasure.iFlowers);

		sSame = TestMeshPlantMeasure(TestMeshPlantKind(i));
		AssertTrue(sSame.fSum == sMeasure.fSum);
		pPlant->SetParameterValue(MPS_Seed, 2);
		sSame = TestMeshPlantMeasure(pPlant);
		AssertFalse(sSame.fSum == sMeasure.fSum);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A stem's places are along an arc as long as it is, that begins at its
// lean and ends its bend further over.  With more stems, those there were
// stand where they did.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshPlantStem(void)
{
	SMeshPlantStem	sStem;
	SMeshPlantStem	sSame;
	Ptr<CMeshPlant>	pPlant;
	SFloat32Vec3	sPosition;
	SFloat32Vec3	sDirection;
	SFloat32Vec3	sBefore;
	SFloat32Vec3	sStep;
	float32			fLength;
	int32			iBend;
	int32			i;

	sStem.sFoot.Init(1.0f, 0.0f, 2.0f);
	sStem.sOut.Init(0.6f, 0.0f, 0.8f);
	sStem.fLean = 0.3f;
	sStem.fLength = 2.0f;
	sStem.iNumber = 0;
	for (iBend = 0; iBend < 3; iBend++)
	{
		sStem.fBend = iBend - 1.0f;
		sStem.GetPlace(0.0f, &sBefore, &sDirection);
		AssertFloat(1.0f, sBefore.x, 5);
		AssertFloat(2.0f, sBefore.z, 5);
		AssertFloat(cosf(0.3f), sDirection.y, 5);
		fLength = 0.0f;
		for (i = 1; i <= 100; i++)
		{
			sStem.GetPlace(i * 0.01f, &sPosition, &sDirection);
			sStep = sPosition - sBefore;
			fLength += (float32)sStep.Magnitude();
			AssertTrue(Float32Vec3Dot(&sStep, &sDirection) > 0.0199f);
			AssertFloat(1.0f, (float32)sDirection.Magnitude(), 4);
			sBefore = sPosition;
		}
		AssertFloat(2.0f, fLength, 2);
		AssertFloat(cosf(0.3f + sStem.fBend), sDirection.y, 4);
	}

	pPlant = TestMeshPlantKind(1);
	pPlant->GetStem(&sStem, 7);
	pPlant->SetParameterValue(MPS_Stems, 200);
	pPlant->GetStem(&sSame, 7);
	AssertFloat(sStem.sFoot.x, sSame.sFoot.x, 6);
	AssertFloat(sStem.sFoot.z, sSame.sFoot.z, 6);
	AssertFloat(sStem.fLean, sSame.fLean, 6);
	AssertFloat(sStem.fLength, sSame.fLength, 6);
	for (i = 0; i < 200; i++)
	{
		pPlant->GetStem(&sSame, i);
		AssertTrue(sSame.sFoot.Magnitude() <= pPlant->GetParameterValue(MPS_Spread) * pPlant->GetParameterValue(MPS_Size) * 1.0001);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A larger plant is the same one.  With too many faces for its leaves it
// has fewer of them, and coarse fewer still.  With no height it's leaves
// alone, and with no leaves its stems, which are closed.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshPlantSettings(void)
{
	Ptr<CMeshPlant>	pPlant;
	Ptr<CMesh>		pMesh;
	STestMeshPlant	sMeasure;
	STestMeshPlant	sLarger;
	STestMeshPlant	sFewer;

	pPlant = TestMeshPlantKind(3);
	sMeasure = TestMeshPlantMeasure(pPlant);
	pPlant->SetParameterValue(MPS_Size, pPlant->GetParameterValue(MPS_Size) * 4.0);
	sLarger = TestMeshPlantMeasure(pPlant);
	AssertFloat(sMeasure.fHeight * 4.0f, sLarger.fHeight, 4);
	AssertFloat(sMeasure.fSpread * 4.0f, sLarger.fSpread, 4);
	AssertInt(sMeasure.iLeaves, sLarger.iLeaves);

	pPlant = TestMeshPlantKind(1);
	pPlant->SetParameterValue(MPS_Flowers, 0);
	pPlant->SetParameterValue(MPS_Stems, 300);
	pPlant->SetParameterValue(MPS_Leaves, 30);
	pPlant->SetParameterValue(MPS_LeafFaces, 20000);
	sMeasure = TestMeshPlantMeasure(pPlant);
	AssertTrue((sMeasure.iLeaves > 18000) && (sMeasure.iLeaves < 22000));
	pPlant->SetCoarse(true);
	sFewer = TestMeshPlantMeasure(pPlant);
	AssertTrue((sFewer.iLeaves > 4000) && (sFewer.iLeaves < 6000));
	AssertTrue(sFewer.iStems < sMeasure.iStems);
	pPlant->SetCoarse(false);

	pPlant->SetParameterValue(MPS_LeafFaces, 0);
	pMesh = MakeGeneratedMesh(pPlant);
	AssertInt(sMeasure.iStems, pMesh->NumFaces());
	AssertInt(0, CountMeshOpenEdges(&pMesh));
	pPlant->SetParameterValue(MPS_Height, 0.0);
	pPlant->SetParameterValue(MPS_Leaves, 0.0);
	AssertInt(0, MakeGeneratedMesh(pPlant)->NumFaces());
}


//////////////////////////////////////////////////////////////////////////
//
// With fewer flowers there are fewer stalks, one to each, and with none
// there are no stalks.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshPlantStalks(void)
{
	Ptr<CMeshPlant>	pPlant;
	STestMeshPlant	sAll;
	STestMeshPlant	sSome;
	STestMeshPlant	sNone;
	float32			fFlowers;
	float32			fStalks;

	pPlant = TestMeshPlantKind(TEST_MESH_PLANT_HYDRANGEA);
	pPlant->SetParameterValue(MPS_FlowerFaces, 1000000);
	sAll = TestMeshPlantMeasure(pPlant);
	pPlant->SetParameterValue(MPS_FlowerFaces, sAll.iFlowers / 4);
	sSome = TestMeshPlantMeasure(pPlant);
	pPlant->SetParameterValue(MPS_FlowerFaces, 0);
	sNone = TestMeshPlantMeasure(pPlant);
	AssertInt(0, sNone.iFlowers);
	fFlowers = (float32)sSome.iFlowers / sAll.iFlowers;
	fStalks = (float32)(sSome.iStems - sNone.iStems) / (sAll.iStems - sNone.iStems);
	AssertTrue((fFlowers > 0.15f) && (fFlowers < 0.35f));
	AssertTrue(fabsf(fStalks - fFlowers) < 0.0001f);
	pPlant->SetParameterValue(MPS_Flowers, 0);
	AssertInt(sNone.iStems, TestMeshPlantMeasure(pPlant).iStems);
}


//////////////////////////////////////////////////////////////////////////
//
// Several leaves at a joint are evenly round it, and the next joint's are
// turned from them.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshPlantTogether(void)
{
	Ptr<CMeshPlant>	pPlant;
	Ptr<CMesh>		pMesh;
	SFloat32Vec3*	psFoot;
	int32			iLeafCorners;
	int32			iJoints;
	float32			fHeight;
	int				i;

	pPlant = OPMalloc<CMeshPlant>();
	pPlant->SetParameterValue(MPS_Stems, 1);
	pPlant->SetParameterValue(MPS_Lean, 0);
	pPlant->SetParameterValue(MPS_Bend, 0);
	pPlant->SetParameterValue(MPS_Leaves, 12);
	pPlant->SetParameterValue(MPS_Together, 4);
	pPlant->SetParameterValue(MPS_LeafFaces, 1);
	iLeafCorners = MakeGeneratedMesh(pPlant)->NumCorners();
	pPlant->SetParameterValue(MPS_LeafFaces, 100000);
	pMesh = MakeGeneratedMesh(pPlant);
	AssertInt(0, (pMesh->NumCorners() - iLeafCorners) % 12);
	iLeafCorners = (pMesh->NumCorners() - iLeafCorners) / 12;  //A leaf's.

	//A leaf's first corner is its foot.  There are three joints, with four leaves each at the same height.
	iJoints = 0;
	fHeight = -1.0f;
	for (i = pMesh->NumCorners() - 12 * iLeafCorners; i < pMesh->NumCorners(); i += iLeafCorners)
	{
		psFoot = pMesh->GetPosition(i);
		if (fabsf(psFoot->y - fHeight) > 0.001f)
		{
			iJoints++;
			fHeight = psFoot->y;
		}
		AssertTrue(psFoot->y > 0.0f);
	}
	AssertInt(3, iJoints);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMeshPlant(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();
	TestMeshPlantKinds();
	TestMeshPlantStem();
	TestMeshPlantSettings();
	TestMeshPlantStalks();
	TestMeshPlantTogether();
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();

	TestStatistics();
}

