#include "BaseLib/LeakDetector.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "StandardLib/Unknowns.h"
#include "TestLib/Assert.h"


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
void TestTextMarkupParser(void);
void TestGeometryMap(void);
void TestMaps(void);
void TestMapViewport(void);
void TestTileMapGenerator(void);
void TestMeshColours(void);
void TestMeshUVCoords(void);
void TestMeshMaterials(void);
void TestMeshFaceReturn(void);
void TestMeshPolygons(void);
void TestMeshEdit(void);
void TestMeshShapes(void);
void TestQuickHull(void);
void TestShape(void);
void TestRevolvedShape(void);
void TestShapeCombination(void);
void TestConvexHull(void);
void TestMeshUVMeasures(void);
void TestBitmapPacker(void);
void TestMeshUVConformal(void);
void TestMeshUnwrap(void);
void TestMeshUnwrapFlattening(void);
void TestMeshBake(void);
void TestMeshConnectivity(void);
void TestMeshModifierStack(void);
void TestMeshSourceModifier(void);
void TestMeshNormalModifiers(void);
void TestMeshFixReversed(void);
void TestMeshCornerMerge(void);
void TestMeshRemoveDegenerate(void);
void TestMeshWeldCorners(void);
void TestMeshEdgeCollapse(void);
void TestMeshMergeNormals(void);
void TestNormalGeneration(void);
void TestMeshOBJReader(void);
void TestMeshOBJWriter(void);
void TestMeshVRMLReader(void);
void TestSceneFile(void);
void TestSceneFileGoober(void);
void TestScene(void);
void TestConnectionAnimation(void);
void TestSkeleton(void);
void TestSceneGoober(void);
void TestSceneGooberResave(void);
void TestImageResampler(void);
void TestSound(void);
void TestSoundWAV(void);
void TestSoundResampler(void);
void TestSoundCel(void);
void TestModPlayer(void);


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
	TestImageOpacity();
	TestImageColour();
	TestImageReader();
	TestImageWriter();
	TestImageBMP();
	TestImageTGA();
	TestImagePNG();
	TestObjectConverterImage();
	TestCompressionRLE();
	TestBC7();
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
	TestImageResampler();
	TestImageModifierDrawBox();
	TestColourBlend();
	TestColourHSV();
	TestImageDraw();
	TestVectorPath();
	TestImageRecolour();
	TestImageSwizzle();
	TestImageCombiner();
	TestImageToR3G3B2A();
	TestImageSFTWriter();
	TestImageSFTQuantise();
	TestImageCelsFile();
	TestMaps();
	TestMapViewport();
	TestTileMapGenerator();
	TestFont();
	TestTrueTypeFont();
	TestFontFamily();
	TestTextMarkupParser();
	TestGeometryMap();
	TestImageCelsSource();
	TestMeshColours();
	TestMeshUVCoords();
	TestMeshMaterials();
	TestMeshFaceReturn();
	TestMeshPolygons();
	TestMeshEdit();
	TestMeshShapes();
	TestQuickHull();
	TestShape();
	TestRevolvedShape();
	TestShapeCombination();
	TestConvexHull();
	TestMeshUVMeasures();
	TestBitmapPacker();
	TestMeshUVConformal();
	TestMeshUnwrap();
	TestMeshUnwrapFlattening();
	TestMeshBake();
	TestVirtualTexture();
	TestMeshConnectivity();
	TestMeshModifierStack();
	TestMeshSourceModifier();
	TestMeshNormalModifiers();
	TestMeshFixReversed();
	TestMeshCornerMerge();
	TestMeshRemoveDegenerate();
	TestMeshWeldCorners();
	TestMeshEdgeCollapse();
	TestMeshMergeNormals();
	TestNormalGeneration();
	TestMeshOBJReader();
	TestMeshOBJWriter();
	TestMeshVRMLReader();
	TestSceneFile();
	TestSceneFileGoober();
	TestScene();
	TestConnectionAnimation();
	TestSkeleton();
	TestSceneGoober();
	TestSceneGooberResave();
	TestSound();
	TestSoundWAV();
	TestSoundResampler();
	TestSoundCel();
	TestModPlayer();

	cFileUtil.RemoveDir("Output");

	MemoryKill();
	TypeConverterKill();
	TypesKill();

	iResult = TestTotalStatistics();
	LeakDetection();
	return iResult;
}

