#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/Atomic.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/Timer.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshEditor.h"
#include "ProceduralLib/MeshTree.h"
#include "TestLib/Assert.h"
#include "BehaviourFile.h"
#include "MeshMeasures.h"


//One with no leaves: its wood alone, unless TREE_LEAVES is set for a report's.
static Ptr<CMeshTree> TestMeshTreeBare(void)
{
	Ptr<CMeshTree>	pTree;

	pTree = OPMalloc<CMeshTree>();
	if (getenv("TREE_LEAVES") == NULL)
	{
		pTree->SetParameterValue(MTS_Leaves, 0);
	}
	return pTree;
}


static Ptr<CMeshEditor> TestMeshTreeEditor(Ptr<CMeshTree> pTree)
{
	Ptr<CMeshEditor>	pEditor;

	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->mcModifiers.InsertModifier(0, pTree);
	return pEditor;
}


//////////////////////////////////////////////////////////////////////////
//
// The mesh is closed, faces out, of the two kinds of wood, and each tube
// starts inside the solid or on it.  Its normals are units, on the side
// its faces are.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshTreeWhole(void)
{
	Ptr<CMeshTree>		pTree;
	Ptr<CMesh>			pMesh;
	Ptr<CShapeStems>	pSolid;
	CStems*				pcStems;
	SMeshNormalFace*	psNormals;
	SMeshUVFace*		psUVs;
	SFloat32Vec2*		psUV;
	SFloat32Vec3		sNormal;
	SFloat32Vec3		sMiddle;
	SFloat32Vec3*		psNormal;
	float32				fLeast;
	float32				fVolume;
	float32				fStems;
	float32				fLength;
	float32				fFurthest;
	SStemJoint*			psJoint;
	SStem*				psStem;
	int32				iThick;
	int32				iSolid;
	int32				iTubes;
	int32				iWrong;
	int32				iAgainst;
	int32				iOutside;
	int					iFace;
	int					i;
	lsize				u;

	pTree = TestMeshTreeBare();
	AssertInt(PSL_NumSlots, pTree->NumSlots());
	AssertInt(MGH_NumSheets, pTree->NumSheets());
	AssertInt(PSL_Stem, pTree->GetSheetSlot(MGH_Twigs));
	pMesh = MakeGeneratedMesh(pTree);
	AssertInt(0, CountMeshOpenEdges(&pMesh));

	iSolid = 0;
	iTubes = 0;
	iWrong = 0;
	iAgainst = 0;
	iOutside = 0;
	for (iFace = 0; iFace < pMesh->NumFaces(); iFace++)
	{
		psNormals = pMesh->mcNormals.mcFaces.Get(iFace);
		psUVs = pMesh->mcUVs.mcLayers.Get(0)->mcFaces.Get(iFace);
		MeshFaceNormal(&pMesh, iFace, &sNormal, &sMiddle);
		if (pMesh->mcMaterials.mcFaces.GetValue(iFace) == PSL_Stem)
		{
			iSolid++;
			iWrong += (psUVs->aiUVs[0] == -1) ? 0 : 1;
		}
		else
		{
			iTubes++;
			iWrong += (pMesh->mcMaterials.mcFaces.GetValue(iFace) == PSL_NumSlots + MGH_Twigs) ? 0 : 1;
			for (i = 0; i < NUM_FACE_CORNERS; i++)
			{
				psUV = pMesh->mcUVs.mcLayers.Get(0)->mcUVs.Get(psUVs->aiUVs[i]);
				iOutside += ((psUV->x > 0.0f) && (psUV->x < 1.0f) && (psUV->y >= 0.0f) && (psUV->y <= 1.0f)) ? 0 : 1;
			}
		}
		for (i = 0; i < NUM_FACE_CORNERS; i++)
		{
			psNormal = pMesh->mcNormals.mcNormals.Get(psNormals->aiCornerNormals[i]);
			iWrong += (fabsf((float32)psNormal->Magnitude() - 1.0f) < 0.001f) ? 0 : 1;
			iAgainst += (Float32Vec3Dot(psNormal, &sNormal) < -0.2f * (float32)sNormal.Magnitude()) ? 1 : 0;
		}
	}
	AssertTrue(iSolid > 1000);
	AssertTrue(iTubes > 5000);
	AssertInt(0, iWrong);
	AssertInt(0, iOutside);
	AssertTrue(iAgainst < (iSolid + iTubes) / 200);

	//As much wood as the stems are, near enough: branches begin inside others, and blends fill corners.
	pcStems = pTree->GetStems();
	fStems = 0.0f;
	for (u = 0; u < pcStems->NumStems(); u++)
	{
		psStem = pcStems->GetStem(u);
		for (i = 0; i < psStem->iNum - 1; i++)
		{
			psJoint = pcStems->GetJoint(psStem->iFirst + i);
			fLength = psJoint[1].fAlong - psJoint[0].fAlong;
			fStems += fLength * 3.14159f / 3.0f * (psJoint[0].fRadius * psJoint[0].fRadius + psJoint[0].fRadius * psJoint[1].fRadius + psJoint[1].fRadius * psJoint[1].fRadius);
		}
	}
	fVolume = MeshVolume(&pMesh);
	AssertTrue(fVolume > fStems * 0.7f);
	AssertTrue(fVolume < fStems * 1.15f);

	fLeast = (float32)(pTree->GetParameterValue(MTS_Solid) * pTree->GetGrowth()->GetPoint(0)->fRadius);
	pSolid = OTMalloc<CShapeStems>(pcStems, fLeast, 1.0f);
	fFurthest = 0.0f;
	for (u = 0; u < pcStems->NumStems(); u++)
	{
		psStem = pcStems->GetStem(u);
		iThick = pcStems->NumThicker(psStem, fLeast);
		if ((iThick < 2) || (iThick == psStem->iNum))
		{
			continue;
		}
		psJoint = pcStems->GetJoint(psStem->iFirst + iThick - 1);  //Where its tube starts.
		fLength = pSolid->Distance(&psJoint->sPosition) + psJoint->fRadius;
		fFurthest = (fLength > fFurthest) ? fLength : fFurthest;
	}
	AssertTrue(fFurthest < fLeast * 0.01f);
}


