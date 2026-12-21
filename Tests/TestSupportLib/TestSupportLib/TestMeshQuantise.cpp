#include <math.h>
#include "BaseLib/FloatHelper.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/Logger.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Material.h"
#include "SupportLib/Mesh.h"
#include "SupportLib/MeshEdgeCollapse.h"
#include "SupportLib/MeshModifierStack.h"
#include "SupportLib/MeshQuantise.h"
#include "SupportLib/MeshRemoveDegenerate.h"
#include "SupportLib/MeshWeldCorners.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// A flat grid iCells by iCells of squares 10 wide, two faces a square, whose
// UVs are its positions over a hundred, each face corner its own, plus up to
// fNoise either way.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMesh> TestMeshQuantiseGrid(int iCells, float32 fNoise)
{
	Ptr<CMesh>		pMesh;
	CMeshUVLayer*	pcLayer;
	SMeshUVFace*	psUVFace;
	SFloat32Vec3*	psPosition;
	float32			fWobble;
	int				iFirst;
	int				iRow;
	int				iFace;
	int				x;
	int				y;
	int				k;

	pMesh = OPMalloc<CMesh>();
	pMesh->mcNormals.mbInUse = true;
	iRow = iCells + 1;
	for (y = 0; y <= iCells; y++)
	{
		for (x = 0; x <= iCells; x++)
		{
			pMesh->AddCorner((float32)(x * 10), (float32)(y * 10), 0.0f);
		}
	}
	for (y = 0; y < iCells; y++)
	{
		for (x = 0; x < iCells; x++)
		{
			iFirst = y * iRow + x;
			pMesh->AddFace(iFirst, iFirst + 1, iFirst + iRow + 1);
			pMesh->AddFace(iFirst, iFirst + iRow + 1, iFirst + iRow);
		}
	}

	pMesh->mcUVs.mbInUse = true;
	pMesh->mcUVs.AddLayer(pMesh->GetConnectivity());
	pcLayer = pMesh->mcUVs.mcLayers.Get(0);
	for (iFace = 0; iFace < pMesh->NumFaces(); iFace++)
	{
		psUVFace = pcLayer->mcFaces.Get(iFace);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			psPosition = pMesh->GetPosition(pMesh->GetFaceCorners(iFace)[k]);
			fWobble = fNoise * (float32)(((iFace * NUM_FACE_CORNERS + k) * 7) % 5 - 2) * 0.5f;
			psUVFace->aiUVs[k] = (int)pcLayer->mcUVs.NumElements();
			pMesh->AddUV(psPosition->x * 0.01f + fWobble, psPosition->y * 0.01f - fWobble, 0);
		}
	}
	return pMesh;
}


//////////////////////////////////////////////////////////////////////////
//
// How many faces pSource has after the modifiers, the quantiser first if
// iUVExponent isn't MESH_QUANTISE_NONE, then edge collapse.
//
//////////////////////////////////////////////////////////////////////////
static int TestMeshQuantiseCollapsed(Ptr<CMesh> pSource, int32 iUVExponent)
{
	CMeshModifierStack	cStack;
	int					iNumFaces;

	cStack.Init(pSource);
	if (iUVExponent != MESH_QUANTISE_NONE)
	{
		cStack.AddModifier<CMeshQuantise>(iUVExponent, MESH_QUANTISE_NONE, MESH_QUANTISE_NONE);
	}
	cStack.AddModifier<CMeshEdgeCollapse>(0.1f, 0.0f, 0.0f, 0.0f);
	iNumFaces = cStack.GetOutput()->NumFaces();
	cStack.Kill();
	return iNumFaces;
}


//////////////////////////////////////////////////////////////////////////
//
// A grid whose copies of each UV differ by a millionth is all seams to edge
// collapse, so it hardly simplifies.  Put on a grid of 2 to the -16 first, the
// copies are equal again and it simplifies as far as the clean grid.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshQuantiseMakesUVsEqual(void)
{
	int	iClean;
	int	iNoisy;
	int	iQuantised;

	iClean = TestMeshQuantiseCollapsed(TestMeshQuantiseGrid(6, 0.0f), MESH_QUANTISE_NONE);
	iNoisy = TestMeshQuantiseCollapsed(TestMeshQuantiseGrid(6, 0.000001f), MESH_QUANTISE_NONE);
	iQuantised = TestMeshQuantiseCollapsed(TestMeshQuantiseGrid(6, 0.000001f), -16);

	AssertTrue(iClean < 72 / 4);
	AssertTrue(iNoisy > iClean * 2);
	AssertInt(iClean, iQuantised);
}


