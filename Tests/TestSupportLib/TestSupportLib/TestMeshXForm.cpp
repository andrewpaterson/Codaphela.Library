#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Mesh.h"
#include "SupportLib/MeshBoxEditor.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/MeshModifierList.h"
#include "SupportLib/MeshSmoothGroups.h"
#include "SupportLib/MeshXForm.h"
#include "TestLib/Assert.h"


#define TEST_MESH_XFORM_SEGMENTS	2


//////////////////////////////////////////////////////////////////////////
//
// A surface sloping up along x, half a unit a unit, TEST_MESH_XFORM_SEGMENTS
// units a side.  Its corners' normals are its slope's and a corner's UV is
// its x and z.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMesh> TestMeshXFormMakeSlope(void)
{
	Ptr<CMesh>		pMesh;
	SFloat32Vec3	sNormal;
	int*			piCorners;
	int				iSide;
	int				x;
	int				z;
	int				i;
	int				k;

	iSide = TEST_MESH_XFORM_SEGMENTS + 1;
	pMesh = OPMalloc<CMesh>();
	pMesh->mcNormals.mbInUse = true;
	pMesh->mcUVs.mbInUse = true;
	for (z = 0; z < iSide; z++)
	{
		for (x = 0; x < iSide; x++)
		{
			pMesh->AddCorner((float32)x, 0.5f * (float32)x, (float32)z);
			pMesh->AddUV((float32)x, (float32)z);
		}
	}
	for (z = 0; z < TEST_MESH_XFORM_SEGMENTS; z++)
	{
		for (x = 0; x < TEST_MESH_XFORM_SEGMENTS; x++)
		{
			i = z * iSide + x;
			pMesh->AddFace(i, i + iSide, i + 1);
			pMesh->AddFace(i + 1, i + iSide, i + iSide + 1);
		}
	}
	sNormal.Init(-0.5f, 1.0f, 0.0f);
	sNormal.Normalize();
	pMesh->AddNormal(sNormal.x, sNormal.y, sNormal.z);
	for (i = 0; i < pMesh->NumFaces(); i++)
	{
		piCorners = pMesh->GetFaceCorners(i);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			pMesh->mcNormals.mcFaces.Get(i)->aiCornerNormals[k] = pMesh->NumFaces();
			pMesh->mcUVs.mcLayers.Get(0)->mcFaces.Get(i)->aiUVs[k] = piCorners[k];
		}
	}
	return pMesh;
}


