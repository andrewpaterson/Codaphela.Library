#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/Codabase.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/SequenceFactory.h"
#include "StandardLib/Objects.h"
#include "StandardLib/ArrayObject.h"
#include "StandardLib/NamedObjectFile.h"
#include "SupportLib/Glyph.h"
#include "SupportLib/ImageCel.h"
#include "SupportLib/ImageCelMask.h"
#include "SupportLib/ImageCelTransparent.h"
#include "SupportLib/ImageReader.h"
#include "SupportLib/ImageDivider.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestImageCelCropBorders(void)
{
	CImageCel	cCel;

	Ptr<CImage> pcImage = ReadImage(LT_Persistent, "Input" _FS_ "cel1.png");
	cCel.Init(&pcImage);
	cCel.CropTransparentBorders();

	AssertInt((int32)24, cCel.GetSubImage()->GetFullWidth());
	AssertInt((int32)24, cCel.GetSubImage()->GetImageWidth());
	AssertInt((int32)24, cCel.GetSubImage()->GetFullHeight());
	AssertInt((int32)24, cCel.GetSubImage()->GetImageHeight());

	cCel.Kill();
	pcImage->Kill();

	pcImage = ReadImage(LT_Persistent, "Input" _FS_ "cel2.png");
	cCel.Init(&pcImage);
	cCel.CropTransparentBorders();

	AssertInt((int32)24, cCel.GetSubImage()->GetFullWidth());
	AssertInt((int32)21, cCel.GetSubImage()->GetImageWidth());
	AssertInt((int32)24, cCel.GetSubImage()->GetFullHeight());
	AssertInt((int32)18, cCel.GetSubImage()->GetImageHeight());
	AssertInt((int32)1, cCel.GetSubImage()->mcImageRect.msTopLeft.x);
	AssertInt((int32)3, cCel.GetSubImage()->mcImageRect.msTopLeft.y);

	cCel.Kill();
	pcImage->Kill();

	pcImage = ReadImage(LT_Persistent, "Input" _FS_ "cel3.png");
	cCel.Init(&pcImage);
	cCel.CropTransparentBorders();

	AssertInt((int32)24, cCel.GetSubImage()->GetFullWidth());
	AssertInt((int32)0, cCel.GetSubImage()->GetImageWidth());
	AssertInt((int32)24, cCel.GetSubImage()->GetFullHeight());
	AssertInt((int32)0, cCel.GetSubImage()->GetImageHeight());
	AssertBool(true, cCel.GetSubImage()->IsImageEmpty());

	cCel.Kill();
	pcImage->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestImageCelMaskCropBorders(void)
{
	CImageDivider	cDivider;
	CImageCelMask*	pcRect1;
	CImageCelMask*	pcRect2;

	Ptr<CImage> pcImage = ReadImage(LT_Persistent, "Input" _FS_ "cel4.png");
	Ptr<CImage> pcMask = OPMalloc<CImage>();

	cDivider.Init(LT_Persistent, &pcImage);
	cDivider.GenerateFromBorder(pcMask);
	
	AssertSize(2, cDivider.GetDestImageCels()->NumElements());
	pcRect1 = (CImageCelMask*)cDivider.GetDestImageCels()->UnsafeGetObject(0);
	pcRect2 = (CImageCelMask*)cDivider.GetDestImageCels()->UnsafeGetObject(1);
	AssertInt(1, pcRect1->GetMask());
	AssertInt(2, pcRect2->GetMask());

	AssertInt((int32)36, pcRect1->GetSubImage()->GetFullWidth());
	AssertInt((int32)28, pcRect1->GetSubImage()->GetImageWidth());
	AssertInt((int32)22, pcRect1->GetSubImage()->GetFullHeight());
	AssertInt((int32)18, pcRect1->GetSubImage()->GetImageHeight());

	AssertInt((int32)31, pcRect2->GetSubImage()->GetFullWidth());
	AssertInt((int32)25, pcRect2->GetSubImage()->GetImageWidth());
	AssertInt((int32)22, pcRect2->GetSubImage()->GetFullHeight());
	AssertInt((int32)11, pcRect2->GetSubImage()->GetImageHeight());

	cDivider.Kill();
	pcImage = NULL;
	pcMask = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestImageCelTransparentColourCropBorders(void)
{
	CImageCelTransparent	cCel;
	uint32					cBlack;

	cBlack = 0x5a000000;  //the 5a represents garbage.  Only the first three bytes are used.
	Ptr<CImage> pcImage = ReadImage(LT_Persistent, "Input" _FS_ "cel5.png");
	cCel.Init(&pcImage, (SImageColour*)&cBlack);
	cCel.CropTransparentBorders();

	AssertInt((int32)24, cCel.GetSubImage()->GetFullWidth());
	AssertInt((int32)18, cCel.GetSubImage()->GetImageWidth());
	AssertInt((int32)24, cCel.GetSubImage()->GetFullHeight());
	AssertInt((int32)19, cCel.GetSubImage()->GetImageHeight());
	AssertInt((int32)4, cCel.GetSubImage()->mcImageRect.msTopLeft.x);
	AssertInt((int32)2, cCel.GetSubImage()->mcImageRect.msTopLeft.y);

	cCel.Kill();
	pcImage->Kill();
}


#define IMAGE_CEL_SAVED_DIRECTORY	"Output" _FS_ "ImageCel" _FS_ "Saved"
#define IMAGE_CEL_SAVED_FILE		"Output" _FS_ "ImageCel" _FS_ "Cels"


//////////////////////////////////////////////////////////////////////////
//
// A cel with offsets and an alignment, a mask cel and a transparent cel
// of one image, and a glyph of the first, in an array named "Cels".
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CArrayObject> MakeSavedCels(CSubImage* pcSubImage)
{
	Ptr<CArrayObject>			pCels;
	Ptr<CImage>					pImage;
	Ptr<CImageCel>				pCel;
	Ptr<CImageCelMask>			pMasked;
	Ptr<CImageCelTransparent>	pTransparent;
	Ptr<CGlyph>					pGlyph;
	uint32						cBlack;

	cBlack = 0x5a000000;
	pImage = ReadImage(LT_Persistent, "Input" _FS_ "cel5.png");
	pCel = OPMalloc<CImageCel>(pImage, 1, 2, 10, 12, 3, 4, 5, 6, SUB_IMAGE_ALIGNMENT_RIGHT | SUB_IMAGE_ALIGNMENT_BOTTOM);
	pMasked = OPMalloc<CImageCelMask>(pImage, pImage, (uint16)2, true, 0, 0, 8, 8);
	pTransparent = OPMalloc<CImageCelTransparent>(pImage, (SImageColour*)&cBlack);
	pGlyph = OPMalloc<CGlyph>(pCel, (int16)7);
	*pcSubImage = *pCel->GetSubImage();

	pCels = OPNMalloc<CArrayObject>("Cels");
	pCels->Add(pCel);
	pCels->Add(pMasked);
	pCels->Add(pTransparent);
	pCels->Add(pGlyph);
	return pCels;
}


//////////////////////////////////////////////////////////////////////////
//
// The cels loaded are as they were saved, sharing their image, and the
// glyph's cel is the first of them.  The transparent cel still knows its
// colour: it crops as it did before it was saved.
//
//////////////////////////////////////////////////////////////////////////
static void AssertSavedCels(Ptr<CArrayObject> pCels, CSubImage* pcSubImage)
{
	Ptr<CImageCel>				pCel;
	Ptr<CImageCelMask>			pMasked;
	Ptr<CImageCelTransparent>	pTransparent;
	Ptr<CGlyph>					pGlyph;

	AssertTrue(pCels.IsNotNull());
	if (pCels.IsNull())
	{
		return;
	}
	AssertSize(4, pCels->NumElements());
	pCel = pCels->Get(0);
	pMasked = pCels->Get(1);
	pTransparent = pCels->Get(2);
	pGlyph = pCels->Get(3);
	AssertTrue(pCel.IsNotNull());
	AssertTrue(pMasked.IsNotNull());
	AssertTrue(pTransparent.IsNotNull());
	AssertTrue(pGlyph.IsNotNull());
	if (pCel.IsNull() || pMasked.IsNull() || pTransparent.IsNull() || pGlyph.IsNull() || pCel->GetSourceImage().IsNull())
	{
		return;
	}

	AssertMemory(pcSubImage, pCel->GetSubImage(), sizeof(CSubImage));
	AssertInt(24, pCel->GetSourceImage()->GetWidth());
	AssertPointer(pCel->GetSourceImage().Object(), pMasked->GetSourceImage().Object());
	AssertPointer(pCel->GetSourceImage().Object(), pTransparent->GetSourceImage().Object());

	AssertInt(2, pMasked->GetMask());
	AssertInt((int32)8, pMasked->GetSubImage()->GetImageWidth());

	AssertInt((int32)24, pTransparent->GetSubImage()->GetImageWidth());
	pTransparent->CropTransparentBorders();
	AssertInt((int32)18, pTransparent->GetSubImage()->GetImageWidth());
	AssertInt((int32)19, pTransparent->GetSubImage()->GetImageHeight());
	AssertInt((int32)4, pTransparent->GetSubImage()->mcImageRect.msTopLeft.x);
	AssertInt((int32)2, pTransparent->GetSubImage()->mcImageRect.msTopLeft.y);

	AssertInt(7, pGlyph->GetStep());
	AssertPointer(pCel.Object(), pGlyph->GetCel().Object());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddSavedCelConstructors(void)
{
	gcObjects.AddConstructor<CImage>();
	gcObjects.AddConstructor<CImageCel>();
	gcObjects.AddConstructor<CImageCelMask>();
	gcObjects.AddConstructor<CImageCelTransparent>();
	gcObjects.AddConstructor<CGlyph>();
}


//////////////////////////////////////////////////////////////////////////
//
// Cels and glyphs save what their fields hold, through a Codabase.
//
//////////////////////////////////////////////////////////////////////////
void TestImageCelSaveDatabase(void)
{
	CFileUtil			cFileUtil;
	CCodabase*			pcDatabase;
	CSequence*			pcSequence;
	Ptr<CArrayObject>	pCels;
	CSubImage			cSubImage;

	cFileUtil.RemoveDir(IMAGE_CEL_SAVED_DIRECTORY);
	AssertTrue(cFileUtil.TouchDir(IMAGE_CEL_SAVED_DIRECTORY));
	pcSequence = CSequenceFactory::Create(IMAGE_CEL_SAVED_DIRECTORY, DS_No);
	pcDatabase = CCodabaseFactory::Create(IMAGE_CEL_SAVED_DIRECTORY, IWT_No, DS_No);
	AssertTrue(pcDatabase->Open());

	ObjectsInit(pcDatabase, pcSequence);
	AddSavedCelConstructors();
	pCels = MakeSavedCels(&cSubImage);
	ORoot()->Add(pCels);
	AssertTrue(ObjectsFlush());
	AssertTrue(pcDatabase->Contains("Cels"));
	pCels = NULL;
	ObjectsKill(false);

	ObjectsInit(pcDatabase, pcSequence);
	AddSavedCelConstructors();
	pCels = gcObjects.Get<CArrayObject>("Cels");
	AssertSavedCels(pCels, &cSubImage);
	pCels = NULL;
	ObjectsKill(false);

	AssertTrue(pcDatabase->Close());
	SafeKill(pcDatabase);
	SafeKill(pcSequence);
	cFileUtil.RemoveDir(IMAGE_CEL_SAVED_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// The same through a named object file, plain and with descriptions.
//
//////////////////////////////////////////////////////////////////////////
void TestImageCelSaveFile(bool bDescribed)
{
	CFileUtil			cFileUtil;
	Ptr<CArrayObject>	pCels;
	CSubImage			cSubImage;
	bool				bReadDescribed;

	cFileUtil.TouchDir("Output" _FS_ "ImageCel");
	ObjectsInit();
	AddSavedCelConstructors();
	pCels = MakeSavedCels(&cSubImage);
	AssertTrue(WriteNamedObjectFile(pCels.BaseObject(), IMAGE_CEL_SAVED_FILE, bDescribed));
	pCels = NULL;
	ObjectsKill(false);

	ObjectsInit();
	AddSavedCelConstructors();
	bReadDescribed = !bDescribed;
	pCels = ReadNamedObjectFile(IMAGE_CEL_SAVED_FILE, "Cels", &bReadDescribed);
	AssertBool(bDescribed, bReadDescribed);
	AssertSavedCels(pCels, &cSubImage);
	pCels = NULL;
	ObjectsKill(false);

	cFileUtil.RemoveDir("Output" _FS_ "ImageCel");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestImageCel(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();

	TestImageCelCropBorders();
	TestImageCelMaskCropBorders();
	TestImageCelTransparentColourCropBorders();

	ObjectsKill(false);

	TestImageCelSaveDatabase();
	TestImageCelSaveFile(false);
	TestImageCelSaveFile(true);
	DataIOKill();

	TestStatistics();
}

