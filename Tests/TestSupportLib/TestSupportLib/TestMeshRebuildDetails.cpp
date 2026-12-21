#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Mesh.h"
#include "SupportLib/MeshCornerMerge.h"
#include "SupportLib/MeshFixReversed.h"
#include "SupportLib/MeshMergeNormals.h"
#include "SupportLib/MeshWeldCorners.h"
#include "SupportLib/MeshModifier.h"
#include "SupportLib/MeshModifierStack.h"
#include "SupportLib/Skeleton.h"
#include "TestLib/Assert.h"


//Turns every face round through BuildFromFaces: each face's corners 0, 2, 1, with paiFaceOrder saying so.
class CTestMeshTurnFaces : public CMeshModifier
{
CONSTRUCTABLE(CTestMeshTurnFaces);
DESTRUCTABLE(CTestMeshTurnFaces);
public:
	void Init(void)
	{
		PreInit();
		PostInit();
	}

	void Class(void) override
	{
		CMeshModifier::Class();
	}

	Ptr<CMesh> Modify(ELifetime eLifetime, Ptr<CMesh> pMesh) override
	{
		SMeshRebuild	sRebuild;
		CArrayInt		aiFaceCorners;
		CArrayInt		aiFaceOrder;
		Ptr<CMesh>		pOutput;
		int*			piCorners;
		int				iFace;

		aiFaceCorners.Init();
		aiFaceOrder.Init();
		for (iFace = 0; iFace < pMesh->NumFaces(); iFace++)
		{
			piCorners = pMesh->GetFaceCorners(iFace);
			aiFaceCorners.Add(piCorners[0]);
			aiFaceCorners.Add(piCorners[2]);
			aiFaceCorners.Add(piCorners[1]);
			aiFaceOrder.Add(0);
			aiFaceOrder.Add(2);
			aiFaceOrder.Add(1);
		}
		sRebuild.Init(pMesh->GetPosition(0), pMesh->NumCorners(), aiFaceCorners.GetData());
		sRebuild.paiFaceOrder = aiFaceOrder.GetData();
		pOutput = BuildFromFaces(eLifetime, &pMesh, &sRebuild);
		aiFaceOrder.Kill();
		aiFaceCorners.Kill();
		return pOutput;
	}
};


//////////////////////////////////////////////////////////////////////////
//
// A vert of one or two weights.
//
//////////////////////////////////////////////////////////////////////////
static void TestMeshRebuildSetWeights(CMeshSkinVert* pcVert, int iMatrix1, float32 fWeight1, int iMatrix2 = -1, float32 fWeight2 = 0.0f)
{
	SSkinWeight*	psWeight;

	pcVert->mcWeights.ReInit();
	psWeight = pcVert->mcWeights.Add();
	psWeight->iMatrix = iMatrix1;
	psWeight->fWeight = fWeight1;
	if (iMatrix2 >= 0)
	{
		psWeight = pcVert->mcWeights.Add();
		psWeight->iMatrix = iMatrix2;
		psWeight->fWeight = fWeight2;
	}
	pcVert->SortSkinWeights();
}


