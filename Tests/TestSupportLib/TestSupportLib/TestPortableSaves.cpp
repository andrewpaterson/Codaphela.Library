#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/NaiveFile.h"
#include "StandardLib/ArrayObject.h"
#include "StandardLib/NamedObjectFile.h"
#include "StandardLib/ObjectSchema.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Image.h"
#include "SupportLib/Mesh.h"
#include "SupportLib/MeshModifierStack.h"
#include "SupportLib/MeshUnwrap.h"
#include "SupportLib/VirtualTexture.h"
#include "TestLib/Assert.h"


//A file written by a 64 bit build and kept, of the objects that save a collection of ints, or of structs of ints or
//sizes: a mesh and its details, an unwrap, a modifier stack, a virtual texture and an image's channels.
#define TEST_PORTABLE_SAVES_OUTPUT	"Output" _FS_ "PortableSaves"
#define TEST_PORTABLE_SAVES_WRITTEN	"Output" _FS_ "PortableSaves" _FS_ "Saves"
#define TEST_PORTABLE_SAVES_PATCHED	"Output" _FS_ "PortableSaves" _FS_ "Patched"
#define TEST_PORTABLE_SAVES_KEPT	"Input" _FS_ "PortableSaves" _FS_ "Saves"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestPortableSavesConstructors(void)
{
	gcObjects.AddConstructor<CImage>();
	gcObjects.AddConstructor<CMaterial>();
	gcObjects.AddConstructor<CMesh>();
	gcObjects.AddConstructor<CMeshModifierStack>();
	gcObjects.AddConstructor<CMeshUnwrap>();
	gcObjects.AddConstructor<CVirtualTexture>();
}


