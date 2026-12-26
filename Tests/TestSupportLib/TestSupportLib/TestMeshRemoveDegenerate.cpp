#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Mesh.h"
#include "SupportLib/MeshModifierStack.h"
#include "SupportLib/MeshRemoveDegenerate.h"
#include "SupportLib/Skeleton.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestMeshRemoveDegenerateAssertCorners(CMesh* pcMesh, int iFace, int iCorner1, int iCorner2, int iCorner3)
{
	int*	piCorners;

	piCorners = pcMesh->GetFaceCorners(iFace);
	AssertInt(iCorner1, piCorners[0]);
	AssertInt(iCorner2, piCorners[1]);
	AssertInt(iCorner3, piCorners[2]);
}


//////////////////////////////////////////////////////////////////////////
//
// Two faces with area, either side of three without: one in a line, one
// with two corners in the same place and one with a corner twice.  The last
// face has corner normals and colours.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMesh> TestMeshRemoveDegenerateMesh(void)
{
	Ptr<CMesh>			pMesh;
	SMeshNormalFace*	psNormalFace;
	int					k;

	pMesh = OPMalloc<CMesh>();
	pMesh->mcNormals.mbInUse = true;
	pMesh->mcColours.mbInUse = true;
	pMesh->mcColours.mcColours.Add(0xFF111111);
	pMesh->mcColours.mcColours.Add(0xFF222222);

	pMesh->AddCorner(0, 0, 0);
	pMesh->AddCorner(100, 0, 0);
	pMesh->AddCorner(0, 100, 0);
	pMesh->AddCorner(50, 0, 0);
	pMesh->AddCorner(0, 0, 0);
	pMesh->AddCorner(100, 100, 0);
	pMesh->AddFace(0, 1, 2);
	pMesh->AddFace(0, 3, 1);
	pMesh->AddFace(0, 4, 2);
	pMesh->AddFace(1, 1, 2);
	pMesh->AddFace(1, 5, 2);
	pMesh->SetFaceName(0, 7);
	pMesh->SetFaceName(4, 8);

	pMesh->AddNormal(0, 0.6f, 0.8f);
	psNormalFace = pMesh->mcNormals.mcFaces.Get(4);
	for (k = 0; k < NUM_FACE_CORNERS; k++)
	{
		psNormalFace->aiCornerNormals[k] = 5;
		pMesh->mcColours.mcFaces.Get(4)->aiCornerColours[k] = 1;
	}
	return pMesh;
}


