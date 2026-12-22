#include "BaseLib/Atomic.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/MeshSphereEditor.h"
#include "SupportLib/MeshFlatFaces.h"
#include "SupportLib/MeshMergeNormals.h"
#include "SupportLib/Sphere.h"
#include "SupportLib/Box.h"
#include "SupportLib/Cylinder.h"
#include "SupportLib/HalfSpace.h"
#include "SupportLib/ShapeUnion.h"
#include "ProceduralLib/MeshShapeEditor.h"
#include "TestLib/Assert.h"
#include "MeshMeasures.h"


//////////////////////////////////////////////////////////////////////////
//
// How many objects of a class are in memory.
//
//////////////////////////////////////////////////////////////////////////
static size TestMeshShapeEditorCount(const char* szClassName)
{
	SIndexesIterator	sIter;
	OIndex				oi;
	CPointer			p;
	size				uiCount;

	uiCount = 0;
	oi = gcObjects.StartMemoryIteration(&sIter);
	while (oi != INVALID_O_INDEX)
	{
		p = gcObjects.TestGetFromMemory(oi);
		if (StringCompare(p->ClassName(), szClassName) == 0)
		{
			uiCount++;
		}
		oi = gcObjects.IterateMemory(&sIter);
	}
	p = NULL;
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// A sphere is meshed by its own editor, exactly: the same corners and
// faces as a CMeshSphereEditor of its values.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshShapeEditorPrimitive(void)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMeshEditor>	pDirect;
	Ptr<CMesh>			pMesh;
	Ptr<CMesh>			pExpected;
	SFloat32Vec3		sCentre;
	SFloat32Vec3		sZDirection;
	bool				bSame;
	int					i;

	sCentre.Init(1, -2, 3);
	sZDirection.Init(0, 0, 1);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshShapeEditor>(OPMalloc<CSphere>(&sCentre, 2.0f), 0.1f, 1.0f);
	pMesh = pEditor->GetOutput();

	pDirect = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pDirect->AddModifier<CMeshSphereEditor>(&sZDirection, &sCentre, 2.0f, MESH_SHAPE_SEGMENTS, MESH_SHAPE_SEGMENTS / 2);
	pExpected = pDirect->GetOutput();

	AssertInt(pExpected->NumCorners(), pMesh->NumCorners());
	AssertInt(pExpected->NumFaces(), pMesh->NumFaces());
	bSame = true;
	for (i = 0; i < pMesh->NumCorners(); i++)
	{
		bSame &= (*pMesh->GetPosition(i) == *pExpected->GetPosition(i));
	}
	AssertTrue(bSame);
}


//////////////////////////////////////////////////////////////////////////
//
// A cylinder pushed through a box is an isosurface: closed and facing
// out, but for slivers under a hundredth of a smallest cell's face (two
// at the cylinder's rim, where two leaves fit vertices on the crease a
// thousandth apart), and with flat normals merged after it, normals in
// use.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshShapeEditorIsosurface(void)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CShapeUnion>	pUnion;
	Ptr<CMesh>			pMesh;
	SFloat32Box			sBox;
	SFloat32Vec3		sCentre;
	SFloat32Vec3		asAxes[3];
	SFloat32Vec3		sAxis;
	SFloat32Vec3		sStart;

	sCentre.Init(0.03f, 0.04f, -0.6f);
	asAxes[0].Init(1, 0, 0);
	asAxes[1].Init(0, 1, 0);
	asAxes[2].Init(0, 0, 1);
	sBox.Init(&sCentre, &asAxes[0], 1.5f, &asAxes[1], 1.5f, &asAxes[2], 0.8f);
	sAxis.Init(0, 0, 1);
	sStart.Init(0.1f, 0.05f, -0.5f);
	pUnion = OPMalloc<CShapeUnion>();
	pUnion->Add(OPMalloc<CBox>(&sBox));
	pUnion->Add(OPMalloc<CCylinder>(&sAxis, &sStart, 0.7f, 1.6f));

	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshShapeEditor>(pUnion, 0.0625f, 0.5f);
	pMesh = pEditor->GetOutput();
	AssertTrue(pMesh->NumFaces() > 1000);
	AssertInt(0, CountMeshOpenEdges(&pMesh));
	AssertInt(2, MeshEulerCharacteristic(&pMesh));
	AssertInt(0, CountMeshFacesFacingIn(&pMesh, &pUnion, 0.0625f * 0.0625f * 0.01f));
	AssertTrue(FurthestMeshCornerFromSurface(&pMesh, &pUnion) < 0.02f);

	pEditor->AddModifier<CMeshFlatFaces>();
	pEditor->AddModifier<CMeshMergeNormals>(MESH_SHAPE_SPLIT_ANGLE);
	pMesh = pEditor->GetOutput();
	AssertTrue(pMesh->mcNormals.InUse());
	AssertInt(0, CountMeshOpenEdges(&pMesh));
}