//////////////////////////////////////////////////////////////////////////
//
// A square of two faces, flat, so that every build works out the same
// normals for it.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMesh> TestPortableSavesMesh(void)
{
	Ptr<CMesh>		pMesh;
	Ptr<CMaterial>	pMaterial;
	CMeshUVLayer*	pcLayer;
	uint32			auiColours[3];

	pMesh = OPMalloc<CMesh>();
	pMesh->mcNormals.mbInUse = true;
	pMesh->mcUVs.mbInUse = true;
	pMesh->mcMaterials.mbInUse = true;
	pMesh->mcColours.mbInUse = true;

	pMaterial = OPMalloc<CMaterial>();
	pMaterial->mszName.Set("Paint");
	pMesh->mcMaterials.mapMaterials.Add(pMaterial);

	pMesh->AddCorner(0.0f, 0.0f, 0.0f);
	pMesh->AddCorner(1.0f, 0.0f, 0.0f);
	pMesh->AddCorner(1.0f, 1.0f, 0.0f);
	pMesh->AddCorner(0.0f, 1.0f, 0.0f);
	pMesh->AddFace(0, 1, 2);
	pMesh->AddFace(0, 2, 3);
	pMesh->SetFaceName(1, 32767);

	pMesh->AddUV(0.0f, 0.0f);
	pMesh->AddUV(1.0f, 0.0f);
	pMesh->AddUV(1.0f, 1.0f);
	pMesh->AddUV(0.0f, 1.0f);
	pcLayer = pMesh->mcUVs.mcLayers.Get(0);
	pcLayer->miLayoutWidth = 512;
	pcLayer->miLayoutHeight = 256;
	pcLayer->mcFaces.Get(0)->aiUVs[0] = 0;
	pcLayer->mcFaces.Get(0)->aiUVs[1] = 1;
	pcLayer->mcFaces.Get(0)->aiUVs[2] = 2;
	pcLayer->mcFaces.Get(1)->aiUVs[0] = -1;

	auiColours[0] = 0xFF0000FFUL;
	auiColours[1] = 0xFF00FF00UL;
	auiColours[2] = 0xFFFF0000UL;
	pMesh->mcColours.mcColours.Add(auiColours, 3);
	pMesh->mcColours.mcFaces.Get(0)->aiCornerColours[0] = 2;
	pMesh->mcColours.mcFaces.Get(0)->aiCornerColours[1] = 1;
	pMesh->mcColours.mcFaces.Get(0)->aiCornerColours[2] = 0;

	pMesh->mcMaterials.mcFaces.SetValue(1, 7);
	return pMesh;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CArrayObject> TestPortableSavesMake(void)
{
	Ptr<CArrayObject>		pSaves;
	Ptr<CMesh>				pMesh;
	Ptr<CMeshModifierStack>	pStack;
	Ptr<CMeshUnwrap>		pUnwrap;
	Ptr<CVirtualTexture>	pTexture;
	Ptr<CImage>				pImage;
	char*					pcPixels;
	lsize					i;

	pSaves = OPNMalloc<CArrayObject>("Saves");
	ORoot()->Add(pSaves);
	pMesh = TestPortableSavesMesh();
	pSaves->Add(pMesh);

	pStack = OPMalloc<CMeshModifierStack>();
	pSaves->Add(pStack);
	pUnwrap = pStack->AddModifier<CMeshUnwrap>(1.0f);
	pStack->AddModifier<CMeshUnwrap>(2.0f);
	pStack->SetAlwaysShown(0, true);
	pStack->SetEnabled(1, false);
	pUnwrap->maiChartRects.Add(0);
	pUnwrap->maiChartRects.Add(-32767 - 1);
	pUnwrap->maiChartRects.Add(32767);
	pUnwrap->maiChartRects.Add(64);

	pTexture = OPMalloc<CVirtualTexture>();
	pTexture->maiPlaces.Add(120);
	pTexture->maiPlaces.Add(240);
	pSaves->Add(pTexture);

	pImage = OPMalloc<CImage>(3, 2, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
	pcPixels = (char*)pImage->GetData();
	for (i = 0; i < pImage->GetByteSize(); i++)
	{
		pcPixels[i] = (char)(i * 5);
	}
	pImage->muiChangeStamp = 1;  //It counts the images changed in the run so far.
	pSaves->Add(pImage);
	return pSaves;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestPortableSavesCheckMesh(Ptr<CMesh> pMesh)
{
	CMeshUVLayer*	pcLayer;
	int*			paiCorners;

	AssertTrue(pMesh.IsNotNull());
	if (pMesh.IsNull())
	{
		return;
	}
	AssertInt(4, pMesh->NumCorners());
	AssertInt(2, pMesh->NumFaces());
	paiCorners = pMesh->GetFaceCorners(1);
	AssertInt(0, paiCorners[0]);
	AssertInt(2, paiCorners[1]);
	AssertInt(3, paiCorners[2]);

	AssertSize(1, pMesh->mcUVs.mcLayers.NumElements());
	pcLayer = pMesh->mcUVs.mcLayers.Get(0);
	AssertInt(512, pcLayer->miLayoutWidth);
	AssertInt(256, pcLayer->miLayoutHeight);
	AssertInt(2, pcLayer->mcFaces.Get(0)->aiUVs[2]);
	AssertInt(-1, pcLayer->mcFaces.Get(1)->aiUVs[0]);

	AssertTrue(pMesh->mcNormals.mcFaces.NumElements() == 2);
	AssertTrue(pMesh->mcColours.mcFaces.NumElements() == 2);
	AssertInt(2, pMesh->mcColours.mcFaces.Get(0)->aiCornerColours[0]);
	AssertTrue(pMesh->mcColours.mcColours.GetValue(2) == 0xFFFF0000UL);

	AssertTrue(pMesh->mcMaterials.mcFaces.NumElements() == 2);
	AssertInt(7, pMesh->mcMaterials.mcFaces.GetValue(1));
	AssertString("Paint", pMesh->mcMaterials.mapMaterials.Get(0)->mszName.Text());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestPortableSavesCheck(Ptr<CArrayObject> pSaves)
{
	Ptr<CMesh>				pMesh;
	Ptr<CMeshModifierStack>	pStack;
	Ptr<CMeshUnwrap>		pUnwrap;
	Ptr<CVirtualTexture>	pTexture;
	Ptr<CImage>				pImage;
	char*					pcPixels;

	AssertTrue(pSaves.IsNotNull());
	if (pSaves.IsNull())
	{
		return;
	}
	AssertSize(4, pSaves->NumElements());

	pMesh = pSaves->Get(0);
	TestPortableSavesCheckMesh(pMesh);

	pStack = pSaves->Get(1);
	AssertInt(2, pStack->NumModifiers());
	AssertTrue(pStack->IsEnabled(0));
	AssertTrue(pStack->IsAlwaysShown(0));
	AssertFalse(pStack->IsEnabled(1));
	AssertFalse(pStack->IsAlwaysShown(1));

	pUnwrap = pStack->GetModifier<CMeshUnwrap>();
	AssertSize(4, pUnwrap->maiChartRects.NumElements());
	AssertInt(-32767 - 1, pUnwrap->maiChartRects.GetValue(1));
	AssertInt(32767, pUnwrap->maiChartRects.GetValue(2));

	pTexture = pSaves->Get(2);
	AssertSize(2, pTexture->maiPlaces.NumElements());
	AssertInt(240, pTexture->maiPlaces.GetValue(1));

	pImage = pSaves->Get(3);
	AssertTrue(pImage->GetByteSize() == 18);
	AssertSize(3, pImage->GetPixelByteStride());
	pcPixels = (char*)pImage->GetData();
	AssertInt(85, (int)(uint8)pcPixels[17]);
}


//////////////////////////////////////////////////////////////////////////
//
// Where the writing build's sizes are in the schema of the file in
// pcFile, the first three uint32s 4, 8 and 8 after the schema's magic;
// -1 if they aren't there.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: a 65 suite makes each test file a program of its own, so it holds what it needs.
static int64 TestPortableSavesFindSizes(CNaiveFile* pcFile)
{
	char*	pc;
	lsize	uiSize;
	lsize	i;
	int32	iMagic;
	uint32	auiSizes[3];
	bool	bSchema;

	pc = (char*)pcFile->Get();
	uiSize = (lsize)pcFile->Size();
	iMagic = OBJECT_SCHEMA;
	auiSizes[0] = 4;
	auiSizes[1] = 8;
	auiSizes[2] = 8;
	bSchema = false;
	for (i = 0; i + sizeof(auiSizes) <= uiSize; i++)
	{
		if (!bSchema)
		{
			bSchema = memcmp(&pc[i], &iMagic, sizeof(iMagic)) == 0;
		}
		else if (memcmp(&pc[i], auiSizes, sizeof(auiSizes)) == 0)
		{
			return (int64)i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Every build writes the kept file, byte for byte but for its own sizes
// in the schema, and reads it, through a copy with those put in.
//
//////////////////////////////////////////////////////////////////////////
void TestPortableSavesFile(void)
{
	CFileUtil			cFileUtil;
	Ptr<CArrayObject>	pSaves;
	CNaiveFile			cKept;
	CNaiveFile			cWritten;
	int64				iSizes;
	uint32				auiSizes[3];
	char*				pcSizes;
	bool				bRefused;

	cFileUtil.RemoveDir(TEST_PORTABLE_SAVES_OUTPUT);
	AssertTrue(cFileUtil.TouchDir(TEST_PORTABLE_SAVES_OUTPUT));

	ObjectsInit();
	TestPortableSavesConstructors();
	pSaves = TestPortableSavesMake();
	AssertTrue(WriteNamedObjectFile(pSaves.BaseObject(), TEST_PORTABLE_SAVES_WRITTEN));
	pSaves = NULL;
	ObjectsFlush();
	ObjectsKill();

	AssertTrue(cKept.Init()->Read(TEST_PORTABLE_SAVES_KEPT "." OBJECT_FILE_EXTENSION));
	AssertTrue(cWritten.Init()->Read(TEST_PORTABLE_SAVES_WRITTEN "." OBJECT_FILE_EXTENSION));
	AssertLong(cKept.Size(), cWritten.Size());
	iSizes = TestPortableSavesFindSizes(&cKept);
	AssertTrue(iSizes > 0);
	if ((cKept.Size() == cWritten.Size()) && (iSizes > 0))
	{
		pcSizes = &((char*)cWritten.Get())[iSizes];
		memcpy(auiSizes, pcSizes, sizeof(auiSizes));
		memcpy(pcSizes, &((char*)cKept.Get())[iSizes], sizeof(auiSizes));
		AssertMemory(cKept.Get(), cWritten.Get(), (size)cKept.Size());
		memcpy(&((char*)cKept.Get())[iSizes], auiSizes, sizeof(auiSizes));
		AssertTrue(cKept.Write(TEST_PORTABLE_SAVES_PATCHED "." OBJECT_FILE_EXTENSION));
	}
	cWritten.Kill();
	cKept.Kill();

	ObjectsInit();
	TestPortableSavesConstructors();
	bRefused = true;
	pSaves = ReadNamedObjectFile(TEST_PORTABLE_SAVES_PATCHED, "Saves", &bRefused);
	AssertFalse(bRefused);
	TestPortableSavesCheck(pSaves);
	pSaves = NULL;
	ObjectsFlush();
	ObjectsKill();

	cFileUtil.RemoveDir(TEST_PORTABLE_SAVES_OUTPUT);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPortableSaves(void)
{
	BeginTests();

	DataIOInit();

	TestPortableSavesFile();

	DataIOKill();

	TestStatistics();
}

