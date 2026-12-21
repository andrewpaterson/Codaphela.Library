#include "BaseLib/NaiveFile.h"
#include "BaseLib/PointerRemapper.h"
#include <string.h>
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/Logger.h"
#include "StandardLib/Unknowns.h"
#include "StandardLib/Objects.h"
#include "StandardLib/Array.h"
#include "SupportLib/Image.h"
#include "SupportLib/ImageReader.h"
#include "SupportLib/ImageAccessorCreator.h"
#include "SupportLib/ImageModifierDrawBox.h"
#include "SupportLib/ImageCopier.h"
#include "SupportLib/ImageWriter.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertFile.h"
#include "TestReadImage.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> ReallocateImageAndReturn(Ptr<CImage> pImage)
{
	Ptr<CImage>	pNewImage;

	pNewImage = OPMalloc<CImage>(pImage);
	pNewImage->White();
	return pNewImage;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CArray<CImage>> SomethingWeirdIsGoingOn(void)
{
	Ptr<CImage>				pImage;
	Ptr<CArray<CImage>>		pArray;

	pArray = OPMalloc<CArray<CImage>>();
	pImage = OPMalloc<CImage>(3, 2, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, IMAGE_OPACITY, CHANNEL_STOP);
	pImage->Black();

	pImage = ReallocateImageAndReturn(pImage);

	pArray->Add(pImage);

	return pArray;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestImagePassOnstack(void)
{
	ObjectsInit();
	{
		Ptr<CRoot>				pRoot;
		Ptr<CArray<CImage>>		pArray;
		Ptr<CImage>				pImage;
		uint32*					piData;

		pRoot = ORoot();
		pArray = SomethingWeirdIsGoingOn();
		pRoot->Add(pArray);

		pImage = pArray->Get(0);
		AssertSize(3, pImage->GetWidth());
		AssertSize(2, pImage->GetHeight());

		piData = (uint32*)pImage->GetData();
		AssertInt(0xffffffff, *piData);

		pArray = NULL;
		pRoot->RemoveAll();
	}
	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestImageKillChannels(void)
{
	ObjectsInit();
	{
		CChannels* pcChannelsSource;
		CChannels* pcChannelsDest;

		AssertSize(0, gcObjects.NumMemoryIndexes());

		Ptr<CImage> pImageSource = OPMalloc<CImage>(3, 2, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
		pImageSource->Black();
		Ptr<CImage> pImageDest = OPMalloc<CImage>(3, 2, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
		pImageDest->Black();

		AssertSize(2, gcObjects.NumMemoryIndexes());

		pcChannelsSource = &pImageSource->mcChannels;
		pcChannelsDest = &pImageDest->mcChannels;

		AssertSize(6, pcChannelsSource->GetSize());
		AssertSize(2, pImageSource.NumEmbedded());  //Two because the Image is considered to be embedded in itself along with the Channels.
		pImageSource = NULL;
		AssertSize(0, pImageSource.NumEmbedded());

		AssertSize(6, pcChannelsDest->GetSize());
		AssertSize(2, pImageDest.NumEmbedded());
		pImageDest = NULL;
		AssertSize(0, pImageDest.NumEmbedded());

		AssertSize(0, gcObjects.NumMemoryIndexes());
	}
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestImageCopier(void)
{
	ObjectsInit();
	{
		CImage						cImageDest;
		CImageModifierDrawBox		cBox;
		CImage						cImageSource;
		char						szSourceRGB[18] = "ABCDEFGHIJKLMNOPQ";
		char						szSourceRB[12] = "ACDFGIJLMOP";
		char						szSourceR2G2B2[36] = "AaBbCcDdEeFfGgHhIiJjKkLlMmNnOoPpQqR";
		char*						pcData;
		bool						bResult;
		char						szDestSameType[18] = "BACEDFHGIKJLNMOQP";
		char						szDestRGBMissingType[18] = "A\0CD\0FG\0IJ\0LM\0OP\0";
		char						szDestRGMissingType[13] = "ABDEGHJKMNPQ";
		char						szDestRGBDifferentType[36] = "AABBCCDDEEFFGGHHIIJJKKLLMMNNOOPPQQ";
		char						szDestRGBDifferentType2[18] = "abcdefghijklmnopq";
		CImageColourRGB				cRGB;
		CChannels*					pcChannelsSource;
		CChannels*					pcChannelsDest;

		//Same format, Same types ------------------------------------------
		cImageDest.Init(3, 2, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
		pcChannelsDest = &cImageDest.mcChannels;
		cImageDest.Black();

		cImageSource.Init(3, 2, szSourceRGB, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
		pcChannelsSource = &cImageSource.mcChannels;

		bResult = cImageSource.IsSameFormat(&cImageDest);
		AssertTrue(bResult);

		CImageCopier::Copy(&cImageSource, &cImageDest, 0, 0, NULL);
		pcData = (char*)cImageDest.GetData();
		AssertString(szSourceRGB, pcData);

		AssertSize(0, gcObjects.NumMemoryIndexes());

		AssertSize(6, pcChannelsSource->GetSize());
		AssertSize(2, cImageSource.NumEmbedded());
		cImageSource.Kill();
		AssertSize(0, pcChannelsSource->GetSize());
		AssertSize(6, pcChannelsDest->GetSize());
		AssertSize(2, cImageDest.NumEmbedded());
		cImageDest.Kill();
		AssertSize(0, pcChannelsDest->GetSize());
		AssertSize(0, gcObjects.NumMemoryIndexes());

		//Different format, Same types ------------------------------------------
		cImageDest.Init(3, 2, PT_uint8, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
		pcChannelsDest = &cImageDest.mcChannels;
		cImageDest.Black();

		cImageSource.Init(3, 2, szSourceRGB, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
		pcChannelsSource = &cImageSource.mcChannels;

		bResult = cImageSource.IsSameFormat(&cImageDest);
		AssertBool(false, bResult);

		CImageCopier::Copy(&cImageSource, &cImageDest, 0, 0, NULL);
		pcData = (char*)cImageDest.GetData();
		AssertString(szDestSameType, pcData);

		AssertSize(6, pcChannelsSource->GetSize());
		AssertSize(2, cImageSource.NumEmbedded());
		cImageSource.Kill();
		AssertSize(0, pcChannelsSource->GetSize());
		AssertSize(6, pcChannelsDest->GetSize());
		AssertSize(2, cImageDest.NumEmbedded());
		cImageDest.Kill();
		AssertSize(0, pcChannelsDest->GetSize());

		//Different format, Missing source types ------------------------------------------
		cImageDest.Init(3, 2, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
		pcChannelsDest = &cImageDest.mcChannels;

		cRGB.Init(0, 0, 0);
		cBox.Init(NULL, &cRGB);
		cBox.Modify(LT_Persistent, &cImageDest);
		cBox.Kill();

		cImageSource.Init(3, 2, szSourceRB, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
		pcChannelsSource = &cImageSource.mcChannels;

		bResult = cImageSource.IsSameFormat(&cImageDest);
		AssertBool(false, bResult);

		CImageCopier::Copy(&cImageSource, &cImageDest, 0, 0, NULL);
		pcData = (char*)cImageDest.GetData();
		AssertMemory(szDestRGBMissingType, pcData, 18);

		cImageSource.Kill();
		cImageDest.Kill();

		//Different format, Missing dest types ------------------------------------------
		cImageDest.Init(3, 2, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, CHANNEL_STOP);
		pcChannelsDest = &cImageDest.mcChannels;
		cImageDest.Black();

		cImageSource.Init(3, 2, szSourceRGB, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
		pcChannelsSource = &cImageSource.mcChannels;

		bResult = cImageSource.IsSameFormat(&cImageDest);
		AssertBool(false, bResult);

		CImageCopier::Copy(&cImageSource, &cImageDest, 0, 0 , NULL);
		pcData = (char*)cImageDest.GetData();
		AssertMemory(szDestRGMissingType, pcData, 12);

		cImageSource.Kill();
		cImageDest.Kill();

		//Different types ------------------------------------------
		cImageDest.Init(3, 2, PT_uint16, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
		pcChannelsDest = &cImageDest.mcChannels;
		cImageDest.Black();
		AssertSize(3*2 * 3*2, cImageDest.GetByteSize());

		cImageSource.Init(3, 2, szSourceRGB, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
		pcChannelsSource = &cImageSource.mcChannels;

		bResult = cImageSource.IsSameFormat(&cImageDest);
		AssertBool(false, bResult);

		CImageCopier::Copy(&cImageSource, &cImageDest, 0, 0, NULL);
		pcData = (char*)cImageDest.GetData();
		AssertString(szDestRGBDifferentType, pcData);

		cImageSource.Kill();
		cImageDest.Kill();

		//Different types ------------------------------------------
		cImageDest.Init(3, 2, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
		pcChannelsDest = &cImageDest.mcChannels;
		cImageDest.Black();
		AssertSize(3*2 * 3, cImageDest.GetByteSize());

		cImageSource.Init(3, 2, szSourceR2G2B2, PT_uint16, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
		pcChannelsSource = &cImageSource.mcChannels;

		bResult = cImageSource.IsSameFormat(&cImageDest);
		AssertBool(false, bResult);

		CImageCopier::Copy(&cImageSource, &cImageDest, 0, 0, NULL);
		pcData = (char*)cImageDest.GetData();

		AssertString(szDestRGBDifferentType2, pcData);

		cImageSource.Kill();
		cImageDest.Kill();
	}
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
// The copier over pairs of layouts: an image of the source's channels is
// copied into one of the dest's, and every byte of the dest must be what
// copying a pixel at a time through the two images' accessors gives
// (TestImageCopierPixels, which is how CImageCopier copies when no faster
// way is right).  Each pair says how the copier must copy it: a pixel at a
// time, rows by the byte map, or rows of whole pixels.
//
//////////////////////////////////////////////////////////////////////////
struct STestCopierChannel
{
	size			iChannel;
	EPrimitiveType	eType;
	bool			bReverse;
};


enum ETestCopierWay
{
	TCW_Pixels,
	TCW_MappedRows,
	TCW_WholeRows,
};


#define TEST_COPIER_SOURCE_WIDTH	5
#define TEST_COPIER_SOURCE_HEIGHT	4
#define TEST_COPIER_DEST_WIDTH		7
#define TEST_COPIER_DEST_HEIGHT		6


//////////////////////////////////////////////////////////////////////////
//
// An image of the channels, each byte of it its index times 37 and the
// seed.
//
//////////////////////////////////////////////////////////////////////////
static void TestImageCopierInit(CImage* pcImage, uint32 uiWidth, uint32 uiHeight, const STestCopierChannel* pasChannels, size uiNumChannels, uint8 uiSeed)
{
	size	i;
	lsize	uiByte;
	lsize	uiByteSize;
	uint8*	puiData;

	pcImage->Init();
	pcImage->BeginChange();
	for (i = 0; i < uiNumChannels; i++)
	{
		pcImage->AddChannel(pasChannels[i].iChannel, pasChannels[i].eType, pasChannels[i].bReverse);
	}
	pcImage->SetSize(uiWidth, uiHeight);
	AssertTrue(pcImage->EndChange());

	uiByteSize = pcImage->GetByteSize();
	puiData = (uint8*)pcImage->GetData();
	for (uiByte = 0; uiByte < uiByteSize; uiByte++)
	{
		puiData[uiByte] = (uint8)(uiByte * 37 + uiSeed);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The copy a pixel at a time: the source's channels that the dest has,
// read in the dest's types, set in the dest.
//
//////////////////////////////////////////////////////////////////////////
static void TestImageCopierPixels(CImage* pcSource, CImage* pcDest, int iDestX, int iDestY, int iSourceX1, int iSourceY1, int iSourceX2, int iSourceY2)
{
	CImageAccessorCreator	cCreator;
	CImageAccessor*			pcSourceAccessor;
	CImageAccessor*			pcDestAccessor;
	SImageCopy				sCopy;
	uint32					isx;
	uint32					isy;

	cCreator.InitToRead(pcSource);
	cCreator.AddAccess(pcDest);
	pcSourceAccessor = cCreator.CreateAndKill();
	pcDestAccessor = NULL;
	if (pcSourceAccessor)
	{
		cCreator.Init(pcDest);
		cCreator.AddAccess(pcSourceAccessor);
		pcDestAccessor = cCreator.CreateAndKill();
	}

	sCopy.Init(iDestX, iDestY, iSourceX1, iSourceY1, iSourceX2, iSourceY2, pcDest->GetImageWidth(), pcDest->GetImageHeight());
	if (pcSourceAccessor && pcDestAccessor && !pcDestAccessor->IsEmpty() && sCopy.bValid)
	{
		for (isy = sCopy.uiSourceY1; isy < sCopy.uiSourceY2; isy++)
		{
			for (isx = sCopy.uiSourceX1; isx < sCopy.uiSourceX2; isx++)
			{
				pcDestAccessor->Set(sCopy.uiDestX + isx - sCopy.uiSourceX1, sCopy.uiDestY + isy - sCopy.uiSourceY1, pcSourceAccessor->Get(isx, isy));
			}
		}
	}

	if (pcDestAccessor)
	{
		pcDestAccessor->Kill();
	}
	if (pcSourceAccessor)
	{
		pcSourceAccessor->Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One pair of layouts and one rectangle: the copier's dest against the
// pixel at a time one, which started the same.
//
//////////////////////////////////////////////////////////////////////////
static void TestImageCopierRect(const STestCopierChannel* pasSource, size uiNumSource, const STestCopierChannel* pasDest, size uiNumDest, ETestCopierWay eWay, int iDestX, int iDestY, int iSourceX1, int iSourceY1, int iSourceX2, int iSourceY2)
{
	CImage			cSource;
	CImage			cExpected;
	CImage			cDest;
	CImageCopier	cCopier;

	TestImageCopierInit(&cSource, TEST_COPIER_SOURCE_WIDTH, TEST_COPIER_SOURCE_HEIGHT, pasSource, uiNumSource, 11);
	TestImageCopierInit(&cExpected, TEST_COPIER_DEST_WIDTH, TEST_COPIER_DEST_HEIGHT, pasDest, uiNumDest, 201);
	TestImageCopierInit(&cDest, TEST_COPIER_DEST_WIDTH, TEST_COPIER_DEST_HEIGHT, pasDest, uiNumDest, 201);
	AssertLSize(cExpected.GetByteSize(), cDest.GetByteSize());

	TestImageCopierPixels(&cSource, &cExpected, iDestX, iDestY, iSourceX1, iSourceY1, iSourceX2, iSourceY2);

	if (cCopier.Init(&cSource, &cDest))
	{
		cCopier.Copy(iDestX, iDestY, iSourceX1, iSourceY1, iSourceX2, iSourceY2);
	}
	AssertBool(eWay != TCW_Pixels, cCopier.CopiesRows());
	AssertBool(eWay == TCW_WholeRows, cCopier.CopiesWholePixels());
	cCopier.Kill();

	AssertMemory(cExpected.GetData(), cDest.GetData(), (size)cDest.GetByteSize());

	cDest.Kill();
	cExpected.Kill();
	cSource.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A pair of layouts: all of the source, a part of it put inside the dest,
// and parts that go off each of the dest's edges or miss it.
//
//////////////////////////////////////////////////////////////////////////
static void TestImageCopierPair(const STestCopierChannel* pasSource, size uiNumSource, const STestCopierChannel* pasDest, size uiNumDest, ETestCopierWay eWay)
{
	TestImageCopierRect(pasSource, uiNumSource, pasDest, uiNumDest, eWay, 0, 0, 0, 0, TEST_COPIER_SOURCE_WIDTH, TEST_COPIER_SOURCE_HEIGHT);
	TestImageCopierRect(pasSource, uiNumSource, pasDest, uiNumDest, eWay, 1, 2, 0, 0, TEST_COPIER_SOURCE_WIDTH, TEST_COPIER_SOURCE_HEIGHT);
	TestImageCopierRect(pasSource, uiNumSource, pasDest, uiNumDest, eWay, 2, 1, 1, 1, 4, 3);
	TestImageCopierRect(pasSource, uiNumSource, pasDest, uiNumDest, eWay, 3, 2, 2, 0, 3, 1);
	TestImageCopierRect(pasSource, uiNumSource, pasDest, uiNumDest, eWay, -2, -1, 0, 0, TEST_COPIER_SOURCE_WIDTH, TEST_COPIER_SOURCE_HEIGHT);
	TestImageCopierRect(pasSource, uiNumSource, pasDest, uiNumDest, eWay, 4, 4, 0, 0, TEST_COPIER_SOURCE_WIDTH, TEST_COPIER_SOURCE_HEIGHT);
	TestImageCopierRect(pasSource, uiNumSource, pasDest, uiNumDest, eWay, 6, 5, 1, 1, 5, 4);
	TestImageCopierRect(pasSource, uiNumSource, pasDest, uiNumDest, eWay, 7, 0, 0, 0, TEST_COPIER_SOURCE_WIDTH, TEST_COPIER_SOURCE_HEIGHT);
	TestImageCopierRect(pasSource, uiNumSource, pasDest, uiNumDest, eWay, 0, 6, 0, 0, TEST_COPIER_SOURCE_WIDTH, TEST_COPIER_SOURCE_HEIGHT);
	TestImageCopierRect(pasSource, uiNumSource, pasDest, uiNumDest, eWay, -5, 0, 0, 0, TEST_COPIER_SOURCE_WIDTH, TEST_COPIER_SOURCE_HEIGHT);
	TestImageCopierRect(pasSource, uiNumSource, pasDest, uiNumDest, eWay, 0, 0, 3, 2, 3, 4);
}


#define TEST_COPIER_PAIR(asSource, asDest, eWay)	TestImageCopierPair(asSource, sizeof(asSource) / sizeof(STestCopierChannel), asDest, sizeof(asDest) / sizeof(STestCopierChannel), eWay)


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestImageCopierLayouts(void)
{
	ObjectsInit();
	{
		STestCopierChannel	asRGB8[] = { { IMAGE_DIFFUSE_RED, PT_uint8, false }, { IMAGE_DIFFUSE_GREEN, PT_uint8, false }, { IMAGE_DIFFUSE_BLUE, PT_uint8, false } };
		STestCopierChannel	asBGR8[] = { { IMAGE_DIFFUSE_BLUE, PT_uint8, false }, { IMAGE_DIFFUSE_GREEN, PT_uint8, false }, { IMAGE_DIFFUSE_RED, PT_uint8, false } };
		STestCopierChannel	asRGBA8[] = { { IMAGE_DIFFUSE_RED, PT_uint8, false }, { IMAGE_DIFFUSE_GREEN, PT_uint8, false }, { IMAGE_DIFFUSE_BLUE, PT_uint8, false }, { IMAGE_OPACITY, PT_uint8, false } };
		STestCopierChannel	asARGB8[] = { { IMAGE_OPACITY, PT_uint8, false }, { IMAGE_DIFFUSE_RED, PT_uint8, false }, { IMAGE_DIFFUSE_GREEN, PT_uint8, false }, { IMAGE_DIFFUSE_BLUE, PT_uint8, false } };
		STestCopierChannel	asGrey8[] = { { IMAGE_DIFFUSE_GREY, PT_uint8, false } };
		STestCopierChannel	asGreyA8[] = { { IMAGE_DIFFUSE_GREY, PT_uint8, false }, { IMAGE_OPACITY, PT_uint8, false } };
		STestCopierChannel	asMaskRGBSpecular8[] = { { IMAGE_MASK, PT_uint8, false }, { IMAGE_DIFFUSE_RED, PT_uint8, false }, { IMAGE_DIFFUSE_GREEN, PT_uint8, false }, { IMAGE_DIFFUSE_BLUE, PT_uint8, false }, { IMAGE_SPECULAR, PT_uint8, false } };
		STestCopierChannel	asRGB16[] = { { IMAGE_DIFFUSE_RED, PT_uint16, false }, { IMAGE_DIFFUSE_GREEN, PT_uint16, false }, { IMAGE_DIFFUSE_BLUE, PT_uint16, false } };
		STestCopierChannel	asRGB16Reversed[] = { { IMAGE_DIFFUSE_RED, PT_uint16, true }, { IMAGE_DIFFUSE_GREEN, PT_uint16, true }, { IMAGE_DIFFUSE_BLUE, PT_uint16, true } };
		STestCopierChannel	asARGB16[] = { { IMAGE_OPACITY, PT_uint16, false }, { IMAGE_DIFFUSE_RED, PT_uint16, false }, { IMAGE_DIFFUSE_GREEN, PT_uint16, false }, { IMAGE_DIFFUSE_BLUE, PT_uint16, false } };
		STestCopierChannel	asRGBA16Reversed[] = { { IMAGE_DIFFUSE_RED, PT_uint16, true }, { IMAGE_DIFFUSE_GREEN, PT_uint16, true }, { IMAGE_DIFFUSE_BLUE, PT_uint16, true }, { IMAGE_OPACITY, PT_uint16, true } };
		STestCopierChannel	asRGB16HalfReversed[] = { { IMAGE_DIFFUSE_RED, PT_uint16, false }, { IMAGE_DIFFUSE_GREEN, PT_uint16, true }, { IMAGE_DIFFUSE_BLUE, PT_uint16, false } };
		STestCopierChannel	asMixed[] = { { IMAGE_DIFFUSE_RED, PT_uint8, false }, { IMAGE_NORMAL_X, PT_float32, false }, { IMAGE_DIFFUSE_GREEN, PT_uint16, false }, { IMAGE_NORMAL_Y, PT_float32, true }, { IMAGE_OPACITY, PT_uint8, false } };
		STestCopierChannel	asMixedOtherOrder[] = { { IMAGE_NORMAL_Y, PT_float32, false }, { IMAGE_OPACITY, PT_uint8, false }, { IMAGE_DIFFUSE_GREEN, PT_uint16, true }, { IMAGE_NORMAL_X, PT_float32, false }, { IMAGE_DIFFUSE_RED, PT_uint8, false }, { IMAGE_MASK, PT_uint8, false } };
		STestCopierChannel	asRGBFloat[] = { { IMAGE_DIFFUSE_RED, PT_float32, false }, { IMAGE_DIFFUSE_GREEN, PT_float32, false }, { IMAGE_DIFFUSE_BLUE, PT_float32, false } };
		STestCopierChannel	asRGBNybbles[] = { { IMAGE_DIFFUSE_RED, PT_nybble, false }, { IMAGE_DIFFUSE_GREEN, PT_nybble, false }, { IMAGE_DIFFUSE_BLUE, PT_nybble, false } };
		STestCopierChannel	asGreyBit[] = { { IMAGE_DIFFUSE_GREY, PT_bit, true } };
		STestCopierChannel	asGreyCrumb[] = { { IMAGE_DIFFUSE_GREY, PT_crumb, false } };
		STestCopierChannel	asNormals[] = { { IMAGE_NORMAL_X, PT_float32, false }, { IMAGE_NORMAL_Y, PT_float32, false }, { IMAGE_NORMAL_Z, PT_float32, false } };

		//The same layout.
		TEST_COPIER_PAIR(asRGB8, asRGB8, TCW_WholeRows);
		TEST_COPIER_PAIR(asARGB8, asARGB8, TCW_WholeRows);
		TEST_COPIER_PAIR(asGrey8, asGrey8, TCW_WholeRows);
		TEST_COPIER_PAIR(asRGB16, asRGB16, TCW_WholeRows);
		TEST_COPIER_PAIR(asRGB16Reversed, asRGB16Reversed, TCW_WholeRows);
		TEST_COPIER_PAIR(asMixed, asMixed, TCW_WholeRows);

		//The same channels in another order: a PNG's RGBA into the image it is read as.
		TEST_COPIER_PAIR(asRGBA8, asARGB8, TCW_MappedRows);
		TEST_COPIER_PAIR(asARGB8, asRGBA8, TCW_MappedRows);
		TEST_COPIER_PAIR(asRGB8, asBGR8, TCW_MappedRows);
		TEST_COPIER_PAIR(asMixed, asMixedOtherOrder, TCW_MappedRows);
		TEST_COPIER_PAIR(asMixedOtherOrder, asMixed, TCW_MappedRows);

		//A dest with fewer channels, and with more, which are left as they were.
		TEST_COPIER_PAIR(asRGBA8, asRGB8, TCW_MappedRows);
		TEST_COPIER_PAIR(asARGB8, asRGB8, TCW_MappedRows);
		TEST_COPIER_PAIR(asRGB8, asARGB8, TCW_MappedRows);
		TEST_COPIER_PAIR(asRGB8, asRGBA8, TCW_MappedRows);
		TEST_COPIER_PAIR(asRGB8, asMaskRGBSpecular8, TCW_MappedRows);
		TEST_COPIER_PAIR(asMaskRGBSpecular8, asRGB8, TCW_MappedRows);
		TEST_COPIER_PAIR(asMaskRGBSpecular8, asBGR8, TCW_MappedRows);
		TEST_COPIER_PAIR(asGreyA8, asARGB8, TCW_MappedRows);
		TEST_COPIER_PAIR(asGrey8, asGreyA8, TCW_MappedRows);
		TEST_COPIER_PAIR(asGreyA8, asGrey8, TCW_MappedRows);

		//No channel of the source's in the dest.
		TEST_COPIER_PAIR(asGrey8, asRGB8, TCW_Pixels);
		TEST_COPIER_PAIR(asNormals, asARGB8, TCW_Pixels);

		//Samples whose bytes are reversed, in the source, the dest and both: a PNG's 16 bit samples.
		TEST_COPIER_PAIR(asRGB16Reversed, asRGB16, TCW_MappedRows);
		TEST_COPIER_PAIR(asRGB16, asRGB16Reversed, TCW_MappedRows);
		TEST_COPIER_PAIR(asRGBA16Reversed, asARGB16, TCW_MappedRows);
		TEST_COPIER_PAIR(asARGB16, asRGBA16Reversed, TCW_MappedRows);
		TEST_COPIER_PAIR(asRGB16HalfReversed, asRGB16, TCW_MappedRows);
		TEST_COPIER_PAIR(asRGB16Reversed, asRGB16HalfReversed, TCW_MappedRows);

		//Another type for a channel.
		TEST_COPIER_PAIR(asRGB8, asRGB16, TCW_Pixels);
		TEST_COPIER_PAIR(asRGB16, asRGB8, TCW_Pixels);
		TEST_COPIER_PAIR(asRGB16Reversed, asRGB8, TCW_Pixels);
		TEST_COPIER_PAIR(asRGB8, asRGBFloat, TCW_Pixels);
		TEST_COPIER_PAIR(asRGBFloat, asARGB8, TCW_Pixels);
		TEST_COPIER_PAIR(asRGBA8, asRGB16Reversed, TCW_Pixels);

		//Channels of bits.
		TEST_COPIER_PAIR(asRGBNybbles, asRGB8, TCW_Pixels);
		TEST_COPIER_PAIR(asRGB8, asRGBNybbles, TCW_Pixels);
		TEST_COPIER_PAIR(asRGBNybbles, asRGBNybbles, TCW_Pixels);
		TEST_COPIER_PAIR(asGreyBit, asGrey8, TCW_Pixels);
		TEST_COPIER_PAIR(asGrey8, asGreyBit, TCW_Pixels);
		TEST_COPIER_PAIR(asGreyCrumb, asGreyA8, TCW_Pixels);
		TEST_COPIER_PAIR(asGreyA8, asGreyCrumb, TCW_Pixels);
		TEST_COPIER_PAIR(asGreyBit, asGreyCrumb, TCW_Pixels);
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// One copier used a row at a time on a source whose data is moved before
// each row, as the PNG reader does with the rows it has decoded.
//
//////////////////////////////////////////////////////////////////////////
void TestImageCopierMovedSource(void)
{
	ObjectsInit();
	{
		STestCopierChannel	asRGBA8[] = { { IMAGE_DIFFUSE_RED, PT_uint8, false }, { IMAGE_DIFFUSE_GREEN, PT_uint8, false }, { IMAGE_DIFFUSE_BLUE, PT_uint8, false }, { IMAGE_OPACITY, PT_uint8, false } };
		STestCopierChannel	asARGB8[] = { { IMAGE_OPACITY, PT_uint8, false }, { IMAGE_DIFFUSE_RED, PT_uint8, false }, { IMAGE_DIFFUSE_GREEN, PT_uint8, false }, { IMAGE_DIFFUSE_BLUE, PT_uint8, false } };
		uint8				auiRows[TEST_COPIER_DEST_HEIGHT][TEST_COPIER_DEST_WIDTH * 4];
		uint8				auiExpected[TEST_COPIER_DEST_HEIGHT][TEST_COPIER_DEST_WIDTH * 4];
		CImage				cRow;
		CImage				cDest;
		CImageCopier		cCopier;
		uint32				x;
		uint32				y;
		size				i;

		for (y = 0; y < TEST_COPIER_DEST_HEIGHT; y++)
		{
			for (x = 0; x < TEST_COPIER_DEST_WIDTH; x++)
			{
				for (i = 0; i < 4; i++)
				{
					auiRows[y][x * 4 + i] = (uint8)(y * 40 + x * 5 + i + 1);
				}
				auiExpected[y][x * 4 + 0] = auiRows[y][x * 4 + 3];
				auiExpected[y][x * 4 + 1] = auiRows[y][x * 4 + 0];
				auiExpected[y][x * 4 + 2] = auiRows[y][x * 4 + 1];
				auiExpected[y][x * 4 + 3] = auiRows[y][x * 4 + 2];
			}
		}

		TestImageCopierInit(&cDest, TEST_COPIER_DEST_WIDTH, TEST_COPIER_DEST_HEIGHT, asARGB8, 4, 201);

		//The import image is one row, moved down the rows.
		cRow.Init();
		cRow.BeginChange();
		for (i = 0; i < 4; i++)
		{
			cRow.AddChannel(asRGBA8[i].iChannel, asRGBA8[i].eType, asRGBA8[i].bReverse);
		}
		cRow.SetData(auiRows[0]);
		cRow.SetSize(TEST_COPIER_DEST_WIDTH, TEST_COPIER_DEST_HEIGHT);
		AssertTrue(cRow.EndChange());

		AssertTrue(cCopier.Init(&cRow, &cDest));
		AssertTrue(cCopier.CopiesRows());
		AssertFalse(cCopier.CopiesWholePixels());
		for (y = 0; y < TEST_COPIER_DEST_HEIGHT; y++)
		{
			cRow.SetData(auiRows[y]);
			cCopier.Copy(0, y, 0, 0, TEST_COPIER_DEST_WIDTH, 1);
		}
		cCopier.Kill();

		AssertLSize(sizeof(auiExpected), cDest.GetByteSize());
		AssertMemory(auiExpected, cDest.GetData(), sizeof(auiExpected));

		cRow.Kill();
		cDest.Kill();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// An image copied into itself, the copy over what is still to be read:
// the pixels go one at a time from the first, so a copy to the right or
// down repeats what it has written.  The copier would copy whole rows,
// and doesn't when the two images' data overlap.
//
//////////////////////////////////////////////////////////////////////////
void TestImageCopierIntoItself(void)
{
	ObjectsInit();
	{
		STestCopierChannel	asARGB8[] = { { IMAGE_OPACITY, PT_uint8, false }, { IMAGE_DIFFUSE_RED, PT_uint8, false }, { IMAGE_DIFFUSE_GREEN, PT_uint8, false }, { IMAGE_DIFFUSE_BLUE, PT_uint8, false } };
		int					aaiCopies[6][6] = { { 1, 0, 0, 0, 6, 6 }, { 0, 1, 0, 0, 7, 5 }, { 2, 1, 0, 0, 5, 5 }, { 0, 0, 1, 0, 7, 6 }, { 0, 0, 2, 1, 7, 6 }, { 0, 0, 0, 0, 7, 6 } };
		CImage				cExpected;
		CImage				cImage;
		CImageCopier		cCopier;
		size				i;

		for (i = 0; i < 6; i++)
		{
			TestImageCopierInit(&cExpected, TEST_COPIER_DEST_WIDTH, TEST_COPIER_DEST_HEIGHT, asARGB8, 4, 77);
			TestImageCopierInit(&cImage, TEST_COPIER_DEST_WIDTH, TEST_COPIER_DEST_HEIGHT, asARGB8, 4, 77);

			TestImageCopierPixels(&cExpected, &cExpected, aaiCopies[i][0], aaiCopies[i][1], aaiCopies[i][2], aaiCopies[i][3], aaiCopies[i][4], aaiCopies[i][5]);

			AssertTrue(cCopier.Init(&cImage, &cImage));
			AssertTrue(cCopier.CopiesWholePixels());
			cCopier.Copy(aaiCopies[i][0], aaiCopies[i][1], aaiCopies[i][2], aaiCopies[i][3], aaiCopies[i][4], aaiCopies[i][5]);
			cCopier.Kill();

			AssertMemory(cExpected.GetData(), cImage.GetData(), (size)cImage.GetByteSize());

			cImage.Kill();
			cExpected.Kill();
		}
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestImageCopierRealPNG(void)
{
	char				szDirectory[] = "Output" _FS_ "CopierRealPNG";
	CIndexTreeMemory	cMemory;
	CFileUtil			cFileUtil;

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
	AssertTrue(cFileUtil.TouchDir(szDirectory));

	ObjectsInit();
	{
		Ptr<CImage>		pImage;
		CArrayChannel	asChannels;
		SChannel*		psChannel;
		Ptr<CImage>		pDestImage;
		size			uiWidth;
		size			uiHeight;
		CImageCopier	cCopier;
		CChars			szOutputFilename;
		CChars			szInputFilename;
		bool			bWritten;

		pImage = TestReadImage("SpaceCrusade", "SoulSucker.png");

		asChannels.Init();
		pImage->GetAllChannels(&asChannels);

		AssertSize(4, asChannels.NumElements());
		psChannel = asChannels.Get(0);
		AssertSize(IMAGE_OPACITY, psChannel->iChannel);
		AssertInt(PT_uint8, psChannel->eType);
		AssertFalse(psChannel->bReverse);

		psChannel = asChannels.Get(1);
		AssertSize(IMAGE_DIFFUSE_RED, psChannel->iChannel);
		AssertInt(PT_uint8, psChannel->eType);

		psChannel = asChannels.Get(2);
		AssertSize(IMAGE_DIFFUSE_GREEN, psChannel->iChannel);
		AssertInt(PT_uint8, psChannel->eType);

		psChannel = asChannels.Get(3);
		AssertSize(IMAGE_DIFFUSE_BLUE, psChannel->iChannel);
		AssertInt(PT_uint8, psChannel->eType);

		asChannels.Kill();

		uiWidth = pImage->GetWidth() / 2;
		uiHeight = pImage->GetHeight();
		pDestImage = OPMalloc<CImage>((uint32)uiWidth, (uint32)uiHeight, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
		AssertFalse(pDestImage.IsNull());

		pDestImage->Black();
		cCopier.Init(pImage, pDestImage);
		cCopier.Copy(0, 0);
		cCopier.Kill();

		szOutputFilename.Init(szDirectory);
		cFileUtil.AppendToPath(&szOutputFilename, "SoulSucker.png");

		bWritten = WriteImage(pDestImage, szOutputFilename.Text(), IT_PNG);
		AssertTrue(bWritten);


		szInputFilename.Init(szOutputFilename);
		szInputFilename.Replace("Output", "Input");

		AssertFile(szInputFilename, szOutputFilename);

		szOutputFilename.Kill();
		szInputFilename.Kill();
	}
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertImageSize(int32 iWidth, int32 iHeight, int32 iExpectedWidth, int32 iExpectedHeight, lsize uiExpectedByteSize)
{
	CImage	cImage;

	cImage.Init(iWidth, iHeight, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, IMAGE_OPACITY, CHANNEL_STOP);
	AssertInt(iExpectedWidth, cImage.GetWidth());
	AssertInt(iExpectedHeight, cImage.GetHeight());
	AssertLSize(uiExpectedByteSize, cImage.GetByteSize());
	if (uiExpectedByteSize == 0)
	{
		AssertNull(cImage.GetData());
	}
	else
	{
		AssertNotNull(cImage.GetData());
	}
	cImage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Sizes that can't be addressed give an empty (0 x 0) image rather than a
// wrapped size with too little data.
//
//////////////////////////////////////////////////////////////////////////
void TestImageSizeLimits(void)
{
	SLogConfig	sLogConfig;

	ObjectsInit();

	AssertImageSize(13, 7, 13, 7, 13 * 7 * 4);

	sLogConfig = gcLogger.SetSilent();
	AssertImageSize(-5, 10, 0, 0, 0);			//Negative width.
#ifndef BUILD_64
	//These can be addressed in a 64 bit build, where they would allocate 6.4GB to 19.6GB.
	AssertImageSize(65536, 65536, 0, 0, 0);		//Width * height overflows 32 bits.
	AssertImageSize(70000, 70000, 0, 0, 0);		//Width * height overflows 32 bits.
	AssertImageSize(40000, 40000, 0, 0, 0);		//Width * height fits but the bytes (6.4GB) can't be addressed.
#endif // BUILD_64
	gcLogger.SetConfig(&sLogConfig);

	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
// An image can draw onto memory it doesn't own (e.g. a WinGDI DIB
// section).  Black and White must still clear it.
//
//////////////////////////////////////////////////////////////////////////
void TestImageBlackWhiteUserData(void)
{
	Ptr<CImage>	pImage;
	uint8		auiData[3 * 2 * 4 + 1];
	size		i;

	ObjectsInit();

	memset(auiData, 0x5A, sizeof(auiData));
	pImage = OPMalloc<CImage>(3, 2, (void*)auiData, PT_uint8, IMAGE_DIFFUSE_BLUE, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_RED, IMAGE_OPACITY, CHANNEL_STOP);
	AssertPointer(auiData, pImage->GetData());

	pImage->Black();
	for (i = 0; i < 3 * 2 * 4; i++)
	{
		AssertInt(0, auiData[i]);
	}
	AssertInt(0x5A, auiData[3 * 2 * 4]);

	pImage->White();
	for (i = 0; i < 3 * 2 * 4; i++)
	{
		AssertInt(0xFF, auiData[i]);
	}
	AssertInt(0x5A, auiData[3 * 2 * 4]);

	pImage = NULL;

	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
// An image prints whatever number of channels it has (there were room for
// eight), and the accessors it prints with are freed.
//
//////////////////////////////////////////////////////////////////////////
void TestImagePrintManyChannels(void)
{
	Ptr<CImage>	pImage;
	CChars		sz;
	size		uiUnknowns;

	ObjectsInit();

	pImage = OPMalloc<CImage>(2, 1);  //Red, green and blue.
	pImage->BeginChange();
	pImage->AddChannel(IMAGE_OPACITY, IMAGE_MASK, IMAGE_BUMP_U, IMAGE_BUMP_V, PT_uint8);
	pImage->AddChannel(IMAGE_SPECULAR, IMAGE_NORMAL_X, PT_uint8);
	AssertTrue(pImage->EndChange());
	AssertSize(9, pImage->GetChannels()->GetNumChannels());

	uiUnknowns = gcUnknowns.NumElements();
	sz.Init();
	pImage->Print(&sz);
	AssertSize(uiUnknowns, gcUnknowns.NumElements());
	AssertTrue(sz.StartsWith("Object["));
	sz.Kill();

	pImage = NULL;

	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
// The order of an image's red, green and blue channels, each of the six.
//
//////////////////////////////////////////////////////////////////////////
static void TestImageColourOrder(EChannel eFirst, EChannel eSecond, EChannel eThird, EColourOrder eExpected)
{
	CImage	cImage;

	cImage.Init(2, 2, PT_uint8, eFirst, eSecond, eThird, CHANNEL_STOP);
	AssertInt(eExpected, cImage.GetColourOrder());
	cImage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestImageColourOrders(void)
{
	ObjectsInit();

	TestImageColourOrder(IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CCO_RGB);
	TestImageColourOrder(IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_BLUE, IMAGE_DIFFUSE_GREEN, CCO_RBG);
	TestImageColourOrder(IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_BLUE, CCO_GRB);
	TestImageColourOrder(IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, IMAGE_DIFFUSE_RED, CCO_GBR);
	TestImageColourOrder(IMAGE_DIFFUSE_BLUE, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, CCO_BRG);
	TestImageColourOrder(IMAGE_DIFFUSE_BLUE, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_RED, CCO_BGR);

	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestImage(void)
{
	BeginTests();

	DataIOInit();

	TestImagePassOnstack();
	TestImageKillChannels();
	TestImageCopier();
	TestImageCopierLayouts();
	TestImageCopierMovedSource();
	TestImageCopierIntoItself();
	TestImageCopierRealPNG();
	TestImageSizeLimits();
	TestImageBlackWhiteUserData();
	TestImagePrintManyChannels();
	TestImageColourOrders();

	DataIOKill();

	TestStatistics();
}