//////////////////////////////////////////////////////////////////////////
//
// How far apart two verts' weights are, over every matrix either uses.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshSkinVertWeightChange(void)
{
	CMeshSkinVert	cOne;
	CMeshSkinVert	cHalves;
	CMeshSkinVert	cOther;

	cOne.Init();
	cHalves.Init();
	cOther.Init();
	TestMeshRebuildSetWeights(&cOne, 0, 1.0f);
	TestMeshRebuildSetWeights(&cHalves, 0, 0.5f, 1, 0.5f);
	TestMeshRebuildSetWeights(&cOther, 2, 1.0f);

	AssertDouble(0.0, cOne.WeightChange(&cOne), 6);
	AssertDouble(1.0, cOne.WeightChange(&cHalves), 6);
	AssertDouble(1.0, cHalves.WeightChange(&cOne), 6);
	AssertDouble(2.0, cOne.WeightChange(&cOther), 6);

	cOther.Kill();
	cHalves.Kill();
	cOne.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Any number of verts mixed by their shares add up to one, largest first;
// a vert with no share adds nothing, and the mix can go into one of them.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshSkinVertMix(void)
{
	CMeshSkinVert	acVerts[4];
	CMeshSkinVert	cMixed;
	CMeshSkinVert*	apcVerts[4];
	float64			afShares[4];
	int				i;

	cMixed.Init();
	for (i = 0; i < 4; i++)
	{
		acVerts[i].Init();
		apcVerts[i] = &acVerts[i];
		afShares[i] = 0.25;
	}
	TestMeshRebuildSetWeights(&acVerts[0], 0, 1.0f);
	TestMeshRebuildSetWeights(&acVerts[1], 0, 1.0f);
	TestMeshRebuildSetWeights(&acVerts[2], 0, 0.5f, 1, 0.5f);
	TestMeshRebuildSetWeights(&acVerts[3], 2, 1.0f);

	cMixed.Mix(apcVerts, afShares, 4);
	AssertSize(3, cMixed.mcWeights.NumElements());
	AssertInt(0, cMixed.mcWeights.Get(0)->iMatrix);
	AssertFloat(0.625f, cMixed.mcWeights.Get(0)->fWeight, 5);
	AssertInt(2, cMixed.mcWeights.Get(1)->iMatrix);
	AssertFloat(0.25f, cMixed.mcWeights.Get(1)->fWeight, 5);
	AssertInt(1, cMixed.mcWeights.Get(2)->iMatrix);
	AssertFloat(0.125f, cMixed.mcWeights.Get(2)->fWeight, 5);

	//Shares that don't add up to one are scaled; one with none adds nothing.
	afShares[0] = 2.0;
	afShares[1] = 0.0;
	afShares[2] = 0.0;
	afShares[3] = 2.0;
	cMixed.Mix(apcVerts, afShares, 4);
	AssertSize(2, cMixed.mcWeights.NumElements());
	AssertFloat(0.5f, cMixed.mcWeights.Get(0)->fWeight, 5);
	AssertFloat(0.5f, cMixed.mcWeights.Get(1)->fWeight, 5);

	//Into the first of the two it mixes.
	afShares[0] = 0.5;
	afShares[1] = 0.5;
	apcVerts[1] = &acVerts[3];
	acVerts[0].Mix(apcVerts, afShares, 2);
	AssertSize(2, acVerts[0].mcWeights.NumElements());
	AssertFloat(0.5f, acVerts[0].mcWeights.Get(0)->fWeight, 5);
	AssertDouble(0.0, acVerts[0].WeightChange(&cMixed), 6);

	for (i = 0; i < 4; i++)
	{
		acVerts[i].Kill();
	}
	cMixed.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Two faces sharing an edge, each corner's normal its own and up, the
// second wound the other way if bSecondReversed, the faces of two colours; a UV layer, each face corner's own UV; two materials, a
// face each; and a skin of two bones, each corner on one.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMesh> TestMeshRebuildSquare(Ptr<CSkeleton> pSkeleton, Ptr<CMaterial> pFirst, Ptr<CMaterial> pSecond, bool bSecondReversed = false)
{
	Ptr<CMesh>			pMesh;
	SMeshNormalFace*	psNormalFace;
	SMeshUVFace*		psUVFace;
	CMeshSkinVert*		pcVert;
	SFloat4x4			sMatrix;
	int					iFace;
	int					i;
	int					k;
	size				uiBone;

	pMesh = OPMalloc<CMesh>();
	pMesh->mcNormals.mbInUse = true;
	pMesh->mcColours.mbInUse = true;
	pMesh->AddCorner(0, 0, 0);
	pMesh->AddCorner(1, 0, 0);
	pMesh->AddCorner(1, 1, 0);
	pMesh->AddCorner(0, 1, 0);
	pMesh->AddFace(0, 1, 2);
	if (bSecondReversed)
	{
		pMesh->AddFace(0, 3, 2);
	}
	else
	{
		pMesh->AddFace(0, 2, 3);
	}

	for (iFace = 0; iFace < 2; iFace++)
	{
		psNormalFace = pMesh->mcNormals.mcFaces.Get(iFace);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			psNormalFace->aiCornerNormals[k] = (int)pMesh->mcNormals.mcNormals.NumElements();
			pMesh->AddNormal(0.0f, 0.1f * (float32)(iFace * NUM_FACE_CORNERS + k), 1.0f);
		}
	}

	pMesh->mcColours.mcColours.Add(0xFF0000FF);
	pMesh->mcColours.mcColours.Add(0xFF00FF00);
	for (iFace = 0; iFace < 2; iFace++)
	{
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			pMesh->mcColours.mcFaces.Get(iFace)->aiCornerColours[k] = (k == 0) ? 1 : 0;
		}
	}

	pMesh->mcUVs.mbInUse = true;
	pMesh->mcUVs.AddLayer(pMesh->GetConnectivity());
	for (iFace = 0; iFace < 2; iFace++)
	{
		psUVFace = pMesh->mcUVs.mcLayers.Get(0)->mcFaces.Get(iFace);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			psUVFace->aiUVs[k] = (int)pMesh->mcUVs.mcLayers.Get(0)->mcUVs.NumElements();
			pMesh->AddUV((float32)(iFace * 10 + k), 0.5f, 0);
		}
	}

	pMesh->mcMaterials.mbInUse = true;
	pMesh->mcMaterials.mapMaterials.Add(pFirst);
	pMesh->mcMaterials.mapMaterials.Add(pSecond);
	pMesh->mcMaterials.mcFaces.SetValue(0, 0);
	pMesh->mcMaterials.mcFaces.SetValue(1, 1);

	Float4x4Identity(&sMatrix);
	pMesh->mcSkin.mbInUse = true;
	for (uiBone = 0; uiBone < 2; uiBone++)
	{
		pMesh->mcSkin.mapBones.Add(pSkeleton->mapBones.Get(uiBone));
		pMesh->mcSkin.mcInverseSkinMatricies.Add(&sMatrix);
	}
	for (i = 0; i < pMesh->NumCorners(); i++)
	{
		pcVert = pMesh->mcSkin.mcSkinVerts.Add();
		pcVert->Init();
		TestMeshRebuildSetWeights(pcVert, i % 2, 1.0f);
	}
	return pMesh;
}


