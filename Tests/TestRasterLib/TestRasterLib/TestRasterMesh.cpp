#include <stdlib.h>
#include <string.h>
#include "BaseLib/DiskFile.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/NumberControl.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ColourARGB32.h"
#include "SupportLib/Image.h"
#include "SupportLib/Material.h"
#include "SupportLib/Mesh.h"
#include "RasterLib/RasterMesh.h"
#include "RasterRenderLib/RasterMeshBuild.h"
#include "TestLib/Assert.h"
#include "TestLib/FailingAllocator.h"


#define TEST_RASTER_FILE_NUM_VERTICES	16	//Where a mesh file's header says how many vertices it has.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestRasterMeshBuild(void)
{
	CMesh				cMesh;
	Ptr<CRasterMesh>	pRaster;
	SMeshNormalFace*	psNormalFace;
	SMeshFaceColour*	psColourFace;
	SRasterVertex*		psVertex;
	SRasterTriangle*	psTriangle;
	int					i;

	cMesh.Init();
	cMesh.mcNormals.mbInUse = true;
	cMesh.mcColours.mbInUse = true;
	cMesh.mcColours.mcColours.Add(Set32BitColour((uint8)255, (uint8)0, (uint8)0, (uint8)255));
	cMesh.mcColours.mcColours.Add(Set32BitColour((uint8)0, (uint8)0, (uint8)255, (uint8)128));

	//A 4 x 2 quad, from (10, 20, 30), and a triangle with no corner normals that shares none of its corners.
	cMesh.AddCorner(10.0f, 20.0f, 30.0f);
	cMesh.AddCorner(14.0f, 20.0f, 30.0f);
	cMesh.AddCorner(14.0f, 22.0f, 30.0f);
	cMesh.AddCorner(10.0f, 22.0f, 30.0f);
	cMesh.AddCorner(10.0f, 20.0f, 31.0f);
	cMesh.AddCorner(14.0f, 20.0f, 31.0f);
	cMesh.AddCorner(14.0f, 22.0f, 31.0f);
	cMesh.AddFace(0, 1, 2);
	cMesh.AddFace(0, 2, 3);
	cMesh.AddFace(4, 5, 6);

	//Corner normals are after the three flat ones.
	cMesh.AddNormal(0.0f, 0.0f, 1.0f);
	for (i = 0; i < 2; i++)
	{
		psNormalFace = cMesh.mcNormals.mcFaces.Get(i);
		psNormalFace->aiCornerNormals[0] = 3;
		psNormalFace->aiCornerNormals[1] = 3;
		psNormalFace->aiCornerNormals[2] = 3;

		psColourFace = cMesh.mcColours.mcFaces.Get(i);
		psColourFace->aiCornerColours[0] = 0;
	}
	psColourFace = cMesh.mcColours.mcFaces.Get(2);
	psColourFace->aiCornerColours[0] = 1;

	pRaster = OTMalloc<CRasterMesh>();
	BuildRasterMesh(&pRaster, &cMesh);
	AssertFalse(cMesh.GetConnectivity()->IsGenerated());

	//The quad shares corners 0 and 2.  The triangle has its own.
	AssertSize(7, pRaster->masVertices.NumElements());
	AssertSize(2, pRaster->masOpaque.NumElements());
	AssertSize(1, pRaster->masTransparent.NumElements());

	psTriangle = pRaster->masOpaque.Get(1);
	AssertInt(0, psTriangle->aiVertex[0]);
	AssertInt(2, psTriangle->aiVertex[1]);
	AssertInt(3, psTriangle->aiVertex[2]);
	AssertInt((int32)0xFFFF0000, (int32)psTriangle->uiColour);

	psTriangle = pRaster->masTransparent.Get(0);
	AssertInt((int32)0x800000FF, (int32)psTriangle->uiColour);

	//Centred on (12, 21, 30.5) with its half width of 2 made RASTER_MESH_HALF_EXTENT.
	psVertex = pRaster->masVertices.Get(0);
	AssertInt(-RASTER_MESH_HALF_EXTENT, psVertex->sPosition.x);
	AssertInt(-RASTER_MESH_HALF_EXTENT / 2, psVertex->sPosition.y);
	AssertInt(-RASTER_MESH_HALF_EXTENT / 4, psVertex->sPosition.z);
	AssertInt(0, psVertex->sNormal.x.miRaw);
	AssertInt(0, psVertex->sNormal.y.miRaw);
	AssertInt(16384, psVertex->sNormal.z.miRaw);

	psVertex = pRaster->masVertices.Get(2);
	AssertInt(RASTER_MESH_HALF_EXTENT, psVertex->sPosition.x);
	AssertInt(RASTER_MESH_HALF_EXTENT / 2, psVertex->sPosition.y);

	//The triangle uses its flat normal, which faces out of the plane.
	psVertex = pRaster->masVertices.Get(6);
	AssertInt(16384, psVertex->sNormal.z.miRaw);

}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestRasterMeshDifferentNormals(void)
{
	CMesh				cMesh;
	Ptr<CRasterMesh>	pRaster;

	//The faces share an edge but not their flat normals, so the shared corners must not be merged.
	cMesh.Init();
	cMesh.mcNormals.mbInUse = true;
	cMesh.AddCorner(0.0f, 0.0f, 0.0f);
	cMesh.AddCorner(1.0f, 0.0f, 0.0f);
	cMesh.AddCorner(0.0f, 1.0f, 0.0f);
	cMesh.AddCorner(0.0f, 0.0f, 1.0f);
	cMesh.AddFace(0, 1, 2);
	cMesh.AddFace(1, 0, 3);

	pRaster = OTMalloc<CRasterMesh>();
	BuildRasterMesh(&pRaster, &cMesh);
	AssertSize(6, pRaster->masVertices.NumElements());
	AssertInt(16384, pRaster->masVertices.Get(0)->sNormal.z.miRaw);
	AssertInt(16384, pRaster->masVertices.Get(3)->sNormal.y.miRaw);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestRasterMeshEmpty(void)
{
	CMesh				cMesh;
	Ptr<CRasterMesh>	pRaster;

	cMesh.Init();
	pRaster = OTMalloc<CRasterMesh>();
	BuildRasterMesh(&pRaster, &cMesh);
	AssertSize(0, pRaster->masVertices.NumElements());
	AssertSize(0, pRaster->masOpaque.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
// iVertex's position and a normal facing +Z.
//
//////////////////////////////////////////////////////////////////////////
static void TestRasterAddVertex(CRasterMesh* pcRaster, int32 x, int32 y, int32 z)
{
	SRasterVertex*	psVertex;

	psVertex = pcRaster->masVertices.Add();
	psVertex->sPosition.Init(x, y, z);
	psVertex->sNormal.Init(SRasterUnit::FromRaw(0), SRasterUnit::FromRaw(0), SRasterUnit::FromInt(1));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestRasterAddTriangle(CArrayRasterTriangle* pasTriangles, int32 i0, int32 i1, int32 i2, uint32 uiColour)
{
	SRasterTriangle*	psTriangle;

	psTriangle = pasTriangles->Add();
	psTriangle->aiVertex[0] = i0;
	psTriangle->aiVertex[1] = i1;
	psTriangle->aiVertex[2] = i2;
	psTriangle->uiColour = uiColour;
}


//////////////////////////////////////////////////////////////////////////
//
// Built where it is and at the scale given, not centred or fitted.
//
//////////////////////////////////////////////////////////////////////////
void TestRasterMeshBuildScaled(void)
{
	CMesh				cMesh;
	Ptr<CRasterMesh>	pRaster;

	cMesh.Init();
	cMesh.AddCorner(10.0f, 20.0f, 30.0f);
	cMesh.AddCorner(14.0f, 20.0f, 30.0f);
	cMesh.AddCorner(14.0f, 22.0f, 30.0f);
	cMesh.AddFace(0, 1, 2);

	pRaster = OTMalloc<CRasterMesh>();
	BuildRasterMesh(&pRaster, &cMesh, 100);
	AssertSize(3, pRaster->masVertices.NumElements());
	AssertInt(1000, pRaster->masVertices.Get(0)->sPosition.x);
	AssertInt(2000, pRaster->masVertices.Get(0)->sPosition.y);
	AssertInt(3000, pRaster->masVertices.Get(0)->sPosition.z);
	AssertInt(1400, pRaster->masVertices.Get(1)->sPosition.x);
	AssertInt(1000, pRaster->msMin.x);
	AssertInt(1400, pRaster->msMax.x);
	AssertInt(2200, pRaster->msMax.y);
	AssertSize(1, pRaster->NumTriangles());
}


//////////////////////////////////////////////////////////////////////////
//
// A sliver a thousandth of a unit across has no area at 100 raster units to
// one, and has at a million, so it's only left out of the first.  Its corner
// stays a vertex.
//
//////////////////////////////////////////////////////////////////////////
void TestRasterMeshBuildRemovesDegenerate(void)
{
	CMesh				cMesh;
	Ptr<CRasterMesh>	pRaster;

	cMesh.Init();
	cMesh.AddCorner(0.0f, 0.0f, 0.0f);
	cMesh.AddCorner(10.0f, 0.0f, 0.0f);
	cMesh.AddCorner(0.0f, 10.0f, 0.0f);
	cMesh.AddCorner(5.0f, 0.001f, 0.0f);
	cMesh.AddFace(0, 1, 2);
	cMesh.AddFace(0, 1, 3);

	pRaster = OTMalloc<CRasterMesh>();
	BuildRasterMesh(&pRaster, &cMesh, 100);
	AssertSize(4, pRaster->masVertices.NumElements());
	AssertSize(1, pRaster->NumTriangles());
	AssertInt(2, pRaster->masOpaque.Get(0)->aiVertex[2]);
	AssertInt(1000, pRaster->msMax.y);

	BuildRasterMesh(&pRaster, &cMesh, 1 << 20);
	AssertSize(2, pRaster->NumTriangles());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestRasterMeshRemoveDegenerate(void)
{
	Ptr<CRasterMesh>	pRaster;

	pRaster = OTMalloc<CRasterMesh>();
	TestRasterAddVertex(&pRaster, 0, 0, 0);
	TestRasterAddVertex(&pRaster, 100, 0, 0);
	TestRasterAddVertex(&pRaster, 0, 100, 0);
	TestRasterAddVertex(&pRaster, 200, 0, 0);
	TestRasterAddVertex(&pRaster, 0, 0, 0);

	TestRasterAddTriangle(&pRaster->masOpaque, 0, 1, 2, 0xFF111111);		//Kept.
	TestRasterAddTriangle(&pRaster->masOpaque, 0, 1, 3, 0xFF222222);		//In a line.
	TestRasterAddTriangle(&pRaster->masOpaque, 0, 4, 1, 0xFF333333);		//Two corners in the same place.
	TestRasterAddTriangle(&pRaster->masOpaque, 1, 0, 2, 0xFF444444);		//Kept: wound the other way isn't degenerate.
	TestRasterAddTriangle(&pRaster->masTransparent, 1, 1, 2, 0x80555555);	//One vertex twice.
	TestRasterAddTriangle(&pRaster->masTransparent, 0, 1, 2, 0x80666666);	//Kept.

	AssertSize(3, pRaster->RemoveDegenerate());
	AssertSize(2, pRaster->masOpaque.NumElements());
	AssertSize(1, pRaster->masTransparent.NumElements());
	AssertIntHex((int32)0xFF111111, (int32)pRaster->masOpaque.Get(0)->uiColour);
	AssertIntHex((int32)0xFF444444, (int32)pRaster->masOpaque.Get(1)->uiColour);
	AssertIntHex((int32)0x80666666, (int32)pRaster->masTransparent.Get(0)->uiColour);
	AssertSize(0, pRaster->RemoveDegenerate());
}


//////////////////////////////////////////////////////////////////////////
//
// Triangles that differ only in being two sided are in runs of their own,
// which keep it when degenerate triangles go, and through a file.
//
//////////////////////////////////////////////////////////////////////////
void TestRasterMeshTwoSidedRuns(void)
{
	CFileUtil			cFileUtil;
	Ptr<CRasterMesh>	pRaster;
	Ptr<CRasterMesh>	pLoaded;

	pRaster = OTMalloc<CRasterMesh>();
	TestRasterAddVertex(&pRaster, 0, 0, 0);
	TestRasterAddVertex(&pRaster, 100, 0, 0);
	TestRasterAddVertex(&pRaster, 0, 100, 0);
	TestRasterAddVertex(&pRaster, 200, 0, 0);
	AssertFalse(pRaster->IsTwoSided());

	TestRasterAddTriangle(&pRaster->masOpaque, 0, 1, 3, 0xFF111111);  //In a line.
	pRaster->AddRun(&pRaster->masOpaqueRuns, 0, RASTER_NO_TEXTURE);
	TestRasterAddTriangle(&pRaster->masOpaque, 0, 1, 2, 0xFF222222);
	pRaster->AddRun(&pRaster->masOpaqueRuns, 1, RASTER_NO_TEXTURE, RASTER_NO_TEXTURE, RASTER_BUMP_MESH, true);
	TestRasterAddTriangle(&pRaster->masOpaque, 0, 3, 2, 0xFF333333);
	pRaster->AddRun(&pRaster->masOpaqueRuns, 2, RASTER_NO_TEXTURE, RASTER_NO_TEXTURE, RASTER_BUMP_MESH, true);
	AssertSize(2, pRaster->masOpaqueRuns.NumElements());
	AssertInt(2, (int)pRaster->masOpaqueRuns.Get(1)->uiNumTriangles);
	AssertTrue(pRaster->IsTwoSided());
	AssertSize(8, pRaster->NumScreenVertices());

	AssertSize(1, pRaster->RemoveDegenerate());
	AssertSize(1, pRaster->masOpaqueRuns.NumElements());
	AssertInt(1, pRaster->masOpaqueRuns.Get(0)->iTwoSided);

	cFileUtil.TouchDir("Output");
	AssertTrue(pRaster->WriteFile("Output" _FS_ "TwoSided.rastermesh", 7));
	pLoaded = OTMalloc<CRasterMesh>();
	AssertTrue(pLoaded->ReadFile("Output" _FS_ "TwoSided.rastermesh", 7));
	AssertTrue(pLoaded->IsTwoSided());
	AssertInt(2, (int)pLoaded->masOpaqueRuns.Get(0)->uiNumTriangles);
	cFileUtil.Delete("Output" _FS_ "TwoSided.rastermesh");
}


//////////////////////////////////////////////////////////////////////////
//
// A run that loses all its triangles goes, and those after it keep their
// textures, bumps and bumps' spaces.
//
//////////////////////////////////////////////////////////////////////////
void TestRasterMeshRemoveDegenerateRuns(void)
{
	Ptr<CRasterMesh>	pRaster;
	SRasterTextureRun*	psRun;

	pRaster = OTMalloc<CRasterMesh>();
	TestRasterAddVertex(&pRaster, 0, 0, 0);
	TestRasterAddVertex(&pRaster, 100, 0, 0);
	TestRasterAddVertex(&pRaster, 0, 100, 0);
	TestRasterAddVertex(&pRaster, 200, 0, 0);

	TestRasterAddTriangle(&pRaster->masOpaque, 0, 1, 3, 0xFF111111);  //In a line.
	pRaster->AddRun(&pRaster->masOpaqueRuns, 0, 0, 5, RASTER_BUMP_MESH);
	TestRasterAddTriangle(&pRaster->masOpaque, 0, 1, 2, 0xFF222222);
	pRaster->AddRun(&pRaster->masOpaqueRuns, 1, 1, 6, RASTER_BUMP_TANGENT);
	AssertSize(2, pRaster->masOpaqueRuns.NumElements());

	AssertSize(1, pRaster->RemoveDegenerate());
	AssertSize(1, pRaster->masOpaqueRuns.NumElements());
	psRun = pRaster->masOpaqueRuns.Get(0);
	AssertInt(0, (int32)psRun->uiFirst);
	AssertInt(1, (int32)psRun->uiNumTriangles);
	AssertInt(1, psRun->iTexture);
	AssertInt(6, psRun->iBump);
	AssertInt(RASTER_BUMP_TANGENT, psRun->iBumpSpace);
}


//////////////////////////////////////////////////////////////////////////
//
// A vertex's padding after its normal is saved with it, so it's zero
// whatever was in the memory before.
//
//////////////////////////////////////////////////////////////////////////
void TestRasterMeshPadding(void)
{
	CMesh				cMesh;
	Ptr<CRasterMesh>	pRaster;
	SRasterVertex*		psVertex;
	uint8*				puiPad;
	size				uiPad;
	size				i;
	size				j;

	cMesh.Init();
	cMesh.AddCorner(0.0f, 0.0f, 0.0f);
	cMesh.AddCorner(1.0f, 0.0f, 0.0f);
	cMesh.AddCorner(0.0f, 1.0f, 0.0f);
	cMesh.AddFace(0, 1, 2);

	pRaster = OTMalloc<CRasterMesh>();
	for (i = 0; i < 3; i++)
	{
		psVertex = pRaster->masVertices.Add();
		memset(psVertex, 0xFF, sizeof(SRasterVertex));
	}
	BuildRasterMesh(&pRaster, &cMesh);
	AssertSize(3, pRaster->masVertices.NumElements());

	uiPad = sizeof(SRasterVertex) - (sizeof(SInt32Vec3) + sizeof(SRasterUnitVec3));
	for (i = 0; i < pRaster->masVertices.NumElements(); i++)
	{
		puiPad = (uint8*)(&pRaster->masVertices.Get(i)->sNormal + 1);
		for (j = 0; j < uiPad; j++)
		{
			AssertInt(0, puiPad[j]);
		}
	}

}


//////////////////////////////////////////////////////////////////////////
//
// A textured square of two triangles sharing two corners, the first drawn
// with a material unlit or not and the second with another.
//
//////////////////////////////////////////////////////////////////////////
static void TestRasterMeshUnlitSquare(CMesh* pcMesh, bool bFirstUnlit, bool bSecondUnlit)
{
	Ptr<CImage>		pImage;
	Ptr<CMaterial>	apMaterials[2];
	CMeshUVLayer*	pcLayer;
	uint8			auiTexel[3] = { 255, 255, 255 };
	int				aiFaces[2][3] = { { 0, 1, 2 }, { 0, 2, 3 } };
	int				i;
	int				k;

	pImage = OPMalloc<CImage>(1, 1, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
	memcpy(pImage->GetData(), auiTexel, sizeof(auiTexel));
	for (i = 0; i < 2; i++)
	{
		apMaterials[i] = OPMalloc<CMaterial>();
		apMaterials[i]->msProperties.mcDiffuseColour.Init(1.0f, 1.0f, 1.0f, 1.0f);
		apMaterials[i]->GetImage(MI_Diffuse)->mpImage = pImage;
	}
	apMaterials[0]->msProperties.mbUnlit = bFirstUnlit;
	apMaterials[1]->msProperties.mbUnlit = bSecondUnlit;

	pcMesh->Init();
	pcMesh->mcNormals.mbInUse = true;
	pcMesh->mcUVs.mbInUse = true;
	pcMesh->mcUVs.AddLayer(pcMesh->GetConnectivity());
	pcMesh->mcMaterials.mbInUse = true;
	pcMesh->mcMaterials.mapMaterials.Add(apMaterials[0]);
	pcMesh->mcMaterials.mapMaterials.Add(apMaterials[1]);
	pcMesh->AddCorner(0.0f, 0.0f, 0.0f);
	pcMesh->AddCorner(2.0f, 0.0f, 0.0f);
	pcMesh->AddCorner(2.0f, 2.0f, 0.0f);
	pcMesh->AddCorner(0.0f, 2.0f, 0.0f);
	pcMesh->AddFace(aiFaces[0][0], aiFaces[0][1], aiFaces[0][2]);
	pcMesh->AddFace(aiFaces[1][0], aiFaces[1][1], aiFaces[1][2]);

	pcLayer = pcMesh->mcUVs.mcLayers.Get(0);
	pcLayer->mcUVs.Add()->Init(0.0f, 0.0f);
	pcLayer->mcUVs.Add()->Init(1.0f, 0.0f);
	pcLayer->mcUVs.Add()->Init(1.0f, 1.0f);
	pcLayer->mcUVs.Add()->Init(0.0f, 1.0f);
	//One corner normal, after the two flat ones, so the triangles share corners 0 and 2.
	pcMesh->AddNormal(0.0f, 0.0f, 1.0f);
	for (i = 0; i < 2; i++)
	{
		pcMesh->mcMaterials.mcFaces.SetValue((size)i, i);
		for (k = 0; k < 3; k++)
		{
			pcLayer->mcFaces.Get(i)->aiUVs[k] = aiFaces[i][k];
			pcMesh->mcNormals.mcFaces.Get(i)->aiCornerNormals[k] = 2;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An unlit material's triangles (mbUnlit) get their own copies of the
// vertices they share with lit ones, put from muiFirstUnlit on, with the
// same positions, normals and UVs.  A mesh all unlit has no copies, every
// vertex from 0 unlit, and one all lit has RASTER_ALL_LIT.
//
//////////////////////////////////////////////////////////////////////////
void TestRasterMeshBuildUnlit(void)
{
	CMesh				cMesh;
	Ptr<CRasterMesh>	pRaster;
	SRasterTriangle*	psLit;
	SRasterTriangle*	psUnlit;
	SRasterVertex*		psVertex;
	SRasterVertex*		psCopy;
	int					k;

	TestRasterMeshUnlitSquare(&cMesh, false, true);
	pRaster = OTMalloc<CRasterMesh>();
	BuildRasterMesh(&pRaster, &cMesh);
	AssertSize(7, pRaster->masVertices.NumElements());
	AssertSize(7, pRaster->masUVs.NumElements());
	AssertInt(4, (int32)pRaster->muiFirstUnlit);
	AssertSize(2, pRaster->masOpaque.NumElements());
	psLit = pRaster->masOpaque.Get(0);
	psUnlit = pRaster->masOpaque.Get(1);
	AssertInt(0, psLit->aiVertex[0]);
	AssertInt(2, psLit->aiVertex[2]);
	for (k = 0; k < 3; k++)
	{
		AssertTrue(psUnlit->aiVertex[k] >= 4);
	}
	AssertInt(4, psUnlit->aiVertex[0]);
	psVertex = pRaster->masVertices.Get(2);
	psCopy = pRaster->masVertices.Get(5);
	AssertInt(psVertex->sPosition.x, psCopy->sPosition.x);
	AssertInt(psVertex->sPosition.y, psCopy->sPosition.y);
	AssertInt(psVertex->sNormal.z.miRaw, psCopy->sNormal.z.miRaw);
	AssertInt(pRaster->masUVs.Get(2)->x, pRaster->masUVs.Get(5)->x);
	AssertInt(pRaster->masUVs.Get(2)->y, pRaster->masUVs.Get(5)->y);
	cMesh.Kill();

	TestRasterMeshUnlitSquare(&cMesh, true, true);
	BuildRasterMesh(&pRaster, &cMesh);
	AssertSize(4, pRaster->masVertices.NumElements());
	AssertInt(0, (int32)pRaster->muiFirstUnlit);
	cMesh.Kill();

	TestRasterMeshUnlitSquare(&cMesh, false, false);
	BuildRasterMesh(&pRaster, &cMesh);
	AssertSize(4, pRaster->masVertices.NumElements());
	AssertIntHex((int32)RASTER_ALL_LIT, (int32)pRaster->muiFirstUnlit);
	cMesh.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A bump image in tangent space brings each vertex's tangent space, the
// unlit copies' too: the square's U runs along +x and its V along +y, so
// down its images is +y.  Its run says its bump is in tangent space, and
// both are saved in the file.  A bump in the mesh's space brings none.
//
//////////////////////////////////////////////////////////////////////////
void TestRasterMeshBuildTangents(void)
{
	CFileUtil			cFileUtil;
	CMesh				cMesh;
	Ptr<CRasterMesh>	pRaster;
	Ptr<CRasterMesh>	pLoaded;
	Ptr<CImage>			pBump;
	Ptr<CMaterial>		pMaterial;
	SRasterTangent*		psTangent;
	SRasterTangent*		psLoaded;
	SRasterTextureRun*	psRun;
	uint8				auiTexel[3] = { 128, 128, 255 };
	size				i;

	pBump = OPMalloc<CImage>(1, 1, PT_uint8, IMAGE_NORMAL_X, IMAGE_NORMAL_Y, IMAGE_NORMAL_Z, CHANNEL_STOP);
	memcpy(pBump->GetData(), auiTexel, sizeof(auiTexel));
	TestRasterMeshUnlitSquare(&cMesh, false, true);
	pMaterial = cMesh.mcMaterials.mapMaterials.Get(0);
	pMaterial->GetImage(MI_Bump)->mpImage = pBump;
	pRaster = OTMalloc<CRasterMesh>();
	BuildRasterMesh(&pRaster, &cMesh);

	AssertSize(7, pRaster->masVertices.NumElements());
	AssertSize(7, pRaster->masTangents.NumElements());
	for (i = 0; i < 7; i++)
	{
		psTangent = pRaster->masTangents.Get(i);
		AssertInt(1 << SRasterUnit::Bits, psTangent->sTangent.x.miRaw);
		AssertInt(0, psTangent->sTangent.y.miRaw);
		AssertInt(0, psTangent->sTangent.z.miRaw);
		AssertInt(0, psTangent->sDown.x.miRaw);
		AssertInt(1 << SRasterUnit::Bits, psTangent->sDown.y.miRaw);
		AssertInt(0, psTangent->sDown.z.miRaw);
	}
	psRun = pRaster->masOpaqueRuns.Get(0);
	AssertTrue(psRun->iBump != RASTER_NO_TEXTURE);
	AssertInt(RASTER_BUMP_TANGENT, psRun->iBumpSpace);
	AssertInt(RASTER_NO_TEXTURE, pRaster->masOpaqueRuns.Get(1)->iBump);
	AssertTrue(pRaster->HasBumps());

	cFileUtil.TouchDir("Output");
	AssertTrue(pRaster->WriteFile("Output" _FS_ "Tangents.rastermesh", 7));
	pLoaded = OTMalloc<CRasterMesh>();
	AssertTrue(pLoaded->ReadFile("Output" _FS_ "Tangents.rastermesh", 7));
	AssertSize(7, pLoaded->masTangents.NumElements());
	for (i = 0; i < 7; i++)
	{
		psTangent = pRaster->masTangents.Get(i);
		psLoaded = pLoaded->masTangents.Get(i);
		AssertInt(0, memcmp(psTangent, psLoaded, sizeof(SRasterTangent)));
	}
	AssertInt(RASTER_BUMP_TANGENT, pLoaded->masOpaqueRuns.Get(0)->iBumpSpace);
	cFileUtil.Delete("Output" _FS_ "Tangents.rastermesh");

	pMaterial->msProperties.meBumpSpace = BS_Mesh;
	BuildRasterMesh(&pRaster, &cMesh);
	AssertSize(0, pRaster->masTangents.NumElements());
	AssertInt(RASTER_BUMP_MESH, pRaster->masOpaqueRuns.Get(0)->iBumpSpace);
	pMaterial = NULL;
	cMesh.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What's saved loads the same, but not as the mesh of another source, nor
// from no file.
//
//////////////////////////////////////////////////////////////////////////
void TestRasterMeshFile(void)
{
	Ptr<CRasterMesh>	pRaster;
	Ptr<CRasterMesh>	pLoaded;
	CFileUtil			cFileUtil;

	cFileUtil.TouchDir("Output");
	pRaster = OTMalloc<CRasterMesh>();
	TestRasterAddVertex(&pRaster, 1, 2, 3);
	TestRasterAddVertex(&pRaster, 100, 0, 0);
	TestRasterAddVertex(&pRaster, 0, 100, 0);
	TestRasterAddTriangle(&pRaster->masOpaque, 0, 1, 2, 0xFF112233);
	TestRasterAddTriangle(&pRaster->masTransparent, 0, 2, 1, 0x80445566);
	pRaster->msMin.Init(0, 0, 0);
	pRaster->msMax.Init(100, 100, 3);
	pRaster->muiFirstUnlit = 2;
	AssertTrue(pRaster->WriteFile("Output" _FS_ "Mesh.rastermesh", 0x1234567812345678ULL));

	pLoaded = OTMalloc<CRasterMesh>();
	AssertFalse(pLoaded->ReadFile("Output" _FS_ "NoSuchMesh.rastermesh", 0x1234567812345678ULL));
	AssertFalse(pLoaded->ReadFile("Output" _FS_ "Mesh.rastermesh", 0x1234567812345679ULL));
	AssertSize(0, pLoaded->masVertices.NumElements());
	AssertTrue(pLoaded->ReadFile("Output" _FS_ "Mesh.rastermesh", 0x1234567812345678ULL));
	AssertSize(3, pLoaded->masVertices.NumElements());
	AssertSize(1, pLoaded->masOpaque.NumElements());
	AssertSize(1, pLoaded->masTransparent.NumElements());
	AssertInt(2, pLoaded->masVertices.Get(0)->sPosition.y);
	AssertIntHex((int32)0xFF112233, (int32)pLoaded->masOpaque.Get(0)->uiColour);
	AssertIntHex((int32)0x80445566, (int32)pLoaded->masTransparent.Get(0)->uiColour);
	AssertInt(100, pLoaded->msMax.x);
	AssertInt(2, (int32)pLoaded->muiFirstUnlit);
	cFileUtil.Delete("Output" _FS_ "Mesh.rastermesh");
}


//////////////////////////////////////////////////////////////////////////
//
// A file that's cut short, or longer than its header says, or whose header
// asks for more than is there, is refused and leaves the mesh as it was.
//
//////////////////////////////////////////////////////////////////////////
void TestRasterMeshFileDamaged(void)
{
	Ptr<CRasterMesh>	pRaster;
	Ptr<CRasterMesh>	pLoaded;
	CFileUtil			cFileUtil;
	CDiskFile			cFile;
	uint8				auiFile[1024];
	uint32				uiMany;
	lsize				uiLength;
	int					i;

	cFileUtil.TouchDir("Output");
	pRaster = OTMalloc<CRasterMesh>();
	TestRasterAddVertex(&pRaster, 1, 2, 3);
	TestRasterAddVertex(&pRaster, 100, 0, 0);
	TestRasterAddVertex(&pRaster, 0, 100, 0);
	TestRasterAddTriangle(&pRaster->masOpaque, 0, 1, 2, 0xFF112233);
	AssertTrue(pRaster->WriteFile("Output" _FS_ "Damaged.rastermesh", 5));

	cFile.Init("Output" _FS_ "Damaged.rastermesh");
	AssertTrue(cFile.Open(EFM_Read));
	uiLength = (lsize)cFile.Size();
	AssertTrue(uiLength + 1 < sizeof(auiFile));
	memset(auiFile, 0, sizeof(auiFile));
	AssertLong((int64)uiLength, (int64)cFile.Read(auiFile, 1, uiLength));
	cFile.Close();

	pLoaded = OTMalloc<CRasterMesh>();
	TestRasterAddVertex(&pLoaded, 7, 8, 9);
	for (i = 0; i < 3; i++)
	{
		AssertTrue(cFile.Open(EFM_Write_Replace));
		if (i == 2)
		{
			uiMany = 0xFFFFFFFF;
			memcpy(&auiFile[TEST_RASTER_FILE_NUM_VERTICES], &uiMany, sizeof(uiMany));
		}
		cFile.Write(auiFile, 1, (i == 0) ? uiLength - 1 : ((i == 1) ? uiLength + 1 : uiLength));
		cFile.Close();
		AssertFalse(pLoaded->ReadFile("Output" _FS_ "Damaged.rastermesh", 5));
		AssertSize(1, pLoaded->masVertices.NumElements());
		AssertInt(7, pLoaded->masVertices.Get(0)->sPosition.x);
		AssertSize(0, pLoaded->masOpaque.NumElements());
	}
	cFile.Kill();
	cFileUtil.Delete("Output" _FS_ "Damaged.rastermesh");
}


//////////////////////////////////////////////////////////////////////////
//
// Without the memory for one of its arrays, whichever it is, a mesh isn't
// read, and is empty; with it, it is.
//
//////////////////////////////////////////////////////////////////////////
void TestRasterMeshFileNoMemory(void)
{
	Ptr<CRasterMesh>		pRaster;
	Ptr<CRasterMesh>		pLoaded;
	CTestFailingAllocator	cFailing;
	CFileUtil				cFileUtil;
	int32					i;
	bool					bRead;

	cFileUtil.TouchDir("Output");
	pRaster = OTMalloc<CRasterMesh>();
	TestRasterAddVertex(&pRaster, 1, 2, 3);
	TestRasterAddVertex(&pRaster, 100, 0, 0);
	TestRasterAddVertex(&pRaster, 0, 100, 0);
	TestRasterAddTriangle(&pRaster->masOpaque, 0, 1, 2, 0xFF112233);
	TestRasterAddTriangle(&pRaster->masTransparent, 0, 2, 1, 0x80445566);
	pRaster->masUVs.Add()->Init(4, 5);
	AssertTrue(pRaster->WriteFile("Output" _FS_ "NoMemory.rastermesh", 6));

	cFailing.Init();
	pLoaded = OTMalloc<CRasterMesh>();
	pLoaded->masVertices.Init(&cFailing);
	pLoaded->masOpaque.Init(&cFailing);
	pLoaded->masTransparent.Init(&cFailing);
	pLoaded->masUVs.Init(&cFailing);
	bRead = false;
	for (i = 0; !bRead && (i < 10); i++)
	{
		cFailing.FailNever();
		cFailing.FailAfter(i);
		bRead = pLoaded->ReadFile("Output" _FS_ "NoMemory.rastermesh", 6);
		if (!bRead)
		{
			AssertSize(0, pLoaded->masVertices.NumElements());
			AssertSize(0, pLoaded->masOpaque.NumElements());
			AssertInt(0, cFailing.miAllocations);
		}
	}
	AssertTrue(bRead);
	AssertInt(5, i);  //Each of the four failed once.
	AssertSize(3, pLoaded->masVertices.NumElements());
	AssertIntHex((int32)0x80445566, (int32)pLoaded->masTransparent.Get(0)->uiColour);
	AssertInt(5, pLoaded->masUVs.Get(0)->y);
	pLoaded->Clear();
	AssertInt(0, cFailing.miAllocations);
	pLoaded = NULL;
	cFileUtil.Delete("Output" _FS_ "NoMemory.rastermesh");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestRasterMesh(void)
{
	BeginTests();

	DataIOInit();
	NumberInit();
	ObjectsInit();

	TestRasterMeshBuild();
	TestRasterMeshBuildUnlit();
	TestRasterMeshDifferentNormals();
	TestRasterMeshEmpty();
	TestRasterMeshBuildScaled();
	TestRasterMeshBuildRemovesDegenerate();
	TestRasterMeshRemoveDegenerate();
	TestRasterMeshRemoveDegenerateRuns();
	TestRasterMeshTwoSidedRuns();
	TestRasterMeshPadding();
	TestRasterMeshBuildTangents();
	TestRasterMeshFile();
	TestRasterMeshFileDamaged();
	TestRasterMeshFileNoMemory();

	ObjectsKill(false);
	NumberKill();
	DataIOKill();

	TestStatistics();
}

