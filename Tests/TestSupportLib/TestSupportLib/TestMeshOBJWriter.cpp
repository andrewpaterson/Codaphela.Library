#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/TextFile.h"
#include "SupportLib/Mesh.h"
#include "SupportLib/MeshBoxEditor.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/MeshReader.h"
#include "SupportLib/MeshWriter.h"
#include "SupportLib/OBJReader.h"
#include "SupportLib/OBJWriter.h"
#include "SupportLib/Scene.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertFile.h"


void MakeSmoothedBox(CMesh* pcMesh, CMeshEditor* pcEditor);


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AssertFileContains(const char* szFilename, const char* szExpected)
{
	CTextFile	cTextFile;

	cTextFile.Init();
	AssertTrue(cTextFile.Read(szFilename));
	AssertTrue(strstr(cTextFile.mcText.Text(), szExpected) != NULL);
	cTextFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An editor writes its polygons as polygons, and reading that and writing it
// again gives the same file.  A mesh on its own writes its triangles.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshOBJWriterPolygons(void)
{
	ObjectsInit();
	{
		Ptr<CMesh>			pMesh;
		Ptr<CMeshEditor>	pEditor;

		pMesh = OPMalloc<CMesh>();
		pEditor = OPMalloc<CMeshEditor>(pMesh);
		AssertTrue(LoadOBJ(pEditor, "Input/Shape/OBJPolygons.OBJ"));

		AssertTrue(SaveOBJ(&pEditor, "Output/Shape/Polygons.OBJ"));
		AssertFile("Input/Shape/OBJPolygonsWritten.OBJ", "Output/Shape/Polygons.OBJ");

		AssertTrue(SaveOBJ(&pMesh, "Output/Shape/PolygonTriangles.OBJ"));
		AssertFileContains("Output/Shape/PolygonTriangles.OBJ", "# 10 triangles");

		pMesh = OPMalloc<CMesh>();
		pEditor = OPMalloc<CMeshEditor>(pMesh);
		AssertTrue(LoadOBJ(pEditor, "Input/Shape/OBJPolygonsWritten.OBJ"));
		AssertInt(10, pMesh->NumFaces());
		AssertInt(4, pEditor->NumPolygons());

		AssertTrue(SaveOBJ(&pEditor, "Output/Shape/PolygonsAgain.OBJ"));
		AssertFile("Input/Shape/OBJPolygonsWritten.OBJ", "Output/Shape/PolygonsAgain.OBJ");
	}
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
// A box's sides are polygons that an editor writes as such.  With UVs on
// every other face its faces don't agree, so it writes the same as a mesh.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshOBJWriterBox(void)
{
	ObjectsInit();
	{
		CMesh				cMesh;
		CMeshEditor			cMeshEditor;
		CMesh				cRead;
		SFloat32Vec3		sXDirection;
		SFloat32Vec3		sYDirection;
		SFloat32Vec3		sZDirection;
		SFloat32Vec3		sStart;
		Ptr<CMeshBoxEditor>	pBoxEditor;

		MakeSmoothedBox(&cMesh, &cMeshEditor);
		AssertTrue(SaveOBJ(&cMeshEditor, "Output/Shape/SmoothingFromEditor.OBJ"));
		AssertFile("Input/Shape/Smoothing.OBJ", "Output/Shape/SmoothingFromEditor.OBJ");
		cMeshEditor.RemoveModifiers();
		cMeshEditor.Kill();
		cMesh.Kill();

		cMesh.Init();
		cMeshEditor.Init(&cMesh);
		sXDirection.Init(1, 0, 0);
		sYDirection.Init(0, 1, 0);
		sZDirection.Init(0, 0, 1);
		sStart.Init(-0.5f, -0.5f, -0.5f);
		pBoxEditor = cMeshEditor.AddModifier<CMeshBoxEditor>(&sXDirection, &sYDirection, &sZDirection, &sStart, 2, 2, 2);
		cMeshEditor.Collapse();
		AssertInt(48, cMesh.NumFaces());
		AssertInt(24, cMeshEditor.NumPolygons());

		AssertTrue(SaveOBJ(&cMeshEditor, "Output/Shape/BoxPolygons.OBJ"));
		AssertFileContains("Output/Shape/BoxPolygons.OBJ", "# 24 polygons");

		cRead.Init();
		AssertTrue(ReadMesh(&cRead, "Output/Shape/BoxPolygons.OBJ"));
		AssertInt(26, cRead.NumCorners());
		AssertInt(48, cRead.NumFaces());
		cRead.Kill();

		cMeshEditor.RemoveModifiers();
		cMeshEditor.Kill();
		cMesh.Kill();
	}
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
// What one line of a file can't say is written as triangles.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshOBJWriterPolygonsAsTriangles(void)
{
	ObjectsInit();
	{
		CMesh			cMesh;
		CMeshEditor		cMeshEditor;
		SMeshUVFace*	psFaceUV;

		//A corner in the middle of a polygon.
		cMesh.Init();
		cMeshEditor.Init(&cMesh);
		cMesh.AddCorner(0, 0, 0);
		cMesh.AddCorner(2, 0, 0);
		cMesh.AddCorner(2, 2, 0);
		cMesh.AddCorner(0, 2, 0);
		cMesh.AddCorner(1, 1, 0);
		cMeshEditor.AddFace(0, 1, 4, 0, true, false, false);
		cMeshEditor.AddFace(1, 2, 4, 0, true, false, false);
		cMeshEditor.AddFace(2, 3, 4, 0, true, false, false);
		cMeshEditor.AddFace(3, 0, 4, 0, true, false, false);
		AssertInt(1, cMeshEditor.NumPolygons());
		AssertTrue(SaveOBJ(&cMeshEditor, "Output/Shape/MiddleCorner.OBJ"));
		AssertFileContains("Output/Shape/MiddleCorner.OBJ", "f  1 2 5\n");
		AssertFileContains("Output/Shape/MiddleCorner.OBJ", "# 4 triangles");
		cMeshEditor.Kill();
		cMesh.Kill();

		//A quad's faces that agree on their UVs is one line.
		cMesh.Init();
		cMeshEditor.Init(&cMesh);
		cMesh.mcUVs.mbInUse = true;
		cMesh.AddCorner(0, 0, 0);
		cMesh.AddCorner(1, 0, 0);
		cMesh.AddCorner(1, 1, 0);
		cMesh.AddCorner(0, 1, 0);
		cMesh.AddUV(0, 0);
		cMesh.AddUV(1, 0);
		cMesh.AddUV(1, 1);
		cMesh.AddUV(0, 1);
		cMesh.AddUV(0.5f, 1);
		cMeshEditor.AddQuad(0, 1, 2, 3);
		psFaceUV = cMesh.mcUVs.mcLayers.Get(0)->mcFaces.Get(0);
		psFaceUV->aiUVs[0] = 0;
		psFaceUV->aiUVs[1] = 1;
		psFaceUV->aiUVs[2] = 3;
		psFaceUV = cMesh.mcUVs.mcLayers.Get(0)->mcFaces.Get(1);
		psFaceUV->aiUVs[0] = 1;
		psFaceUV->aiUVs[1] = 2;
		psFaceUV->aiUVs[2] = 3;
		AssertTrue(SaveOBJ(&cMeshEditor, "Output/Shape/QuadUVs.OBJ"));
		AssertFileContains("Output/Shape/QuadUVs.OBJ", "f  1/1 2/2 3/3 4/4\n");

		//With a seam across it, they don't.
		psFaceUV->aiUVs[2] = 4;
		AssertTrue(SaveOBJ(&cMeshEditor, "Output/Shape/QuadSeam.OBJ"));
		AssertFileContains("Output/Shape/QuadSeam.OBJ", "f  1/1 2/2 4/4\n");
		AssertFileContains("Output/Shape/QuadSeam.OBJ", "f  2/2 3/3 4/5\n");
		cMeshEditor.Kill();
		cMesh.Kill();

		//A quad that isn't flat has faces with different normals.
		cMesh.Init();
		cMesh.mcNormals.mbInUse = true;
		cMeshEditor.Init(&cMesh);
		cMesh.AddCorner(0, 0, 0);
		cMesh.AddCorner(1, 0, 0);
		cMesh.AddCorner(1, 1, 1);
		cMesh.AddCorner(0, 1, 0);
		cMeshEditor.AddQuad(0, 1, 2, 3);
		AssertTrue(SaveOBJ(&cMeshEditor, "Output/Shape/BentQuad.OBJ"));
		AssertFileContains("Output/Shape/BentQuad.OBJ", "# 2 triangles");
		cMeshEditor.Kill();
		cMesh.Kill();
	}
	ObjectsKill(false);
}


//A triangle facing z with a UV at each corner, of a material with an image.
static Ptr<CMeshEditor> TestMeshOBJWriterTriangle(Ptr<CMaterial> pMaterial)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMesh>			pMesh;
	SMeshUVFace*		psFaceUV;
	int					i;

	pMesh = OPMalloc<CMesh>();
	pMesh->mcNormals.mbInUse = true;
	pMesh->mcUVs.mbInUse = true;
	pMesh->mcMaterials.mbInUse = true;
	pEditor = OPMalloc<CMeshEditor>(pMesh);
	pMesh->AddCorner(0, 0, 0);
	pMesh->AddCorner(1, 0, 0);
	pMesh->AddCorner(0, 1, 0);
	pMesh->AddUV(0, 0);
	pMesh->AddUV(1, 0);
	pMesh->AddUV(0, 0.75f);
	pEditor->AddFace(0, 1, 2, 0, true, true, true);
	psFaceUV = pMesh->mcUVs.mcLayers.Get(0)->mcFaces.Get(0);
	for (i = 0; i < NUM_FACE_CORNERS; i++)
	{
		psFaceUV->aiUVs[i] = i;
	}
	pMesh->mcMaterials.mapMaterials.Add(pMaterial);
	pMesh->mcMaterials.mcFaces.Resize(1);
	pMesh->mcMaterials.mcFaces.SetValue(0, 0);
	return pEditor;
}


static Ptr<CInstanceMesh> TestMeshOBJWriterPlace(Ptr<CScene> pScene, Ptr<CMeshEditor> pEditor, const char* szName, float32 fScaleX, float32 fScaleY, float32 z)
{
	Ptr<CInstance>		pInstance;
	Ptr<CInstanceMesh>	pInstanceMesh;
	Ptr<CConnection>	pConnection;

	pInstance = OPMalloc<CInstance>();
	pInstance->mszName.Set(szName);
	pConnection = OPMalloc<CConnection>();
	pConnection->msLocalMatrix.Identity();
	pConnection->msLocalMatrix.x.x = fScaleX;
	pConnection->msLocalMatrix.y.y = fScaleY;
	pConnection->msLocalMatrix.pos.z = z;
	pInstance->mapConnections.Add(pConnection);
	pInstanceMesh = pInstance->AddMesh(pEditor);
	pInstanceMesh->mapConnections.Add(pConnection);
	pScene->mapInstances.Add(pInstance);
	return pInstanceMesh;
}


//////////////////////////////////////////////////////////////////////////
//
// A scene's two instances of one mesh are two objects where they are in the
// world, the hidden one too, the mirrored one's face still facing the way
// its normal does.  V is turned over.  Each material is once in the MTL,
// two of one name told apart, and an image two have is one PNG.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshOBJWriterScene(void)
{
	CFileUtil	cFileUtil;

	ObjectsInit();
	{
		Ptr<CScene>			pScene;
		Ptr<CMeshEditor>	pEditor;
		Ptr<CMeshEditor>	pReadEditor;
		Ptr<CMesh>			pRead;
		Ptr<CMaterial>		pRed;
		Ptr<CMaterial>		pOther;
		SFloat32Vec3		sA;
		SFloat32Vec3		sB;
		SFloat32Vec3		sAcross;
		int*				piCorners;
		int					i;

		pRed = OPMalloc<CMaterial>();
		pRed->mszName.Set("Red paint");
		pRed->msProperties.mcDiffuseColour.Init(1.0f, 1.0f, 0.5f, 0.25f);
		pRed->GetImage(MI_Diffuse)->mpImage = OPMalloc<CImage>(2, 2, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
		pOther = OPMalloc<CMaterial>();
		pOther->mszName.Set("Red_paint");
		pOther->GetImage(MI_Diffuse)->mpImage = pRed->GetImage(MI_Diffuse)->mpImage;
		pScene = OPMalloc<CScene>();
		pEditor = TestMeshOBJWriterTriangle(pRed);
		TestMeshOBJWriterPlace(pScene, pEditor, "First", 1.0f, 4.0f, 5.0f);
		TestMeshOBJWriterPlace(pScene, pEditor, "Second", -2.0f, 1.0f, 0.0f)->mapMaterials.Add(pOther);
		pScene->mapInstances.Get(1)->Hide();
		AssertTrue(SaveOBJ(&pScene, "Output/Shape/Scene.OBJ"));

		pRead = OPMalloc<CMesh>();
		pReadEditor = OPMalloc<CMeshEditor>(pRead);
		AssertTrue(LoadOBJ(pReadEditor, "Output/Shape/Scene.OBJ"));
		AssertInt(6, pRead->NumCorners());
		AssertInt(2, pRead->NumFaces());
		AssertFloat(4.0f, pRead->GetPosition(2)->y, 5);
		AssertFloat(5.0f, pRead->GetPosition(2)->z, 5);
		AssertFloat(-2.0f, pRead->GetPosition(4)->x, 5);
		AssertFloat(1.0f, pRead->mcUVs.mcLayers.Get(0)->mcUVs.Get(0)->y, 5);
		AssertFloat(0.25f, pRead->mcUVs.mcLayers.Get(0)->mcUVs.Get(2)->y, 5);
		for (i = 0; i < 2; i++)
		{
			piCorners = pRead->GetFaceCorners(i);
			sA = *pRead->GetPosition(piCorners[1]) - *pRead->GetPosition(piCorners[0]);
			sB = *pRead->GetPosition(piCorners[2]) - *pRead->GetPosition(piCorners[0]);
			Float32Vec3Cross(&sAcross, &sA, &sB);
			AssertTrue(sAcross.z > 0.0f);
		}
		AssertFileContains("Output/Shape/Scene.OBJ", "mtllib Scene.mtl\n");
		AssertFileContains("Output/Shape/Scene.OBJ", "o First\n");
		AssertFileContains("Output/Shape/Scene.OBJ", "o Second\n");
		AssertFileContains("Output/Shape/Scene.OBJ", "usemtl Red_paint\nf  1/1/1 2/2/1 3/3/1\n");
		AssertFileContains("Output/Shape/Scene.OBJ", "usemtl Red_paint_2\nf  6/6/2 5/5/2 4/4/2\n");
		AssertFileContains("Output/Shape/Scene.mtl", "newmtl Red_paint\nKd 1");
		AssertFileContains("Output/Shape/Scene.mtl", "map_Kd Scene_Red_paint.png\n\nnewmtl Red_paint_2\n");
		AssertTrue(cFileUtil.Exists("Output/Shape/Scene_Red_paint.png"));
		AssertFalse(cFileUtil.Exists("Output/Shape/Scene_Red_paint_2.png"));

		AssertFalse(SaveOBJ(&pScene, "Output/Shape/NoSuchDirectory/Scene.OBJ"));
		AssertFalse(cFileUtil.Exists("Output/Shape/NoSuchDirectory"));
	}
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
// A number has six decimals, rounded, and is never minus nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshOBJWriterNumbers(void)
{
	ObjectsInit();
	{
		Ptr<CMesh>			pMesh;
		Ptr<CMeshEditor>	pEditor;

		pMesh = OPMalloc<CMesh>();
		pEditor = OPMalloc<CMeshEditor>(pMesh);
		pMesh->AddCorner(0.0f, -0.5f, 1.0f / 3.0f);
		pMesh->AddCorner(-0.0000001f, 0.0625f, -999.25f);
		pMesh->AddCorner(1234.5678f, -123456.75f, 16777216.0f);
		pEditor->AddFace(0, 1, 2, 0, true, true, true);

		AssertTrue(SaveOBJ(&pEditor, "Output/Shape/Numbers.OBJ"));
		AssertFileContains("Output/Shape/Numbers.OBJ", "v  0.000000 -0.500000 0.333328\n");
		AssertFileContains("Output/Shape/Numbers.OBJ", "v  0.000000 0.062500 -999.250000\n");
		AssertFileContains("Output/Shape/Numbers.OBJ", "v  1234.567749 -123456.750000 16777216.000000\n");
	}
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMeshOBJWriterFailures(void)
{
	ObjectsInit();
	{
		CMesh	cMesh;

		cMesh.Init();
		AssertFalse(WriteMesh(&cMesh, "Output/Shape/NoSuchDirectory/Empty.OBJ"));
		cMesh.Kill();
	}
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMeshOBJWriter(void)
{
	CFileUtil	cFileUtil;

	BeginTests();

	DataIOInit();
	NumberInit();

	cFileUtil.RemoveDir("Output/Shape");
	cFileUtil.MakeDir("Output/Shape");

	TestMeshOBJWriterPolygons();
	TestMeshOBJWriterBox();
	TestMeshOBJWriterPolygonsAsTriangles();
	TestMeshOBJWriterScene();
	TestMeshOBJWriterNumbers();
	TestMeshOBJWriterFailures();

	cFileUtil.RemoveDir("Output/Shape");

	NumberKill();
	DataIOKill();

	TestStatistics();
}