//////////////////////////////////////////////////////////////////////////
//
// A turned face's UVs, corner normals and colours are turned with its
// corners, and its material and the corners' weights stay theirs.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshBuildFromFacesTurned(void)
{
	CMeshModifierStack	cStack;
	Ptr<CSkeleton>		pSkeleton;
	Ptr<CMaterial>		pFirst;
	Ptr<CMaterial>		pSecond;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;
	CMeshUVLayer*		pcLayer;
	SFloat32Vec3*		psNormal;
	SFloat32Vec3*		psPosition;
	SFloat4x4			sMatrix;
	int*				piCorners;
	int					aiTurned[NUM_FACE_CORNERS] = { 0, 2, 1 };
	int					iFace;
	int					k;
	int					iCorner;

	Float4x4Identity(&sMatrix);
	pSkeleton = OPMalloc<CSkeleton>();
	pSkeleton->AddBone("Root", NULL, &sMatrix);
	pSkeleton->AddBone("Arm", pSkeleton->mapBones.Get(0), &sMatrix);
	pFirst = OPMalloc<CMaterial>();
	pSecond = OPMalloc<CMaterial>();
	pSource = TestMeshRebuildSquare(pSkeleton, pFirst, pSecond);

	cStack.Init(pSource);
	cStack.AddModifier<CTestMeshTurnFaces>();
	pOutput = cStack.GetOutput();
	AssertInt(2, pOutput->NumFaces());
	AssertInt(4, pOutput->NumCorners());
	pcLayer = pOutput->mcUVs.mcLayers.Get(0);
	for (iFace = 0; iFace < 2; iFace++)
	{
		piCorners = pOutput->GetFaceCorners(iFace);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			iCorner = pSource->GetFaceCorners(iFace)[aiTurned[k]];
			psPosition = pOutput->GetPosition(piCorners[k]);
			AssertFloat(pSource->GetPosition(iCorner)->x, psPosition->x, 5);
			AssertFloat(pSource->GetPosition(iCorner)->y, psPosition->y, 5);
			AssertFloat((float32)(iFace * 10 + aiTurned[k]), pcLayer->mcUVs.Get(pcLayer->mcFaces.Get(iFace)->aiUVs[k])->x, 5);
			psNormal = pOutput->mcNormals.mcNormals.Get(pOutput->mcNormals.mcFaces.Get(iFace)->aiCornerNormals[k]);
			AssertFloat(0.1f * (float32)(iFace * NUM_FACE_CORNERS + aiTurned[k]), psNormal->y, 5);
			AssertInt((aiTurned[k] == 0) ? 1 : 0, pOutput->mcColours.mcFaces.Get(iFace)->aiCornerColours[k]);
			AssertInt(iCorner % 2, pOutput->mcSkin.mcSkinVerts.Get(piCorners[k])->mcWeights.Get(0)->iMatrix);
		}
		AssertInt(iFace, pOutput->mcMaterials.mcFaces.GetValue(iFace));
	}

	//Turned, its flat normal faces the other way.
	AssertFloat(-1.0f, pOutput->mcNormals.mcNormals.Get(pOutput->mcNormals.mcFaces.Get(0)->iFaceNormal)->z, 5);

	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a rebuilt square's faces kept their UVs, colours and materials,
