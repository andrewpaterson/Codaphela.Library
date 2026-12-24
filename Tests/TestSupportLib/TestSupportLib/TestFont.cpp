#include <string.h>
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/UTF8.h"
#include "BaseLib/UTF16.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/Timer.h"
#include "BaseLib/MemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageReader.h"
#include "SupportLib/ImageWriter.h"
#include "SupportLib/Font.h"
#include "SupportLib/FontFactory.h"
#include "SupportLib/Text.h"
#include "SupportLib/TextNewLine.h"
#include "SupportLib/SimpleTextReader.h"
#include "SupportLib/TextUTF16Short.h"
#include "SupportLib/TextUTF16Long.h"
#include "SupportLib/TextUTF16Multi.h"
#include "SupportLib/TextLayout.h"
#include "SupportLib/GlyphListFontDraw.h"
#include "SupportLib/MapFontDraw.h"
#include "SupportLib/Maps.h"
#include "SupportLib/MapViewport.h"
#include "SupportLib/TrueTypeFont.h"
#include "SupportLib/TrueTypeFontFactory.h"
#include "SupportLib/FontWriter.h"
#include "SupportLib/FontReader.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertFile.h"
#ifdef LINUX_GNU
#if __has_include(<valgrind/valgrind.h>)
#include <valgrind/valgrind.h>
#define TEST_FONT_UNDER_VALGRIND	(RUNNING_ON_VALGRIND != 0)
#endif // __has_include(<valgrind/valgrind.h>)
#endif // LINUX_GNU
#ifndef TEST_FONT_UNDER_VALGRIND
#define TEST_FONT_UNDER_VALGRIND	false
#endif // !TEST_FONT_UNDER_VALGRIND


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertUTFChar(char* szExpected, char* szActual, size uiActualLength)
{
	size	uiExpectedLength;

	uiExpectedLength = strlen(szExpected);
	AssertSize(uiExpectedLength, uiActualLength);
	AssertMemory(szExpected, szActual, uiActualLength);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFontCreateFont(void)
{
	ObjectsInit();
	{
		CFontFactory				cFactory;
		CFontImportParameters		cImportParams;
		CFontCreationParameters		cCreateParams;
		CChars						szCharacterFile;
		CChars						szImageFile;
		Ptr<CFont>					pFont;
		char						szDirectory[] = { "Input" _FS_ "Font Pack" _FS_ };
		bool						bExists;
		SIndexTreeMemoryIterator	sIter;
		char						szCharacter[5];
		size						uiLength;

		cCreateParams.Init(8, 8);

		szCharacterFile.Init(szDirectory);
		szCharacterFile.Append("anuvverbubbla_8x8.txt");
		szImageFile.Init(szDirectory);
		szImageFile.Append("anuvverbubbla_8x8.png");

		bExists = cImportParams.Init(szImageFile.Text(), szCharacterFile.Text(), 8, 8);
		AssertTrue(bExists);
		cFactory.Init();
		pFont = cFactory.Generate(&cImportParams, &cCreateParams);
		AssertTrue(pFont.IsNotNull());

		AssertSize(73, pFont->NumGlyphs());

		memset(szCharacter, 0, 5);
		memset(szCharacter, 0x7F, 4);
		AssertTrue(pFont->StartIteration(&sIter, (uint8*)szCharacter, &uiLength, 4));
		AssertUTFChar("\x5&", szCharacter, uiLength);
		AssertTrue(pFont->Iterate(&sIter, (uint8*)szCharacter, &uiLength, 4));
		AssertTrue(pFont->Iterate(&sIter, (uint8*)szCharacter, &uiLength, 4));
		AssertTrue(pFont->Iterate(&sIter, (uint8*)szCharacter, &uiLength, 4));
		AssertTrue(pFont->Iterate(&sIter, (uint8*)szCharacter, &uiLength, 4));
		AssertTrue(pFont->Iterate(&sIter, (uint8*)szCharacter, &uiLength, 4));
		AssertTrue(pFont->Iterate(&sIter, (uint8*)szCharacter, &uiLength, 4));
		AssertTrue(pFont->Iterate(&sIter, (uint8*)szCharacter, &uiLength, 4));
		sIter.Kill();

		cFactory.Kill();
		cImportParams.Kill();

		szCharacterFile.Kill();
		szImageFile.Kill();
	}
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CFont> CreateFont(char* szFontName, int iCharWidth, int iCharHeight)
{
	CFontFactory				cFactory;
	CFontImportParameters		cImportParams;
	CFontCreationParameters		cCreateParams;
	CChars						szCharacterFile;
	CChars						szImageFile;
	Ptr<CFont>					pFont;
	char						szDirectory[] = { "Input" _FS_ "Font Pack" _FS_ };
	bool						bExists;

	cCreateParams.Init(iCharWidth, iCharHeight);

	szCharacterFile.Init(szDirectory);
	szCharacterFile.Append(szFontName);
	szCharacterFile.Append(".txt");
	szImageFile.Init(szDirectory);
	szImageFile.Append(szFontName);
	szImageFile.Append(".png");

	bExists = cImportParams.Init(szImageFile.Text(), szCharacterFile.Text(), iCharWidth, iCharHeight);
	if (!bExists)
	{
		szCharacterFile.Kill();
		szImageFile.Kill();
		cImportParams.Kill();
		return NULL;
	}
	
	cFactory.Init();
	pFont = cFactory.Generate(&cImportParams, &cCreateParams);
	szCharacterFile.Kill();
	szImageFile.Kill();
	cFactory.Kill();
	cImportParams.Kill();

	return pFont;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFontLookupText(void)
{
	ObjectsInit();
	{
		Ptr<CFont>			pFont;
		Ptr<CText>			pText;
		CSimpleTextReader	cTextReader;
		size				uiNumRuns;
		size				uiNumElements;
		CTextRun*			pcRun;
		CTextElement*		pcElement;
		CTextUTF16Short*	pcUTF16Short;
		CChars				sz;

		pFont = CreateFont("anuvverbubbla_8x8", 8, 8);
		cTextReader.Init(&pFont);
		pText = cTextReader.Read(LT_Persistent, "Input" _FS_ "Text" _FS_ "Test1 anuvverbubbla.txt");
		cTextReader.Kill();

		uiNumRuns = pText->NumRuns();
		AssertSize(3, uiNumRuns);

		pcRun = pText->GetRun(0);
		uiNumElements = pcRun->NumElements();
		AssertSize(2, uiNumElements);
		pcElement = pcRun->GetElement(0);
		AssertString("CTextUTF16Short", pcElement->ClassName());
		pcUTF16Short = (CTextUTF16Short*)pcElement;
		sz.Init();
		pcUTF16Short->PrintAsASCII(&sz);
		AssertString("¿BACK IN THE DÄY?  ! ", sz.Text());
		sz.Kill();
		pcElement = pcRun->GetElement(1);
		AssertString("CTextNewLine", pcElement->ClassName());

		pcRun = pText->GetRun(1);
		uiNumElements = pcRun->NumElements();
		AssertSize(2, uiNumElements);
		pcElement = pcRun->GetElement(0);
		AssertString("CTextUTF16Short", pcElement->ClassName());
		pcUTF16Short = (CTextUTF16Short*)pcElement;
		sz.Init();
		pcUTF16Short->PrintAsASCII(&sz);
		AssertString(" Ñ = (5   3 + 7 / 2)", sz.Text());
		sz.Kill();
		pcElement = pcRun->GetElement(1);
		AssertString("CTextNewLine", pcElement->ClassName());

		pcRun = pText->GetRun(2);
		uiNumElements = pcRun->NumElements();
		AssertSize(2, uiNumElements);
		pcElement = pcRun->GetElement(0);
		AssertString("CTextUTF16Short", pcElement->ClassName());
		pcUTF16Short = (CTextUTF16Short*)pcElement;
		sz.Init();
		pcUTF16Short->PrintAsASCII(&sz);
		AssertString("  ©< >© UNICORNS  ", sz.Text());
		sz.Kill();
		pcElement = pcRun->GetElement(1);
		AssertString("CTextNewLine", pcElement->ClassName());

		pText->Kill();
		pFont = NULL;
	}
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
// A file that starts with UTF-16's byte order mark, either way round, is read
// to its end and no further.
//
//////////////////////////////////////////////////////////////////////////
void TestFontUTF16File(void)
{
	ObjectsInit();
	{
		Ptr<CFont>			pFont;
		Ptr<CText>			pText;
		CSimpleTextReader	cTextReader;
		CFileUtil			cFileUtil;
		CFileBasic			cFile;
		CChars				sz;
		const char*			szText = "ABCDEFGH";
		uint8				auiText[18];
		size				i;
		size				uiOrder;

		pFont = CreateFont("anuvverbubbla_8x8", 8, 8);
		cFileUtil.MakeDir("Output" _FS_ "Text");
		for (uiOrder = 0; uiOrder < 2; uiOrder++)
		{
			auiText[uiOrder] = 0xFF;
			auiText[1 - uiOrder] = 0xFE;
			for (i = 0; i < 8; i++)
			{
				auiText[2 + i * 2 + uiOrder] = (uint8)szText[i];
				auiText[2 + i * 2 + 1 - uiOrder] = 0;
			}
			cFile.Init(DiskFile("Output" _FS_ "Text" _FS_ "UTF16.txt"));
			AssertTrue(cFile.Open(EFM_Write_Create));
			AssertTrue(cFile.WriteData(auiText, sizeof(auiText)));
			AssertTrue(cFile.Close());
			cFile.Kill();

			cTextReader.Init(&pFont);
			pText = cTextReader.Read(LT_Persistent, "Output" _FS_ "Text" _FS_ "UTF16.txt");
			cTextReader.Kill();
			AssertTrue(pText.IsNotNull());
			if (pText.IsNotNull())
			{
				AssertSize(1, pText->NumRuns());
				AssertSize(1, pText->GetRun(0)->NumElements());
				sz.Init();
				((CTextUTF16Short*)pText->GetRun(0)->GetElement(0))->PrintAsASCII(&sz);
				AssertString("ABCDEFGH", sz.Text());
				sz.Kill();
			}
			pText = NULL;
		}
		pFont = NULL;
	}
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
// Text that isn't valid UTF-8, or has a character joined from more code points than
// the reader's buffer holds, is refused.  U+FFFD is a character like any other.
//
//////////////////////////////////////////////////////////////////////////
void TestFontInvalidText(void)
{
	ObjectsInit();
	{
		Ptr<CFont>			pFont;
		Ptr<CText>			pText;
		CSimpleTextReader	cTextReader;
		CUTF8				cUTF8;
		const char*			aszInvalid[] = { "A\xFF" "A", "A\xC3" "A", "\xE2\x82",
											 "\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA8" };
		size				i;

		pFont = CreateFont("anuvverbubbla_8x8", 8, 8);
		cTextReader.Init(&pFont);
		for (i = 0; i < 4; i++)
		{
			cUTF8.Init(aszInvalid[i]);
			pText = cTextReader.Read(LT_Persistent, &cUTF8, true);
			AssertTrue(pText.IsNull());
			cUTF8.Kill();
		}

		cUTF8.Init("A\xEF\xBF\xBD" "A");
		pText = cTextReader.Read(LT_Persistent, &cUTF8, true);
		AssertTrue(pText.IsNotNull());
		cUTF8.Kill();
		cTextReader.Kill();
		pText = NULL;
		pFont = NULL;
	}
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
// A new line is allocated its own size, not CTextUTF16Multi's (the line
// it was copied from): what AllocateNewLine takes from the text's
// allocator is what a CTextNewLine takes.
//
//////////////////////////////////////////////////////////////////////////
void TestFontAllocateNewLine(void)
{
	ObjectsInit();
	{
		CMemoryAllocator	cAllocator;
		Ptr<CText>			pText;
		CTextNewLine*		pcNewLine;
		void*				pvExpected;
		uint64				ulliBefore;
		uint64				ulliNewLine;
		uint64				ulliExpected;

		cAllocator.Init();
		pText = OPMalloc<CText>(&cAllocator);

		ulliBefore = cAllocator.GetMemory()->GetTotalAllocatedMemory();
		pcNewLine = pText->AllocateNewLine();
		AssertNotNull(pcNewLine);
		AssertTrue(pcNewLine->IsNewLine());
		ulliNewLine = cAllocator.GetMemory()->GetTotalAllocatedMemory() - ulliBefore;

		pvExpected = cAllocator.Malloc(sizeof(CTextNewLine));
		ulliExpected = cAllocator.GetMemory()->GetTotalAllocatedMemory() - ulliBefore - ulliNewLine;
		AssertLong(ulliExpected, ulliNewLine);

		cAllocator.Free(pvExpected);
		pcNewLine->Kill();
		cAllocator.Free(pcNewLine);
		pText = NULL;
		cAllocator.Kill();
	}
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertGlyph(int iXExpected, int iYExpected, char* szExpected, SGlyphPosition* psGlyph)
{
	CChars						sz;

	AssertInt((int32)iXExpected, psGlyph->sPosition.x);
	AssertInt((int32)iYExpected, psGlyph->sPosition.y);
	sz.Init();
	psGlyph->pcGlyph->Print(&sz);
	AssertString(szExpected, sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFontGetGlyphsFromText(void)
{
	ObjectsInit();
	{
		Ptr<CFont>					pFont;
		Ptr<CText>					pText;
		CSimpleTextReader			cTextReader;
		CTextLayout					cLayout;
		Ptr<CGlyphListFontDraw>		pFontDraw;
		CArrayGlyphPosition* pacGlyphs;

		pFont = CreateFont("anuvverbubbla_8x8", 8, 8);
		cTextReader.Init(&pFont);
		pText = cTextReader.Read(LT_Persistent, "Input" _FS_ "Text" _FS_ "Test1 anuvverbubbla.txt");
		cTextReader.Kill();

		pFontDraw = OTMalloc<CGlyphListFontDraw>();

		cLayout.Init();
		cLayout.Layout(pFontDraw, pText);
		cLayout.Kill();

		pacGlyphs = pFontDraw->GetGlyphs();
		AssertSize(59, pacGlyphs->NumElements());
		AssertGlyph(0, 0,
			"    ··  \n"
			"   ·••· \n"
			"   ···  \n"
			" ···OO· \n"
			"·•@@@•· \n"
			"·OO·····\n"
			"··ooooo·\n"
			" ·······\n", pacGlyphs->Get(0));
		AssertGlyph(8, 0,
			"······· \n"
			"·•••••··\n"
			"·oo··o•·\n"
			"·OOOOo· \n"
			"·@@··@o·\n"
			"·OOOOOO·\n"
			"·ooooo··\n"
			"······· \n", pacGlyphs->Get(1));
		AssertGlyph(16, 0,
			" ······ \n"
			"··••••··\n"
			"·oo···o·\n"
			"·OOOOOO·\n"
			"·@@···@·\n"
			"·OO· ·O·\n"
			"·oo· ·o·\n"
			"···· ···\n", pacGlyphs->Get(2));
		AssertGlyph(24, 0,
			" ·······\n"
			"··•••••·\n"
			"·oo·····\n"
			"·OO·    \n"
			"·@@·····\n"
			"·OOOOOO·\n"
			"··ooooo·\n"
			" ·······\n", pacGlyphs->Get(3));

		AssertGlyph(144, 0,
			"", pacGlyphs->Get(18));
		AssertGlyph(152, 0,
			" ··· \n"
			"·•••·\n"
			"·oo··\n"
			"·O·· \n"
			" ··  \n"
			"·OO· \n"
			"·oo· \n"
			" ··  \n", pacGlyphs->Get(19));
		AssertGlyph(160, 0,
			" ·· ·· \n"
			"··•·•··\n"
			"·OO•OO·\n"
			" ·@@@· \n"
			"  ·O·  \n"
			"   ·   \n", pacGlyphs->Get(20));

		AssertGlyph(24, 8,
			"······\n"
			"·oooo·\n"
			"······\n"
			"·@@@@·\n"
			"······\n", pacGlyphs->Get(24));
		AssertGlyph(64, 8,
			"   ··   \n"
			"  ····  \n"
			" ··oo·· \n"
			"··OOOO··\n"
			" ·•@@•· \n"
			"··OOOO··\n"
			"·o····o·\n"
			"···  ···\n", pacGlyphs->Get(29));

		pFontDraw->Kill();
		pText->Kill();
		pFont = NULL;
	}
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFontMapFontWriteToImage(void)
{
	char		szDirectory[] = "Output" _FS_ "MapFontDraw";
	CFileUtil	cFileUtil;

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
	AssertTrue(cFileUtil.TouchDir(szDirectory));

	ObjectsInit();
	{
		Ptr<CFont>			pFont;
		Ptr<CRoot>			pRoot;
		Ptr<CText>			pText;
		CSimpleTextReader	cTextReader;
		Ptr<CTextLayout>	pLayout;
		Ptr<CMapFontDraw>	pFontDraw;
		Ptr<CSpriteMap>		pSpriteMap;
		Ptr<CImage>			pImage;
		CChars				szOutputFilename;
		CChars				szInputFilename;
		bool				bWritten;

		pRoot = ORoot();
		pFont = CreateFont("anuvverbubbla_8x8", 8, 8);
		pRoot->Add(pFont);
		cTextReader.Init(&pFont);
		pText = cTextReader.Read(LT_Persistent, "Input" _FS_ "Text" _FS_ "Test1 anuvverbubbla.txt");
		pRoot->Add(pText);
		cTextReader.Kill();

		pSpriteMap = OPMalloc<CSpriteMap>();
		pFontDraw = OTMalloc<CMapFontDraw>(pSpriteMap);
		pRoot->Add(pSpriteMap);
		pRoot->Add(pFontDraw);

		pSpriteMap->BeginChange();
		pLayout = OTMalloc<CTextLayout>();
		pLayout->Layout(pFontDraw, pText);
		pLayout = NULL;
		pSpriteMap->EndChange();

		pImage = pSpriteMap->WriteToImage();

		szOutputFilename.Init(szDirectory);
		cFileUtil.AppendToPath(&szOutputFilename, "anuvverbubbla.txt.png");
		bWritten = WriteImage(pImage, szOutputFilename.Text());
		AssertTrue(bWritten);

		pFontDraw->Kill();
		pText->Kill();
		pFont = NULL;

		szInputFilename.Init(szOutputFilename);
		szInputFilename.Replace("Output", "Input");

		AssertFile(szInputFilename, szOutputFilename);

		szOutputFilename.Kill();
		szInputFilename.Kill();
	}
	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFontMapFontViewportLayout(void)
{
	char		szDirectory[] = "Output" _FS_ "MapFontDraw";
	CFileUtil	cFileUtil;

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
	AssertTrue(cFileUtil.TouchDir(szDirectory));

	ObjectsInit();
	{
		Ptr<CRoot>					pRoot;
		Ptr<CFont>					pFont;
		Ptr<CText>					pText;
		CSimpleTextReader			cTextReader;
		Ptr<CTextLayout>			pLayout;
		Ptr<CMapFontDraw>			pFontDraw;
		Ptr<CSpriteMap>				pSpriteMap;
		CChars						szOutputFilename;
		CChars						szInputFilename;
		bool						bWritten;
		Ptr<CMaps>					pMaps;
		Ptr<CImage>					pDestImage;
		Ptr<CImageCelBlitterCache>	pBlitterCache;
		bool						bResult;
		CTimer						cTimer;
		int64						iMilliseconds;
		int64						iFastest;
		int							iBlit;

		pRoot = ORoot();
		pFont = CreateFont("nuskool_krome_64x64", 64, 64);
		pRoot->Add(pFont);
		cTextReader.Init(&pFont);
		pText = cTextReader.Read(LT_Persistent, "Input" _FS_ "Text" _FS_ "Test1 nuskool_krome_64x64.txt");
		cTextReader.Kill();

		pDestImage = OPMalloc<CImage>(1280, 720, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
		pDestImage->Black();

		pBlitterCache = OTMalloc<CImageCelBlitterCache>(pDestImage);
		pRoot->Add(pBlitterCache);

		pMaps = OPNMalloc<CMaps>("Maps", pBlitterCache, pDestImage);
		pRoot->Add(pMaps);

		pSpriteMap = OPMalloc<CSpriteMap>();
		pFontDraw = OTMalloc<CMapFontDraw>(pSpriteMap);
		pRoot->Add(pFontDraw);

		gcObjects.DisableValidation();

		pSpriteMap->BeginChange();
		pLayout = OTMalloc<CTextLayout>();
		pRoot->Add(pLayout);
		pLayout->Layout(pFontDraw, pText);
		pSpriteMap->EndChange();
		pMaps->AddMap(pSpriteMap);
		pLayout = NULL;

		bResult = pMaps->CreateCelBlitters();
		AssertTrue(bResult);

		//The fastest of five blits (onto black each time, as the first), which a busy machine hardly slows.
		pMaps->SetViewportPosition(0, 0);
		iFastest = -1;
		for (iBlit = 0; iBlit < 5; iBlit++)
		{
			pDestImage->Black();
			cTimer.Init();
			bResult = pMaps->Blit(false);
			AssertTrue(bResult);
			cTimer.Update();
			iMilliseconds = cTimer.GetTotalTimeInMillieconds();
			cTimer.Kill();
			if ((iFastest < 0) || (iMilliseconds < iFastest))
			{
				iFastest = iMilliseconds;
			}
		}
#if !defined(__SANITIZE_THREAD__) && !defined(_DEBUG)
		//Not in a Debug build, nor under ThreadSanitizer or valgrind, which run everything several (valgrind, many) times
		//slower: a Debug blit takes about 1 ms on a quiet machine, but over 10 ms beside a sweep's other runs.
		if (!TEST_FONT_UNDER_VALGRIND)
		{
			AssertTrue(iFastest < 10);
		}
#else
		(void)iFastest;
#endif // !__SANITIZE_THREAD__ && !_DEBUG

		gcObjects.EnableValidation();
		gcObjects.ValidateObjectsConsistency();

		szOutputFilename.Init(szDirectory);
		cFileUtil.AppendToPath(&szOutputFilename, "nuskool_krome_64x64.txt.png");
		bWritten = WriteImage(pDestImage, szOutputFilename.Text());
		AssertTrue(bWritten);

		pFontDraw->Kill();
		pText = NULL;
		pFont = NULL;
		pMaps = NULL;

		szInputFilename.Init(szOutputFilename);
		szInputFilename.Replace("Output", "Input");

		AssertFile(szInputFilename, szOutputFilename);

		szOutputFilename.Kill();
		szInputFilename.Kill();
	}
	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CFont> CreateTrueTypeFont(Ptr<CRoot> pRoot, char* szFontFile, float32 fPixelSize, char* szCharacterFile)
{
	CTrueTypeFont			cTrueTypeFont;
	CTrueTypeFontFactory	cFactory;
	CTextFile				cTextFile;
	CImageColourRGB			cWhite;
	CChars					szFilename;
	Ptr<CFontDescription>	pDescription;
	Ptr<CImage>				pImage;
	Ptr<CFont>				pFont;

	szFilename.Init("Input" _FS_ "Fonts" _FS_);
	szFilename.Append(szFontFile);
	cTrueTypeFont.Init();
	if (!cTrueTypeFont.Load(szFilename.Text()))
	{
		szFilename.Kill();
		cTrueTypeFont.Kill();
		return NULL;
	}
	szFilename.Kill();

	cTextFile.Init();
	if (!cTextFile.Read(szCharacterFile))
	{
		cTextFile.Kill();
		cTrueTypeFont.Kill();
		return NULL;
	}

	cWhite.Init(1.0f, 1.0f, 1.0f);
	cFactory.Init(&cTrueTypeFont, fPixelSize);
	pDescription = cFactory.Describe(szFontFile, cTextFile.Text());
	pImage = cFactory.Rasterise(pDescription, &cWhite);
	if (pImage.IsNotNull())
	{
		pRoot->Add(pImage);
		pFont = OTMalloc<CFont>(pDescription, pImage);
		pRoot->Add(pFont);
	}
	cFactory.Kill();
	cTextFile.Kill();
	cTrueTypeFont.Kill();

	return pFont;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFontTrueTypeCreateFont(void)
{
	char		szDirectory[] = "Output" _FS_ "TrueTypeFont";
	CFileUtil	cFileUtil;

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
	AssertTrue(cFileUtil.TouchDir(szDirectory));

	ObjectsInit();
	{
		Ptr<CRoot>		pRoot;
		Ptr<CFont>		pFont;
		Ptr<CImage>		pImage;
		Ptr<CGlyph>		pGlyph;
		CSubImage*		pcSubImage;
		CChars			szOutputFilename;
		CChars			szInputFilename;

		gcObjects.DisableValidation();

		pRoot = ORoot();
		//Validating every object each time a glyph is added is too slow for hundreds of glyphs; validate once afterwards.
		gcObjects.DisableValidation();
		pFont = CreateTrueTypeFont(pRoot, "LiberationSans-Regular.ttf", 24.0f, "Input" _FS_ "Text" _FS_ "Test1 LiberationSans-Regular.txt");
		gcObjects.EnableValidation();
		gcObjects.ValidateObjectsConsistency();
		AssertTrue(pFont.IsNotNull());
		pImage = pFont->GetImage();
		AssertTrue(pImage.IsNotNull());

		AssertSize(658, pFont->NumGlyphs());
		AssertInt(22, pFont->GetAscent());
		AssertInt(6, pFont->GetDescent());
		AssertInt(28, pFont->GetLineHeight());
		AssertInt(7, pFont->GetSpaceWidth());
		AssertInt((int32)512, pImage->GetWidth());
		AssertInt((int32)452, pImage->GetHeight());

		//Liberation Sans 'A' advances 1366 units (16 pixels) and is 1409 units high (17 rows), starting 5 rows below the top of the line.
		pGlyph = pFont->GetGlyph((uint16)'A', 1);
		AssertTrue(pGlyph.IsNotNull());
		AssertInt(16, pGlyph->GetFullWidth());
		AssertInt(28, pGlyph->GetFullHeight());
		pcSubImage = pGlyph->GetSubImage();
		AssertInt((int32)0, pcSubImage->GetImageLeft());
		AssertInt((int32)5, pcSubImage->GetImageTop());
		AssertInt((int32)16, pcSubImage->GetImageWidth());
		AssertInt((int32)17, pcSubImage->GetImageHeight());

		//Space has no image, only an advance.
		pGlyph = pFont->GetGlyph((uint16)' ', 1);
		AssertTrue(pGlyph.IsNotNull());
		AssertInt(7, pGlyph->GetFullWidth());
		AssertInt(28, pGlyph->GetFullHeight());
		AssertInt((int32)0, pGlyph->GetSubImage()->GetImageWidth());

		//Code points below 0xFF are keyed with one byte, others with more.
		pGlyph = pFont->GetGlyph((uint16)0x00C1, 1);
		AssertTrue(pGlyph.IsNotNull());
		AssertInt(16, pGlyph->GetFullWidth());
		pGlyph = pFont->GetGlyph((uint32)0x0416, 2);
		AssertTrue(pGlyph.IsNotNull());
		pGlyph = pFont->GetGlyph((uint32)0x4E00, 2);
		AssertTrue(pGlyph.IsNull());

		gcObjects.EnableValidation();
		gcObjects.ValidateObjectsConsistency();

		szOutputFilename.Init(szDirectory);
		cFileUtil.AppendToPath(&szOutputFilename, "LiberationSans-Regular.png");
		AssertTrue(WriteImage(pImage, szOutputFilename.Text()));

		szInputFilename.Init(szOutputFilename);
		szInputFilename.Replace("Output", "Input");
		AssertFile(szInputFilename, szOutputFilename);

		szOutputFilename.Kill();
		szInputFilename.Kill();
	}
	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFontTrueTypeWriteText(void)
{
	char		szDirectory[] = "Output" _FS_ "TrueTypeFont";
	char		szTextFile[] = "Input" _FS_ "Text" _FS_ "Test1 LiberationSans-Regular.txt";
	CFileUtil	cFileUtil;

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
	AssertTrue(cFileUtil.TouchDir(szDirectory));

	ObjectsInit();
	{
		Ptr<CRoot>					pRoot;
		Ptr<CFont>					pFont;
		Ptr<CText>					pText;
		CSimpleTextReader			cTextReader;
		Ptr<CTextLayout>			pLayout;
		Ptr<CMapFontDraw>			pFontDraw;
		Ptr<CSpriteMap>				pSpriteMap;
		Ptr<CMaps>					pMaps;
		Ptr<CImage>					pDestImage;
		Ptr<CImageCelBlitterCache>	pBlitterCache;
		CChars						szOutputFilename;
		CChars						szInputFilename;

		gcObjects.DisableValidation();

		pRoot = ORoot();
		//Validating every object each time a glyph is added is too slow for hundreds of glyphs; validate once afterwards.
		gcObjects.DisableValidation();
		pFont = CreateTrueTypeFont(pRoot, "LiberationSans-Regular.ttf", 24.0f, szTextFile);
		AssertTrue(pFont.IsNotNull());

		cTextReader.Init(&pFont);
		pText = cTextReader.Read(LT_Persistent, szTextFile);
		cTextReader.Kill();
		AssertTrue(pText.IsNotNull());
		pRoot->Add(pText);
		AssertSize(17, pText->NumRuns());

		pDestImage = OPMalloc<CImage>(1024, 480, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
		pDestImage->Black();
		pRoot->Add(pDestImage);

		pBlitterCache = OTMalloc<CImageCelBlitterCache>(pDestImage);
		pRoot->Add(pBlitterCache);

		pMaps = OPNMalloc<CMaps>("TrueType Maps", pBlitterCache, pDestImage);
		pRoot->Add(pMaps);

		pSpriteMap = OPMalloc<CSpriteMap>();
		pRoot->Add(pSpriteMap);
		pFontDraw = OTMalloc<CMapFontDraw>(pSpriteMap);
		pRoot->Add(pFontDraw);
		pLayout = OTMalloc<CTextLayout>();
		pRoot->Add(pLayout);

		pSpriteMap->BeginChange();
		pLayout->Layout(pFontDraw, pText);
		pSpriteMap->EndChange();
		pMaps->AddMap(pSpriteMap);

		AssertTrue(pMaps->CreateCelBlitters());
		pMaps->SetViewportPosition(0, 0);
		AssertTrue(pMaps->Blit(false));
		gcObjects.EnableValidation();
		gcObjects.ValidateObjectsConsistency();

		gcObjects.EnableValidation();
		gcObjects.ValidateObjectsConsistency();

		szOutputFilename.Init(szDirectory);
		cFileUtil.AppendToPath(&szOutputFilename, "Test1 LiberationSans-Regular.txt.png");
		AssertTrue(WriteImage(pDestImage, szOutputFilename.Text()));

		szInputFilename.Init(szOutputFilename);
		szInputFilename.Replace("Output", "Input");
		AssertFile(szInputFilename, szOutputFilename);

		szOutputFilename.Kill();
		szInputFilename.Kill();
	}
	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertFontGlyphsEqual(Ptr<CFont> pExpected, Ptr<CFont> pActual)
{
	SIndexTreeMemoryIterator	sIter;
	uint8						auiKey[5];
	size						uiLength;
	bool						bExists;
	Ptr<CGlyph>					pExpectedGlyph;
	Ptr<CGlyph>					pActualGlyph;
	CSubImage*					pcExpected;
	CSubImage*					pcActual;
	size						uiCount;

	AssertSize(pExpected->NumGlyphs(), pActual->NumGlyphs());

	uiCount = 0;
	memset(auiKey, 0, 5);
	bExists = pExpected->StartIteration(&sIter, auiKey, &uiLength, 4);
	while (bExists)
	{
		pExpectedGlyph = pExpected->GetGlyph(auiKey, uiLength);
		pActualGlyph = pActual->GetGlyph(auiKey, uiLength);
		AssertTrue(pActualGlyph.IsNotNull());
		AssertInt(pExpectedGlyph->GetStep(), pActualGlyph->GetStep());
		AssertTrue(pActual->GetImage() == pActualGlyph->GetSourceImage());

		pcExpected = pExpectedGlyph->GetSubImage();
		pcActual = pActualGlyph->GetSubImage();
		AssertInt((int32)pcExpected->mcImageRect.msTopLeft.x, pcActual->mcImageRect.msTopLeft.x);
		AssertInt((int32)pcExpected->mcImageRect.msTopLeft.y, pcActual->mcImageRect.msTopLeft.y);
		AssertInt((int32)pcExpected->mcImageRect.msBottomRight.x, pcActual->mcImageRect.msBottomRight.x);
		AssertInt((int32)pcExpected->mcImageRect.msBottomRight.y, pcActual->mcImageRect.msBottomRight.y);
		AssertInt((int32)pcExpected->msOffsetTopLeft.x, pcActual->msOffsetTopLeft.x);
		AssertInt((int32)pcExpected->msOffsetTopLeft.y, pcActual->msOffsetTopLeft.y);
		AssertInt((int32)pcExpected->msOffsetBottomRight.x, pcActual->msOffsetBottomRight.x);
		AssertInt((int32)pcExpected->msOffsetBottomRight.y, pcActual->msOffsetBottomRight.y);
		AssertInt((int32)pcExpected->msAlignment.x, pcActual->msAlignment.x);
		AssertInt((int32)pcExpected->msAlignment.y, pcActual->msAlignment.y);

		uiCount++;
		bExists = pExpected->Iterate(&sIter, auiKey, &uiLength, 4);
	}
	AssertSize(pExpected->NumGlyphs(), uiCount);
}


//////////////////////////////////////////////////////////////////////////
//
// Inter's variable font gives its default instance, Regular.
//
//////////////////////////////////////////////////////////////////////////
void TestFontTrueTypeWriteAndRead(void)
{
	char		szDirectory[] = "Output" _FS_ "TrueTypeFont";
	CFileUtil	cFileUtil;

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
	AssertTrue(cFileUtil.TouchDir(szDirectory));

	ObjectsInit();
	{
		Ptr<CRoot>		pRoot;
		Ptr<CFont>		pFont;
		Ptr<CFont>		pLoadedFont;
		Ptr<CImage>		pImage;
		Ptr<CImage>		pLoadedImage;
		CChars			szImageFilename;
		CChars			szCelsFilename;
		CChars			szFontFilename;
		CChars			szLoadedImageFilename;
		CChars			szInputFilename;

		pRoot = ORoot();
		//Validating every object each time a glyph is added is too slow for hundreds of glyphs; validate once afterwards.
		gcObjects.DisableValidation();
		//14 points on a 96 DPI screen.
		pFont = CreateTrueTypeFont(pRoot, "InterVariable.ttf", 14.0f * 96.0f / 72.0f, "Input" _FS_ "Text" _FS_ "Inter-Regular characters.txt");
		AssertTrue(pFont.IsNotNull());
		AssertSize(586, pFont->NumGlyphs());
		pImage = pFont->GetImage();
		AssertTrue(pImage.IsNotNull());

		szImageFilename.Init(szDirectory);
		cFileUtil.AppendToPath(&szImageFilename, "Inter-Regular-14pt.png");
		szCelsFilename.Init(szDirectory);
		cFileUtil.AppendToPath(&szCelsFilename, "Inter-Regular-14pt.cels");
		szFontFilename.Init(szDirectory);
		cFileUtil.AppendToPath(&szFontFilename, "Inter-Regular-14pt.font");

		AssertTrue(WriteImage(pImage, szImageFilename.Text()));
		AssertTrue(FontWriter(pFont, szImageFilename.Text(), szCelsFilename.Text(), szFontFilename.Text()));

		pLoadedFont = FontReader(szFontFilename.Text());
		AssertTrue(pLoadedFont.IsNotNull());
		pRoot->Add(pLoadedFont);

		AssertString("InterVariable.ttf", pLoadedFont->GetFontName());
		AssertInt(pFont->GetSpaceWidth(), pLoadedFont->GetSpaceWidth());
		AssertInt(pFont->GetAscent(), pLoadedFont->GetAscent());
		AssertInt(pFont->GetDescent(), pLoadedFont->GetDescent());
		//Comparing makes every glyph of both fonts so is also done without validating each one.
		AssertFontGlyphsEqual(pFont, pLoadedFont);
		gcObjects.EnableValidation();
		gcObjects.ValidateObjectsConsistency();

		pLoadedImage = pLoadedFont->GetImage();
		AssertTrue(pLoadedImage.IsNotNull());
		AssertTrue(pLoadedImage != pImage);
		AssertInt((int32)pImage->GetWidth(), pLoadedImage->GetWidth());
		AssertInt((int32)pImage->GetHeight(), pLoadedImage->GetHeight());

		szInputFilename.Init(szImageFilename);
		szInputFilename.Replace("Output", "Input");
		AssertFile(szInputFilename, szImageFilename);
		szInputFilename.Kill();

		szInputFilename.Init(szCelsFilename);
		szInputFilename.Replace("Output", "Input");
		AssertFile(szInputFilename, szCelsFilename);
		szInputFilename.Kill();

		szInputFilename.Init(szFontFilename);
		szInputFilename.Replace("Output", "Input");
		AssertFile(szInputFilename, szFontFilename);
		szInputFilename.Kill();

		//The loaded image must write the same file as the one it was read from.
		szLoadedImageFilename.Init(szDirectory);
		cFileUtil.AppendToPath(&szLoadedImageFilename, "Inter-Regular-14pt Loaded.png");
		AssertTrue(WriteImage(pLoadedImage, szLoadedImageFilename.Text()));
		AssertFile(szImageFilename.Text(), szLoadedImageFilename.Text());
		szLoadedImageFilename.Kill();

		szFontFilename.Kill();
		szCelsFilename.Kill();
		szImageFilename.Kill();
	}
	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
// A font written with its image as its opacity alone, a grey image, reads
// back with the opacity it had, every pixel white or the colour given (the
// rasterised image's are white in a glyph's rectangle only).
//
//////////////////////////////////////////////////////////////////////////
void TestFontOpacityImageWriteAndRead(void)
{
	char		szDirectory[] = "Output" _FS_ "TrueTypeFontOpacity";
	CFileUtil	cFileUtil;

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
	AssertTrue(cFileUtil.TouchDir(szDirectory));

	ObjectsInit();
	{
		Ptr<CRoot>		pRoot;
		Ptr<CFont>		pFont;
		Ptr<CFont>		pLoadedFont;
		Ptr<CFont>		pOrangeFont;
		Ptr<CImage>		pImage;
		Ptr<CImage>		pLoadedImage;
		Ptr<CImage>		pGrey;
		CChars			szImageFilename;
		CChars			szCelsFilename;
		CChars			szFontFilename;
		const uint8*	puiPixel;
		const uint8*	puiLoaded;
		const uint8*	puiOrange;
		lsize			uiPixels;
		lsize			i;
		lsize			uiCovered;
		lsize			uiWrong;

		pRoot = ORoot();
		gcObjects.DisableValidation();
		pFont = CreateTrueTypeFont(pRoot, "InterVariable.ttf", 14.0f * 96.0f / 72.0f, "Input" _FS_ "Text" _FS_ "Inter-Regular characters.txt");
		AssertTrue(pFont.IsNotNull());
		pImage = pFont->GetImage();
		AssertTrue(pImage.IsNotNull());
		AssertSize(4, pImage->GetPixelByteStride());

		szImageFilename.Init(szDirectory);
		cFileUtil.AppendToPath(&szImageFilename, "Inter-Regular-14pt.png");
		szCelsFilename.Init(szDirectory);
		cFileUtil.AppendToPath(&szCelsFilename, "Inter-Regular-14pt.cels");
		szFontFilename.Init(szDirectory);
		cFileUtil.AppendToPath(&szFontFilename, "Inter-Regular-14pt.font");

		AssertTrue(FontOpacityImageWriter(pFont, szImageFilename.Text()));
		AssertTrue(FontWriter(pFont, szImageFilename.Text(), szCelsFilename.Text(), szFontFilename.Text()));

		//The image written is one byte a pixel.
		pGrey = ReadImage(LT_Persistent, szImageFilename.Text());
		AssertTrue(pGrey.IsNotNull());
		AssertTrue(pGrey->HasChannel(IMAGE_DIFFUSE_GREY));
		AssertSize(1, pGrey->GetPixelByteStride());
		AssertInt((int32)pImage->GetWidth(), pGrey->GetWidth());
		AssertInt((int32)pImage->GetHeight(), pGrey->GetHeight());

		pLoadedFont = FontReader(szFontFilename.Text());
		AssertTrue(pLoadedFont.IsNotNull());
		pRoot->Add(pLoadedFont);
		AssertInt(pFont->GetSpaceWidth(), pLoadedFont->GetSpaceWidth());
		AssertInt(pFont->GetAscent(), pLoadedFont->GetAscent());
		AssertInt(pFont->GetDescent(), pLoadedFont->GetDescent());
		AssertFontGlyphsEqual(pFont, pLoadedFont);

		pLoadedImage = pLoadedFont->GetImage();
		AssertTrue(pLoadedImage.IsNotNull());
		AssertInt((int32)pImage->GetWidth(), pLoadedImage->GetWidth());
		AssertInt((int32)pImage->GetHeight(), pLoadedImage->GetHeight());
		AssertSize(4, pLoadedImage->GetPixelByteStride());
		AssertTrue(pLoadedImage->HasChannels(IMAGE_OPACITY, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP));
		AssertTrue(pImage->GetByteSize() == pLoadedImage->GetByteSize());

		//In a colour too.  Where the rasterised image has any opacity the white font's pixel is its pixel.
		pOrangeFont = FontReader(szFontFilename.Text(), 255, 128, 0);
		AssertTrue(pOrangeFont.IsNotNull());
		pRoot->Add(pOrangeFont);
		puiPixel = (const uint8*)pImage->GetConstData();
		puiLoaded = (const uint8*)pLoadedImage->GetConstData();
		puiOrange = (const uint8*)pOrangeFont->GetImage()->GetConstData();
		uiPixels = (lsize)pImage->GetWidth() * pImage->GetHeight();
		uiCovered = 0;
		uiWrong = 0;
		for (i = 0; i < uiPixels; i++)
		{
			if ((puiLoaded[0] != puiPixel[0]) || (puiLoaded[1] != 255) || (puiLoaded[2] != 255) || (puiLoaded[3] != 255))
			{
				uiWrong++;
			}
			if ((puiOrange[0] != puiPixel[0]) || (puiOrange[1] != 255) || (puiOrange[2] != 128) || (puiOrange[3] != 0))
			{
				uiWrong++;
			}
			if (puiPixel[0] != 0)
			{
				uiCovered++;
				if (memcmp(puiPixel, puiLoaded, 4) != 0)
				{
					uiWrong++;
				}
			}
			puiPixel += 4;
			puiLoaded += 4;
			puiOrange += 4;
		}
		AssertTrue(uiCovered > 1000);
		AssertTrue(uiWrong == 0);

		gcObjects.EnableValidation();
		gcObjects.ValidateObjectsConsistency();

		szFontFilename.Kill();
		szCelsFilename.Kill();
		szImageFilename.Kill();
	}
	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
// Bytes that aren't a character have no key: ReadKey once gave the UTF-8
// reader's error code, 65535, as the length of a 64 byte key.
//
//////////////////////////////////////////////////////////////////////////
void TestFontReadKeyBadText(void)
{
	ObjectsInit();
	{
		Ptr<CFontDescription>	pDescription;
		CUTF8					cUTF8;
		uint8					auiKey[FONT_MAX_KEY_LENGTH];
		char					szName[] = { "Bad Text" };

		//A description with no glyphs and no image: building a font from its image is too slow for the 65 suites.
		pDescription = OTMalloc<CFontDescription>(szName, 4, 6, 2, 0, 0);

		cUTF8.Init((uint8*)"\xFF", 1);
		AssertSize(0, pDescription->ReadKey(&cUTF8, auiKey, FONT_MAX_KEY_LENGTH));
		cUTF8.Kill();

		cUTF8.Init((uint8*)"\xFF", 1);
		AssertNull(pDescription->GetGlyph(&cUTF8));
		cUTF8.Kill();

		cUTF8.Init((uint8*)"a", 1);
		AssertSize(1, pDescription->ReadKey(&cUTF8, auiKey, FONT_MAX_KEY_LENGTH));
		AssertInt('a', auiKey[0]);
		cUTF8.Kill();

		pDescription = NULL;
	}
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
// A joined character is kept in a text as the text had it, though its code
// points' bytes have zeros among them.
//
//////////////////////////////////////////////////////////////////////////
void TestFontJoinedCharacterText(void)
{
	ObjectsInit();
	{
		Ptr<CText>			pText;
		CSimpleTextReader	cReader;
		CUTF16				cUTF16;
		CUTF8				cUTF8;
		CTextRun*			pcRun;
		CTextUTF16Multi*	pcMulti;
		uint16				auiJoined[] = { 0x2600, 0x200D, 0xD83D, 0xDE00, 0x200D, 0x0100 };

		cReader.Init(NULL);
		cUTF8.Init((uint8*)"\xE2\x98\x80\xE2\x80\x8D\xF0\x9F\x98\x80\xE2\x80\x8D\xC4\x80", 15);
		pText = cReader.Read(LT_Transient, &cUTF8, true);
		AssertNotNull(&pText);
		AssertSize(1, pText->NumRuns());
		pcRun = pText->GetRun(0);
		AssertSize(1, pcRun->NumElements());
		AssertTrue(pcRun->GetElement(0)->IsUTF16Multi());
		pcMulti = (CTextUTF16Multi*)pcRun->GetElement(0);
		AssertSize(sizeof(auiJoined), pcMulti->CharByteLength());
		AssertMemory(auiJoined, pcMulti->GetChar(), sizeof(auiJoined));
		cUTF8.Kill();

		cUTF16.Init(auiJoined, 6);
		pText = cReader.Read(LT_Transient, &cUTF16, true);
		AssertNotNull(&pText);
		pcMulti = (CTextUTF16Multi*)pText->GetRun(0)->GetElement(0);
		AssertSize(sizeof(auiJoined), pcMulti->CharByteLength());
		AssertMemory(auiJoined, pcMulti->GetChar(), sizeof(auiJoined));
		cUTF16.Kill();

		//One that isn't joined, of two uint16s.
		cUTF8.Init((uint8*)"\xF0\x9F\x98\x80", 4);
		pText = cReader.Read(LT_Transient, &cUTF8, true);
		AssertNotNull(&pText);
		if (pText.IsNotNull())
		{
			AssertTrue(pText->GetRun(0)->GetElement(0)->IsUTF16Long());
		}
		cUTF8.Kill();
		cReader.Kill();
		pText = NULL;
	}
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFont(void)
{
	BeginTests();

	DataIOInit();

	TestFontCreateFont();
	TestFontLookupText();
	TestFontUTF16File();
	TestFontInvalidText();
	TestFontAllocateNewLine();
	TestFontGetGlyphsFromText();
	TestFontReadKeyBadText();
	TestFontMapFontWriteToImage();
	TestFontMapFontViewportLayout();
	TestFontTrueTypeCreateFont();
	TestFontTrueTypeWriteText();
	TestFontTrueTypeWriteAndRead();
	TestFontOpacityImageWriteAndRead();
	TestFontJoinedCharacterText();

	DataIOKill();

	TestStatistics();
}

