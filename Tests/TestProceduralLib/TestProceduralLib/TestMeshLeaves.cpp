#include <math.h>
#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshEditor.h"
#include "ProceduralLib/MeshLeaves.h"
#include "ProceduralLib/MeshTree.h"
#include "TestLib/Assert.h"
#include "MeshMeasures.h"


//Which side of the line from one corner to another a third is, pressed flat: over 0 to its left.
static float32 TestMeshLeavesSide(SLeafCorner* psFrom, SLeafCorner* psTo, SLeafCorner* psCorner)
{
	return (psTo->fAcross - psFrom->fAcross) * (psCorner->fAlong - psFrom->fAlong) - (psTo->fAlong - psFrom->fAlong) * (psCorner->fAcross - psFrom->fAcross);
}


//Whether an edge of one face has all of the other on its far side, which one of the two has if they don't overlap.
static bool TestMeshLeavesParts(CLeaf* pcLeaf, int* piFace, int* piOther)
{
	float32	fSide;
	int		i;
	int		j;
	bool	bParts;

	for (i = 0; i < 3; i++)
	{
		bParts = true;
		for (j = 0; j < 3; j++)
		{
			fSide = TestMeshLeavesSide(pcLeaf->GetCorner(piFace[i]), pcLeaf->GetCorner(piFace[(i + 1) % 3]), pcLeaf->GetCorner(piOther[j]));
			bParts = bParts && (fSide <= 0.00001f);
		}
		if (bParts)
		{
			return true;
		}
	}
	return false;
}


