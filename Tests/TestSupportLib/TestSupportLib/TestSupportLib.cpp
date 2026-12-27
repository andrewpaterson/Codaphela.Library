#include "BaseLib/LeakDetector.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "StandardLib/Unknowns.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"


void TestColourBlend(void);
void TestColourHSV(void);
void TestBumpMapper(void);
void TestImage(void);
void TestImageOpacity(void);
void TestImageCel(void);
void TestImageCelsSource(void);
void TestImageWriter(void);
void TestImageBMP(void);
void TestImageTGA(void);
void TestImagePNG(void);
void TestObjectConverterImage(void);
void TestCompressionRLE(void);
void TestBC7(void);
void TestVirtualTexture(void);
void TestImageColour(void);
void TestImageCombiner(void);
void TestImageDivider(void);
void TestImageDraw(void);
void TestVectorPath(void);
void TestImageModifierDrawBox(void);
void TestImageGreyToRGB(void);
void TestImageModifierStack(void);
void TestImageReader(void);
void TestImageRecolour(void);
void TestImageRGBToGrey(void);
void TestImageSwizzle(void);
void TestRectangleBestPacker(void);
void TestRectangle(void);
void TestRectanglePow2Packer(void);
void TestRectangleLinePacker(void);
void TestRectangleBestPackerWithRotation(void);
void TestImageToR3G3B2A(void);
void TestImageSFTWriter(void);
void TestImageSFTQuantise(void);
void TestImageCelsFile(void);
void TestFont(void);
void TestTrueTypeFont(void);
void TestFontFamily(void);
void TestTransientChildren(void);
void TestTextMarkupParser(void);
void TestGeometryMap(void);
void TestMaps(void);
void TestMapViewport(void);
void TestTileMapGenerator(void);
void TestMeshColours(void);
void TestMeshUVCoords(void);
void TestMeshMaterials(void);
void TestPixelDifference(void);
void TestPortableSaves(void);
void TestMeshFaceReturn(void);
void TestMeshPolygons(void);
void TestMeshEdit(void);
void TestMeshShapes(void);
void TestQuickHull(void);
void TestShape(void);
void TestRevolvedShape(void);
void TestShapeCombination(void);
void TestConvexHull(void);
void TestGraphLayout(void);
void TestSVGWriter(void);
void TestDiagram(void);
void TestDiagramLayout(void);
void TestDiagramPaint(void);
void TestDiagramRings(void);
void TestMeshUVMeasures(void);
void TestBitmapPacker(void);
void TestMeshUVConformal(void);
void TestMeshUnwrap(void);
void TestMeshUnwrapLargestLayout(void);
void TestMeshUnwrapFlattening(void);
void TestMeshBake(void);
void TestMeshConnectivity(void);
void TestMeshModifierStack(void);
void TestMeshSourceModifier(void);
void TestMeshNormalModifiers(void);
void TestMeshFixReversed(void);
void TestMeshCornerMerge(void);
void TestMeshRemoveDegenerate(void);
void TestMeshRebuildDetails(void);
void TestMeshFaceTree(void);
void TestScenePick(void);
void TestMeshWeldCorners(void);
void TestMeshTessellate(void);
void TestMeshXForm(void);
void TestMeshDisplace(void);
void TestMeshEdgeCollapse(void);
void TestMeshEdgeCollapseDetails(void);
void TestMeshEdgeCollapseAttributes(void);
void TestMeshEdgeCollapseSphereAttributes(void);
void TestMeshQuantise(void);
void TestMeshMergeNormals(void);
void TestNormalGeneration(void);
void TestMeshOBJReader(void);
void TestMeshOBJWriter(void);
void TestMeshVRMLReader(void);
void TestSceneFile(void);
void TestSceneShrink(void);
void TestSceneFileGoober(void);
void TestScene(void);
void TestConnectionAnimation(void);
void TestSkeleton(void);
void TestSceneGoober(void);
void TestSceneGooberResave(void);
void TestImageResampler(void);
void TestImageResampleBicubic(void);
void TestSound(void);
void TestSoundWAV(void);
void TestSoundResampler(void);
void TestSoundCel(void);
void TestModPlayer(void);
void TestXMPlayer(void);
void TestTransientTools(void);