//////////////////////////////////////////////////////////////////////////
//
// The same settings and seed are the same bytes.  A look at how it's
// grown doesn't grow it again, and one setting changed does.  Longer
// joints make the same tree larger.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshTreeSame(void)
{
	Ptr<CMeshTree>	pTree;
	Ptr<CMesh>		pFirst;
	Ptr<CMesh>		pSecond;
	SFloat32Vec3	sFirst;
	SGrowthPoint*	psPoint;
	int				i;
	bool			bSame;

	pTree = TestMeshTreeBare();
	pTree->SetParameterValue(MTS_Age, 12);
	pFirst = MakeGeneratedMesh(pTree);
	pTree = TestMeshTreeBare();
	pTree->SetParameterValue(MTS_Age, 12);
	pSecond = MakeGeneratedMesh(pTree);
	AssertInt(pFirst->NumFaces(), pSecond->NumFaces());
	AssertInt(pFirst->NumCorners(), pSecond->NumCorners());
	bSame = true;
	for (i = 0; i < pFirst->NumCorners(); i++)
	{
		bSame = bSame && (memcmp(pFirst->GetPosition(i), pSecond->GetPosition(i), sizeof(SFloat32Vec3)) == 0);
	}
	AssertTrue(bSame);

	psPoint = pTree->GetGrowth()->GetPoint(20);
	sFirst = psPoint->sPosition;
	psPoint->sPosition.x = 100.0f;
	AssertTrue(pTree->Grow());
	AssertFloat(100.0f, pTree->GetGrowth()->GetPoint(20)->sPosition.x, 3);
	pTree->SetParameterValue(MTS_Joint, 0.3);
	AssertTrue(pTree->Grow());
	AssertFloat(sFirst.y * 2.0f, pTree->GetGrowth()->GetPoint(20)->sPosition.y, 2);
	AssertFloat(sFirst.x * 2.0f, pTree->GetGrowth()->GetPoint(20)->sPosition.x, 2);
}


