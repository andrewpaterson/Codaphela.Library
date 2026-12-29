#include <string.h>
#include "BaseLib/NaiveFile.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/Unknowns.h"
#include "StandardLib/Objects.h"
#include "StandardLib/ChannelsAccessorContiguous.h"
#include "StandardLib/ChannelsAccessorCreatorParams.h"
#include "SupportLib/Image.h"
#include "SupportLib/ImageReader.h"
#include "SupportLib/ImageAccessorCreator.h"
#include "SupportLib/ImageModifierDrawBox.h"
#include "SupportLib/ImageCopier.h"
#include "SupportLib/ImageBlitter.h"
#include "SupportLib/ImageWriter.h"
#include "SupportLib/ImageRowBlitterFactory.h"
#include "SupportLib/ImagePremultipliedBlend.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertFile.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> TestImageOpacityReadImage(char* szFilename)
{
	CFileUtil			cFileUtil;
	CChars				szInputFilename;
	Ptr<CImage>			pBackground;

	szInputFilename.Init();
	cFileUtil.CurrentDirectory(&szInputFilename);
	cFileUtil.AppendToPath(&szInputFilename, "Input");
	cFileUtil.AppendToPath(&szInputFilename, szFilename);
	AssertTrue(cFileUtil.Exists(szInputFilename.Text()));

	pBackground = ReadImage(LT_Persistent, szInputFilename.Text(), IT_Unknown, true);
	AssertTrue(pBackground.IsNotNull());
	szInputFilename.Kill();

	return pBackground;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestImageOpacityBlitter(char* szDirectory, char* szInputPathName, char* szTestFilename, int32 x, int32 y)
{
	CFileUtil			cFileUtil;

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
	AssertTrue(cFileUtil.TouchDir(szDirectory));

	ObjectsInit();
	{
		Ptr<CImage>		pBackgroundImage;
		Ptr<CImage>		pMakiImage;
		Ptr<CImageCel>	pBackgroundCel;
		Ptr<CImageCel>	pMakiCel;
		CArrayChannel	asChannels;
		SChannel*		psChannel;
		Ptr<CImage>		pDestImage;
		size			uiWidth;
		size			uiHeight;
		CImageBlitter	cBlitter;
		CChars			szOutputFilename;
		CChars			szInputFilename;
		bool			bWritten;
		bool			bResult;

		pBackgroundImage = TestImageOpacityReadImage("Fighting320.png");
		pMakiImage = TestImageOpacityReadImage(szInputPathName);

		asChannels.Init();
		pBackgroundImage->GetAllChannels(&asChannels);
		AssertSize(3, asChannels.NumElements());
		psChannel = asChannels.Get(0);
		AssertSize(IMAGE_DIFFUSE_RED, psChannel->iChannel);
		AssertInt(PT_uint8, psChannel->eType);
		AssertFalse(psChannel->bReverse);
		asChannels.Kill();

		asChannels.Init();
		pMakiImage->GetAllChannels(&asChannels);
		AssertSize(4, asChannels.NumElements());
		psChannel = asChannels.Get(0);
		AssertSize(IMAGE_OPACITY, psChannel->iChannel);
		AssertInt(PT_uint8, psChannel->eType);
		AssertFalse(psChannel->bReverse);
		asChannels.Kill();


		uiWidth = pBackgroundImage->GetWidth();
		uiHeight = pBackgroundImage->GetHeight();
		pDestImage = OPMalloc<CImage>((uint32)uiWidth, (uint32)uiHeight, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
		pDestImage->Black();

		pBackgroundCel = OPMalloc<CImageCel>(pBackgroundImage);
		pMakiCel = OPMalloc<CImageCel>(pMakiImage, true);

		cBlitter.Init(pBackgroundCel, pDestImage);
		bResult = cBlitter.Configure(&gcImageRowBlitterFactory, false);
		AssertTrue(bResult);
		cBlitter.Blit(0, 0);
		cBlitter.Kill();

		cBlitter.Init(pMakiCel, pDestImage);
		bResult = cBlitter.Configure(&gcImageRowBlitterFactory, false);
		AssertTrue(bResult);
		cBlitter.Blit(x, y);
		cBlitter.Kill();

		szOutputFilename.Init(szDirectory);
		cFileUtil.AppendToPath(&szOutputFilename, szTestFilename);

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
void TestImageOpacitySizingBlitter(char* szDirectory, char* szInputPathName, char* szTestFilename, int32 x, int32 y, int32 iWidth, int32 iHeight)
{
	CFileUtil			cFileUtil;

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
	AssertTrue(cFileUtil.TouchDir(szDirectory));

	ObjectsInit();
	{
		Ptr<CImage>		pBackgroundImage;
		Ptr<CImage>		pMakiImage;
		Ptr<CImageCel>	pBackgroundCel;
		Ptr<CImageCel>	pMakiCel;
		CArrayChannel	asChannels;
		SChannel*		psChannel;
		Ptr<CImage>		pDestImage;
		size			uiWidth;
		size			uiHeight;
		CImageBlitter	cBlitter;
		CChars			szOutputFilename;
		CChars			szInputFilename;
		bool			bWritten;
		bool			bResult;

		pBackgroundImage = TestImageOpacityReadImage("Fighting320.png");
		pMakiImage = TestImageOpacityReadImage(szInputPathName);

		asChannels.Init();
		pBackgroundImage->GetAllChannels(&asChannels);
		AssertSize(3, asChannels.NumElements());
		psChannel = asChannels.Get(0);
		AssertSize(IMAGE_DIFFUSE_RED, psChannel->iChannel);
		AssertInt(PT_uint8, psChannel->eType);
		AssertFalse(psChannel->bReverse);
		asChannels.Kill();

		asChannels.Init();
		pMakiImage->GetAllChannels(&asChannels);
		AssertSize(4, asChannels.NumElements());
		psChannel = asChannels.Get(0);
		AssertSize(IMAGE_OPACITY, psChannel->iChannel);
		AssertInt(PT_uint8, psChannel->eType);
		AssertFalse(psChannel->bReverse);
		asChannels.Kill();


		uiWidth = pBackgroundImage->GetWidth();
		uiHeight = pBackgroundImage->GetHeight();
		pDestImage = OPMalloc<CImage>((uint32)uiWidth, (uint32)uiHeight, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
		pDestImage->Black();

		pBackgroundCel = OPMalloc<CImageCel>(pBackgroundImage);
		pMakiCel = OPMalloc<CImageCel>(pMakiImage, true);

		cBlitter.Init(pBackgroundCel, pDestImage);
		bResult = cBlitter.Configure(&gcImageRowBlitterFactory, false);
		AssertTrue(bResult);
		cBlitter.Blit(0, 0);
		cBlitter.Kill();

		cBlitter.Init(pMakiCel, pDestImage);
		bResult = cBlitter.Configure(&gcImageRowBlitterFactory, true);
		AssertTrue(bResult);
		cBlitter.Blit(x, y, iWidth, iHeight);
		cBlitter.Kill();

		szOutputFilename.Init(szDirectory);
		cFileUtil.AppendToPath(&szOutputFilename, szTestFilename);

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
void TestImageOpacityOpaqueBlitter(void)
{
	TestImageOpacityBlitter("Output" _FS_ "ImageOpacityCopier", "MakiStand.png", "Fighting.png", 100, 87);
	TestImageOpacityBlitter("Output" _FS_ "ImageOpacityCopier", "MakiStand.png", "FightingZero.png", 0, 0);
	TestImageOpacityBlitter("Output" _FS_ "ImageOpacityCopier", "MakiStand.png", "FightingMinus10Y.png", 120, -10);
	TestImageOpacityBlitter("Output" _FS_ "ImageOpacityCopier", "MakiStand.png", "FightingPlus210Y.png", 77, 120);
	TestImageOpacityBlitter("Output" _FS_ "ImageOpacityCopier", "MakiStand.png", "FightingMinus18X.png", -18, 60);
	TestImageOpacityBlitter("Output" _FS_ "ImageOpacityCopier", "MakiStand.png", "FightingPlus295X.png", 295, 68);
	TestImageOpacityBlitter("Output" _FS_ "ImageOpacityCopier", "ImageOpacityCopier" _FS_ "MakiWalkWide.png", "FightingPlusWide.png", -170, -3);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestImageOpacityTranslucentBlitter(void)
{
	TestImageOpacityBlitter("Output" _FS_ "ImageOpacityCopier", "ImageOpacityCopier" _FS_ "MakiStandFeathered.png", "FightingFeathered.png", 100, 87);
	TestImageOpacityBlitter("Output" _FS_ "ImageOpacityCopier", "ImageOpacityCopier" _FS_ "MakiStandFeathered.png", "FightingFeathered.png", 100, 87);
	TestImageOpacityBlitter("Output" _FS_ "ImageOpacityCopier", "ImageOpacityCopier" _FS_ "MakiStandFeathered.png", "FightingZeroFeathered.png", 0, 0);
	TestImageOpacityBlitter("Output" _FS_ "ImageOpacityCopier", "ImageOpacityCopier" _FS_ "MakiStandFeathered.png", "FightingMinus10YFeathered.png", 120, -10);
	TestImageOpacityBlitter("Output" _FS_ "ImageOpacityCopier", "ImageOpacityCopier" _FS_ "MakiStandFeathered.png", "FightingPlus210YFeathered.png", 77, 120);
	TestImageOpacityBlitter("Output" _FS_ "ImageOpacityCopier", "ImageOpacityCopier" _FS_ "MakiStandFeathered.png", "FightingMinus18XFeathered.png", -18, 60);
	TestImageOpacityBlitter("Output" _FS_ "ImageOpacityCopier", "ImageOpacityCopier" _FS_ "MakiStandFeathered.png", "FightingPlus295XFeathered.png", 295, 68);
	TestImageOpacityBlitter("Output" _FS_ "ImageOpacityCopier", "ImageOpacityCopier" _FS_ "MakiWalkWideTranslucent.png", "FightingPlusWideTranslucent.png", -170, -3);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestImageOpacityOpaqueSizingBlitter(void)
{
	TestImageOpacitySizingBlitter("Output" _FS_ "ImageOpacityCopier", "MakiStand.png", "SizingNoScale.png", 100, 87, 42, 91);
	TestImageOpacitySizingBlitter("Output" _FS_ "ImageOpacityCopier", "MakiStand.png", "SizingPlusOneX.png", 100, 87, 43, 91);
	TestImageOpacitySizingBlitter("Output" _FS_ "ImageOpacityCopier", "MakiStand.png", "SizingPlusTwoX.png", 100, 87, 44, 91);
	TestImageOpacitySizingBlitter("Output" _FS_ "ImageOpacityCopier", "MakiStand.png", "SizingPlusThreeX.png", 100, 87, 45, 91);
	TestImageOpacitySizingBlitter("Output" _FS_ "ImageOpacityCopier", "MakiStand.png", "SizingPlusFourX.png", 100, 87, 46, 91);
	TestImageOpacitySizingBlitter("Output" _FS_ "ImageOpacityCopier", "MakiStand.png", "SizingPlusFiveX.png", 100, 87, 47, 91);
	TestImageOpacitySizingBlitter("Output" _FS_ "ImageOpacityCopier", "MakiStand.png", "SizingDoubleX.png", 100, 87, 82, 91);
	TestImageOpacitySizingBlitter("Output" _FS_ "ImageOpacityCopier", "MakiStand.png", "SizingDoublePlusOneX.png", 100, 87, 83, 91);
	TestImageOpacitySizingBlitter("Output" _FS_ "ImageOpacityCopier", "MakiStand.png", "SizingOneX.png", 100, 87, 1, 91);
	TestImageOpacitySizingBlitter("Output" _FS_ "ImageOpacityCopier", "MakiStand.png", "SizingZeroX.png", 100, 87, 0, 91);
	TestImageOpacitySizingBlitter("Output" _FS_ "ImageOpacityCopier", "MakiStand.png", "SizingTwoX.png", 100, 87, 2, 91);
	TestImageOpacitySizingBlitter("Output" _FS_ "ImageOpacityCopier", "MakiStand.png", "SizingFourX.png", 100, 87, 4, 91);
	TestImageOpacitySizingBlitter("Output" _FS_ "ImageOpacityCopier", "MakiStand.png", "SizingEightX.png", 100, 87, 8, 91);
	TestImageOpacitySizingBlitter("Output" _FS_ "ImageOpacityCopier", "MakiStand.png", "SizingFifteenX.png", 100, 87, 15, 91);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestImageOpacityTranslucentSizingBlitter(void)
{
	TestImageOpacitySizingBlitter("Output" _FS_ "ImageOpacityCopier", "ImageOpacityCopier" _FS_ "MakiStandFeathered.png", "SizingNoScaleFeathered.png", 100, 87, 42, 91);
	TestImageOpacitySizingBlitter("Output" _FS_ "ImageOpacityCopier", "ImageOpacityCopier" _FS_ "MakiStandFeathered.png", "SizingPlusOneXFeathered.png", 100, 87, 43, 91);
	TestImageOpacitySizingBlitter("Output" _FS_ "ImageOpacityCopier", "ImageOpacityCopier" _FS_ "MakiStandFeathered.png", "SizingPlusTwoXFeathered.png", 100, 87, 44, 91);
	TestImageOpacitySizingBlitter("Output" _FS_ "ImageOpacityCopier", "ImageOpacityCopier" _FS_ "MakiStandFeathered.png", "SizingPlusThreeXFeathered.png", 100, 87, 45, 91);
	TestImageOpacitySizingBlitter("Output" _FS_ "ImageOpacityCopier", "ImageOpacityCopier" _FS_ "MakiStandFeathered.png", "SizingPlusFourXFeathered.png", 100, 87, 46, 91);
	TestImageOpacitySizingBlitter("Output" _FS_ "ImageOpacityCopier", "ImageOpacityCopier" _FS_ "MakiStandFeathered.png", "SizingPlusFiveXFeathered.png", 100, 87, 47, 91);
	TestImageOpacitySizingBlitter("Output" _FS_ "ImageOpacityCopier", "ImageOpacityCopier" _FS_ "MakiStandFeathered.png", "SizingDoubleXFeathered.png", 100, 87, 82, 91);
	TestImageOpacitySizingBlitter("Output" _FS_ "ImageOpacityCopier", "ImageOpacityCopier" _FS_ "MakiStandFeathered.png", "SizingDoublePlusOneXFeathered.png", 100, 87, 83, 91);
	TestImageOpacitySizingBlitter("Output" _FS_ "ImageOpacityCopier", "ImageOpacityCopier" _FS_ "MakiStandFeathered.png", "SizingOneXFeathered.png", 100, 87, 1, 91);
	TestImageOpacitySizingBlitter("Output" _FS_ "ImageOpacityCopier", "ImageOpacityCopier" _FS_ "MakiStandFeathered.png", "SizingZeroXFeathered.png", 100, 87, 0, 91);
	TestImageOpacitySizingBlitter("Output" _FS_ "ImageOpacityCopier", "ImageOpacityCopier" _FS_ "MakiStandFeathered.png", "SizingTwoXFeathered.png", 100, 87, 2, 91);
	TestImageOpacitySizingBlitter("Output" _FS_ "ImageOpacityCopier", "ImageOpacityCopier" _FS_ "MakiStandFeathered.png", "SizingFourXFeathered.png", 100, 87, 4, 91);
	TestImageOpacitySizingBlitter("Output" _FS_ "ImageOpacityCopier", "ImageOpacityCopier" _FS_ "MakiStandFeathered.png", "SizingEightXFeathered.png", 100, 87, 8, 91);
	TestImageOpacitySizingBlitter("Output" _FS_ "ImageOpacityCopier", "ImageOpacityCopier" _FS_ "MakiStandFeathered.png", "SizingFifteenXFeathered.png", 100, 87, 15, 91);
}


//////////////////////////////////////////////////////////////////////////
//
// An opaque image sized onto an image with the channels given: each pixel
// in the clip is the source's under its middle, and every other byte is as
// it was, but for a byte that's ignored.  iColour is where red is in a
// destination pixel, iStep how far on green is, and iOpacity and iOther
// where its opacity and a channel of its own are, or -1.
//
//////////////////////////////////////////////////////////////////////////
//noinspection LongParameterList: a test's cases, each a call.
static void TestImageOpacitySizedOnto(Ptr<CImage> pDest, int32 iColour, int32 iStep, int32 iOpacity, int32 iOther, SInt32Vec2 sPlace, SInt32Vec2 sSize, CInt32Rect* pcClip)
{
	Ptr<CImage>		pSource;
	Ptr<CImageCel>	pCel;
	CImageBlitter	cBlitter;
	SInt32Vec2		sFrom;
	uint8*			puiSource;
	uint8*			puiDest;
	int32			iStride;
	int32			iWrong;
	int32			i;
	int32			x;
	int32			y;
	bool			bIn;

	pSource = OPMalloc<CImage>((uint32)7, (uint32)5, PT_uint8, IMAGE_OPACITY, IMAGE_DIFFUSE_BLUE, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_RED, CHANNEL_STOP);
	puiSource = (uint8*)pSource->GetData();
	for (i = 0; i < 7 * 5 * 4; i++)
	{
		puiSource[i] = (i % 4 == 0) ? 255 : (uint8)(i + 1);
	}
	iStride = (int32)pDest->GetPixelByteStride();
	puiDest = (uint8*)pDest->GetData();
	memset(puiDest, 200, (size)pDest->GetWidth() * pDest->GetHeight() * iStride);

	pCel = OPMalloc<CImageCel>(pSource);
	cBlitter.Init(pCel, pDest);
	AssertTrue(cBlitter.Configure(&gcImageRowBlitterFactory, true));
	AssertTrue(cBlitter.Blit(sPlace.x, sPlace.y, sSize.x, sSize.y, pcClip));
	cBlitter.Kill();

	iWrong = 0;
	puiDest = (uint8*)pDest->GetConstData();
	for (y = 0; y < (int32)pDest->GetHeight(); y++)
	{
		for (x = 0; x < (int32)pDest->GetWidth(); x++, puiDest += iStride)
		{
			bIn = (x >= sPlace.x) && (y >= sPlace.y) && (x < sPlace.x + sSize.x) && (y < sPlace.y + sSize.y);
			bIn = bIn && ((pcClip == NULL) || ((x >= pcClip->GetLeft()) && (y >= pcClip->GetTop()) && (x < pcClip->GetRight()) && (y < pcClip->GetBottom())));
			if (bIn)
			{
				sFrom.Init((2 * (x - sPlace.x) + 1) * 7 / (2 * sSize.x), (2 * (y - sPlace.y) + 1) * 5 / (2 * sSize.y));
			}
			for (i = 0; i < 3; i++)
			{
				iWrong += (puiDest[iColour + i * iStep] != (bIn ? puiSource[(sFrom.y * 7 + sFrom.x) * 4 + 3 - i] : 200)) ? 1 : 0;
			}
			iWrong += ((iOpacity != -1) && (puiDest[iOpacity] != (bIn ? 255 : 200))) ? 1 : 0;
			iWrong += ((iOther != -1) && (puiDest[iOther] != 200)) ? 1 : 0;
		}
	}
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
// Rows that are drawn more than once are the one above them copied, when
// that's all there is of their pixels.
//
//////////////////////////////////////////////////////////////////////////
void TestImageOpacitySizedRows(void)
{
	SInt32Vec2	asSizes[6] = { SInt32Vec2(21, 15), SInt32Vec2(14, 10), SInt32Vec2(28, 5), SInt32Vec2(7, 20), SInt32Vec2(17, 13), SInt32Vec2(4, 3) };
	SInt32Vec2	asPlaces[3] = { SInt32Vec2(3, 2), SInt32Vec2(-4, -5), SInt32Vec2(20, 11) };
	CInt32Rect	cClip;
	int32		iSize;
	int32		iPlace;
	int32		iClip;

	ObjectsInit();
	{
		Ptr<CImage>	pIgnored;
		Ptr<CImage>	pColours;
		Ptr<CImage>	pOpacity;
		Ptr<CImage>	pOther;

		pIgnored = OPMalloc<CImage>((uint32)32, (uint32)24, PT_uint8, IMAGE_DIFFUSE_BLUE, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_RED, IMAGE_IGNORED, CHANNEL_STOP);
		pColours = OPMalloc<CImage>((uint32)32, (uint32)24, PT_uint8, IMAGE_DIFFUSE_BLUE, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_RED, CHANNEL_STOP);
		pOpacity = OPMalloc<CImage>((uint32)32, (uint32)24, PT_uint8, IMAGE_OPACITY, IMAGE_DIFFUSE_BLUE, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_RED, CHANNEL_STOP);
		pOther = OPMalloc<CImage>((uint32)32, (uint32)24, PT_uint8, IMAGE_DIFFUSE_BLUE, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_RED, IMAGE_ILLUMINATION_RED, CHANNEL_STOP);
		cClip.Init(5, 4, 19, 17);
		for (iSize = 0; iSize < 6; iSize++)
		{
			for (iPlace = 0; iPlace < 3; iPlace++)
			{
				for (iClip = 0; iClip < 2; iClip++)
				{
					TestImageOpacitySizedOnto(pIgnored, 2, -1, -1, -1, asPlaces[iPlace], asSizes[iSize], (iClip == 1) ? &cClip : NULL);
					TestImageOpacitySizedOnto(pColours, 2, -1, -1, -1, asPlaces[iPlace], asSizes[iSize], (iClip == 1) ? &cClip : NULL);
					TestImageOpacitySizedOnto(pOpacity, 3, -1, 0, -1, asPlaces[iPlace], asSizes[iSize], (iClip == 1) ? &cClip : NULL);
					TestImageOpacitySizedOnto(pOther, 2, -1, -1, 3, asPlaces[iPlace], asSizes[iSize], (iClip == 1) ? &cClip : NULL);
				}
			}
		}
	}
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertRGBAPixel(uint8 r, uint8 g, uint8 b, uint8 a, uint8* puiPixel)
{
	AssertInt(r, puiPixel[0]);
	AssertInt(g, puiPixel[1]);
	AssertInt(b, puiPixel[2]);
	AssertInt(a, puiPixel[3]);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestImageOpacityPremultipliedBlend(void)
{
	ObjectsInit();
	{
		Ptr<CImage>		pSource;
		Ptr<CImage>		pDest;
		Ptr<CImage>		pOpaque;
		uint8			auiSource[8] = { 0, 0, 128, 128,  255, 255, 255, 255 };  //Half transparent blue then white, multiplied by their opacity.
		uint8			auiDest[12] = { 200, 0, 0, 255,  0, 0, 0, 0,  10, 20, 30, 64 };
		uint8*			puiDest;
		uint8*			puiOpaque;
		CInt32Rect		cClip;

		pSource = OPMalloc<CImage>(2, 1, CFT_RGBA, CCO_RGB, CRGB_24bit, ARGB_8bit);
		memcpy(pSource->GetData(), auiSource, 8);
		pDest = OPMalloc<CImage>(3, 1, CFT_RGBA, CCO_RGB, CRGB_24bit, ARGB_8bit);
		puiDest = (uint8*)pDest->GetData();

		//Over opaque red, over nothing (the source is unchanged) and clipped off the right.
		memcpy(puiDest, auiDest, 12);
		AssertTrue(BlendPremultipliedImage(pSource, pDest, 0, 0));
		AssertRGBAPixel(100, 0, 128, 255, &puiDest[0]);
		AssertRGBAPixel(255, 255, 255, 255, &puiDest[4]);
		AssertRGBAPixel(10, 20, 30, 64, &puiDest[8]);

		memcpy(puiDest, auiDest, 12);
		AssertTrue(BlendPremultipliedImage(pSource, pDest, 1, 0));
		AssertRGBAPixel(200, 0, 0, 255, &puiDest[0]);
		AssertRGBAPixel(0, 0, 128, 128, &puiDest[4]);
		AssertRGBAPixel(255, 255, 255, 255, &puiDest[8]);

		memcpy(puiDest, auiDest, 12);
		AssertTrue(BlendPremultipliedImage(pSource, pDest, 2, 0));
		AssertRGBAPixel(200, 0, 0, 255, &puiDest[0]);
		AssertRGBAPixel(0, 0, 0, 0, &puiDest[4]);
		AssertRGBAPixel(5, 10, 143, 160, &puiDest[8]);

		//Clipped off the left and the top.
		memcpy(puiDest, auiDest, 12);
		AssertTrue(BlendPremultipliedImage(pSource, pDest, -1, 0));
		AssertRGBAPixel(255, 255, 255, 255, &puiDest[0]);
		AssertRGBAPixel(0, 0, 0, 0, &puiDest[4]);
		AssertTrue(BlendPremultipliedImage(pSource, pDest, 0, -1));
		AssertRGBAPixel(255, 255, 255, 255, &puiDest[0]);
		AssertTrue(BlendPremultipliedImage(pSource, pDest, 3, 0));
		AssertRGBAPixel(10, 20, 30, 64, &puiDest[8]);

		//Only the destination pixels inside the clip are blended.
		memcpy(puiDest, auiDest, 12);
		cClip.Init(1, 0, 2, 1);
		AssertTrue(BlendPremultipliedImage(pSource, pDest, 0, 0, &cClip));
		AssertRGBAPixel(200, 0, 0, 255, &puiDest[0]);
		AssertRGBAPixel(255, 255, 255, 255, &puiDest[4]);
		AssertRGBAPixel(10, 20, 30, 64, &puiDest[8]);
		memcpy(puiDest, auiDest, 12);
		cClip.Init(-5, -5, 1, 5);
		AssertTrue(BlendPremultipliedImage(pSource, pDest, 0, 0, &cClip));
		AssertRGBAPixel(100, 0, 128, 255, &puiDest[0]);
		AssertRGBAPixel(0, 0, 0, 0, &puiDest[4]);
		memcpy(puiDest, auiDest, 12);
		cClip.Init(0, 1, 3, 2);
		AssertTrue(BlendPremultipliedImage(pSource, pDest, 0, 0, &cClip));
		AssertRGBAPixel(200, 0, 0, 255, &puiDest[0]);
		AssertRGBAPixel(0, 0, 0, 0, &puiDest[4]);

		//A destination without opacity only has its colour blended.
		pOpaque = OPMalloc<CImage>(1, 1, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		puiOpaque = (uint8*)pOpaque->GetData();
		puiOpaque[0] = 200;
		puiOpaque[1] = 0;
		puiOpaque[2] = 0;
		AssertTrue(BlendPremultipliedImage(pSource, pOpaque, 0, 0));
		AssertInt(100, puiOpaque[0]);
		AssertInt(0, puiOpaque[1]);
		AssertInt(128, puiOpaque[2]);

		//The source must have opacity.
		AssertFalse(BlendPremultipliedImage(pOpaque, pDest, 0, 0));
	}
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
// A cel premultiplied is a copy: each colour byte times its pixel's
// opacity, rounded, the opacity kept, the cel's part of the image the
// same, and the cel given untouched.  An image without opacity can't be.
//
//////////////////////////////////////////////////////////////////////////
void TestImageOpacityPremultiplyCel(void)
{
	ObjectsInit();
	{
		Ptr<CImage>		pImage;
		Ptr<CImage>		pOpaque;
		Ptr<CImageCel>	pCel;
		Ptr<CImageCel>	pPremultiplied;
		uint8			auiPixels[16] = { 200, 100, 50, 255,  200, 100, 50, 128,  200, 100, 50, 0,  10, 20, 30, 64 };
		uint8*			puiData;
		CInt32Rect		cBounds;

		pImage = OTMalloc<CImage>(4, 1, CFT_RGBA, CCO_RGB, CRGB_24bit, ARGB_8bit);
		memcpy(pImage->GetData(), auiPixels, 16);
		pCel = OTMalloc<CImageCel>(pImage, 1, 0, 4, 1);

		pPremultiplied = PremultiplyImageCel(pCel);
		AssertTrue(pPremultiplied.IsNotNull());
		AssertFalse(pPremultiplied->GetSourceImage() == pImage);
		puiData = (uint8*)pPremultiplied->GetSourceImage()->GetData();
		AssertRGBAPixel(200, 100, 50, 255, &puiData[0]);
		AssertRGBAPixel(100, 50, 25, 128, &puiData[4]);
		AssertRGBAPixel(0, 0, 0, 0, &puiData[8]);
		AssertRGBAPixel(3, 5, 8, 64, &puiData[12]);
		AssertRGBAPixel(200, 100, 50, 128, &((uint8*)pImage->GetData())[4]);
		pPremultiplied->GetImageSourceBounds(&cBounds);
		AssertInt(1, cBounds.GetLeft());
		AssertInt(3, cBounds.GetWidth());

		pOpaque = OTMalloc<CImage>(1, 1, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		AssertTrue(PremultiplyImageCel(OTMalloc<CImageCel>(pOpaque)).IsNull());
	}
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
// A byte the way blending a premultiplied pixel gives it, written out
// from the formula: uiSource + uiDest * (255 - uiAlpha) / 255, rounded,
// no more than 255.
//
//////////////////////////////////////////////////////////////////////////
uint8 ExpectedPremultipliedByte(size uiSource, size uiDest, size uiAlpha)
{
	size	uiResult;

	uiResult = uiSource + (uiDest * (255 - uiAlpha) + 127) / 255;
	return (uint8)((uiResult > 255) ? 255 : uiResult);
}


//////////////////////////////////////////////////////////////////////////
//
// Every kind of source pixel (empty, transparent with colour, opaque and
// in between) over a destination with and without opacity, as the
// window's blue, green, red, opacity canvases are, and clipped: each byte
// is what the formula gives.
//
//////////////////////////////////////////////////////////////////////////
void TestImageOpacityPremultipliedBlendEveryPixel(void)
{
	ObjectsInit();
	{
		Ptr<CImage>		pSource;
		Ptr<CImage>		pDest;
		uint8			auiBefore[16 * 8 * 4];
		uint8*			puiSource;
		uint8*			puiDest;
		uint32			uiRandom;
		size			i;
		size			uiPixel;
		size			uiChannel;
		size			uiAlpha;
		size			uiWrong;
		int32			x;
		int32			y;
		bool			bDestOpacity;
		bool			bInside;
		CInt32Rect		cClip;
		uint8			uiExpected;

		pSource = OPMalloc<CImage>(16, 8, PT_uint8, IMAGE_DIFFUSE_BLUE, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_RED, IMAGE_OPACITY, CHANNEL_STOP);
		puiSource = (uint8*)pSource->GetData();
		uiRandom = 12345;
		for (uiPixel = 0; uiPixel < 16 * 8; uiPixel++)
		{
			for (uiChannel = 0; uiChannel < 4; uiChannel++)
			{
				uiRandom = uiRandom * 1103515245 + 12345;
				puiSource[uiPixel * 4 + uiChannel] = (uint8)(uiRandom >> 16);
			}
			//A quarter each: empty, opaque, transparent with colour, and in between (premultiplied, so no colour above it).
			uiAlpha = puiSource[uiPixel * 4 + 3];
			switch (uiPixel % 4)
			{
			case 0:
				memset(&puiSource[uiPixel * 4], 0, 4);
				break;
			case 1:
				puiSource[uiPixel * 4 + 3] = 255;
				break;
			case 2:
				puiSource[uiPixel * 4 + 3] = 0;
				break;
			default:
				for (uiChannel = 0; uiChannel < 3; uiChannel++)
				{
					puiSource[uiPixel * 4 + uiChannel] = (uint8)(puiSource[uiPixel * 4 + uiChannel] * uiAlpha / 255);
				}
				break;
			}
		}

		for (i = 0; i < 2; i++)
		{
			bDestOpacity = (i == 0);
			pDest = OPMalloc<CImage>(16, 8, PT_uint8, IMAGE_DIFFUSE_BLUE, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_RED, bDestOpacity ? IMAGE_OPACITY : IMAGE_IGNORED, CHANNEL_STOP);
			puiDest = (uint8*)pDest->GetData();
			for (uiChannel = 0; uiChannel < 16 * 8 * 4; uiChannel++)
			{
				uiRandom = uiRandom * 1103515245 + 12345;
				auiBefore[uiChannel] = (uint8)(uiRandom >> 16);
			}
			memcpy(puiDest, auiBefore, 16 * 8 * 4);

			//Half the source, moved one right and one down, and cut by the clip.
			cClip.Init(2, 2, 13, 7);
			AssertTrue(BlendPremultipliedImage(pSource, pDest, 1, 1, &cClip));

			uiWrong = 0;
			for (y = 0; y < 8; y++)
			{
				for (x = 0; x < 16; x++)
				{
					bInside = (x >= 2) && (x < 13) && (y >= 2) && (y < 7);
					uiPixel = (size)((y - 1) * 16 + (x - 1));
					for (uiChannel = 0; uiChannel < 4; uiChannel++)
					{
						uiExpected = auiBefore[(y * 16 + x) * 4 + uiChannel];
						if (bInside && ((uiChannel < 3) || bDestOpacity))
						{
							uiExpected = ExpectedPremultipliedByte(puiSource[uiPixel * 4 + uiChannel], uiExpected, puiSource[uiPixel * 4 + 3]);
						}
						if (puiDest[(y * 16 + x) * 4 + uiChannel] != uiExpected)
						{
							uiWrong++;
						}
					}
				}
			}
			AssertSize(0, uiWrong);
		}
	}
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
// A cel's opacity as its blitter finds it, of an image whose opacity is a
// byte (read as bytes since DRGViewPlan D-10): its pixels all 255, some
// 0, or one between; a partly covered pixel outside the cel doesn't
// count.
//
//////////////////////////////////////////////////////////////////////////
static EColourOpacity TestImageOpacityOf(uint8 uiInside, uint8 uiOutside)
{
	Ptr<CImage>			pImage;
	Ptr<CImage>			pDest;
	Ptr<CImageCel>		pCel;
	Ptr<CImageBlitter>	pBlitter;
	uint8*				puiPixel;
	size				i;
	EColourOpacity		eOpacity;

	pImage = OPMalloc<CImage>(8, 8, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, IMAGE_OPACITY, CHANNEL_STOP);
	puiPixel = (uint8*)pImage->GetData();
	for (i = 0; i < 64; i++)
	{
		puiPixel[i * 4 + 0] = 10;
		puiPixel[i * 4 + 1] = 20;
		puiPixel[i * 4 + 2] = 30;
		puiPixel[i * 4 + 3] = 0xFF;
	}
	puiPixel[(3 * 8 + 4) * 4 + 3] = uiInside;	//(4, 3), inside the cel.
	puiPixel[(7 * 8 + 7) * 4 + 3] = uiOutside;	//(7, 7), outside it.
	pCel = OPMalloc<CImageCel>(pImage, 1, 1, 6, 6);
	pDest = OPMalloc<CImage>(16, 16, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
	pBlitter = OTMalloc<CImageBlitter>(pCel, pDest);
	AssertTrue(pBlitter->Configure(&gcImageRowBlitterFactory, false));
	eOpacity = pBlitter->GetSourceOpacity();
	pBlitter = NULL;
	pDest = NULL;
	pCel = NULL;
	pImage = NULL;
	return eOpacity;
}


void TestImageOpacityByteFormat(void)
{
	ObjectsInit();
	AssertInt(CPO_Opaque, TestImageOpacityOf(0xFF, 0xFF));
	AssertInt(CPO_Transparent, TestImageOpacityOf(0, 0xFF));
	AssertInt(CPO_Translucent, TestImageOpacityOf(0x80, 0xFF));
	AssertInt(CPO_Opaque, TestImageOpacityOf(0xFF, 0x80));
	AssertInt(CPO_Opaque, TestImageOpacityOf(0xFF, 0));
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestImageOpacity(void)
{
	BeginTests();

	DataIOInit();
	
	TestImageOpacityOpaqueBlitter();
	TestImageOpacityTranslucentBlitter();
	TestImageOpacityOpaqueSizingBlitter();
	TestImageOpacityTranslucentSizingBlitter();
	TestImageOpacitySizedRows();
	TestImageOpacityPremultipliedBlend();
	TestImageOpacityPremultipliedBlendEveryPixel();
	TestImageOpacityPremultiplyCel();
	TestImageOpacityByteFormat();

	DataIOKill();

	TestStatistics();
}