int __cdecl main(void)
{
	CFileUtil	cFileUtil;
	int			iResult;

	BreakOnAllocation(0);
	InitTotalStatistics();
	InitAllocatorDebug(4 MB);

	TypesInit();
	TypeConverterInit();
	MemoryInit();

	cFileUtil.RemoveDir("Output");
	cFileUtil.MakeDir("Output");
	
	TestImage();
#ifndef NO_65X	//Over the 4G instructions a 65 suite gives it: 24.6G on the 65C64; passes given longer.
	TestImageOpacity();
#endif
	TestImageColour();
	TestImageReader();
	TestImageWriter();
	TestImageBMP();
	TestImageTGA();
	TestImagePNG();
	TestObjectConverterImage();
	TestPixelDifference();
	TestCompressionRLE();
#ifndef NO_65X	//The BC7 encoder and decoder are only needed on the host (SupportLib's unwrapping.md, "BC7 codec").
	TestBC7();
#endif
	TestImageGreyToRGB();
	TestImageRGBToGrey();
	TestImageDivider();
	TestBumpMapper();
	TestImageCel();
	TestRectangle();
	TestRectangleBestPacker();
	TestRectanglePow2Packer();
	TestRectangleLinePacker();
	TestRectangleBestPackerWithRotation();
	TestImageModifierStack();
#ifndef NO_65X	//Over the 4G instructions a 65 suite gives it: 24.0G on the 65C64; passes given longer.
	TestImageResampler();
#endif
	TestImageResampleBicubic();
	TestImageModifierDrawBox();
	TestColourBlend();
	TestColourHSV();
	TestImageDraw();
	TestVectorPath();
	TestImageRecolour();
	TestImageSwizzle();
#ifndef NO_65X	//Its 18MB combined image doesn't fit in the 48MB heap: SavePNG can't allocate to write it.
	TestImageCombiner();
#endif
	TestImageToR3G3B2A();
	TestImageSFTWriter();
	TestImageSFTQuantise();
	TestImageCelsFile();
	TestMaps();
	TestMapViewport();
	TestTileMapGenerator();
#ifndef NO_65X	//Over the 6G instructions a 65 suite gives it: 16.6G on the 65C64; passes given longer.
	TestFont();
#endif
#ifndef NO_816	//Over the 6G instructions a 65 suite gives it on the W65C816 (2026-12-22); 5.1G on the 65C64.
	TestTrueTypeFont();
#endif
	TestFontFamily();
	TestTransientChildren();
	TestTextMarkupParser();
	TestGeometryMap();
	TestImageCelsSource();
	TestMeshColours();
	TestMeshUVCoords();
	TestMeshMaterials();
	TestPortableSaves();
	TestMeshFaceReturn();
	TestMeshPolygons();
	TestMeshEdit();
#ifndef NO_65X	//Over the 4G instructions a 65 suite gives it: under 20G on the 65C64; passes given longer.
	TestMeshShapes();
#endif
	TestQuickHull();
	TestShape();
	TestRevolvedShape();
	TestShapeCombination();
	TestConvexHull();
	TestGraphLayout();
	TestSVGWriter();
	TestDiagram();
	TestDiagramLayout();
	TestDiagramPaint();
#ifndef NO_65X	//Over the 6G instructions a 65 suite gives it: 193G cycles on the 65C64, passing; over 200G on the W65C816.
	TestDiagramRings();
#endif
	TestMeshUVMeasures();
	TestBitmapPacker();
	TestMeshUVConformal();
	TestMeshUnwrap();
	TestMeshUnwrapLargestLayout();
	TestMeshUnwrapFlattening();
	TestMeshBake();
#ifndef NO_65X	//Its pages are baked and encoded as BC7 (SupportLib's unwrapping.md), on the host.
	TestVirtualTexture();
#endif
	TestMeshConnectivity();
	TestMeshModifierStack();
	TestMeshSourceModifier();
	TestMeshNormalModifiers();
	TestMeshFixReversed();
	TestMeshCornerMerge();
	TestMeshRemoveDegenerate();
	TestMeshRebuildDetails();
	TestMeshFaceTree();
	TestScenePick();
	TestMeshWeldCorners();
	TestMeshTessellate();
	TestMeshXForm();
	TestMeshDisplace();
	TestMeshEdgeCollapse();
	TestMeshEdgeCollapseDetails();
	TestMeshEdgeCollapseAttributes();
	TestMeshEdgeCollapseSphereAttributes();
	TestMeshQuantise();
	TestMeshMergeNormals();
#ifndef NO_65X	//Over the 4G instructions a 65 suite gives it: 35.2G on the 65C64; passes given longer.
	TestNormalGeneration();
#endif
	TestMeshOBJReader();
	TestMeshOBJWriter();
	TestMeshVRMLReader();
	TestSceneFile();
	TestSceneShrink();
	TestSceneFileGoober();
	TestScene();
	TestConnectionAnimation();
	TestSkeleton();
#ifndef NO_816	//Their images are 33MB, more than the W65C816's 16MB.
	TestSceneGoober();
	TestSceneGooberResave();
#endif
	TestSound();
	TestSoundWAV();
#ifndef NO_65X	//Over the 4G instructions a 65 suite gives it: 16.8G on the 65C64; passes given longer.
	TestSoundResampler();
#endif
	TestSoundCel();
#ifndef NO_65X	//Over the 4G instructions a 65 suite gives it: 9.8G on the 65C64; passes given longer.
	TestModPlayer();
	TestXMPlayer();
	TestTransientTools();
#endif

	cFileUtil.RemoveDir("Output");

	MemoryKill();
	TypeConverterKill();
	TypesKill();

	iResult = TestTotalStatistics();
	LeakDetection();
	return iResult;
}

