#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ColourARGB32.h"
#include "SupportLib/Mesh.h"
#include "SupportLib/MeshBoxEditor.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/MeshModifierStack.h"
#include "SupportLib/MeshTessellate.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// pSource divided iIterations times.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMesh> TestMeshTessellateOutput(CMeshModifierStack* pcStack, Ptr<CMesh> pSource, int32 iIterations)
{
	Ptr<CMeshTessellate>	pTessellate;

	pcStack->Init(pSource);
	pTessellate = pcStack->AddModifier<CMeshTessellate>(iIterations);
	return pcStack->GetOutput();
}


//////////////////////////////////////////////////////////////////////////
//
// The mesh's area, and the volume inside it if it's closed.
//
//////////////////////////////////////////////////////////////////////////
static void TestMeshTessellateMeasure(CMesh* pcMesh, float64* pfArea, float64* pfVolume)
{
	SFloat32Vec3*	psA;
	SFloat32Vec3	sB;
	SFloat32Vec3	sC;
	SFloat32Vec3	sCross;
	int*			piCorners;
	int				i;

	*pfArea = 0.0;
	*pfVolume = 0.0;
	for (i = 0; i < pcMesh->NumFaces(); i++)
	{
		piCorners = pcMesh->GetFaceCorners(i);
		psA = pcMesh->GetPosition(piCorners[0]);
		sB = *pcMesh->GetPosition(piCorners[1]) - *psA;
		sC = *pcMesh->GetPosition(piCorners[2]) - *psA;
		Float32Vec3Cross(&sCross, &sB, &sC);
		*pfArea += sCross.Magnitude() / 2.0;
		*pfVolume += Float32Vec3Dot(psA, &sCross) / 6.0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A box of 12 faces, 8 corners and 18 edges: each division makes four times
// the faces and a corner for each edge, and it stays closed and the same
// box, its first corners its own.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshTessellateBox(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;
	SFloat32Vec3		sX;
	SFloat32Vec3		sY;
	SFloat32Vec3		sZ;
	SFloat32Vec3		sStart;
	float64				fArea;
	float64				fVolume;
	int					i;
	int					iOpen;

	sX.Init(2, 0, 0);
	sY.Init(0, 3, 0);
	sZ.Init(0, 0, 4);
	sStart.Init(-1, 0, 0);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshBoxEditor>(&sX, &sY, &sZ, &sStart, 1, 1, 1);
	pSource = pEditor->GetOutput();
	AssertInt(12, pSource->NumFaces());
	AssertInt(8, pSource->NumCorners());

	pOutput = TestMeshTessellateOutput(&cStack, pSource, 1);
	AssertInt(48, pOutput->NumFaces());
	AssertInt(8 + 18, pOutput->NumCorners());
	AssertInt(12, pSource->NumFaces());
	for (i = 0; i < 8; i++)
	{
		AssertFloat3(*pSource->GetPosition(i), pOutput->GetPosition(i), 6);
	}
	for (i = 0; i < 48; i++)
	{
		AssertInt(pSource->GetFaceName(i / 4), pOutput->GetFaceName(i));
	}
	cStack.Kill();

	pOutput = TestMeshTessellateOutput(&cStack, pSource, 3);
	AssertInt(12 * 64, pOutput->NumFaces());
	AssertInt(12 * 64 / 2 + 2, pOutput->NumCorners());
	iOpen = 0;
	for (i = 0; i < pOutput->NumEdges(); i++)
	{
		if ((pOutput->GetEdge(i)->maiFace[0] < 0) || (pOutput->GetEdge(i)->maiFace[1] < 0))
		{
			iOpen++;
		}
	}
	AssertInt(0, iOpen);
	TestMeshTessellateMeasure(&pOutput, &fArea, &fVolume);
	AssertDouble(52.0, fArea, 3);
	AssertDouble(24.0, fVolume, 3);
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Two faces of a square with every detail, their UVs different along the
// edge they share.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMesh> TestMeshTessellateMakeSquare(void)
{
	Ptr<CMesh>		pMesh;
	CMeshUVLayer*	pcLayer;
	SFloat32Vec2	sUV;
	SSkinWeight*	psWeight;
	int				i;

	pMesh = OPMalloc<CMesh>();
	pMesh->mcNormals.mbInUse = true;
	pMesh->mcColours.mbInUse = true;
	pMesh->mcUVs.mbInUse = true;
	pMesh->mcSkin.mbInUse = true;
	pMesh->mcMaterials.mbInUse = true;
	pMesh->mcSmoothing.mbInUse = true;

	pMesh->AddCorner(0, 0, 0);
	pMesh->AddCorner(2, 0, 0);
	pMesh->AddCorner(2, 2, 0);
	pMesh->AddCorner(0, 2, 0);
	pcLayer = pMesh->mcUVs.EnsureLayerExists(0, pMesh->GetConnectivity());
	pMesh->AddFace(0, 1, 2);
	pMesh->AddFace(0, 2, 3);
	pMesh->SetFaceName(0, 5);
	pMesh->SetFaceName(1, 6);

	pcLayer->miLayoutWidth = 64;
	pcLayer->miLayoutHeight = 32;
	for (i = 0; i < 6; i++)
	{
		sUV.Init(i * 0.1f, i * 0.2f);
		pcLayer->mcUVs.Add(&sUV);
		pcLayer->mcFaces.Get(i / 3)->aiUVs[i % 3] = i;
	}

	pMesh->mcColours.mcColours.Add(Set32BitColour((uint32)0, (uint32)0, (uint32)0, (uint32)255));
	pMesh->mcColours.mcColours.Add(Set32BitColour((uint32)200, (uint32)100, (uint32)50, (uint32)255));
	for (i = 0; i < 3; i++)
	{
		pMesh->mcColours.mcFaces.Get(0)->aiCornerColours[i] = (i == 1) ? 1 : 0;
		pMesh->mcColours.mcFaces.Get(1)->aiCornerColours[i] = 1;
	}

	pMesh->AddNormal(0, 0, 1);
	pMesh->AddNormal(1, 0, 0);
	pMesh->mcNormals.mcFaces.Get(0)->aiCornerNormals[0] = 2;
	pMesh->mcNormals.mcFaces.Get(0)->aiCornerNormals[1] = 3;
	pMesh->mcNormals.mcFaces.Get(0)->aiCornerNormals[2] = 2;

	pMesh->mcMaterials.mcFaces.SetValue(0, 0);
	pMesh->mcMaterials.mcFaces.SetValue(1, 1);
	pMesh->mcSmoothing.mauiGroups.SetValue(0, 1);
	pMesh->mcSmoothing.mauiGroups.SetValue(1, 4);

	for (i = 0; i < 4; i++)
	{
		psWeight = pMesh->mcSkin.mcSkinVerts.Get(i)->mcWeights.Add();
		psWeight->iMatrix = (i == 1) ? 1 : 0;
		psWeight->fWeight = 1.0f;
	}
	return pMesh;
}


//////////////////////////////////////////////////////////////////////////
//
// The first of the square's faces is corners 0, 1 and 2, then the middles
// of 0 to 1 (4), 1 to 2 (5) and 2 to 0 (6).
//
//////////////////////////////////////////////////////////////////////////
void TestMeshTessellateDetails(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;
	CMeshUVLayer*		pcLayer;
	CMeshSkinVert*		pcVert;
	int*				piCorners;
	int*				piUVs;
	int*				piNormals;
	int*				piColours;
	uint32				r, g, b, a;
	int					i;

	pSource = TestMeshTessellateMakeSquare();
	pOutput = TestMeshTessellateOutput(&cStack, pSource, 1);
	AssertInt(8, pOutput->NumFaces());
	AssertInt(4 + 5, pOutput->NumCorners());

	piCorners = pOutput->GetFaceCorners(1);
	AssertInt(4, piCorners[0]);
	AssertInt(1, piCorners[1]);
	AssertInt(5, piCorners[2]);
	AssertFloat3(SFloat32Vec3(1, 0, 0), pOutput->GetPosition(4), 6);
	AssertFloat3(SFloat32Vec3(2, 1, 0), pOutput->GetPosition(5), 6);
	AssertFloat3(SFloat32Vec3(1, 1, 0), pOutput->GetPosition(6), 6);

	for (i = 0; i < 8; i++)
	{
		AssertInt((i < 4) ? 5 : 6, pOutput->GetFaceName(i));
		AssertInt((i < 4) ? 0 : 1, pOutput->mcMaterials.mcFaces.GetValue(i));
		AssertInt((i < 4) ? 1 : 4, (int)pOutput->mcSmoothing.mauiGroups.GetValue(i));
	}

	//The two faces' UVs are apart, so the edge they share has a middle for each.
	pcLayer = pOutput->mcUVs.mcLayers.Get(0);
	AssertInt(64, pcLayer->miLayoutWidth);
	AssertInt(32, pcLayer->miLayoutHeight);
	AssertInt(12, (int)pcLayer->mcUVs.NumElements());
	piUVs = pcLayer->mcFaces.Get(1)->aiUVs;
	AssertFloat(0.05f, pcLayer->mcUVs.Get(piUVs[0])->x, 5);
	AssertFloat(0.1f, pcLayer->mcUVs.Get(piUVs[1])->x, 5);
	AssertFloat(0.15f, pcLayer->mcUVs.Get(piUVs[2])->x, 5);
	AssertFloat(0.3f, pcLayer->mcUVs.Get(piUVs[2])->y, 5);

	//A colour between two different ones is new, and one between the same is it.
	AssertInt(3, (int)pOutput->mcColours.mcColours.NumElements());
	piColours = pOutput->mcColours.mcFaces.Get(1)->aiCornerColours;
	AssertInt(2, piColours[0]);
	AssertInt(1, piColours[1]);
	AssertInt(2, piColours[2]);
	AssertInt(0, pOutput->mcColours.mcFaces.Get(0)->aiCornerColours[2]);
	AssertInt(1, pOutput->mcColours.mcFaces.Get(7)->aiCornerColours[1]);
	Get32BitColour(&r, &g, &b, &a, pOutput->mcColours.mcColours.GetValue(2));
	AssertInt(100, r);
	AssertInt(50, g);
	AssertInt(25, b);
	AssertInt(255, a);

	//Its corner normals follow its flat ones, a middle's a unit; the second face's are still flat.
	piNormals = pOutput->mcNormals.mcFaces.Get(1)->aiCornerNormals;
	AssertInt(9, piNormals[1]);
	AssertFloat3(SFloat32Vec3(1, 0, 0), pOutput->mcNormals.mcNormals.Get(piNormals[1]), 5);
	AssertFloat3(SFloat32Vec3(0.70711f, 0, 0.70711f), pOutput->mcNormals.mcNormals.Get(piNormals[0]), 4);
	AssertInt(piNormals[0], piNormals[2]);
	AssertInt(8, pOutput->mcNormals.mcFaces.Get(0)->aiCornerNormals[2] - 3);
	for (i = 4; i < 8; i++)
	{
		AssertInt(-1, pOutput->mcNormals.mcFaces.Get(i)->aiCornerNormals[0]);
		AssertInt(-1, pOutput->mcNormals.mcFaces.Get(i)->aiCornerNormals[1]);
		AssertInt(-1, pOutput->mcNormals.mcFaces.Get(i)->aiCornerNormals[2]);
		AssertFloat3(SFloat32Vec3(0, 0, 1), pOutput->mcNormals.GetFaceNormal(i), 5);
	}

	pcVert = pOutput->mcSkin.mcSkinVerts.Get(4);
	AssertInt(2, (int)pcVert->mcWeights.NumElements());
	AssertFloat(0.5f, pcVert->mcWeights.Get(0)->fWeight, 5);
	AssertFloat(0.5f, pcVert->mcWeights.Get(1)->fWeight, 5);
	pcVert = pOutput->mcSkin.mcSkinVerts.Get(6);
	AssertInt(1, (int)pcVert->mcWeights.NumElements());
	AssertInt(0, pcVert->mcWeights.Get(0)->iMatrix);
	AssertFloat(1.0f, pcVert->mcWeights.Get(0)->fWeight, 5);
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// No iterations, or no faces, change nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshTessellateLeavesMesh(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;

	pSource = TestMeshTessellateMakeSquare();
	AssertTrue(TestMeshTessellateOutput(&cStack, pSource, 0) == pSource);
	cStack.Kill();

	pSource = OPMalloc<CMesh>();
	pSource->AddCorner(1, 2, 3);
	AssertTrue(TestMeshTessellateOutput(&cStack, pSource, 2) == pSource);
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMeshTessellate(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();

	TestMeshTessellateBox();
	TestMeshTessellateDetails();
	TestMeshTessellateLeavesMesh();

	ObjectsKill(false);
	DataIOKill();

	TestStatistics();
}