//////////////////////////////////////////////////////////////////////////
//
// Coarse it's tubes alone, with fewer faces, and still closed.  Stopped,
// none.  With nothing solid it's tubes with all their sides.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshTreeCoarse(void)
{
	Ptr<CMeshTree>		pTree;
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMesh>			pMesh;
	int32				iStop;
	int32				iSolid;
	int					iFaces;
	int					iFace;

	pTree = TestMeshTreeBare();
	pTree->SetParameterValue(MTS_Age, 12);
	pEditor = TestMeshTreeEditor(pTree);
	iFaces = pEditor->GetOutput()->NumFaces();
	pTree->SetCoarse(true);
	pEditor->mcModifiers.Touch();
	pMesh = pEditor->GetOutput();
	AssertTrue(pMesh->NumFaces() < iFaces);
	AssertInt(0, CountMeshOpenEdges(&pMesh));
	iSolid = 0;
	for (iFace = 0; iFace < pMesh->NumFaces(); iFace++)
	{
		iSolid += (pMesh->mcMaterials.mcFaces.GetValue(iFace) == PSL_Stem) ? 1 : 0;
	}
	AssertInt(0, iSolid);
	pTree->SetCoarse(false);
	pTree->SetParameterValue(MTS_Solid, 0);
	pEditor->mcModifiers.Touch();
	AssertInt(0, CountMeshOpenEdges(&pEditor->GetOutput()));
	iStop = 0;
	pTree->SetStop(&iStop);
	AtomicStore(&iStop, 1);
	pTree->SetParameterValue(MTS_Age, 13);
	pEditor->mcModifiers.Touch();
	AssertInt(0, pEditor->GetOutput()->NumFaces());
	pTree->SetStop(NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// The strips' mesh: its corners where the UVs say, none over another, and
// as thick as the UVs are wide.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshTreeSheet(void)
{
	Ptr<CMeshTree>	pTree;
	Ptr<CMeshSheet>	pSheet;
	CMeshUVLayer*	pcLayer;
	SMeshUVFace*	psFace;
	SFloat32Vec2*	psFrom;
	SFloat32Vec2*	psTo;
	SFloat32Vec2*	psUp;
	SFloat32Vec3	sAcross;
	SFloat32Vec3	sUp;
	int*			piCorners;
	int32			iWidth;
	int32			iHeight;
	int32			iWrong;
	int				iFace;

	pTree = TestMeshTreeBare();
	pSheet = pTree->MakeSheet(LT_Transient, MGH_Twigs);
	AssertTrue(pSheet->mpMesh->NumFaces() > 0);
	pcLayer = pSheet->mpMesh->mcUVs.mcLayers.Get(0);
	iWrong = 0;
	for (iFace = 0; iFace < pSheet->mpMesh->NumFaces(); iFace += 2)
	{
		psFace = pcLayer->mcFaces.Get(iFace);
		piCorners = pSheet->mpMesh->GetFaceCorners(iFace);
		psFrom = pcLayer->mcUVs.Get(psFace->aiUVs[0]);
		psTo = pcLayer->mcUVs.Get(psFace->aiUVs[1]);
		psUp = pcLayer->mcUVs.Get(psFace->aiUVs[2]);
		sAcross = *pSheet->mpMesh->GetPosition(piCorners[1]) - *pSheet->mpMesh->GetPosition(piCorners[0]);
		sUp = *pSheet->mpMesh->GetPosition(piCorners[2]) - *pSheet->mpMesh->GetPosition(piCorners[1]);
		iWrong += (psTo->x > psFrom->x) ? 0 : 1;
		iWrong += (fabsf((psTo->x - psFrom->x) * pSheet->mfWidth / (float32)sAcross.Magnitude() - 1.0f) < 0.02f) ? 0 : 1;
		iWrong += (fabsf((psUp->y - psTo->y) * pSheet->mfHeight / (float32)sUp.Magnitude() - 1.0f) < 0.001f) ? 0 : 1;
	}
	AssertInt(0, iWrong);
	pSheet->GetImageSize(&iWidth, &iHeight, 64.0f, 0);
	AssertInt(0, iWidth % 8);
	AssertInt(0, iHeight % 8);
	AssertTrue(iWidth >= pSheet->mfWidth * pSheet->mfFiner * 64.0f);
	pSheet->GetImageSize(&iWidth, &iHeight, 64000.0f, 256);
	AssertTrue((iWidth <= 256) && (iHeight == 256));
}


//////////////////////////////////////////////////////////////////////////
//
// Seconds and faces for trees of several ages, run when TREE_REPORT is
// set.  TREE_FILE names a file each whole one's triangles are written to.
//
//////////////////////////////////////////////////////////////////////////
//noinspection TestWithoutAssert: a report of times, for a person to read
void TestMeshTreeReport(void)
{
	Ptr<CMeshTree>	pTree;
	Ptr<CMesh>		pMesh;
	CTimer			cTimer;
	FILE*			pvFile;
	float32			fGrow;
	int32			iAge;
	int32			iCoarse;
	int				i;
	int				j;

	pvFile = (getenv("TREE_FILE") != NULL) ? fopen(getenv("TREE_FILE"), "wb") : NULL;
	printf("\n  Age  Coarse   Points     Faces      Grow     Whole\n");
	cTimer.Init();
	for (iAge = 10; iAge <= 30; iAge += 5)
	{
		for (iCoarse = 1; iCoarse >= 0; iCoarse--)
		{
			pTree = TestMeshTreeBare();
			pTree->SetParameterValue(MTS_Age, iAge);
			pTree->SetCoarse(iCoarse == 1);
			cTimer.Update();
			pTree->Grow();
			cTimer.Update();
			fGrow = (float32)cTimer.GetUpdateTimeInSeconds();
			pMesh = MakeGeneratedMesh(pTree);
			cTimer.Update();
			printf("%5d %7d %8d %9d %9.3f %9.3f\n", iAge, iCoarse, (int)pTree->GetGrowth()->NumPoints(), pMesh->NumFaces(), fGrow, fGrow + cTimer.GetUpdateTimeInSeconds());
			if ((pvFile != NULL) && (iCoarse == 0))
			{
				i = pMesh->NumFaces();
				fwrite(&i, sizeof(int), 1, pvFile);
				for (i = 0; i < pMesh->NumFaces(); i++)
				{
					for (j = 0; j < NUM_FACE_CORNERS; j++)
					{
						fwrite(pMesh->GetPosition(pMesh->GetFaceCorners(i)[j]), sizeof(SFloat32Vec3), 1, pvFile);
					}
				}
			}
			pMesh = NULL;
			pTree = NULL;
			ObjectsFlush();
		}
	}
	cTimer.Kill();
	if (pvFile != NULL)
	{
		fclose(pvFile);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One that's been grown among something is saved without either, and grows
// again as it was once it's loaded.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshTreeSaved(void)
{
	Ptr<CMeshTree>	pTree;
	lsize			uiPoints;
	SFloat32Vec3	sLast;

	pTree = OPNMalloc<CMeshTree>(BEHAVIOUR_FILE_NAME);
	ORoot()->Add(pTree);
	pTree->SetParameterValue(MTS_Age, 6);
	pTree->SetParameterValue(MTS_Seed, 5);
	pTree->SetCoarse(true);
	AssertTrue(pTree->Grow());
	uiPoints = pTree->GetGrowth()->NumPoints();
	sLast = pTree->GetGrowth()->GetPoint(uiPoints - 1)->sPosition;
	pTree->SetSurroundings(OTMalloc<CSurroundings>());
	WriteBehaviourFile(pTree);
	pTree = NULL;
	RestartObjects();

	gcObjects.AddConstructor<CMeshTree>();
	pTree = ReadBehaviourFile();
	AssertFalse(pTree->IsCoarse());
	AssertDouble(6.0, pTree->GetParameterValue(MTS_Age), 6);
	AssertLSize(0, pTree->GetGrowth()->NumPoints());
	AssertTrue(pTree->Grow());
	AssertLSize(uiPoints, pTree->GetGrowth()->NumPoints());
	AssertFloat(sLast.x, pTree->GetGrowth()->GetPoint(uiPoints - 1)->sPosition.x, 5);
	AssertFloat(sLast.y, pTree->GetGrowth()->GetPoint(uiPoints - 1)->sPosition.y, 5);
	AssertFloat(sLast.z, pTree->GetGrowth()->GetPoint(uiPoints - 1)->sPosition.z, 5);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMeshTree(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();
	TestMeshTreeWhole();
	ObjectsFlush();
	TestMeshTreeSame();
	ObjectsFlush();
	TestMeshTreeCoarse();
	ObjectsFlush();
	TestMeshTreeSheet();
	ObjectsFlush();
	TestMeshTreeSaved();
	if (getenv("TREE_REPORT") != NULL)
	{
		ObjectsFlush();
		TestMeshTreeReport();
	}
	ObjectsKill();
	DataIOKill();

	TestStatistics();
}
