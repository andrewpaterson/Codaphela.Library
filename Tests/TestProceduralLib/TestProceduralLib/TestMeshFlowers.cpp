#include <math.h>
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/Numbers.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshEditor.h"
#include "ProceduralLib/MeshPlant.h"
#include "ProceduralLib/MeshTree.h"
#include "ProceduralLib/PlantKinds.h"
#include "ProceduralLib/TreeSpecies.h"
#include "TestLib/Assert.h"
#include "MeshMeasures.h"


#define TEST_MESH_FLOWERS_PETAL		3	//The slots the first two tests give a flower's faces.
#define TEST_MESH_FLOWERS_CENTRE	4
#define TEST_MESH_FLOWERS_DOME		32	//A centre's faces.


static void TestMeshFlowersKind(SFlower* psFlower, int32 iPetals, int32 iRings)
{
	psFlower->iPetals = iPetals;
	psFlower->iRings = iRings;
	psFlower->fOpen = 1.4f;
	psFlower->fInnerOpen = 0.5f;
	psFlower->fInnerSize = 0.5f;
	psFlower->fCentre = 0.25f;
	psFlower->sPetal.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// A flower has so many petals in each ring, evenly round, their feet on
// the centre's edge, each ring's between the last's, and lies the way it's
// told.  The inner ring stands up more and is shorter.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshFlowersRings(void)
{
	Ptr<CMeshEditor>	pEditor;
	CMeshPart			cPart;
	CMeshFlowers		cFlowers;
	SFlower				sFlower;
	SMeshLeaf			sPlace;
	CMesh*				pcMesh;
	SFloat32Vec3		sFoot;
	SFloat32Vec3		sFirst;
	SFloat32Vec3		sTip;
	float32				afUp[2];
	int32				iPetalCorners;
	int32				iRing;
	int32				iPetal;
	int32				iCorner;

	TestMeshFlowersKind(&sFlower, 6, 2);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pcMesh = &pEditor->mpMesh;
	cPart.Init(&pEditor);
	cFlowers.Init(&cPart, &sFlower, 5, TEST_MESH_FLOWERS_PETAL, TEST_MESH_FLOWERS_CENTRE);
	sPlace.sFoot.Init(1.0f, 2.0f, 3.0f);
	sPlace.sAlong.Init(1.0f, 0.0f, 0.0f);
	sPlace.sFace.Init(0.0f, 1.0f, 0.0f);
	sPlace.fSize = 2.0f;
	sPlace.iVariant = 3;
	cFlowers.AddLeaf(&sPlace);
	AssertInt(cFlowers.NumLeafFaces(), pcMesh->NumFaces());
	AssertInt(TEST_MESH_FLOWERS_DOME, CountMeshSlotFaces(pcMesh, TEST_MESH_FLOWERS_CENTRE));
	AssertInt(cFlowers.NumLeafFaces() - TEST_MESH_FLOWERS_DOME, CountMeshSlotFaces(pcMesh, TEST_MESH_FLOWERS_PETAL));
	AssertInt(0, CountMeshSlotFaces(pcMesh, TEST_MESH_FLOWERS_PETAL) % 12);

	//A petal has its foot first and its tip last.
	iPetalCorners = (pcMesh->NumCorners() - 18) / 12;
	sFirst.Zero();
	for (iRing = 0; iRing < 2; iRing++)
	{
		for (iPetal = 0; iPetal < 6; iPetal++)
		{
			iCorner = (iRing * 6 + iPetal) * iPetalCorners;
			sFoot = *pcMesh->GetPosition(iCorner) - sPlace.sFoot;
			AssertFloat(0.0f, sFoot.x, 4);
			AssertFloat(0.5f, (float32)sFoot.Magnitude(), 4);
			if (iPetal == 0)
			{
				if (iRing == 1)
				{
					AssertFloat(cosf(N_PI / 6.0f) * 0.25f, Float32Vec3Dot(&sFoot, &sFirst), 4);  //Half way to the last ring's next.
				}
				sFirst = sFoot;
			}
			AssertFloat(cosf(iPetal * N_PI / 3.0f) * 0.25f, Float32Vec3Dot(&sFoot, &sFirst), 4);
			sTip = *pcMesh->GetPosition(iCorner + iPetalCorners - 1) - *pcMesh->GetPosition(iCorner);
			AssertTrue(sTip.Magnitude() < ((iRing == 0) ? 2.001f : 1.001f));
			afUp[iRing] = sTip.x / (float32)sTip.Magnitude();
		}
	}
	AssertTrue(afUp[1] > afUp[0] + 0.3f);

	cFlowers.Kill();
	cPart.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A centre alone is closed and faces out, and its corners' normals are
// units on its faces' side.  Its sheet is flat, in the image, and faces z.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshFlowersCentre(void)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMeshSheet>		pSheet;
	Ptr<CMesh>			pMesh;
	CMeshPart			cPart;
	CMeshFlowers		cFlowers;
	SFlower				sFlower;
	SMeshLeaf			sPlace;
	SFloat32Vec3		sNormal;
	SFloat32Vec3		sMiddle;
	SFloat32Vec3*		psNormal;
	SFloat32Vec2*		psUV;
	int32				iWrong;
	int32				iOpen;
	int					i;
	int					j;

	TestMeshFlowersKind(&sFlower, 1, 1);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	cPart.Init(&pEditor);
	cFlowers.Init(&cPart, &sFlower, 5, TEST_MESH_FLOWERS_PETAL, TEST_MESH_FLOWERS_CENTRE);
	sPlace.sFoot.Zero();
	sPlace.sAlong.Init(0.0f, 1.0f, 0.0f);
	sPlace.sFace.Init(0.0f, 1.0f, 0.0f);  //The way it goes, so any side is its first.
	sPlace.fSize = 4.0f;
	sPlace.iVariant = 0;
	cFlowers.AddLeaf(&sPlace);
	cPart.Finish();
	pMesh = pEditor->mpMesh;
	iWrong = 0;
	for (i = pMesh->NumFaces() - TEST_MESH_FLOWERS_DOME; i < pMesh->NumFaces(); i++)
	{
		MeshFaceNormal(&pMesh, i, &sNormal, &sMiddle);
		iWrong += (Float32Vec3Dot(&sNormal, &sMiddle) > 0.0f) ? 0 : 1;
		for (j = 0; j < NUM_FACE_CORNERS; j++)
		{
			psNormal = pMesh->mcNormals.mcNormals.Get(pMesh->mcNormals.mcFaces.Get(i)->aiCornerNormals[j]);
			iWrong += ((fabsf((float32)psNormal->Magnitude() - 1.0f) < 0.001f) && (Float32Vec3Dot(psNormal, &sNormal) > 0.0f)) ? 0 : 1;
		}
	}
	AssertInt(0, iWrong);
	iOpen = CountMeshOpenEdges(&pMesh);
	cFlowers.Kill();
	cPart.Kill();

	//Its petal has the same open edges with no centre.
	sFlower.fCentre = 0.0f;
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	cPart.Init(&pEditor);
	cFlowers.Init(&cPart, &sFlower, 5, TEST_MESH_FLOWERS_PETAL, TEST_MESH_FLOWERS_CENTRE);
	cFlowers.AddLeaf(&sPlace);
	AssertInt(pMesh->NumFaces() - TEST_MESH_FLOWERS_DOME, pEditor->mpMesh->NumFaces());
	AssertInt(CountMeshOpenEdges(&pEditor->mpMesh), iOpen);
	cFlowers.Kill();
	cPart.Kill();

	pSheet = CMeshFlowers::MakeCentreSheet(LT_Transient);
	pMesh = pSheet->mpMesh;
	AssertInt(24, pMesh->NumFaces());
	iWrong = 0;
	for (i = 0; i < pMesh->NumFaces(); i++)
	{
		MeshFaceNormal(&pMesh, i, &sNormal, &sMiddle);
		iWrong += ((sNormal.z > 0.0f) && (sMiddle.z == 0.0f)) ? 0 : 1;
		for (j = 0; j < NUM_FACE_CORNERS; j++)
		{
			psUV = pMesh->mcUVs.mcLayers.Get(0)->mcUVs.Get(pMesh->mcUVs.mcLayers.Get(0)->mcFaces.Get(i)->aiUVs[j]);
			iWrong += ((psUV->x > 0.0f) && (psUV->x < 1.0f) && (psUV->y > 0.0f) && (psUV->y < 1.0f)) ? 0 : 1;
		}
	}
	AssertInt(0, iWrong);
	AssertFloat(N_PI * 0.9f, MeshArea(&pMesh), 1);
}


//////////////////////////////////////////////////////////////////////////
//
// A plant's flowers are in slots of their own, and there's one to a stem or
// many.  One alone is past the stem's end.  They've a limit of faces, and
// none for the leaves or stems is any different.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshFlowersPlant(void)
{
	Ptr<CMeshPlant>	pPlant;
	Ptr<CMesh>		pMesh;
	Ptr<CMesh>		pPlain;
	SMeshPlantStem	sStem;
	SFloat32Vec3	sEnd;
	SFloat32Vec3	sDirection;
	int32			iPetals;
	int32			iOne;

	pPlant = OPMalloc<CMeshPlant>();
	AssertInt(PSL_Petal, pPlant->GetSheetSlot(MGH_Petals));
	AssertInt(PSL_Centre, pPlant->GetSheetSlot(MGH_Centres));
	AssertTrue(pPlant->IsSheetTwoSided(MGH_Petals));
	AssertTrue(pPlant->IsSheetTwoSided(MGH_Leaves));
	AssertFalse(pPlant->IsSheetTwoSided(MGH_Centres));
	AssertString("Petal", pPlant->GetSlotName(PSL_Petal));
	AssertString("Centre", pPlant->GetSlotName(PSL_Centre));
	pPlant->SetParameterValue(MPS_Stems, 4);
	pPlant->SetParameterValue(MPS_FlowerStalk, 0);
	pPlain = MakeGeneratedMesh(pPlant);
	AssertInt(0, CountMeshSlotFaces(&pPlain, PSL_NumSlots + MGH_Petals));

	pPlant = OPMalloc<CMeshPlant>();
	pPlant->SetParameterValue(MPS_Stems, 4);
	pPlant->SetParameterValue(MPS_FlowerStalk, 0);
	pPlant->SetParameterValue(MPS_Flowers, 1);
	pMesh = MakeGeneratedMesh(pPlant);
	iOne = CountMeshSlotFaces(&pMesh, PSL_NumSlots + MGH_Petals);
	AssertInt(4 * TEST_MESH_FLOWERS_DOME, CountMeshSlotFaces(&pMesh, PSL_NumSlots + MGH_Centres));
	AssertInt(0, iOne % 20);  //Five petals each.
	AssertInt(CountMeshSlotFaces(&pPlain, PSL_NumSlots + MGH_Leaves), CountMeshSlotFaces(&pMesh, PSL_NumSlots + MGH_Leaves));
	AssertInt(CountMeshSlotFaces(&pPlain, PSL_NumSlots + MGH_Twigs), CountMeshSlotFaces(&pMesh, PSL_NumSlots + MGH_Twigs));

	//A stalk takes it further on.
	pPlant = OPMalloc<CMeshPlant>();
	pPlant->SetParameterValue(MPS_Stems, 1);
	pPlant->SetParameterValue(MPS_Leaves, 0);
	pPlant->SetParameterValue(MPS_Flowers, 1);
	pPlant->SetParameterValue(MPS_FlowerStalk, 0.5);
	pPlant->GetStem(&sStem, 0);
	sStem.GetPlace(1.0f, &sEnd, &sDirection);
	sEnd += sDirection * (float32)(0.5 * pPlant->GetParameterValue(MPS_Size));
	pMesh = MakeGeneratedMesh(pPlant);
	AssertTrue(NearestMeshCorner(&pMesh, &sEnd) < pPlant->GetParameterValue(MPS_Size) * pPlant->GetParameterValue(MPS_FlowerSize) * pPlant->GetParameterValue(MPS_Centre) * 1.2);

	pPlant = OPMalloc<CMeshPlant>();
	pPlant->SetParameterValue(MPS_Stems, 4);
	pPlant->SetParameterValue(MPS_Flowers, 12);
	pMesh = MakeGeneratedMesh(pPlant);
	iPetals = CountMeshSlotFaces(&pMesh, PSL_NumSlots + MGH_Petals);
	AssertInt(iOne * 12, iPetals);
	pPlant = OPMalloc<CMeshPlant>();
	pPlant->SetParameterValue(MPS_Stems, 100);
	pPlant->SetParameterValue(MPS_Flowers, 60);
	pPlant->SetParameterValue(MPS_FlowerFaces, 50000);
	pMesh = MakeGeneratedMesh(pPlant);
	iPetals = CountMeshSlotFaces(&pMesh, PSL_NumSlots + MGH_Petals) + CountMeshSlotFaces(&pMesh, PSL_NumSlots + MGH_Centres);
	AssertTrue((iPetals > 40000) && (iPetals < 60000));
}


//////////////////////////////////////////////////////////////////////////
//
// A tree in blossom has the wood and the leaves it had without.  Coarse, or
// with a lower limit, it has less.  No petals go with no centre.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshFlowersTree(void)
{
	Ptr<CMeshTree>	pTree;
	Ptr<CMesh>		apMesh[4];
	int32			aiPetals[4];
	int32			i;

	for (i = 0; i < 4; i++)
	{
		pTree = OPMalloc<CMeshTree>();
		pTree->SetParameterValue(MTS_Age, 8);
		pTree->SetParameterValue(MTS_Flowers, (i == 0) ? 0 : 2);
		if (i == 2)
		{
			pTree->SetParameterValue(MTS_FlowerFaces, 5000);
		}
		pTree->SetCoarse(i == 3);
		apMesh[i] = MakeGeneratedMesh(pTree);
		aiPetals[i] = CountMeshSlotFaces(&apMesh[i], PSL_NumSlots + MGH_Petals);
	}
	AssertInt(0, aiPetals[0]);
	AssertInt(0, CountMeshSlotFaces(&apMesh[0], PSL_NumSlots + MGH_Centres));
	AssertTrue(aiPetals[1] > 5000);
	AssertTrue(CountMeshSlotFaces(&apMesh[1], PSL_NumSlots + MGH_Centres) > 0);
	AssertTrue((aiPetals[2] > 1000) && (aiPetals[2] < 5000));
	AssertTrue(aiPetals[3] <= aiPetals[1]);
	for (i = 1; i < 3; i++)
	{
		AssertInt(CountMeshSlotFaces(&apMesh[0], PSL_Stem), CountMeshSlotFaces(&apMesh[i], PSL_Stem));
		AssertInt(CountMeshSlotFaces(&apMesh[0], PSL_NumSlots + MGH_Twigs), CountMeshSlotFaces(&apMesh[i], PSL_NumSlots + MGH_Twigs));
		AssertInt(CountMeshSlotFaces(&apMesh[0], PSL_NumSlots + MGH_Leaves), CountMeshSlotFaces(&apMesh[i], PSL_NumSlots + MGH_Leaves));
	}
	pTree = OPMalloc<CMeshTree>();
	AssertInt(PSL_Petal, pTree->GetSheetSlot(MGH_Petals));
	AssertInt(PSL_Centre, pTree->GetSheetSlot(MGH_Centres));
}


//////////////////////////////////////////////////////////////////////////
//
// Blossom is on some of a tree's young shoots, about two in five, so its
// leaves show between.  With one flower to a joint and one more at an end,
// there would be as many as that if they were on every one.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshFlowersShoots(void)
{
	Ptr<CMeshTree>	pTree;
	Ptr<CMesh>		pMesh;
	CGrowth*		pcGrowth;
	SGrowthPoint*	psPoint;
	int32			iFrom;
	int32			iAll;
	int32			iFlowers;
	int32			iSeed;
	lsize			u;

	for (iSeed = 1; iSeed <= 3; iSeed++)
	{
		pTree = OPMalloc<CMeshTree>();
		pTree->SetParameterValue(MTS_Seed, iSeed);
		pTree->SetParameterValue(MTS_Age, 10);
		pTree->SetParameterValue(MTS_Flowers, 1);
		pTree->SetParameterValue(MTS_FlowerFaces, 1000000);
		pMesh = MakeGeneratedMesh(pTree);
		pcGrowth = pTree->GetGrowth();
		iFrom = pcGrowth->GetYear() - (int32)pTree->GetParameterValue(MTS_LeafYears);
		iAll = 0;
		for (u = 0; u < pcGrowth->NumPoints(); u++)
		{
			psPoint = pcGrowth->GetPoint(u);
			iAll += ((psPoint->iYear > 0) && (psPoint->iYear > iFrom)) ? ((psPoint->iNext == -1) ? 2 : 1) : 0;
		}
		iFlowers = CountMeshSlotFaces(&pMesh, PSL_NumSlots + MGH_Centres) / TEST_MESH_FLOWERS_DOME;
		AssertTrue(iAll > 200);
		AssertTrue((iFlowers > iAll * 0.3) && (iFlowers < iAll * 0.5));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A kind with flowers has materials for them, and one without has none.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshFlowersMaterials(void)
{
	Ptr<CMeshPlant>	pPlant;
	Ptr<CMeshTree>	pTree;
	bool			bFlowers;
	int32			i;

	for (i = 0; i < NumPlantKinds(); i++)
	{
		pPlant = OPMalloc<CMeshPlant>();
		pPlant->UsePreset(i);
		bFlowers = pPlant->GetParameterValue(MPS_Flowers) > 0;
		AssertBool(bFlowers, pPlant->MakePresetMaterial(LT_Persistent, i, PSL_Petal).IsNotNull());
		AssertBool(bFlowers, pPlant->MakePresetMaterial(LT_Persistent, i, PSL_Centre).IsNotNull());
	}
	for (i = 0; i < NumTreeSpecies(); i++)
	{
		pTree = OPMalloc<CMeshTree>();
		pTree->UsePreset(i);
		bFlowers = pTree->GetParameterValue(MTS_Flowers) > 0;
		AssertBool(bFlowers, pTree->MakePresetMaterial(LT_Persistent, i, PSL_Petal).IsNotNull());
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMeshFlowers(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();
	TestMeshFlowersRings();
	TestMeshFlowersCentre();
	TestMeshFlowersPlant();
	TestMeshFlowersTree();
	TestMeshFlowersShoots();
	TestMeshFlowersMaterials();
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();

	TestStatistics();
}