//////////////////////////////////////////////////////////////////////////
//
// The faces with no area go, and so does the corner only they used.  The
// faces that stay keep their names, normals and colours, and the source is
// left as it was.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshRemoveDegenerateRemovesFaces(void)
{
	CMeshModifierStack			cStack;
	Ptr<CMesh>					pSource;
	Ptr<CMesh>					pOutput;
	Ptr<CMeshRemoveDegenerate>	pRemove;
	SMeshNormalFace*			psNormalFace;
	int							k;

	pSource = TestMeshRemoveDegenerateMesh();
	AssertFalse(CMeshRemoveDegenerate::IsDegenerate(&pSource, 0));
	AssertTrue(CMeshRemoveDegenerate::IsDegenerate(&pSource, 1));
	AssertTrue(CMeshRemoveDegenerate::IsDegenerate(&pSource, 2));
	AssertTrue(CMeshRemoveDegenerate::IsDegenerate(&pSource, 3));
	AssertFalse(CMeshRemoveDegenerate::IsDegenerate(&pSource, 4));

	cStack.Init(pSource);
	pRemove = cStack.AddModifier<CMeshRemoveDegenerate>();
	pOutput = cStack.GetOutput();
	AssertFalse(pOutput == pSource);
	AssertSize(3, pRemove->NumRemoved());

	AssertInt(2, pOutput->NumFaces());
	AssertInt(4, pOutput->NumCorners());
	TestMeshRemoveDegenerateAssertCorners(&pOutput, 0, 0, 1, 2);
	TestMeshRemoveDegenerateAssertCorners(&pOutput, 1, 1, 3, 2);
	AssertFloat(100.0f, pOutput->GetPosition(3)->x, 3);
	AssertFloat(100.0f, pOutput->GetPosition(3)->y, 3);
	AssertInt(7, pOutput->GetFaceName(0));
	AssertInt(8, pOutput->GetFaceName(1));

	//The corner normal is numbered after the two faces' flat normals.
	AssertLSize(3, pOutput->mcNormals.mcNormals.NumElements());
	psNormalFace = pOutput->mcNormals.mcFaces.Get(1);
	for (k = 0; k < NUM_FACE_CORNERS; k++)
	{
		AssertInt(2, psNormalFace->aiCornerNormals[k]);
		AssertInt(1, pOutput->mcColours.mcFaces.Get(1)->aiCornerColours[k]);
	}
	AssertFloat(0.8f, pOutput->mcNormals.mcNormals.Get(2)->z, 3);
	AssertInt((int)0xFF222222, (int)pOutput->mcColours.mcColours.GetValue(1));

	AssertInt(5, pSource->NumFaces());
	AssertInt(6, pSource->NumCorners());

	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Two UV layers, the first a layout and the second with the last face
// untextured; two materials, the first used by no face and the last face
// with none; and a skin of two bones, the last corner on both.
//
//////////////////////////////////////////////////////////////////////////
static void TestMeshRemoveDegenerateAddDetails(CMesh* pcMesh, Ptr<CSkeleton> pSkeleton, Ptr<CMaterial> pUnused, Ptr<CMaterial> pUsed)
{
	CMeshUVLayer*	pcLayer;
	SMeshUVFace*	psUVFace;
	CMeshSkinVert*	pcVert;
	SSkinWeight*	psWeight;
	SFloat4x4		sMatrix;
	int				iFace;
	int				i;
	int				k;
	size			uiBone;

	pcMesh->mcUVs.mbInUse = true;
	pcMesh->mcUVs.AddLayer(pcMesh->GetConnectivity());
	pcMesh->mcUVs.AddLayer(pcMesh->GetConnectivity());
	pcMesh->mcUVs.mcLayers.Get(0)->miLayoutWidth = 256;
	pcMesh->mcUVs.mcLayers.Get(0)->miLayoutHeight = 128;
	for (iFace = 0; iFace < pcMesh->NumFaces(); iFace++)
	{
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			pcMesh->AddUV((float32)(iFace * 10 + k), 0.5f, 0);
			pcMesh->AddUV((float32)k, (float32)iFace, 1);
		}
		pcLayer = pcMesh->mcUVs.mcLayers.Get(0);
		psUVFace = pcLayer->mcFaces.Get(iFace);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			psUVFace->aiUVs[k] = iFace * NUM_FACE_CORNERS + k;
		}
		if (iFace != pcMesh->NumFaces() - 1)
		{
			pcLayer = pcMesh->mcUVs.mcLayers.Get(1);
			psUVFace = pcLayer->mcFaces.Get(iFace);
			for (k = 0; k < NUM_FACE_CORNERS; k++)
			{
				psUVFace->aiUVs[k] = iFace * NUM_FACE_CORNERS + (NUM_FACE_CORNERS - 1 - k);
			}
		}
	}

	pcMesh->mcMaterials.mbInUse = true;
	pcMesh->mcMaterials.mapMaterials.Add(pUnused);
	pcMesh->mcMaterials.mapMaterials.Add(pUsed);
	for (iFace = 0; iFace < pcMesh->NumFaces() - 1; iFace++)
	{
		pcMesh->mcMaterials.mcFaces.SetValue(iFace, 1);
	}

	Float4x4Identity(&sMatrix);
	pcMesh->mcSkin.mbInUse = true;
	for (uiBone = 0; uiBone < 2; uiBone++)
	{
		pcMesh->mcSkin.mapBones.Add(pSkeleton->mapBones.Get(uiBone));
		sMatrix.pos.x = (float32)uiBone;
		pcMesh->mcSkin.mcInverseSkinMatricies.Add(&sMatrix);
	}
	for (i = 0; i < pcMesh->NumCorners(); i++)
	{
		pcVert = pcMesh->mcSkin.mcSkinVerts.Add();
		pcVert->Init();
		psWeight = pcVert->mcWeights.Add();
		psWeight->fWeight = 1.0f;
		psWeight->iMatrix = i % 2;
	}
	pcVert = pcMesh->mcSkin.mcSkinVerts.Get(pcMesh->NumCorners() - 1);
	pcVert->mcWeights.Get(0)->fWeight = 0.75f;
	psWeight = pcVert->mcWeights.Add();
	psWeight->fWeight = 0.25f;
	psWeight->iMatrix = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestMeshRemoveDegenerateAssertUV(CMesh* pcMesh, size iLayer, int iFace, int iCorner, float32 u, float32 v)
{
	CMeshUVLayer*	pcLayer;
	SFloat32Vec2*	psUV;

	pcLayer = pcMesh->mcUVs.mcLayers.Get(iLayer);
	psUV = pcLayer->mcUVs.Get(pcLayer->mcFaces.Get(iFace)->aiUVs[iCorner]);
	AssertFloat(u, psUV->x, 3);
	AssertFloat(v, psUV->y, 3);
}