//What TestMeshShapeEditorStop's sphere counts and stops: as another thread would, it sets the stop flag at a sample.
static int32	giMeshShapeStopSamples;
static int32	giMeshShapeStopAt;  //The sample the flag is set at; -1 for never.
static int32*	gpiMeshShapeStop;


//A sphere meshed as an isosurface (it has no mesh editor of its own) that counts its samples.
class CMeshShapeStoppingSphere : public CSphere
{
CONSTRUCTABLE(CMeshShapeStoppingSphere);
DESTRUCTABLE(CMeshShapeStoppingSphere);
public:
	float32 Distance(SFloat32Vec3* psPosition) override
	{
		if (giMeshShapeStopSamples == giMeshShapeStopAt)
		{
			AtomicStore(gpiMeshShapeStop, 1);
		}
		giMeshShapeStopSamples++;
		return CSphere::Distance(psPosition);
	}
	bool AddMesh(CMeshEditor* pcMeshEditor, int iSegments) override
	{
		return false;
	}
};


//////////////////////////////////////////////////////////////////////////
//
// Stopped (SetStop), the isosurface makes nothing: with the flag set
// before it's meshed it samples the shape not at all, and with it set
// partway through its cells, as another thread would, it stops there,
// at a small share of a whole mesh's samples.  A flag never set leaves
// the mesh as it is without one.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshShapeEditorStop(void)
{
	Ptr<CMeshEditor>				pEditor;
	Ptr<CMeshShapeStoppingSphere>	pSphere;
	Ptr<CMesh>						pMesh;
	SFloat32Vec3					sCentre;
	int32							iStop;
	int32							iWholeSamples;
	int								iWholeFaces;

	sCentre.Init(0.1f, -0.2f, 0.3f);
	pSphere = OPMalloc<CMeshShapeStoppingSphere>(&sCentre, 1.0f);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshShapeEditor>(pSphere, 0.0625f, 0.5f);
	iStop = 0;
	gpiMeshShapeStop = &iStop;
	giMeshShapeStopAt = -1;

	//Whole, with a flag never set.
	pEditor->mcModifiers.GetModifier<CMeshShapeEditor>()->SetStop(&iStop);
	giMeshShapeStopSamples = 0;
	pMesh = pEditor->GetOutput();
	iWholeFaces = pMesh->NumFaces();
	iWholeSamples = giMeshShapeStopSamples;
	AssertTrue(iWholeFaces > 1000);
	AssertTrue(iWholeSamples > 10000);

	//Stopped before.
	AtomicStore(&iStop, 1);
	giMeshShapeStopSamples = 0;
	pEditor->mcModifiers.Touch();
	pMesh = pEditor->GetOutput();
	AssertInt(0, pMesh->NumFaces());
	AssertInt(0, giMeshShapeStopSamples);

	//Stopped partway through its cells.
	AtomicStore(&iStop, 0);
	giMeshShapeStopAt = iWholeSamples / 20;
	giMeshShapeStopSamples = 0;
	pEditor->mcModifiers.Touch();
	pMesh = pEditor->GetOutput();
	AssertInt(1, AtomicLoad(&iStop));
	AssertInt(0, pMesh->NumFaces());
	AssertTrue(giMeshShapeStopSamples < iWholeSamples / 10);

	//Never set again: the whole mesh, as before.
	AtomicStore(&iStop, 0);
	giMeshShapeStopAt = -1;
	giMeshShapeStopSamples = 0;
	pEditor->mcModifiers.Touch();
	pMesh = pEditor->GetOutput();
	AssertInt(iWholeFaces, pMesh->NumFaces());
	AssertInt(iWholeSamples, giMeshShapeStopSamples);

	pEditor->mcModifiers.GetModifier<CMeshShapeEditor>()->SetStop(NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Its parameters are the isosurface's four, the angle in degrees: read
// as Init left them, and set they're what it meshes with, a smaller
// smallest cell and centre tolerance more faces and a larger split
// angle fewer.  The
// defaults are shares of a size.  A smallest cell of no size makes
// nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshShapeEditorParameters(void)
{
	Ptr<CMeshEditor>		pEditor;
	Ptr<CMeshShapeEditor>	pShapeEditor;
	Ptr<CShapeUnion>		pUnion;
	SFloat32Vec3			sCentre;
	int						iFaces;
	int						iFiner;

	pUnion = OPMalloc<CShapeUnion>();
	sCentre.Init(-0.5f, 0.0f, 0.0f);
	pUnion->Add(OPMalloc<CSphere>(&sCentre, 1.0f));
	sCentre.Init(0.6f, 0.1f, 0.0f);
	pUnion->Add(OPMalloc<CSphere>(&sCentre, 0.8f));
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pShapeEditor = pEditor->AddModifier<CMeshShapeEditor>(pUnion, 0.1f, 0.8f);

	AssertInt(4, pShapeEditor->NumParameters());
	AssertString("Smallest cell", pShapeEditor->GetParameter(0)->szName);
	AssertInt(MMPU_Distance, pShapeEditor->GetParameter(0)->eUnits);
	AssertInt(MMPU_Distance, pShapeEditor->GetParameter(1)->eUnits);
	AssertInt(MMPU_Degrees, pShapeEditor->GetParameter(2)->eUnits);
	AssertInt(MMPU_Distance, pShapeEditor->GetParameter(3)->eUnits);
	AssertTrue(pShapeEditor->GetParameter(4) == NULL);
	AssertDouble(0.1, pShapeEditor->GetParameterValue(0), 6);
	AssertDouble(0.8, pShapeEditor->GetParameterValue(1), 6);
	AssertDouble(30.0, pShapeEditor->GetParameterValue(2), 3);
	AssertDouble(0.01, pShapeEditor->GetParameterValue(3), 6);
	iFaces = pEditor->GetOutput()->NumFaces();

	pShapeEditor->SetParameterValue(0, 0.05);
	pShapeEditor->SetParameterValue(3, 0.005);
	AssertFloat(0.05f, pShapeEditor->mfSmallest, 6);
	AssertFloat(0.005f, pShapeEditor->mfCentreTolerance, 6);
	pEditor->mcModifiers.Touch();
	iFiner = pEditor->GetOutput()->NumFaces();
	AssertTrue(iFiner > iFaces);

	//With the centre tolerance loose, the angle splits the cells.
	pShapeEditor->SetParameterValue(3, 0.05);
	pEditor->mcModifiers.Touch();
	iFaces = pEditor->GetOutput()->NumFaces();
	pShapeEditor->SetParameterValue(2, 60.0);
	AssertFloat(MESH_SHAPE_SPLIT_ANGLE * 2.0f, pShapeEditor->mfSplitAngle, 4);
	AssertDouble(60.0, pShapeEditor->GetParameterValue(2), 3);
	pEditor->mcModifiers.Touch();
	AssertTrue(pEditor->GetOutput()->NumFaces() < iFaces);

	pShapeEditor->SetParameterValue(1, 0.4);
	AssertFloat(0.4f, pShapeEditor->mfLargest, 6);

	pShapeEditor->SetParameterDefaults(2.0);
	AssertDouble(0.1, pShapeEditor->GetParameterValue(0), 6);
	AssertDouble(1.6, pShapeEditor->GetParameterValue(1), 6);
	AssertDouble(30.0, pShapeEditor->GetParameterValue(2), 3);
	AssertDouble(0.01, pShapeEditor->GetParameterValue(3), 6);

	pShapeEditor->SetParameterValue(0, 0.0);
	pEditor->mcModifiers.Touch();
	AssertInt(0, pEditor->GetOutput()->NumFaces());
}


//////////////////////////////////////////////////////////////////////////
//
// The modifier holds its shape: a change to the shape and a Touch mesh it
// again, and the shape goes when the editor does.  A half space, with no
// editor and endless bounds, makes nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshShapeEditorHoldsShape(void)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CSphere>		pSphere;
	Ptr<CMesh>			pMesh;
	SFloat32Vec3		sCentre;
	SFloat32Vec3		sNormal;
	SFloat32Plane		sPlane;

	sCentre.Init(1, -2, 3);
	pSphere = OPMalloc<CSphere>(&sCentre, 2.0f);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshShapeEditor>(pSphere, 0.1f, 1.0f);
	pMesh = pEditor->GetOutput();
	AssertFloat(0.0f, FurthestMeshCornerFromSurface(&pMesh, &pSphere), 4);

	pSphere->msSphere.fRadius = 3.0f;
	pEditor->mcModifiers.Touch();
	pMesh = pEditor->GetOutput();
	AssertFloat(0.0f, FurthestMeshCornerFromSurface(&pMesh, &pSphere), 4);

	pMesh = NULL;
	pSphere = NULL;
	AssertSize(1, TestMeshShapeEditorCount("CSphere"));
	pEditor = NULL;
	AssertSize(0, TestMeshShapeEditorCount("CSphere"));
	AssertSize(0, TestMeshShapeEditorCount("CMeshShapeEditor"));

	sNormal.Init(0, 0, 1);
	sPlane.Init(&sNormal, &sCentre);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshShapeEditor>(OPMalloc<CHalfSpace>(&sPlane), 0.1f, 1.0f);
	AssertInt(0, pEditor->GetOutput()->NumFaces());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMeshShapeEditor(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();
	TestMeshShapeEditorPrimitive();
	ObjectsFlush();
	TestMeshShapeEditorIsosurface();
	ObjectsFlush();
	TestMeshShapeEditorParameters();
	ObjectsFlush();
	TestMeshShapeEditorHoldsShape();
	ObjectsFlush();
	gcObjects.AddConstructor<CMeshShapeStoppingSphere>();
	TestMeshShapeEditorStop();
	ObjectsDiscard();
	ObjectsKill(false);
	DataIOKill();

	TestStatistics();
}