//A leaf's faces that are turned over or have no size, and its pairs that lie over each other.
static int32 TestMeshLeavesWrong(SLeaf* psLeaf, int32 iVariant)
{
	CLeaf	cLeaf;
	int*	piFace;
	int32	iWrong;
	size	i;
	size	j;

	cLeaf.Init(psLeaf, 5, iVariant);
	iWrong = 0;
	for (i = 0; i < cLeaf.NumFaces(); i++)
	{
		piFace = cLeaf.GetFace(i);
		iWrong += (TestMeshLeavesSide(cLeaf.GetCorner(piFace[0]), cLeaf.GetCorner(piFace[1]), cLeaf.GetCorner(piFace[2])) > 0.0f) ? 0 : 1;
		for (j = 0; j < i; j++)
		{
			iWrong += (TestMeshLeavesParts(&cLeaf, piFace, cLeaf.GetFace(j)) || TestMeshLeavesParts(&cLeaf, cLeaf.GetFace(j), piFace)) ? 0 : 1;
		}
	}
	cLeaf.Kill();
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// Pressed flat no face lies over another or is turned over, at the ends
// of every setting's range and between.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshLeavesOutline(void)
{
	static const float32	gafWidths[] = { 0.02f, 0.5f, 2.0f };
	static const float32	gafWidest[] = { 0.1f, 0.5f, 0.9f };
	static const float32	gafPoints[] = { 0.3f, 1.0f, 4.0f };
	static const int32		gaiKinds[][2] = { { 0, 0 }, { 1, 0 }, { 5, 0 }, { 12, 0 }, { 0, 1 }, { 0, 7 }, { 0, 24 }, { 5, 7 } };  //Lobes and leaflets.
	SLeaf					sLeaf;
	int32					iWrong;
	int						i;

	iWrong = 0;
	for (i = 0; i < 3 * 3 * 3 * 8; i++)
	{
		sLeaf.Init();
		sLeaf.fWidth = gafWidths[i % 3];
		sLeaf.fWidest = gafWidest[(i / 3) % 3];
		sLeaf.fPoint = gafPoints[(i / 9) % 3];
		sLeaf.iLobes = gaiKinds[i / 27][0];
		sLeaf.iLeaflets = gaiKinds[i / 27][1];
		sLeaf.fLobeDepth = 0.9f;
		sLeaf.iRows = 2 + (i % 2) * 14;
		iWrong += TestMeshLeavesWrong(&sLeaf, i % LEAF_VARIANTS);
	}
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
// A bent leaf's stalk bends with its leaflets: no face reaches past two
// of them.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshLeavesStalk(void)
{
	SLeaf			sLeaf;
	CLeaf			cLeaf;
	SFloat32Vec3	sSide;
	int32			iStraight;
	int32			iLong;
	size			i;
	int				j;

	sLeaf.Init();
	sLeaf.iLeaflets = 18;
	sLeaf.fCurl = 0.0f;
	cLeaf.Init(&sLeaf, 1, 0);
	iStraight = (int32)cLeaf.NumFaces();
	cLeaf.Kill();
	AssertInt(1 + 2 * (18 * 2 + 1), iStraight);

	sLeaf.fCurl = 1.2f;
	cLeaf.Init(&sLeaf, 1, 0);
	AssertTrue(cLeaf.NumFaces() > (size)iStraight + 4);
	iLong = 0;
	for (i = 0; i < cLeaf.NumFaces(); i++)
	{
		for (j = 0; j < 3; j++)
		{
			sSide = cLeaf.GetCorner(cLeaf.GetFace(i)[j])->sPosition - cLeaf.GetCorner(cLeaf.GetFace(i)[(j + 1) % 3])->sPosition;
			iLong += (sSide.Magnitude() > 0.35) ? 1 : 0;
		}
	}
	AssertInt(0, iLong);
	cLeaf.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A leaf that isn't bent is flat, facing z.  Bent, its lengths are the
// same: its middle is as long as it was, and its edges as far out.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshLeavesBent(void)
{
	SLeaf			sLeaf;
	CLeaf			cLeaf;
	SLeafCorner*	psCorner;
	SFloat32Vec3	sBefore;
	SFloat32Vec3	sStep;
	float32			fLength;
	float32			fFurthest;
	size			i;

	sLeaf.Init();
	sLeaf.fFold = 0.0f;
	sLeaf.fCurl = 0.0f;
	cLeaf.Init(&sLeaf, 1, 0);
	fFurthest = 0.0f;
	for (i = 0; i < cLeaf.NumCorners(); i++)
	{
		psCorner = cLeaf.GetCorner(i);
		fFurthest += fabsf(psCorner->sPosition.x - psCorner->fAcross) + fabsf(psCorner->sPosition.y - psCorner->fAlong) + fabsf(psCorner->sPosition.z) + fabsf(psCorner->sNormal.z - 1.0f);
	}
	AssertFloat(0.0f, fFurthest, 4);
	cLeaf.Kill();

	sLeaf.fFold = 0.5f;
	sLeaf.fCurl = 1.5f;
	sLeaf.iRows = 16;
	cLeaf.Init(&sLeaf, 1, 0);
	fLength = 0.0f;
	fFurthest = 0.0f;
	sBefore.Zero();
	for (i = 1; i < cLeaf.NumCorners(); i++)
	{
		psCorner = cLeaf.GetCorner(i);
		fFurthest += fabsf((float32)psCorner->sNormal.Magnitude() - 1.0f);
		if (psCorner->fAcross == 0.0f)
		{
			sStep = psCorner->sPosition - sBefore;
			fLength += (float32)sStep.Magnitude();
			sBefore = psCorner->sPosition;
		}
	}
	AssertFloat(1.0f, fLength, 2);
	AssertFloat(0.0f, fFurthest, 3);
	AssertTrue(sBefore.z < -0.1f);  //Its tip is bent back, away from its face.
	cLeaf.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A leaf put on a mesh starts at its foot, goes the way it's told and
// faces the way it's told, and that way only, in its variant's part of the
// sheet.  One whose face is its way still has a face.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshLeavesPlaced(void)
{
	Ptr<CMeshEditor>	pEditor;
	CMeshPart			cPart;
	CMeshLeaves			cLeaves;
	SLeaf				sLeaf;
	SMeshLeaf			sPlace;
	SFloat32Vec3		sNormal;
	SFloat32Vec3		sMiddle;
	SFloat32Vec3*		psNormal;
	SFloat32Vec2*		psUV;
	CMesh*				pcMesh;
	int32				iFront;
	int32				iAgainst;
	int32				iOutside;
	int					i;

	pEditor = OTMalloc<CMeshEditor>(OTMalloc<CMesh>());
	pcMesh = &pEditor->mpMesh;
	sLeaf.Init();
	sLeaf.fFold = 0.0f;
	sLeaf.fCurl = 0.0f;
	cPart.Init(&pEditor);
	cLeaves.Init(&cPart, &sLeaf, 3);
	sPlace.sFoot.Init(1.0f, 2.0f, 3.0f);
	sPlace.sAlong.Init(1.0f, 0.0f, 0.0f);
	sPlace.sFace.Init(0.5f, 1.0f, 0.0f);
	sPlace.fSize = 2.0f;
	sPlace.iVariant = 2;
	cLeaves.AddLeaf(&sPlace);
	AssertInt(cLeaves.NumLeafFaces(), pcMesh->NumFaces());
	sPlace.sFace = sPlace.sAlong;
	cLeaves.AddLeaf(&sPlace);
	cPart.Finish();
	AssertInt(cLeaves.NumLeafFaces() * 2, pcMesh->NumFaces());

	iFront = 0;
	iAgainst = 0;
	for (i = 0; i < pcMesh->NumFaces(); i++)
	{
		MeshFaceNormal(pcMesh, i, &sNormal, &sMiddle);
		psNormal = pcMesh->mcNormals.mcNormals.Get(pcMesh->mcNormals.mcFaces.Get(i)->aiCornerNormals[0]);
		iAgainst += (Float32Vec3Dot(&sNormal, psNormal) > 0.0f) ? 0 : 1;
		if (i < cLeaves.NumLeafFaces())
		{
			iFront += (psNormal->y > 0.999f) ? 1 : 0;
		}
	}
	AssertInt(cLeaves.NumLeafFaces(), iFront);
	AssertInt(0, iAgainst);
	AssertFloat(1.0f, pcMesh->GetPosition(0)->x, 4);
	AssertFloat(2.0f, pcMesh->GetPosition(0)->y, 4);
	AssertFloat(3.0f, pcMesh->GetPosition(0)->z, 4);
	AssertFloat(3.0f, pcMesh->GetPosition((int)pcMesh->NumCorners() / 2 - 1)->x, 4);

	iOutside = 0;
	for (i = 0; i < pcMesh->NumFaces() * NUM_FACE_CORNERS; i++)
	{
		psUV = pcMesh->mcUVs.mcLayers.Get(0)->mcUVs.Get(pcMesh->mcUVs.mcLayers.Get(0)->mcFaces.Get(i / NUM_FACE_CORNERS)->aiUVs[i % NUM_FACE_CORNERS]);
		iOutside += ((psUV->x > 0.5f) && (psUV->x < 0.75f) && (psUV->y > 0.0f) && (psUV->y < 1.0f)) ? 0 : 1;
	}
	AssertInt(0, iOutside);
	cLeaves.Kill();
	cPart.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A leaf as narrow as they may be has several texels across at its widest,
// at a few texels to a unit, in an image that's still small.
//
//////////////////////////////////////////////////////////////////////////
static void TestMeshLeavesNarrow(void)
{
	static const float32	gafWidths[] = { 0.02f, 0.03f, 0.1f, 0.5f };
	Ptr<CMeshSheet>			pSheet;
	SLeaf					sLeaf;
	SFloat32Vec2*			psUV;
	float32					fLeft;
	float32					fRight;
	int32					iWidth;
	int32					iHeight;
	int						iWide;
	int						i;

	for (iWide = 0; iWide < 4; iWide++)
	{
		sLeaf.Init();
		sLeaf.fWidth = gafWidths[iWide];
		pSheet = CMeshLeaves::MakeSheet(LT_Transient, &sLeaf, 3);
		pSheet->GetImageSize(&iWidth, &iHeight, 16.0f, 0);
		AssertTrue(iWidth <= 160);
		fLeft = 1.0f;
		fRight = 0.0f;
		for (i = 0; i < pSheet->mpMesh->NumCorners() / LEAF_VARIANTS; i++)
		{
			psUV = pSheet->mpMesh->mcUVs.mcLayers.Get(0)->mcUVs.Get(i);
			fLeft = (psUV->x < fLeft) ? psUV->x : fLeft;
			fRight = (psUV->x > fRight) ? psUV->x : fRight;
		}
		AssertTrue((fRight - fLeft) * iWidth > 3.0f);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The sheet has the variants once each however many leaves there are, all
// its UVs in the image, and as much of the image to a unit across as up.
//
//////////////////////////////////////////////////////////////////////////
static void TestMeshLeavesSheetOf(SLeaf* psLeaf)
{
	Ptr<CMeshSheet>	pSheet;
	CMeshUVLayer*	pcLayer;
	SMeshUVFace*	psFace;
	SFloat32Vec2*	psFrom;
	SFloat32Vec2*	psTo;
	SFloat32Vec3*	psStart;
	SFloat32Vec3*	psEnd;
	int*			piCorners;
	int32			iWrong;
	int				iFace;
	int				i;

	pSheet = CMeshLeaves::MakeSheet(LT_Transient, psLeaf, 3);
	pcLayer = pSheet->mpMesh->mcUVs.mcLayers.Get(0);
	iWrong = 0;
	for (iFace = 0; iFace < pSheet->mpMesh->NumFaces(); iFace++)
	{
		psFace = pcLayer->mcFaces.Get(iFace);
		piCorners = pSheet->mpMesh->GetFaceCorners(iFace);
		for (i = 0; i < NUM_FACE_CORNERS; i++)
		{
			psFrom = pcLayer->mcUVs.Get(psFace->aiUVs[i]);
			psTo = pcLayer->mcUVs.Get(psFace->aiUVs[(i + 1) % NUM_FACE_CORNERS]);
			psStart = pSheet->mpMesh->GetPosition(piCorners[i]);
			psEnd = pSheet->mpMesh->GetPosition(piCorners[(i + 1) % NUM_FACE_CORNERS]);
			iWrong += ((psFrom->x > 0.0f) && (psFrom->x < 1.0f) && (psFrom->y > 0.0f) && (psFrom->y < 1.0f)) ? 0 : 1;
			iWrong += (fabsf((psTo->x - psFrom->x) * pSheet->mfWidth - (psEnd->x - psStart->x)) < 0.0001f) ? 0 : 1;
			iWrong += (fabsf((psTo->y - psFrom->y) * pSheet->mfHeight - (psEnd->y - psStart->y)) < 0.0001f) ? 0 : 1;
		}
	}
	AssertInt(0, iWrong);
}


void TestMeshLeavesSheet(void)
{
	SLeaf	sLeaf;

	sLeaf.Init();
	TestMeshLeavesSheetOf(&sLeaf);
	sLeaf.iLobes = 5;
	TestMeshLeavesSheetOf(&sLeaf);
	sLeaf.iLeaflets = 1;
	TestMeshLeavesSheetOf(&sLeaf);
	sLeaf.iLeaflets = 24;
	sLeaf.fWidth = 2.0f;
	sLeaf.fWidest = 0.9f;
	TestMeshLeavesSheetOf(&sLeaf);
}


//A tree's leaf faces: how many, how large in all, and the first one's first corner.
static int32 TestMeshLeavesCount(Ptr<CMeshTree> pTree, float32* pfArea, SFloat32Vec3* psFirst)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMesh>			pMesh;
	SFloat32Vec3		sNormal;
	SFloat32Vec3		sMiddle;
	int32				iLeaves;
	int					i;

	pEditor = OTMalloc<CMeshEditor>(OTMalloc<CMesh>());
	pEditor->mcModifiers.InsertModifier(0, pTree);
	pMesh = pEditor->GetOutput();
	iLeaves = 0;
	*pfArea = 0.0f;
	for (i = 0; i < pMesh->NumFaces(); i++)
	{
		if (pMesh->mcMaterials.mcFaces.GetValue(i) == PSL_NumSlots + MGH_Leaves)
		{
			if (iLeaves == 0)
			{
				*psFirst = *pMesh->GetPosition(pMesh->GetFaceCorners(i)[0]);
			}
			MeshFaceNormal(&pMesh, i, &sNormal, &sMiddle);
			*pfArea += (float32)sNormal.Magnitude() * 0.5f;
			iLeaves++;
		}
	}
	return iLeaves;
}


//////////////////////////////////////////////////////////////////////////
//
// A tree's leaves are the same twice, and another kind of leaf doesn't
// grow it again.  Allowed fewer faces it has fewer leaves and larger, and
// about as many as it's allowed; coarse, a quarter of those.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshLeavesTree(void)
{
	Ptr<CMeshTree>	pTree;
	SFloat32Vec3	sFirst;
	SFloat32Vec3	sAgain;
	float32			fArea;
	float32			fFewer;
	int32			iLeaves;
	int32			iFewer;

	pTree = OTMalloc<CMeshTree>();
	AssertInt(PSL_NumSlots, pTree->NumSlots());
	AssertString("Leaf", pTree->GetSlotName(PSL_Leaf));
	AssertInt(PSL_Leaf, pTree->GetSheetSlot(MGH_Leaves));
	AssertTrue(pTree->IsSheetTwoSided(MGH_Leaves));
	AssertTrue(pTree->IsSheetTwoSided(MGH_Petals));
	AssertFalse(pTree->IsSheetTwoSided(MGH_Twigs));
	AssertFalse(pTree->IsSheetTwoSided(MGH_Centres));
	pTree->SetParameterValue(MTS_Age, 12);
	pTree->SetParameterValue(MTS_LeafFaces, 1000000);
	iLeaves = TestMeshLeavesCount(pTree, &fArea, &sFirst);
	AssertTrue(iLeaves > 10000);
	AssertInt(iLeaves, TestMeshLeavesCount(pTree, &fArea, &sAgain));
	AssertFloat(sFirst.x, sAgain.x, 6);
	AssertFloat(sFirst.y, sAgain.y, 6);

	pTree->GetGrowth()->GetPoint(20)->sPosition.x = 100.0f;
	pTree->SetParameterValue(MTS_LeafFaces, iLeaves / 3);
	iFewer = TestMeshLeavesCount(pTree, &fFewer, &sAgain);
	AssertFloat(100.0f, pTree->GetGrowth()->GetPoint(20)->sPosition.x, 3);
	AssertTrue(iFewer > iLeaves * 0.30f);
	AssertTrue(iFewer < iLeaves * 0.37f);
	AssertTrue(fFewer > fArea * 0.85f);
	AssertTrue(fFewer < fArea * 1.15f);

	pTree->SetCoarse(true);
	pTree->SetParameterValue(MTS_LeafFaces, iLeaves);
	iFewer = TestMeshLeavesCount(pTree, &fFewer, &sAgain);
	AssertTrue(iFewer > iLeaves * 0.22f);
	AssertTrue(iFewer < iLeaves * 0.28f);
	pTree->SetParameterValue(MTS_LeafFaces, 0);
	AssertInt(0, TestMeshLeavesCount(pTree, &fFewer, &sAgain));
	pTree->SetParameterValue(MTS_LeafFaces, iLeaves);
	pTree->SetParameterValue(MTS_Leaves, 0);
	AssertInt(0, TestMeshLeavesCount(pTree, &fFewer, &sAgain));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMeshLeaves(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();
	TestMeshLeavesOutline();
	TestMeshLeavesBent();
	TestMeshLeavesStalk();
	TestMeshLeavesPlaced();
	TestMeshLeavesSheet();
	TestMeshLeavesNarrow();
	ObjectsFlush();
	TestMeshLeavesTree();
	ObjectsKill();
	DataIOKill();

	TestStatistics();
}