//////////////////////////////////////////////////////////////////////////
//
// A value goes to the nearest step, and a value half a step from two goes away
// from 0, as RoundFloat does.  Flat normals aren't rounded, corner normals are.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshQuantiseRounds(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;
	CMeshUVLayer*		pcLayer;
	SFloat32Vec3*		psNormal;
	SFloat32Vec3		sFlat;
	float32				fStep;
	int					iNormal;
	int					k;

	fStep = ldexpf(1.0f, -16);
	pSource = OPMalloc<CMesh>();
	pSource->mcNormals.mbInUse = true;
	pSource->AddCorner(0.0f, 0.0f, 0.0f);
	pSource->AddCorner(10.0f, 0.0f, 0.0f);
	pSource->AddCorner(0.0f, 10.0f, 0.0f);
	pSource->AddFace(0, 1, 2);
	pSource->mcUVs.mbInUse = true;
	pSource->mcUVs.AddLayer(pSource->GetConnectivity());
	pSource->AddUV(fStep * 0.5f, -fStep * 0.5f, 0);
	pSource->AddUV(fStep * 1.5f, fStep * 0.4f, 0);
	pSource->AddUV(0.25f + fStep * 0.6f, -fStep * 1.4f, 0);
	pcLayer = pSource->mcUVs.mcLayers.Get(0);
	for (k = 0; k < NUM_FACE_CORNERS; k++)
	{
		pcLayer->mcFaces.Get(0)->aiUVs[k] = k;
	}
	iNormal = (int)pSource->mcNormals.mcNormals.NumElements();
	pSource->AddNormal(0.6f + fStep * 0.5f, 0.0f, 0.8f - fStep * 0.25f);
	pSource->mcNormals.mcFaces.Get(0)->aiCornerNormals[0] = iNormal;
	sFlat = *pSource->mcNormals.mcNormals.Get(0);

	cStack.Init(pSource);
	cStack.AddModifier<CMeshQuantise>(-16, -16, -16);
	pOutput = cStack.GetOutput();

	AssertFalse(pOutput == pSource);
	pcLayer = pOutput->mcUVs.mcLayers.Get(0);
	AssertTrue(pcLayer->mcUVs.Get(0)->x == fStep);
	AssertTrue(pcLayer->mcUVs.Get(0)->y == -fStep);
	AssertTrue(pcLayer->mcUVs.Get(1)->x == fStep * 2.0f);
	AssertTrue(pcLayer->mcUVs.Get(1)->y == 0.0f);
	AssertTrue(pcLayer->mcUVs.Get(2)->x == 0.25f + fStep);
	AssertTrue(pcLayer->mcUVs.Get(2)->y == -fStep);
	psNormal = pOutput->mcNormals.mcNormals.Get(pOutput->mcNormals.mcFaces.Get(0)->aiCornerNormals[0]);
	AssertTrue(psNormal->x == RoundFloat(0.6f + fStep * 0.5f, -16));
	AssertTrue(psNormal->z == RoundFloat(0.8f - fStep * 0.25f, -16));
	psNormal = pOutput->mcNormals.mcNormals.Get(0);
	AssertTrue((psNormal->x == sFlat.x) && (psNormal->y == sFlat.y) && (psNormal->z == sFlat.z));
	AssertTrue(pSource->mcUVs.mcLayers.Get(0)->mcUVs.Get(0)->x == fStep * 0.5f);
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Two faces exported apart, their shared edge's corners a millionth out of
// place: weld alone can't join them, after the quantiser it can.  A face
// pressed nearly flat is flat after it, and remove degenerate takes it out.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshQuantisePositions(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;

	pSource = OPMalloc<CMesh>();
	pSource->mcNormals.mbInUse = true;
	pSource->AddCorner(0.0f, 0.0f, 0.0f);
	pSource->AddCorner(10.0f, 0.0f, 0.0f);
	pSource->AddCorner(0.0f, 10.0f, 0.0f);
	pSource->AddCorner(10.0f, 0.000001f, 0.0f);
	pSource->AddCorner(10.0f, 10.0f, 0.0f);
	pSource->AddCorner(0.000001f, 10.0f, 0.0f);
	pSource->AddFace(0, 1, 2);
	pSource->AddFace(3, 4, 5);

	cStack.Init(pSource);
	cStack.AddModifier<CMeshWeldCorners>();
	AssertInt(6, cStack.GetOutput()->NumCorners());
	cStack.Kill();

	cStack.Init(pSource);
	cStack.AddModifier<CMeshQuantise>(MESH_QUANTISE_NONE, -16, MESH_QUANTISE_NONE);
	cStack.AddModifier<CMeshWeldCorners>();
	pOutput = cStack.GetOutput();
	AssertInt(4, pOutput->NumCorners());
	AssertInt(2, pOutput->NumFaces());
	cStack.Kill();

	pSource = OPMalloc<CMesh>();
	pSource->mcNormals.mbInUse = true;
	pSource->AddCorner(0.0f, 0.0f, 0.0f);
	pSource->AddCorner(10.0f, 0.0f, 0.0f);
	pSource->AddCorner(0.0f, 10.0f, 0.0f);
	pSource->AddCorner(5.0f, 0.000001f, 0.0f);
	pSource->AddFace(0, 1, 2);
	pSource->AddFace(0, 3, 1);

	cStack.Init(pSource);
	cStack.AddModifier<CMeshRemoveDegenerate>();
	AssertInt(2, cStack.GetOutput()->NumFaces());
	cStack.Kill();

	cStack.Init(pSource);
	cStack.AddModifier<CMeshQuantise>(MESH_QUANTISE_NONE, -16, MESH_QUANTISE_NONE);
	cStack.AddModifier<CMeshRemoveDegenerate>();
	pOutput = cStack.GetOutput();
	AssertInt(1, pOutput->NumFaces());
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A mesh with UVs, normals of its own, a skin and materials keeps them all,
// and its source is as it was.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshQuantiseKeepsDetails(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;
	Ptr<CMaterial>		pMaterial;
	CMeshSkinVert*		pcVert;
	SSkinWeight*		psWeight;
	int					iNormal;
	int					i;
	int					k;

	pSource = TestMeshQuantiseGrid(2, 0.000001f);
	iNormal = (int)pSource->mcNormals.mcNormals.NumElements();
	pSource->AddNormal(0.0f, 0.6f, 0.8f + 0.000001f);
	for (i = 0; i < pSource->NumFaces(); i++)
	{
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			pSource->mcNormals.mcFaces.Get(i)->aiCornerNormals[k] = iNormal;
		}
	}
	pMaterial = OPMalloc<CMaterial>();
	pSource->mcMaterials.mbInUse = true;
	pSource->mcMaterials.mapMaterials.Add(pMaterial);
	for (i = 0; i < pSource->NumFaces(); i++)
	{
		pSource->mcMaterials.mcFaces.SetValue(i, i % 2);
	}
	pSource->mcSkin.mbInUse = true;
	for (i = 0; i < pSource->NumCorners(); i++)
	{
		pcVert = pSource->mcSkin.mcSkinVerts.Add();
		pcVert->Init();
		psWeight = pcVert->mcWeights.Add();
		psWeight->fWeight = 1.0f;
		psWeight->iMatrix = i % 3;
	}

	cStack.Init(pSource);
	cStack.AddModifier<CMeshQuantise>(-16, -16, -16);
	pOutput = cStack.GetOutput();

	AssertInt(pSource->NumFaces(), pOutput->NumFaces());
	AssertInt(pSource->NumCorners(), pOutput->NumCorners());
	AssertTrue(pOutput->mcUVs.InUse());
	AssertSize(pSource->mcUVs.mcLayers.Get(0)->mcUVs.NumElements(), pOutput->mcUVs.mcLayers.Get(0)->mcUVs.NumElements());
	AssertTrue(pOutput->mcMaterials.InUse());
	AssertTrue(pOutput->mcMaterials.mapMaterials.Get(0) == pMaterial);
	AssertTrue(pOutput->mcSkin.InUse());
	for (i = 0; i < pOutput->NumFaces(); i++)
	{
		AssertInt(i % 2, pOutput->mcMaterials.mcFaces.GetValue(i));
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			AssertInt(pSource->mcUVs.mcLayers.Get(0)->mcFaces.Get(i)->aiUVs[k], pOutput->mcUVs.mcLayers.Get(0)->mcFaces.Get(i)->aiUVs[k]);
			AssertInt(iNormal, pOutput->mcNormals.mcFaces.Get(i)->aiCornerNormals[k]);
		}
	}
	for (i = 0; i < pOutput->NumCorners(); i++)
	{
		pcVert = pOutput->mcSkin.mcSkinVerts.Get(i);
		AssertSize(1, pcVert->mcWeights.NumElements());
		AssertInt(i % 3, pcVert->mcWeights.Get(0)->iMatrix);
	}
	AssertTrue(pOutput->mcNormals.mcNormals.Get(iNormal)->z == RoundFloat(0.8f, -16));
	AssertTrue(pSource->mcNormals.mcNormals.Get(iNormal)->z == 0.8f + 0.000001f);
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// With every setting MESH_QUANTISE_NONE the mesh is returned as it was.  An
// exponent RoundFloat can't take is taken as MESH_QUANTISE_NONE.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshQuantiseNothingToDo(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMeshQuantise>	pQuantise;
	SLogConfig			sLogConfig;

	pSource = TestMeshQuantiseGrid(2, 0.000001f);
	cStack.Init(pSource);
	cStack.AddModifier<CMeshQuantise>(MESH_QUANTISE_NONE, MESH_QUANTISE_NONE, MESH_QUANTISE_NONE);
	AssertTrue(cStack.GetOutput() == pSource);
	cStack.Kill();

	sLogConfig = gcLogger.SetSilent();
	pQuantise = OPMalloc<CMeshQuantise>(200, -16, MESH_QUANTISE_MIN_EXPONENT - 1);
	gcLogger.SetConfig(&sLogConfig);
	AssertInt(MESH_QUANTISE_NONE, pQuantise->GetUVExponent());
	AssertInt(-16, pQuantise->GetPositionExponent());
	AssertInt(MESH_QUANTISE_NONE, pQuantise->GetNormalExponent());
	pQuantise = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMeshQuantise(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();

	TestMeshQuantiseMakesUVsEqual();
	TestMeshQuantiseRounds();
	TestMeshQuantisePositions();
	TestMeshQuantiseKeepsDetails();
	TestMeshQuantiseNothingToDo();

	ObjectsKill(false);
	DataIOKill();

	TestStatistics();
}