//////////////////////////////////////////////////////////////////////////
//
// The faces that stay keep their UVs, the layout's size and their material
// slots, so a material no face uses stays where it was.  The corners that stay
// keep their weights, and the skin its matrices and bones.  Only the UVs that
// are used are kept, in the order they're first used.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshRemoveDegenerateKeepsDetails(void)
{
	CMeshModifierStack			cStack;
	Ptr<CMesh>					pSource;
	Ptr<CMesh>					pOutput;
	Ptr<CMeshRemoveDegenerate>	pRemove;
	Ptr<CSkeleton>				pSkeleton;
	Ptr<CMaterial>				pUnused;
	Ptr<CMaterial>				pUsed;
	CMeshUVLayer*				pcLayer;
	CMeshSkinVert*				pcVert;
	SFloat4x4					sMatrix;
	int							k;

	Float4x4Identity(&sMatrix);
	pSkeleton = OPMalloc<CSkeleton>();
	pSkeleton->AddBone("Root", NULL, &sMatrix);
	pSkeleton->AddBone("Arm", pSkeleton->mapBones.Get(0), &sMatrix);
	pUnused = OPMalloc<CMaterial>();
	pUsed = OPMalloc<CMaterial>();

	pSource = TestMeshRemoveDegenerateMesh();
	TestMeshRemoveDegenerateAddDetails(&pSource, pSkeleton, pUnused, pUsed);

	cStack.Init(pSource);
	pRemove = cStack.AddModifier<CMeshRemoveDegenerate>();
	pOutput = cStack.GetOutput();
	AssertFalse(pOutput == pSource);
	AssertSize(3, pRemove->NumRemoved());
	AssertInt(2, pOutput->NumFaces());
	AssertInt(4, pOutput->NumCorners());

	AssertSize(2, pOutput->mcUVs.mcLayers.NumElements());
	pcLayer = pOutput->mcUVs.mcLayers.Get(0);
	AssertInt(256, pcLayer->miLayoutWidth);
	AssertInt(128, pcLayer->miLayoutHeight);
	AssertLSize(6, pcLayer->mcUVs.NumElements());
	pcLayer = pOutput->mcUVs.mcLayers.Get(1);
	AssertInt(0, pcLayer->miLayoutWidth);
	AssertLSize(3, pcLayer->mcUVs.NumElements());
	for (k = 0; k < NUM_FACE_CORNERS; k++)
	{
		TestMeshRemoveDegenerateAssertUV(&pOutput, 0, 0, k, (float32)k, 0.5f);
		TestMeshRemoveDegenerateAssertUV(&pOutput, 0, 1, k, (float32)(40 + k), 0.5f);
		TestMeshRemoveDegenerateAssertUV(&pOutput, 1, 0, k, (float32)(NUM_FACE_CORNERS - 1 - k), 0.0f);
		AssertInt(-1, pcLayer->mcFaces.Get(1)->aiUVs[k]);
		AssertInt(k, pcLayer->mcFaces.Get(0)->aiUVs[k]);
	}

	AssertSize(2, pOutput->mcMaterials.mapMaterials.NumElements());
	AssertTrue(pOutput->mcMaterials.mapMaterials.Get(0) == pUnused);
	AssertTrue(pOutput->mcMaterials.mapMaterials.Get(1) == pUsed);
	AssertInt(1, pOutput->mcMaterials.mcFaces.GetValue(0));
	AssertInt(-1, pOutput->mcMaterials.mcFaces.GetValue(1));

	AssertTrue(pOutput->mcSkin.InUse());
	AssertLSize(4, pOutput->mcSkin.mcSkinVerts.NumElements());
	pcVert = pOutput->mcSkin.mcSkinVerts.Get(1);
	AssertSize(1, pcVert->mcWeights.NumElements());
	AssertInt(1, pcVert->mcWeights.Get(0)->iMatrix);
	pcVert = pOutput->mcSkin.mcSkinVerts.Get(3);
	AssertSize(2, pcVert->mcWeights.NumElements());
	AssertFloat(0.75f, pcVert->mcWeights.Get(0)->fWeight, 3);
	AssertInt(1, pcVert->mcWeights.Get(0)->iMatrix);
	AssertFloat(0.25f, pcVert->mcWeights.Get(1)->fWeight, 3);
	AssertInt(0, pcVert->mcWeights.Get(1)->iMatrix);
	AssertSize(2, pOutput->mcSkin.mapBones.NumElements());
	AssertTrue(pOutput->mcSkin.mapBones.Get(1) == pSkeleton->mapBones.Get(1));
	AssertSize(2, pOutput->mcSkin.mcInverseSkinMatricies.NumElements());
	AssertFloat(1.0f, pOutput->mcSkin.mcInverseSkinMatricies.Get(1)->pos.x, 3);

	AssertInt(5, pSource->NumFaces());
	AssertLSize(15, pSource->mcUVs.mcLayers.Get(0)->mcUVs.NumElements());

	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A mesh whose faces all have area comes back as itself, even a sliver far
// thinner than a renderer's unit.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshRemoveDegenerateNothingToDo(void)
{
	CMeshModifierStack			cStack;
	Ptr<CMesh>					pMesh;
	Ptr<CMeshRemoveDegenerate>	pRemove;

	pMesh = OPMalloc<CMesh>();
	pMesh->AddCorner(0, 0, 0);
	pMesh->AddCorner(100, 0, 0);
	pMesh->AddCorner(50, 0.000001f, 0);
	pMesh->AddFace(0, 1, 2);
	cStack.Init(pMesh);
	pRemove = cStack.AddModifier<CMeshRemoveDegenerate>();
	AssertTrue(cStack.GetOutput() == pMesh);
	AssertSize(0, pRemove->NumRemoved());
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A face's cross product is along its normal and twice its area long, and
// zero for the three faces with no area.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshRemoveDegenerateFaceCross(void)
{
	Ptr<CMesh>		pMesh;
	SFloat64Vec3	sCross;
	int				i;

	pMesh = TestMeshRemoveDegenerateMesh();
	pMesh->GetFaceCross(0, &sCross);
	AssertDouble(0.0, sCross.x, 6);
	AssertDouble(0.0, sCross.y, 6);
	AssertDouble(10000.0, sCross.z, 6);
	for (i = 1; i <= 3; i++)
	{
		pMesh->GetFaceCross(i, &sCross);
		AssertTrue((sCross.x == 0.0) && (sCross.y == 0.0) && (sCross.z == 0.0));
	}

	pMesh->AddCorner(0, 0, 10);
	pMesh->AddFace(0, 2, 6);
	pMesh->GetFaceCross(5, &sCross);
	AssertDouble(1000.0, sCross.x, 6);
	AssertDouble(0.0, sCross.y, 6);
	AssertDouble(0.0, sCross.z, 6);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMeshRemoveDegenerate(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();

	TestMeshRemoveDegenerateRemovesFaces();
	TestMeshRemoveDegenerateKeepsDetails();
	TestMeshRemoveDegenerateNothingToDo();
	TestMeshRemoveDegenerateFaceCross();

	ObjectsKill(false);
	DataIOKill();

	TestStatistics();
}