//////////////////////////////////////////////////////////////////////////
//
// Every corner of every face is where the slope's corner with its UV is
// put, and its normal is its face's, whichever way it's mirrored.
//
//////////////////////////////////////////////////////////////////////////
static void TestMeshXFormMoved(CMeshXForm* pcXForm)
{
	Ptr<CMesh>		pMesh;
	SFloat4x4		sMatrix;
	SFloat32Vec3	sFrom;
	SFloat32Vec3	sExpected;
	SFloat32Vec3	sAcross;
	SFloat32Vec3	sDown;
	SFloat32Vec3	sNormal;
	SFloat32Vec2*	psUV;
	int*			piCorners;
	int				iNormal;
	int				i;
	int				k;

	pMesh = TestMeshXFormMakeSlope();
	pMesh = pcXForm->Modify(LT_Persistent, pMesh);
	pcXForm->GetMatrix(&sMatrix);
	AssertInt(8, pMesh->NumFaces());
	AssertInt(9, pMesh->NumCorners());
	AssertTrue(pMesh->mcUVs.InUse());
	for (i = 0; i < pMesh->NumFaces(); i++)
	{
		piCorners = pMesh->GetFaceCorners(i);
		sAcross = *pMesh->GetPosition(piCorners[1]) - *pMesh->GetPosition(piCorners[0]);
		sDown = *pMesh->GetPosition(piCorners[2]) - *pMesh->GetPosition(piCorners[0]);
		Float32Vec3Cross(&sNormal, &sAcross, &sDown);
		sNormal.Normalize();
		AssertFloat3(sNormal, pMesh->mcNormals.GetFaceNormal(i), 4);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			psUV = pMesh->mcUVs.mcLayers.Get(0)->mcUVs.Get(pMesh->mcUVs.mcLayers.Get(0)->mcFaces.Get(i)->aiUVs[k]);
			sFrom.Init(psUV->x, 0.5f * psUV->x, psUV->y);
			Float32Vec3TransformCoord(&sExpected, &sFrom, &sMatrix);
			AssertFloat3(sExpected, pMesh->GetPosition(piCorners[k]), 4);
			iNormal = pMesh->mcNormals.mcFaces.Get(i)->aiCornerNormals[k];
			AssertTrue(iNormal >= pMesh->NumFaces());
			AssertFloat3(sNormal, pMesh->mcNormals.mcNormals.Get(iNormal), 4);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Scaled, then turned about x, y and z in that order, then moved.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshXFormMatrix(void)
{
	Ptr<CMeshXForm>	pXForm;
	SFloat4x4		sMatrix;
	SFloat32Vec3	sPoint;
	SFloat32Vec3	sExpected;
	SFloat32Vec3	sMoved;
	int32			i;
	float64			afValues[] = { 10.0, 20.0, 30.0, 90.0, 90.0, 0.0, 2.0, 3.0, 4.0 };

	pXForm = OPMalloc<CMeshXForm>();
	AssertInt(9, pXForm->NumParameters());
	for (i = 0; i < 9; i++)
	{
		AssertDouble((i < 6) ? 0.0 : 1.0, pXForm->GetParameterValue(i), 6);
		pXForm->SetParameterValue(i, afValues[i]);
		AssertDouble(afValues[i], pXForm->GetParameterValue(i), 4);
	}

	//(1, 1, 1) is scaled to (2, 3, 4), turned about x to (2, -4, 3), and about y to (3, -4, -2).
	pXForm->GetMatrix(&sMatrix);
	sPoint.Init(1, 1, 1);
	Float32Vec3TransformCoord(&sMoved, &sPoint, &sMatrix);
	sExpected.Init(13, 16, 28);
	AssertFloat3(sExpected, &sMoved, 4);
}


//////////////////////////////////////////////////////////////////////////
//
// Scales that differ, one that mirrors, two that don't between them, and
// all three.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshXFormSurface(void)
{
	Ptr<CMeshXForm>	pXForm;
	SFloat32Vec3	sMove;
	SFloat32Vec3	sTurn;
	SFloat32Vec3	sScale;
	int				i;

	sMove.Init(5, -6, 7);
	sTurn.Init(0.3f, -1.1f, 2.0f);
	for (i = 0; i < 8; i++)
	{
		sScale.Init((i & 1) ? -4.0f : 4.0f, (i & 2) ? -0.5f : 0.5f, (i & 4) ? -3.0f : 3.0f);
		pXForm = OPMalloc<CMeshXForm>(&sMove, &sTurn, &sScale);
		TestMeshXFormMoved(&pXForm);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A surface made flat keeps normals that are units.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshXFormFlat(void)
{
	Ptr<CMeshXForm>	pXForm;
	Ptr<CMesh>		pMesh;
	int				i;

	pXForm = OPMalloc<CMeshXForm>();
	pXForm->SetParameterValue(6, 0.0);
	pXForm->SetParameterValue(7, 0.0);
	pMesh = pXForm->Modify(LT_Persistent, TestMeshXFormMakeSlope());
	AssertInt(8, pMesh->NumFaces());
	for (i = 0; i < pMesh->NumCorners(); i++)
	{
		AssertFloat(0.0f, pMesh->GetPosition(i)->x, 6);
		AssertFloat(0.0f, pMesh->GetPosition(i)->y, 6);
	}
	AssertFloat(1.0f, (float32)pMesh->mcNormals.mcNormals.Get(pMesh->mcNormals.mcFaces.Get(0)->aiCornerNormals[0])->Magnitude(), 5);
}


//////////////////////////////////////////////////////////////////////////
//
// A box smoothed all over: each corner's normal is made again from the box
// as it's moved, which mirrored or not is outward.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshXFormSmoothed(void)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMeshXForm>		pXForm;
	Ptr<CMesh>			pMesh;
	SFloat32Vec3		sX;
	SFloat32Vec3		sY;
	SFloat32Vec3		sZ;
	SFloat32Vec3		sStart;
	SFloat32Vec3*		psNormal;
	int					i;
	int					j;
	int					k;

	sX.Init(2, 0, 0);
	sY.Init(0, 2, 0);
	sZ.Init(0, 0, 2);
	sStart.Init(-1, -1, -1);
	for (j = 0; j < 2; j++)
	{
		pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
		pEditor->AddModifier<CMeshBoxEditor>(&sX, &sY, &sZ, &sStart, 1, 1, 1);
		pEditor->AddModifier<CMeshSmoothGroups>(1u);
		pXForm = pEditor->AddModifier<CMeshXForm>();
		pXForm->SetParameterValue(6, (j == 0) ? 3.0 : -3.0);
		pMesh = pEditor->GetOutput();
		AssertInt(12, pMesh->NumFaces());
		for (i = 0; i < pMesh->NumFaces(); i++)
		{
			for (k = 0; k < NUM_FACE_CORNERS; k++)
			{
				psNormal = pMesh->mcNormals.mcNormals.Get(pMesh->mcNormals.mcFaces.Get(i)->aiCornerNormals[k]);
				AssertFloat(1.0f, (float32)psNormal->Magnitude(), 4);
				AssertTrue(Float32Vec3Dot(psNormal, pMesh->mcNormals.GetFaceNormal(i)) > 0.1f);
				AssertTrue(Float32Vec3Dot(psNormal, pMesh->GetPosition(pMesh->GetFaceCorners(i)[k])) > 0.1f);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One that changes nothing gives the mesh itself, and so does one of
// nothing.  A copy made from the list's is the same.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshXFormLeavesMesh(void)
{
	Ptr<CMeshXForm>		pXForm;
	Ptr<CMeshModifier>	pCopy;
	Ptr<CMesh>			pMesh;

	pMesh = TestMeshXFormMakeSlope();
	pXForm = OPMalloc<CMeshXForm>();
	AssertTrue(pXForm->Modify(LT_Persistent, pMesh) == pMesh);
	pXForm->SetParameterValue(4, 45.0);
	AssertFalse(pXForm->Modify(LT_Persistent, pMesh) == pMesh);
	pMesh = OPMalloc<CMesh>();
	AssertTrue(pXForm->Modify(LT_Persistent, pMesh) == pMesh);

	pCopy = CopyListedMeshModifier(LT_Persistent, &pXForm);
	AssertString("CMeshXForm", pCopy->ClassName());
	AssertDouble(45.0, pCopy->GetParameterValue(4), 4);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMeshXForm(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();

	TestMeshXFormMatrix();
	TestMeshXFormSurface();
	TestMeshXFormFlat();
	TestMeshXFormSmoothed();
	TestMeshXFormLeavesMesh();

	ObjectsKill(false);
	DataIOKill();

	TestStatistics();
}
