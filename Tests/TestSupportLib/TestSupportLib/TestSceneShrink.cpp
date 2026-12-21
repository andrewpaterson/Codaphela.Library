#include <math.h>
#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Mesh.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/MaterialImage.h"
#include "SupportLib/SceneShrink.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// A mesh's share of the faces: in proportion, at least one face, and its
// own faces when there are none to share (HCP65CleanupPlan1 V6 and V7:
// DRGShrink divided by a total of 0, and gave a small mesh a target of
// 0).
//
//////////////////////////////////////////////////////////////////////////
void TestSceneShrinkShare(void)
{
	AssertInt(250, ShrinkMeshShare(1000, 500, 2000));
	AssertInt(500, ShrinkMeshShare(2000, 500, 2000));
	AssertInt(1, ShrinkMeshShare(100, 3, 1000));
	AssertInt(1, ShrinkMeshShare(1, 1, 2));
	AssertInt(0, ShrinkMeshShare(100, 0, 0));
}


//////////////////////////////////////////////////////////////////////////
//
// A curved grid of iCells x iCells squares, two faces each.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMesh> TestSceneShrinkCurve(int iCells)
{
	Ptr<CMesh>	pMesh;
	int			x;
	int			y;
	int			iRow;

	pMesh = OPMalloc<CMesh>();
	iRow = iCells + 1;
	for (y = 0; y <= iCells; y++)
	{
		for (x = 0; x <= iCells; x++)
		{
			pMesh->AddCorner((float32)x, (float32)y, sinf((float32)x * 0.5f) * cosf((float32)y * 0.4f) * 2.0f);
		}
	}
	for (y = 0; y < iCells; y++)
	{
		for (x = 0; x < iCells; x++)
		{
			pMesh->AddFace(y * iRow + x, y * iRow + x + 1, y * iRow + x + iRow + 1);
			pMesh->AddFace(y * iRow + x, y * iRow + x + iRow + 1, y * iRow + x + iRow);
		}
	}
	return pMesh;
}


//////////////////////////////////////////////////////////////////////////
//
// A mesh reduced to a quarter of its faces gets there, and is the
// editor's mesh after; one at its count already is left as it is.
//
//////////////////////////////////////////////////////////////////////////
void TestSceneShrinkMesh(void)
{
	Ptr<CMeshEditor>	pEditor;
	SMeshShrink			sShrink;

	pEditor = OPMalloc<CMeshEditor>(TestSceneShrinkCurve(12));
	ORoot()->Add(pEditor);
	AssertInt(288, pEditor->mpMesh->NumFaces());

	AssertTrue(ShrinkMeshToFaces(pEditor, 288, 1.0f, &sShrink));
	AssertInt(288, sShrink.iFacesBefore);
	AssertInt(288, sShrink.iFacesAfter);
	AssertInt(288, pEditor->mpMesh->NumFaces());

	AssertTrue(ShrinkMeshToFaces(pEditor, 72, 1.0f, &sShrink));
	AssertInt(288, sShrink.iFacesBefore);
	AssertTrue(sShrink.iFacesAfter <= 72);
	AssertTrue(sShrink.iFacesAfter > 0);
	AssertTrue(sShrink.fError > 0.0f);
	AssertFloat(12.0f, sShrink.fSize, 3);
	AssertInt(sShrink.iFacesAfter, pEditor->mpMesh->NumFaces());
	AssertInt(sShrink.iFacesAfter, pEditor->GetOutput()->NumFaces());

	ORoot()->Remove(pEditor);
	pEditor = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// An image made no more than a size across or down keeps its shape, and
// its levels are made again only if it had them; one small enough
// already is left.
//
//////////////////////////////////////////////////////////////////////////
void TestSceneShrinkImage(void)
{
	Ptr<CMaterialImage>	pImage;
	Ptr<CImage>			pSmall;

	pImage = OPMalloc<CMaterialImage>();
	ORoot()->Add(pImage);
	pImage->mpImage = OPMalloc<CImage>(64, 32, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
	AssertTrue(ShrinkMaterialImage(LT_Persistent, &pImage, 16));
	AssertInt(16, (int)pImage->mpImage->GetWidth());
	AssertInt(8, (int)pImage->mpImage->GetHeight());
	AssertSize(0, pImage->mapLevels.NumElements());

	pSmall = pImage->mpImage;
	AssertFalse(ShrinkMaterialImage(LT_Persistent, &pImage, 16));
	AssertTrue(pSmall == pImage->mpImage);

	pImage->mpImage = OPMalloc<CImage>(20, 40, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
	pImage->mapLevels.Add(OPMalloc<CImage>(10, 20, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP));
	AssertTrue(ShrinkMaterialImage(LT_Persistent, &pImage, 8));
	AssertInt(4, (int)pImage->mpImage->GetWidth());
	AssertInt(8, (int)pImage->mpImage->GetHeight());
	AssertSize(3, pImage->mapLevels.NumElements());
	AssertInt(2, (int)pImage->mapLevels.Get(0)->GetWidth());
	AssertInt(4, (int)pImage->mapLevels.Get(0)->GetHeight());
	AssertInt(1, (int)pImage->mapLevels.Get(2)->GetWidth());
	AssertInt(1, (int)pImage->mapLevels.Get(2)->GetHeight());

	pSmall = NULL;
	ORoot()->Remove(pImage);
	pImage = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSceneShrink(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();

	TestSceneShrinkShare();
	TestSceneShrinkMesh();
	TestSceneShrinkImage();

	ObjectsFlush();
	ObjectsKill();
	DataIOKill();

	TestStatistics();
}
