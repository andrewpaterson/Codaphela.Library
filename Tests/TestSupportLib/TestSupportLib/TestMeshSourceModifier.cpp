#include "BaseLib/ArrayInt.h"
#include "BaseLib/Float32Bounds.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Mesh.h"
#include "SupportLib/MeshBoxEditor.h"
#include "SupportLib/MeshCapsuleEditor.h"
#include "SupportLib/MeshConeEditor.h"
#include "SupportLib/MeshCylinderEditor.h"
#include "SupportLib/MeshDiscEditor.h"
#include "SupportLib/MeshGeosphereEditor.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/MeshModifierStack.h"
#include "SupportLib/MeshPlaneEditor.h"
#include "SupportLib/MeshRingEditor.h"
#include "SupportLib/MeshSmoothFaces.h"
#include "SupportLib/MeshSphereEditor.h"
#include "SupportLib/MeshTorusEditor.h"
#include "SupportLib/MeshTubeEditor.h"
#include "TestLib/Assert.h"


enum ETestMeshShape
{
	TMS_Plane,
	TMS_Box,
	TMS_Disc,
	TMS_Ring,
	TMS_Cone,
	TMS_Cylinder,
	TMS_Tube,
	TMS_Sphere,
	TMS_Geosphere,
	TMS_Torus,
	TMS_Capsule,
	TMS_NumShapes
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestMeshSourceAddShape(CMeshModifierStack* pcStack, ETestMeshShape eShape)
{
	SFloat32Vec3	sX;
	SFloat32Vec3	sY;
	SFloat32Vec3	sZ;
	SFloat32Vec3	sStart;

	sX.Init(1, 0, 0);
	sY.Init(0, 1, 0);
	sZ.Init(0, 0, 1);
	sStart.Init(0, 0, 0);

	switch (eShape)
	{
	case TMS_Plane:
		pcStack->AddModifier<CMeshPlaneEditor>(&sX, &sY, &sStart, 2, 2);
		break;
	case TMS_Box:
		pcStack->AddModifier<CMeshBoxEditor>(&sX, &sY, &sZ, &sStart, 2, 2, 2);
		break;
	case TMS_Disc:
		pcStack->AddModifier<CMeshDiscEditor>(&sZ, &sStart, 0.0f, 1.0f, 3, 1);
		break;
	case TMS_Ring:
		pcStack->AddModifier<CMeshRingEditor>(&sZ, &sStart, 1.0f, 1.0f, 1.0f, 4, 3);
		break;
	case TMS_Cone:
		pcStack->AddModifier<CMeshConeEditor>(&sZ, &sStart, 0.5f, 1.0f, 1.0f, 4, 1, 1, 3);
		break;
	case TMS_Cylinder:
		pcStack->AddModifier<CMeshCylinderEditor>(&sZ, &sStart, 1.0f, 1.0f, 4, 1, 3);
		break;
	case TMS_Tube:
		pcStack->AddModifier<CMeshTubeEditor>(&sZ, &sStart, 0.5f, 1.0f, 1.0f, 4, 1, 3);
		break;
	case TMS_Sphere:
		pcStack->AddModifier<CMeshSphereEditor>(&sZ, &sStart, 1.0f, 4, 3);
		break;
	case TMS_Geosphere:
		pcStack->AddModifier<CMeshGeosphereEditor>(&sZ, &sStart, 1.0f, 2);
		break;
	case TMS_Torus:
		pcStack->AddModifier<CMeshTorusEditor>(&sZ, &sStart, 1.0f, 0.25f, 4, 3);
		break;
	case TMS_Capsule:
		pcStack->AddModifier<CMeshCapsuleEditor>(&sZ, &sStart, 0.5f, 2.0f, 8, 2);
		break;
	default:
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A mesh of as many of a shape as are asked for, from an editor that made
// its output twice and collapsed it.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMesh> TestMeshSourceEditorMesh(ETestMeshShape eShape, int iCopies, int* piNumPolygons)
{
	Ptr<CMesh>	pMesh;
	CMeshEditor	cEditor;
	int			i;

	pMesh = OPMalloc<CMesh>();
	cEditor.Init(pMesh);
	for (i = 0; i < iCopies; i++)
	{
		TestMeshSourceAddShape(&cEditor.mcModifiers, eShape);
	}
	cEditor.GetOutput();
	cEditor.mcModifiers.Touch();
	cEditor.Collapse();
	*piNumPolygons = cEditor.NumPolygons();
	cEditor.Kill();
	return pMesh;
}


//////////////////////////////////////////////////////////////////////////
//
// Two of a shape are exactly twice one, neither touching the other, so each
// shape numbers its corners from where the mesh has got to.  Applying them
// again gave the same mesh.
//
//////////////////////////////////////////////////////////////////////////
static void TestMeshSourceEditorAddsShape(ETestMeshShape eShape)
{
	Ptr<CMesh>	pOne;
	Ptr<CMesh>	pTwo;
	int			iOnePolygons;
	int			iTwoPolygons;
	int			iNumCorners;
	int			iNumFaces;
	int			i;
	int			k;

	pOne = TestMeshSourceEditorMesh(eShape, 1, &iOnePolygons);
	pTwo = TestMeshSourceEditorMesh(eShape, 2, &iTwoPolygons);

	iNumCorners = pOne->NumCorners();
	iNumFaces = pOne->NumFaces();
	AssertTrue(iNumFaces > 0);
	AssertInt(iNumCorners * 2, pTwo->NumCorners());
	AssertInt(iNumFaces * 2, pTwo->NumFaces());
	AssertInt(pOne->NumEdges() * 2, pTwo->NumEdges());
	AssertInt(iOnePolygons * 2, iTwoPolygons);

	//The second's faces are the first's, moved along.
	for (i = 0; i < iNumFaces; i++)
	{
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			AssertInt(pOne->GetFaceCorners(i)[k] + iNumCorners, pTwo->GetFaceCorners(iNumFaces + i)[k]);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMeshSourceEditorAddsShapes(void)
{
	int	iShape;

	for (iShape = 0; iShape < TMS_NumShapes; iShape++)
	{
		TestMeshSourceEditorAddsShape((ETestMeshShape)iShape);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A shape is added to what a mesh already has, however many times the
// output is made, and the mesh only has it once it's collapsed.  Clearing
// the editor means starting again from nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshSourceEditorAddsToMesh(void)
{
	CMesh		cMesh;
	CMeshEditor	cEditor;
	Ptr<CMesh>	pOutput;
	int			i;

	cMesh.Init();
	cMesh.AddCorner(0, 0, 0);
	cEditor.Init(&cMesh);
	AssertTrue(&cEditor.GetOutput() == &cMesh);

	TestMeshSourceAddShape(&cEditor.mcModifiers, TMS_Disc);
	TestMeshSourceAddShape(&cEditor.mcModifiers, TMS_Plane);
	for (i = 0; i < 2; i++)
	{
		pOutput = cEditor.GetOutput();
		AssertInt(1 + 4 + 9, pOutput->NumCorners());
		AssertInt(3 + 8, pOutput->NumFaces());
		AssertInt(1, pOutput->GetFaceCorners(0)[0]);
		AssertInt(1, cMesh.NumCorners());
		cEditor.mcModifiers.Touch();
	}

	cEditor.ClearConnectivity();
	AssertInt(0, cMesh.NumCorners());
	AssertInt(4 + 9, cEditor.GetOutput()->NumCorners());
	cEditor.Collapse();
	AssertInt(4 + 9, cMesh.NumCorners());
	AssertInt(0, cEditor.mcModifiers.NumModifiers());
	pOutput = NULL;
	cEditor.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A shape added to a collapsed mesh leaves its polygons, names and visible
// edges as they were, and collapsing again makes that the mesh.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshSourceEditorAddsToCollapsed(void)
{
	CMesh					cMesh;
	CMeshEditor				cEditor;
	Ptr<CMeshPlaneEditor>	pPlane;
	Ptr<CMesh>				pOutput;
	SFloat32Vec3			sX;
	SFloat32Vec3			sY;
	SFloat32Vec3			sStart;
	int						iVisibleEdges;
	int						i;

	sX.Init(1, 0, 0);
	sY.Init(0, 1, 0);
	sStart.Init(0, 0, 0);

	cMesh.Init();
	cEditor.Init(&cMesh);
	pPlane = cEditor.AddModifier<CMeshPlaneEditor>(&sX, &sY, &sStart, 2, 2);
	pPlane->SetFaceName(3);
	cEditor.Collapse();

	AssertInt(4, cEditor.NumPolygons());
	iVisibleEdges = cEditor.NumVisibleEdges(1);
	AssertInt(12, iVisibleEdges);

	TestMeshSourceAddShape(&cEditor.mcModifiers, TMS_Disc);
	for (i = 0; i < 2; i++)
	{
		pOutput = cEditor.GetOutput();
		AssertInt(9 + 4, pOutput->NumCorners());
		AssertInt(8 + 3, pOutput->NumFaces());
		AssertLSize(4 + 3, pOutput->mcPolygons.mcPolygons.NumElements());
		AssertInt(3, pOutput->GetFaceName(7));
		AssertInt(0, pOutput->GetFaceName(8));
		AssertInt(9, pOutput->GetFaceCorners(8)[0]);
		cEditor.mcModifiers.Touch();
	}
	pOutput = NULL;
	cEditor.Collapse();
	AssertInt(9 + 4, cMesh.NumCorners());
	AssertInt(4 + 3, cEditor.NumPolygons());
	AssertInt(iVisibleEdges + 6, cEditor.NumVisibleEdges(1));
	AssertInt(3, cMesh.GetFaceName(7));

	TestMeshSourceAddShape(&cEditor.mcModifiers, TMS_Disc);
	cEditor.Collapse();
	AssertInt(9 + 4 + 4, cMesh.NumCorners());
	AssertInt(4 + 3 + 3, cEditor.NumPolygons());
	cEditor.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A smoothed mesh keeps its corner normals under a new shape, and one with
// materials keeps what it had too.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshSourceEditorKeepsNormals(void)
{
	CMesh				cMesh;
	CMeshEditor			cEditor;
	Ptr<CMesh>			pOutput;
	SFloat32Vec3		sX;
	SFloat32Vec3		sY;
	SFloat32Vec3		sStart;
	SMeshNormalFace*	psNormalFace;
	int					i;

	sX.Init(1, 0, 0);
	sY.Init(0, 1, 0);
	sStart.Init(0, 0, 0);

	cMesh.Init();
	cMesh.mcNormals.mbInUse = true;
	cEditor.Init(&cMesh);
	cEditor.AddModifier<CMeshPlaneEditor>(&sX, &sY, &sStart, 2, 2);
	cEditor.AddModifier<CMeshSmoothFaces>();
	cEditor.Collapse();
	AssertLSize(8 + 9, cMesh.mcNormals.mcNormals.NumElements());

	TestMeshSourceAddShape(&cEditor.mcModifiers, TMS_Disc);
	for (i = 0; i < 2; i++)
	{
		pOutput = cEditor.GetOutput();
		AssertLSize(8 + 3 + 9, pOutput->mcNormals.mcNormals.NumElements());
		psNormalFace = pOutput->mcNormals.mcFaces.Get(0);
		AssertTrue(psNormalFace->aiCornerNormals[0] >= 8 + 3);
		AssertFloat(1.0f, pOutput->mcNormals.mcNormals.Get(psNormalFace->aiCornerNormals[0])->z, 3);
		AssertInt(-1, pOutput->mcNormals.mcFaces.Get(8)->aiCornerNormals[0]);
		cEditor.mcModifiers.Touch();
	}
	pOutput = NULL;
	cEditor.Kill();

	cMesh.ClearConnectivity();
	cMesh.AddCorner(0, 0, 0);
	cMesh.mcMaterials.mbInUse = true;
	cEditor.Init(&cMesh);
	TestMeshSourceAddShape(&cEditor.mcModifiers, TMS_Plane);
	cEditor.Collapse();
	AssertInt(1 + 9, cMesh.NumCorners());
	AssertTrue(cMesh.mcMaterials.InUse());
	cEditor.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A stack with no source starts from an empty mesh and adds each shape to a
// new one, leaving each mesh it was given as it was.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshSourceStackAddsShapes(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pOutput;
	Ptr<CMesh>			pFlattened;

	cStack.Init();
	TestMeshSourceAddShape(&cStack, TMS_Plane);
	TestMeshSourceAddShape(&cStack, TMS_Disc);

	pOutput = cStack.GetOutput();
	AssertInt(9 + 4, pOutput->NumCorners());
	AssertInt(8 + 3, pOutput->NumFaces());
	AssertInt(0, cStack.GetSource()->NumCorners());
	AssertInt(9, pOutput->GetFaceCorners(8)[0]);
	AssertSize(2, gcObjects.TestNumInMemory("CMesh"));  //The empty source and the output: what was between has gone.

	cStack.Touch();
	pOutput = cStack.GetOutput();
	AssertInt(9 + 4, pOutput->NumCorners());
	AssertInt(8 + 3, pOutput->NumFaces());

	cStack.Flatten();
	pFlattened = cStack.GetSource();
	TestMeshSourceAddShape(&cStack, TMS_Disc);
	pOutput = cStack.GetOutput();
	AssertInt(9 + 4 + 4, pOutput->NumCorners());
	AssertInt(9 + 4, pFlattened->NumCorners());

	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What a mesh has stays on its own faces when a shape is added after them.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshSourceStackKeepsDetails(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;
	SMeshNormalFace*	psNormalFace;
	int					iNormal;

	pSource = OPMalloc<CMesh>();
	pSource->mcNormals.mbInUse = true;
	pSource->mcColours.mbInUse = true;
	pSource->mcColours.mcColours.Add(0xFF112233);
	pSource->AddCorner(0, 0, 0);
	pSource->AddCorner(1, 0, 0);
	pSource->AddCorner(0, 1, 0);
	pSource->AddFace(0, 1, 2);
	pSource->SetFaceName(0, 7);
	pSource->AddNormal(0, 0.6f, 0.8f);
	psNormalFace = pSource->mcNormals.mcFaces.Get(0);
	psNormalFace->aiCornerNormals[0] = 1;
	psNormalFace->aiCornerNormals[1] = 1;
	pSource->mcColours.mcFaces.Get(0)->aiCornerColours[2] = 0;

	cStack.Init(pSource);
	TestMeshSourceAddShape(&cStack, TMS_Disc);
	pOutput = cStack.GetOutput();

	AssertInt(3 + 4, pOutput->NumCorners());
	AssertInt(1 + 3, pOutput->NumFaces());
	AssertInt(3, pOutput->GetFaceCorners(1)[0]);
	AssertInt(7, pOutput->GetFaceName(0));

	psNormalFace = pOutput->mcNormals.mcFaces.Get(0);
	iNormal = psNormalFace->aiCornerNormals[0];
	AssertInt(4, iNormal);
	AssertInt(4, psNormalFace->aiCornerNormals[1]);
	AssertInt(-1, psNormalFace->aiCornerNormals[2]);
	AssertFloat(0.8f, pOutput->mcNormals.mcNormals.Get(iNormal)->z, 3);
	AssertInt(-1, pOutput->mcNormals.mcFaces.Get(1)->aiCornerNormals[0]);

	AssertInt(0, pOutput->mcColours.mcFaces.Get(0)->aiCornerColours[2]);
	AssertInt(-1, pOutput->mcColours.mcFaces.Get(1)->aiCornerColours[0]);
	AssertInt((int)0xFF112233, (int)pOutput->mcColours.mcColours.GetValue(0));
	cStack.Kill();

	//Materials stay on the mesh's own faces, and the shape's have none.
	pSource = OPMalloc<CMesh>();
	pSource->mcMaterials.mbInUse = true;
	pSource->AddCorner(0, 0, 0);
	pSource->AddCorner(1, 0, 0);
	pSource->AddCorner(0, 1, 0);
	pSource->AddFace(0, 1, 2);
	pSource->mcMaterials.mapMaterials.Add(OPMalloc<CMaterial>());
	pSource->mcMaterials.mcFaces.SetValue(0, 0);
	cStack.Init(pSource);
	TestMeshSourceAddShape(&cStack, TMS_Disc);
	pOutput = cStack.GetOutput();
	AssertFalse(pOutput == pSource);
	AssertInt(1 + 3, pOutput->NumFaces());
	AssertTrue(pOutput->mcMaterials.InUse());
	AssertSize(1, pOutput->mcMaterials.mapMaterials.NumElements());
	AssertInt(0, pOutput->mcMaterials.mcFaces.GetValue(0));
	AssertInt(-1, pOutput->mcMaterials.mcFaces.GetValue(1));
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The volume inside a closed mesh, less than nothing if its faces face in.
//
//////////////////////////////////////////////////////////////////////////
static float32 TestMeshSourceVolume(CMesh* pcMesh)
{
	SFloat32Vec3	sCross;
	float32			fVolume;
	int*			piCorners;
	int				i;

	fVolume = 0;
	for (i = 0; i < pcMesh->NumFaces(); i++)
	{
		piCorners = pcMesh->GetFaceCorners(i);
		Float32Vec3Cross(&sCross, pcMesh->GetPosition(piCorners[1]), pcMesh->GetPosition(piCorners[2]));
		fVolume += Float32Vec3Dot(pcMesh->GetPosition(piCorners[0]), &sCross) / 6;
	}
	return fVolume;
}


//////////////////////////////////////////////////////////////////////////
//
// A box's lengths are along its own directions, which may be any way: a
// length and a width change about the base's middle and a height from the
// base.  Nothing is too small to say which way it was.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshSourceBoxParameters(void)
{
	Ptr<CMeshBoxEditor>	pBox;
	Ptr<CMesh>			pMesh;
	SFloat32Vec3		sWidth;
	SFloat32Vec3		sLength;
	SFloat32Vec3		sHeight;
	SFloat32Vec3		sStart;

	sWidth.Init(1, 0, 0);
	sLength.Init(0, 0, -1);
	sHeight.Init(0, 1, 0);
	sStart.Init(-0.5f, 0, 0.5f);
	pBox = OPMalloc<CMeshBoxEditor>(&sWidth, &sLength, &sHeight, &sStart, 1, 1, 1);
	AssertInt(6, pBox->NumParameters());
	AssertString("Length", pBox->GetParameter(0)->szName);
	AssertInt(MMPU_Length, pBox->GetParameter(2)->eUnits);
	AssertDouble(1, pBox->GetParameterValue(0), 6);

	pBox->SetParameterValue(0, 4);
	pBox->SetParameterValue(1, 2);
	pBox->SetParameterValue(2, 3);
	AssertDouble(4, pBox->GetParameterValue(0), 6);
	AssertDouble(2, pBox->GetParameterValue(1), 6);
	AssertDouble(3, pBox->GetParameterValue(2), 6);
	AssertFloat3(SFloat32Vec3(-1, 0, 2), &pBox->msStart, 4);
	AssertFloat3(SFloat32Vec3(0, 0, -4), &pBox->msYDirection, 4);

	pBox->SetParameterValue(3, 2);
	pBox->SetParameterValue(4, 3);
	pBox->SetParameterValue(5, 0);
	AssertInt(2, pBox->miYSegments);
	AssertInt(3, pBox->miXSegments);
	AssertInt(1, pBox->miZSegments);
	pMesh = pBox->Modify(LT_Persistent, OPMalloc<CMesh>());
	AssertInt(2 * 2 * (2 * 3 + 2 + 3), pMesh->NumFaces());
	AssertFloat(24, TestMeshSourceVolume(&pMesh), 3);

	pBox->SetParameterValue(2, 0);
	AssertTrue(pBox->GetParameterValue(2) > 0);
	pBox->SetParameterValue(2, 5);
	AssertFloat3(SFloat32Vec3(0, 5, 0), &pBox->msZDirection, 4);

	//The defaults are lengths and not shares of the size given.
	pBox->SetParameterDefaults(100);
	AssertDouble(1, pBox->GetParameterValue(0), 6);
	AssertInt(1, pBox->miXSegments);
	AssertFloat3(SFloat32Vec3(-0.5f, 0, 0.5f), &pBox->msStart, 4);
	pMesh = NULL;
	pBox = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A sphere's one number of segments is its wedges, with half as many
// bands: 3ds Max's sphere of 32 has 482 corners.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshSourceSphereParameters(void)
{
	Ptr<CMeshSphereEditor>	pSphere;
	Ptr<CMesh>				pMesh;
	SFloat32Vec3			sUp;
	SFloat32Vec3			sCentre;

	sUp.Init(0, 1, 0);
	sCentre.Init(0, 0, 0);
	pSphere = OPMalloc<CMeshSphereEditor>(&sUp, &sCentre, 2.0f, 8, 4);
	AssertInt(2, pSphere->NumParameters());
	AssertDouble(2, pSphere->GetParameterValue(0), 6);
	AssertDouble(8, pSphere->GetParameterValue(1), 6);

	pSphere->SetParameterDefaults(100);
	AssertFloat(1, pSphere->mfRadius, 4);
	AssertInt(16, pSphere->miRingSegments);
	pMesh = pSphere->Modify(LT_Persistent, OPMalloc<CMesh>());
	AssertInt(482, pMesh->NumCorners());
	AssertTrue(TestMeshSourceVolume(&pMesh) > 4);

	pSphere->SetParameterValue(1, 1);
	AssertInt(4, pSphere->miWedgeSegments);
	AssertInt(2, pSphere->miRingSegments);
	pSphere->SetParameterValue(0, 0);
	AssertTrue(pSphere->mfRadius > 0);
	pMesh = NULL;
	pSphere = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// How big a mesh is each way, and how many edges have a face on one side
// alone.
//
//////////////////////////////////////////////////////////////////////////
static int TestMeshSourceOpenEdges(CMesh* pcMesh, SFloat32Bounds* psBounds)
{
	CArrayLargeInt	aiFirst;
	CArrayLargeInt	aiNext;
	int*			piCorners;
	int				iOpen;
	int				iSame;
	int				i;
	int				k;
	int				n;

	//Each corner's sides that start at it are a list: aiFirst's, then aiNext's, three to a face.
	psBounds->Init();
	aiFirst.Init();
	aiNext.Init();
	for (i = 0; i < pcMesh->NumCorners(); i++)
	{
		psBounds->Add(pcMesh->GetPosition(i));
		aiFirst.Add(-1);
	}
	for (i = 0; i < pcMesh->NumFaces(); i++)
	{
		piCorners = pcMesh->GetFaceCorners(i);
		for (k = 0; k < 3; k++)
		{
			aiNext.Add(aiFirst.GetValue(piCorners[k]));
			aiFirst.SetValue(piCorners[k], i * 3 + k);
		}
	}

	iOpen = 0;
	for (i = 0; i < pcMesh->NumFaces(); i++)
	{
		piCorners = pcMesh->GetFaceCorners(i);
		for (k = 0; k < 3; k++)
		{
			iSame = 0;
			for (n = aiFirst.GetValue(piCorners[(k + 1) % 3]); n != -1; n = aiNext.GetValue(n))
			{
				iSame += (pcMesh->GetFaceCorners(n / 3)[(n % 3 + 1) % 3] == piCorners[k]) ? 1 : 0;
			}
			iOpen += (iSame == 1) ? 0 : 1;
		}
	}
	aiNext.Kill();
	aiFirst.Kill();
	return iOpen;
}


struct STestMeshSourceSettings
{
	ETestMeshShape	eShape;
	const char*		szNames;
	float64			afValues[6];  //Set,
	float32			afSize[3];  //and how big its mesh then is, along x, y and z,
	float32			fVolume;  //0 for one with no inside,
	int				iFaces;
	int				iOpenEdges;
};


//////////////////////////////////////////////////////////////////////////
//
// The other shapes' parameters are 3ds Max's settings of them: each is
// kept as it's set, and the mesh made is of them, closed and facing out of
// itself.  With many sides its size is nearly the round shape's.  None
// can be set too small for a mesh.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshSourceParameters(void)
{
	static const STestMeshSourceSettings	asSettings[] =
	{
		{ TMS_Cone,			"Radius 1,Radius 2,Height,Height segments,Cap segments,Sides",	{ 2, 1, 3, 2, 3, 64 },	{ 4, 4, 3 },	21.99f,	(2 * 5 + 2 * 2) * 64,	0 },
		{ TMS_Cylinder,		"Radius,Height,Height segments,Cap segments,Sides",				{ 2, 3, 1, 1, 64 },		{ 4, 4, 3 },	37.70f,	(2 * 1 + 2 * 1) * 64,	0 },
		{ TMS_Tube,			"Radius 1,Radius 2,Height,Height segments,Cap segments,Sides",	{ 2, 1, 3, 2, 1, 64 },	{ 4, 4, 3 },	28.27f,	2 * 64 * 6,				0 },
		{ TMS_Tube,			"Radius 1,Radius 2,Height,Height segments,Cap segments,Sides",	{ 1, 2, 3, 2, 1, 64 },	{ 4, 4, 3 },	28.27f,	2 * 64 * 6,				0 },
		{ TMS_Torus,		"Radius 1,Radius 2,Segments,Sides",								{ 3, 1, 64, 48 },		{ 8, 8, 2 },	59.22f,	2 * 64 * 48,			0 },
		{ TMS_Geosphere,	"Radius,Segments",												{ 2, 8 },				{ 4, 4, 4 },	33.51f,	20 * 64,				0 },
		{ TMS_Capsule,		"Radius,Height,Height segments,Sides",							{ 1, 5, 3, 64 },		{ 2, 2, 5 },	13.61f,	(2 * 31 + 2 * 3) * 64,	0 },
		{ TMS_Capsule,		"Radius,Height,Height segments,Sides",							{ 1, 1, 3, 64 },		{ 2, 2, 2 },	4.189f,	2 * 31 * 64,			0 },
		{ TMS_Capsule,		"Radius,Height,Height segments,Sides",							{ 1, 3, 1, 4 },			{ 2, 2, 3 },	0.0f,	(2 + 2) * 4,			0 },
		{ TMS_Disc,			"Radius,Cap segments,Sides",									{ 2, 3, 16 },			{ 4, 4, 0 },	0.0f,	5 * 16,					16 },
		{ TMS_Ring,			"Radius 1,Radius 2,Height,Height segments,Sides",				{ 2, 1, 3, 2, 16 },		{ 4, 4, 3 },	0.0f,	2 * 2 * 16,				32 },
		{ TMS_Plane,		"Length,Width,Length segments,Width segments",					{ 4, 2, 3, 5 },			{ 2, 4, 0 },	0.0f,	2 * 3 * 5,				16 },
	};
	CMeshModifierStack				cStack;
	Ptr<CMeshModifier>				pModifier;
	Ptr<CMesh>						pMesh;
	const STestMeshSourceSettings*	psSettings;
	SFloat32Bounds					sBounds;
	CChars							szNames;
	float64							fDefault;
	size							i;
	int32							k;

	for (i = 0; i < sizeof(asSettings) / sizeof(asSettings[0]); i++)
	{
		psSettings = &asSettings[i];
		cStack.Init();
		TestMeshSourceAddShape(&cStack, psSettings->eShape);
		pModifier = cStack.GetModifier(0);
		szNames.Init();
		for (k = 0; k < pModifier->NumParameters(); k++)
		{
			szNames.Append((k == 0) ? "" : ",");
			szNames.Append(pModifier->GetParameter(k)->szName);
			AssertInt((pModifier->GetParameter(k)->eKind == MMPK_Whole) ? MMPU_None : MMPU_Length, pModifier->GetParameter(k)->eUnits);
		}
		AssertString(psSettings->szNames, szNames.Text());
		szNames.Kill();

		pModifier->SetParameterDefaults(100);
		for (k = 0; k < pModifier->NumParameters(); k++)
		{
			fDefault = pModifier->GetParameter(k)->fDefault;
			AssertDouble((fDefault == 0) ? MESH_SHAPE_SMALLEST_LENGTH : fDefault, pModifier->GetParameterValue(k), 6);
			pModifier->SetParameterValue(k, psSettings->afValues[k]);
		}
		for (k = 0; k < pModifier->NumParameters(); k++)
		{
			AssertDouble(psSettings->afValues[k], pModifier->GetParameterValue(k), 6);
		}
		pMesh = pModifier->Modify(LT_Persistent, OPMalloc<CMesh>());
		AssertInt(psSettings->iFaces, pMesh->NumFaces());
		AssertInt(psSettings->iOpenEdges, TestMeshSourceOpenEdges(&pMesh, &sBounds));
		AssertFloat(psSettings->afSize[0], sBounds.sMaximum.x - sBounds.sMinimum.x, 1);
		AssertFloat(psSettings->afSize[1], sBounds.sMaximum.y - sBounds.sMinimum.y, 1);
		AssertFloat(psSettings->afSize[2], sBounds.sMaximum.z - sBounds.sMinimum.z, 1);
		if (psSettings->fVolume != 0.0f)
		{
			AssertTrue(TestMeshSourceVolume(&pMesh) > psSettings->fVolume * 0.98f);
			AssertTrue(TestMeshSourceVolume(&pMesh) < psSettings->fVolume * 1.001f);
		}

		//Nothing is too small.
		for (k = 0; k < pModifier->NumParameters(); k++)
		{
			pModifier->SetParameterValue(k, 0);
			AssertTrue(pModifier->GetParameterValue(k) > 0);
			AssertTrue(pModifier->GetParameterValue(k) >= pModifier->GetParameter(k)->fMinimum);
		}
		pMesh = pModifier->Modify(LT_Persistent, OPMalloc<CMesh>());
		AssertTrue(pMesh->NumFaces() > 0);
		pMesh = NULL;
		pModifier = NULL;
		cStack.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMeshSourceModifier(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();

	TestMeshSourceEditorAddsShapes();
	TestMeshSourceEditorAddsToMesh();
	TestMeshSourceEditorAddsToCollapsed();
	TestMeshSourceEditorKeepsNormals();
	TestMeshSourceStackAddsShapes();
	TestMeshSourceStackKeepsDetails();
	TestMeshSourceBoxParameters();
	TestMeshSourceSphereParameters();
	TestMeshSourceParameters();

	ObjectsKill(false);
	DataIOKill();

	TestStatistics();
}
