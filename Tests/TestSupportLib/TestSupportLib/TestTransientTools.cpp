#include "BaseLib/Chars.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Font.h"
#include "SupportLib/FontColours.h"
#include "SupportLib/FontDescription.h"
#include "SupportLib/FontFactory.h"
#include "SupportLib/FontFamily.h"
#include "SupportLib/FontList.h"
#include "SupportLib/Glyph.h"
#include "SupportLib/GlyphListFontDraw.h"
#include "SupportLib/ImageCelsSource.h"
#include "SupportLib/ImageCombiner.h"
#include "SupportLib/ImageDivider.h"
#include "SupportLib/ImageSourceDiskFile.h"
#include "SupportLib/ImageSourceMemory.h"
#include "SupportLib/MapFontDraw.h"
#include "SupportLib/ScenePick.h"
#include "SupportLib/TextLayout.h"
#include "SupportLib/TileCelBrush.h"
#include "SupportLib/TileCelGenerator.h"
#include "SupportLib/TileGridImageSource.h"
#include "SupportLib/TileMapGenerator.h"
#include "SupportLib/TileTextWriter.h"
#include "SupportLib/TrueTypeFace.h"
#include "SupportLib/TrueTypeGlyphRasteriser.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertTransient.h"


//////////////////////////////////////////////////////////////////////////
//
// Each class objects.md lists here ("The tools that are transient") is
// transient (its Class() calls Transient()), and an OP allocation of one
// is the logged error: SupportLib's fonts and text drawing, image reading, tile generation and
// scene picking.  The scene file's loader and saver are Scene.cpp's own,
// so aren't here: TestSceneReadLifetime reads a scene through them.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientTools(void)
{
	CChars	szWrong;

	BeginTests();
	DataIOInit();
	ObjectsInit();

	szWrong.Init();
	CheckTransientClass<CFont>("CFont", &szWrong);
	CheckTransientClass<CFontDescription>("CFontDescription", &szWrong);
	CheckTransientClass<CGlyph>("CGlyph", &szWrong);
	CheckTransientClass<CFontFamily>("CFontFamily", &szWrong);
	CheckTransientClass<CFontColours>("CFontColours", &szWrong);
	CheckTransientClass<CFontFactory>("CFontFactory", &szWrong);
	CheckTransientClass<CFontList>("CFontList", &szWrong);
	CheckTransientClass<CTrueTypeFace>("CTrueTypeFace", &szWrong);
	CheckTransientClass<CTrueTypeGlyphRasteriser>("CTrueTypeGlyphRasteriser", &szWrong);  //CGlyphRasteriser is abstract.
	CheckTransientClass<CGlyphListFontDraw>("CGlyphListFontDraw", &szWrong);  //CBaseFontDraw is abstract.
	CheckTransientClass<CMapFontDraw>("CMapFontDraw", &szWrong);  //CBaseFontDraw is abstract.
	CheckTransientClass<CTextLayout>("CTextLayout", &szWrong);
	CheckTransientClass<CTileTextWriter>("CTileTextWriter", &szWrong);
	CheckTransientClass<CImageCelsSource>("CImageCelsSource", &szWrong);
	CheckTransientClass<CImageSourceDiskFile>("CImageSourceDiskFile", &szWrong);  //CImageSource is abstract.
	CheckTransientClass<CImageSourceMemory>("CImageSourceMemory", &szWrong);  //CImageSource is abstract.
	CheckTransientClass<CImageSourceWithCelSources>("CImageSourceWithCelSources", &szWrong);
	CheckTransientClass<CImageCombiner>("CImageCombiner", &szWrong);
	CheckTransientClass<CImageDivider>("CImageDivider", &szWrong);
	CheckTransientClass<CTileMapGenerator>("CTileMapGenerator", &szWrong);
	CheckTransientClass<CTileCelGenerator>("CTileCelGenerator", &szWrong);
	CheckTransientClass<CTileCelBrush>("CTileCelBrush", &szWrong);
	CheckTransientClass<CTileGridImageSource>("CTileGridImageSource", &szWrong);  //CTileGridSource is abstract.
	CheckTransientClass<CScenePick>("CScenePick", &szWrong);
	CheckTransientClass<CScenePickMesh>("CScenePickMesh", &szWrong);
	AssertString("", szWrong.Text());
	szWrong.Kill();

	ObjectsKill();
	DataIOKill();
	TestStatistics();
}