// and its corners their weights, as the corner at each place had.
//
//////////////////////////////////////////////////////////////////////////
static void TestMeshRebuildAssertSquareDetails(CMesh* pcSource, CMesh* pcOutput, int* paiOrder)
{
	CMeshUVLayer*	pcLayer;
	SFloat32Vec3*	psPosition;
	int*			piCorners;
	int				iFace;
	int				k;
	int				iSource;
	int				iWas;

	AssertTrue(pcOutput->mcUVs.InUse());
	AssertTrue(pcOutput->mcSkin.InUse());
	AssertTrue(pcOutput->mcMaterials.InUse());
	AssertSize(2, pcOutput->mcMaterials.mapMaterials.NumElements());
	AssertSize(2, pcOutput->mcSkin.mapBones.NumElements());
	AssertInt(pcSource->NumFaces(), pcOutput->NumFaces());
	pcLayer = pcOutput->mcUVs.mcLayers.Get(0);
	for (iFace = 0; iFace < pcOutput->NumFaces(); iFace++)
	{
		piCorners = pcOutput->GetFaceCorners(iFace);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			iWas = (paiOrder != NULL) ? paiOrder[iFace * NUM_FACE_CORNERS + k] : k;
			iSource = pcSource->GetFaceCorners(iFace)[iWas];
			psPosition = pcOutput->GetPosition(piCorners[k]);
			AssertFloat(pcSource->GetPosition(iSource)->x, psPosition->x, 5);
			AssertFloat(pcSource->GetPosition(iSource)->y, psPosition->y, 5);
			AssertFloat((float32)(iFace * 10 + iWas), pcLayer->mcUVs.Get(pcLayer->mcFaces.Get(iFace)->aiUVs[k])->x, 5);
			AssertInt((iWas == 0) ? 1 : 0, pcOutput->mcColours.mcFaces.Get(iFace)->aiCornerColours[k]);
			AssertDouble(0.0, pcOutput->mcSkin.mcSkinVerts.Get(piCorners[k])->WeightChange(pcSource->mcSkin.mcSkinVerts.Get(iSource)), 6);
		}
		AssertInt(iFace, pcOutput->mcMaterials.mcFaces.GetValue(iFace));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Merging the square's normals, the two faces' normals at the corners they
// share become one, and every other detail is kept.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshMergeNormalsKeepsDetails(void)
{
	CMeshModifierStack	cStack;
	Ptr<CSkeleton>		pSkeleton;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;
	SFloat4x4			sMatrix;
	SMeshNormalFace*	psFirst;
	SMeshNormalFace*	psSecond;

	Float4x4Identity(&sMatrix);
	pSkeleton = OPMalloc<CSkeleton>();
	pSkeleton->AddBone("Root", NULL, &sMatrix);
	pSkeleton->AddBone("Arm", pSkeleton->mapBones.Get(0), &sMatrix);
	pSource = TestMeshRebuildSquare(pSkeleton, OPMalloc<CMaterial>(), OPMalloc<CMaterial>());

	cStack.Init(pSource);
	cStack.AddModifier<CMeshMergeNormals>((float32)(80.0 / MESH_MODIFIER_DEGREES));
	pOutput = cStack.GetOutput();
	AssertFalse(pOutput == pSource);
	TestMeshRebuildAssertSquareDetails(&pSource, &pOutput, NULL);

	//Face 0 is corners 0, 1, 2 and face 1 is 0, 2, 3: they share 0 and 2.
	psFirst = pOutput->mcNormals.mcFaces.Get(0);
	psSecond = pOutput->mcNormals.mcFaces.Get(1);
	AssertInt(psFirst->aiCornerNormals[0], psSecond->aiCornerNormals[0]);
	AssertInt(psFirst->aiCornerNormals[2], psSecond->aiCornerNormals[1]);
	AssertTrue(psFirst->aiCornerNormals[1] != psSecond->aiCornerNormals[2]);
	AssertLSize(2 + 4, pOutput->mcNormals.mcNormals.NumElements());

	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The square's second face wound against its normals is turned round with
// its UVs, corner normals and colours, and every other detail is kept.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshFixReversedKeepsDetails(void)
{
	CMeshModifierStack		cStack;
	Ptr<CSkeleton>			pSkeleton;
	Ptr<CMesh>				pSource;
	Ptr<CMesh>				pOutput;
	Ptr<CMeshFixReversed>	pFix;
	SFloat4x4				sMatrix;
	SFloat32Vec3*			psNormal;
	int						aiOrder[2 * NUM_FACE_CORNERS] = { 0, 1, 2, 0, 2, 1 };
	int						k;

	Float4x4Identity(&sMatrix);
	pSkeleton = OPMalloc<CSkeleton>();
	pSkeleton->AddBone("Root", NULL, &sMatrix);
	pSkeleton->AddBone("Arm", pSkeleton->mapBones.Get(0), &sMatrix);
	pSource = TestMeshRebuildSquare(pSkeleton, OPMalloc<CMaterial>(), OPMalloc<CMaterial>(), true);

	cStack.Init(pSource);
	pFix = cStack.AddModifier<CMeshFixReversed>();
	pOutput = cStack.GetOutput();
	AssertFalse(pOutput == pSource);
	AssertSize(1, pFix->NumFixed());
	TestMeshRebuildAssertSquareDetails(&pSource, &pOutput, aiOrder);
	for (k = 0; k < NUM_FACE_CORNERS; k++)
	{
		psNormal = pOutput->mcNormals.mcNormals.Get(pOutput->mcNormals.mcFaces.Get(1)->aiCornerNormals[k]);
		AssertFloat(0.1f * (float32)(NUM_FACE_CORNERS + aiOrder[NUM_FACE_CORNERS + k]), psNormal->y, 5);
	}
	AssertFloat(1.0f, pOutput->mcNormals.mcNormals.Get(pOutput->mcNormals.mcFaces.Get(1)->iFaceNormal)->z, 5);

	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Welding a square whose faces have corners of their own, the two corners at
// one place with the same weights become one with them, and the two at
// another with different weights stay apart, as a joint's must; the UVs
// and materials are kept.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshWeldCornersKeepsDetails(void)
{
	CMeshModifierStack	cStack;
	Ptr<CSkeleton>		pSkeleton;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;
	SFloat4x4			sMatrix;
	CMeshSkinVert*		pcVert;
	CMeshUVLayer*		pcLayer;
	int*				piFirst;
	int*				piSecond;
	int					i;
	int					iFace;
	int					k;
	int					iSource;

	Float4x4Identity(&sMatrix);
	pSkeleton = OPMalloc<CSkeleton>();
	pSkeleton->AddBone("Root", NULL, &sMatrix);
	pSkeleton->AddBone("Arm", pSkeleton->mapBones.Get(0), &sMatrix);

	pSource = OPMalloc<CMesh>();
	pSource->AddCorner(0, 0, 0);
	pSource->AddCorner(1, 0, 0);
	pSource->AddCorner(1, 1, 0);
	pSource->AddCorner(0, 0, 0);
	pSource->AddCorner(1, 1, 0);
	pSource->AddCorner(0, 1, 0);
	pSource->AddFace(0, 1, 2);
	pSource->AddFace(3, 4, 5);

	pSource->mcUVs.mbInUse = true;
	pSource->mcUVs.AddLayer(pSource->GetConnectivity());
	pcLayer = pSource->mcUVs.mcLayers.Get(0);
	for (iFace = 0; iFace < 2; iFace++)
	{
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			pcLayer->mcFaces.Get(iFace)->aiUVs[k] = (int)pcLayer->mcUVs.NumElements();
			pSource->AddUV((float32)(iFace * 10 + k), 0.5f, 0);
		}
	}
	pSource->mcMaterials.mbInUse = true;
	pSource->mcMaterials.mapMaterials.Add(OPMalloc<CMaterial>());
	pSource->mcMaterials.mapMaterials.Add(OPMalloc<CMaterial>());
	pSource->mcMaterials.mcFaces.SetValue(0, 0);
	pSource->mcMaterials.mcFaces.SetValue(1, 1);

	pSource->mcSkin.mbInUse = true;
	for (i = 0; i < 2; i++)
	{
		pSource->mcSkin.mapBones.Add(pSkeleton->mapBones.Get(i));
		pSource->mcSkin.mcInverseSkinMatricies.Add(&sMatrix);
	}
	for (i = 0; i < pSource->NumCorners(); i++)
	{
		pcVert = pSource->mcSkin.mcSkinVerts.Add();
		pcVert->Init();
		TestMeshRebuildSetWeights(pcVert, 0, 1.0f);
	}
	TestMeshRebuildSetWeights(pSource->mcSkin.mcSkinVerts.Get(3), 0, 1.0f);
	TestMeshRebuildSetWeights(pSource->mcSkin.mcSkinVerts.Get(4), 0, 0.5f, 1, 0.5f);

	cStack.Init(pSource);
	cStack.AddModifier<CMeshWeldCorners>();
	pOutput = cStack.GetOutput();
	AssertFalse(pOutput == pSource);
	AssertInt(5, pOutput->NumCorners());
	AssertInt(2, pOutput->NumFaces());
	piFirst = pOutput->GetFaceCorners(0);
	piSecond = pOutput->GetFaceCorners(1);
	AssertInt(piFirst[0], piSecond[0]);
	AssertTrue(piFirst[2] != piSecond[1]);

	AssertTrue(pOutput->mcSkin.InUse());
	AssertSize(5, pOutput->mcSkin.mcSkinVerts.NumElements());
	AssertSize(2, pOutput->mcSkin.mapBones.NumElements());
	AssertTrue(pOutput->mcMaterials.InUse());
	pcLayer = pOutput->mcUVs.mcLayers.Get(0);
	for (iFace = 0; iFace < 2; iFace++)
	{
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			iSource = pSource->GetFaceCorners(iFace)[k];
			AssertDouble(0.0, pOutput->mcSkin.mcSkinVerts.Get(pOutput->GetFaceCorners(iFace)[k])->WeightChange(pSource->mcSkin.mcSkinVerts.Get(iSource)), 6);
			AssertFloat((float32)(iFace * 10 + k), pcLayer->mcUVs.Get(pcLayer->mcFaces.Get(iFace)->aiUVs[k])->x, 5);
		}
		AssertInt(iFace, pOutput->mcMaterials.mcFaces.GetValue(iFace));
	}
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Merging two corners of different weights in one cell, the corner they
// become has their weights mixed equally, as its position is their average;
// the other corners keep theirs, and the faces their UVs and materials.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshCornerMergeKeepsDetails(void)
{
	CMeshModifierStack	cStack;
	Ptr<CSkeleton>		pSkeleton;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;
	SFloat4x4			sMatrix;
	CMeshSkinVert*		pcVert;
	CMeshSkinVert*		pcMerged;
	CMeshUVLayer*		pcLayer;
	SFloat32Vec3*		psPosition;
	int*				piFirst;
	int*				piSecond;
	int					i;
	int					iFace;
	int					k;

	Float4x4Identity(&sMatrix);
	pSkeleton = OPMalloc<CSkeleton>();
	pSkeleton->AddBone("Root", NULL, &sMatrix);
	pSkeleton->AddBone("Arm", pSkeleton->mapBones.Get(0), &sMatrix);

	pSource = OPMalloc<CMesh>();
	pSource->AddCorner(0, 0, 0);
	pSource->AddCorner(10, 0, 0);
	pSource->AddCorner(10, 10, 0);
	pSource->AddCorner(0, 10, 0);
	pSource->AddCorner(1, 1, 0);
	pSource->AddFace(0, 1, 2);
	pSource->AddFace(4, 2, 3);

	pSource->mcUVs.mbInUse = true;
	pSource->mcUVs.AddLayer(pSource->GetConnectivity());
	pcLayer = pSource->mcUVs.mcLayers.Get(0);
	for (iFace = 0; iFace < 2; iFace++)
	{
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			pcLayer->mcFaces.Get(iFace)->aiUVs[k] = (int)pcLayer->mcUVs.NumElements();
			pSource->AddUV((float32)(iFace * 10 + k), 0.5f, 0);
		}
	}
	pSource->mcMaterials.mbInUse = true;
	pSource->mcMaterials.mapMaterials.Add(OPMalloc<CMaterial>());
	pSource->mcMaterials.mapMaterials.Add(OPMalloc<CMaterial>());
	pSource->mcMaterials.mcFaces.SetValue(0, 0);
	pSource->mcMaterials.mcFaces.SetValue(1, 1);

	pSource->mcSkin.mbInUse = true;
	for (i = 0; i < 2; i++)
	{
		pSource->mcSkin.mapBones.Add(pSkeleton->mapBones.Get(i));
		pSource->mcSkin.mcInverseSkinMatricies.Add(&sMatrix);
	}
	for (i = 0; i < pSource->NumCorners(); i++)
	{
		pcVert = pSource->mcSkin.mcSkinVerts.Add();
		pcVert->Init();
		TestMeshRebuildSetWeights(pcVert, 0, 1.0f);
	}
	TestMeshRebuildSetWeights(pSource->mcSkin.mcSkinVerts.Get(4), 1, 1.0f);

	cStack.Init(pSource);
	cStack.AddModifier<CMeshCornerMerge>(5.0f);
	pOutput = cStack.GetOutput();
	AssertFalse(pOutput == pSource);
	AssertInt(4, pOutput->NumCorners());
	AssertInt(2, pOutput->NumFaces());
	piFirst = pOutput->GetFaceCorners(0);
	piSecond = pOutput->GetFaceCorners(1);
	AssertInt(piFirst[0], piSecond[0]);
	psPosition = pOutput->GetPosition(piFirst[0]);
	AssertFloat(0.5f, psPosition->x, 5);
	AssertFloat(0.5f, psPosition->y, 5);

	AssertTrue(pOutput->mcSkin.InUse());
	AssertSize(4, pOutput->mcSkin.mcSkinVerts.NumElements());
	pcMerged = pOutput->mcSkin.mcSkinVerts.Get(piFirst[0]);
	AssertSize(2, pcMerged->mcWeights.NumElements());
	AssertFloat(0.5f, pcMerged->mcWeights.Get(0)->fWeight, 5);
	AssertFloat(0.5f, pcMerged->mcWeights.Get(1)->fWeight, 5);
	for (k = 1; k < NUM_FACE_CORNERS; k++)
	{
		AssertDouble(0.0, pOutput->mcSkin.mcSkinVerts.Get(piSecond[k])->WeightChange(pSource->mcSkin.mcSkinVerts.Get(0)), 6);
	}

	AssertTrue(pOutput->mcMaterials.InUse());
	pcLayer = pOutput->mcUVs.mcLayers.Get(0);
	for (iFace = 0; iFace < 2; iFace++)
	{
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			AssertFloat((float32)(iFace * 10 + k), pcLayer->mcUVs.Get(pcLayer->mcFaces.Get(iFace)->aiUVs[k])->x, 5);
		}
		AssertInt(iFace, pOutput->mcMaterials.mcFaces.GetValue(iFace));
	}
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMeshRebuildDetails(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();

	TestMeshSkinVertWeightChange();
	TestMeshSkinVertMix();
	TestMeshBuildFromFacesTurned();
	TestMeshMergeNormalsKeepsDetails();
	TestMeshFixReversedKeepsDetails();
	TestMeshWeldCornersKeepsDetails();
	TestMeshCornerMergeKeepsDetails();

	ObjectsKill(false);
	DataIOKill();

	TestStatistics();
}
