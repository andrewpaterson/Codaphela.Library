// TestProceduralLib.cpp : Defines the entry point for the console application.
//

#include "BaseLib/LeakDetector.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"


void TestMeshMeasures(void);
void TestIsosurfaceGrid(void);
void TestMarchingCubes(void);
void TestIsosurfaceFit(void);
void TestDualContouring(void);
void TestIsosurfaceOctree(void);
void TestMeshShapeEditor(void);
void TestMeshShapeNormals(void);
void TestShapeDisplaced(void);
void TestShapeScene(void);
void TestMeshGenerator(void);
void TestMeshRock(void);
void TestMeshScatter(void);
void TestMeshTile(void);
void TestGrowth(void);
void TestShapeStems(void);
void TestMeshTree(void);
void TestSurroundings(void);
void TestTreeSpecies(void);
void TestPlantPlaces(void);
void TestMeshLeaves(void);
void TestMeshPlant(void);
void TestMeshFlowers(void);
void TestMeshClimber(void);
void TestSolidGenerators(void);
void TestSolidOperators(void);
void TestSolidMaterials(void);
void TestSolidFiltering(void);
void TestSolidSurface(void);
void TestBehaviourNeeds(void);
void TestBehaviourItems(void);
void TestBehaviourLists(void);
void TestBehaviourOffers(void);
void TestBehaviourWant(void);
void TestBehaviourChooser(void);
void TestBehaviourSteps(void);
void TestBehaviourTimetable(void);
void TestBehaviourStepper(void);
void TestCreatures(void);
void TestPeople(void);
void TestPersonCouples(void);
void TestPersonHurt(void);
void TestPersonGangs(void);
void TestPersonGrief(void);
void TestPersonCrime(void);
void TestPersonPickPockets(void);
void TestPersonStealing(void);
void TestPersonBurglary(void);
void TestPersonPrison(void);
void TestPersonStandOffs(void);
void TestPersonWeapons(void);
void TestPersonBelongings(void);


int __cdecl main(void)
{
	int iResult;

	BreakOnAllocation(0);
	InitTotalStatistics();

	TypesInit();
	TypeConverterInit();
	MemoryInit();

	TestMeshMeasures();
	TestIsosurfaceGrid();
	TestMarchingCubes();
	TestIsosurfaceFit();
	TestDualContouring();
	TestIsosurfaceOctree();
	TestMeshShapeEditor();
	TestMeshShapeNormals();
	TestShapeDisplaced();
	TestShapeScene();
	TestMeshGenerator();
	TestMeshRock();
	TestMeshScatter();
	TestMeshTile();
	TestGrowth();
	TestShapeStems();
	TestMeshTree();
	TestSurroundings();
	TestTreeSpecies();
	TestPlantPlaces();
	TestMeshLeaves();
	TestMeshPlant();
	TestMeshFlowers();
	TestMeshClimber();
	TestSolidGenerators();
	TestSolidOperators();
	TestSolidMaterials();
	TestSolidFiltering();
	TestSolidSurface();
	TestBehaviourNeeds();
	TestBehaviourItems();
	TestBehaviourLists();
	TestBehaviourOffers();
	TestBehaviourWant();
	TestBehaviourChooser();
	TestBehaviourSteps();
	TestBehaviourTimetable();
	TestBehaviourStepper();
	TestCreatures();
	TestPeople();
	TestPersonCouples();
	TestPersonHurt();
	TestPersonGangs();
	TestPersonGrief();
	TestPersonCrime();
	TestPersonPickPockets();
	TestPersonStealing();
	TestPersonBurglary();
	TestPersonPrison();
	TestPersonStandOffs();
	TestPersonWeapons();
	TestPersonBelongings();

	MemoryKill();
	TypeConverterKill();
	TypesKill();

	iResult = TestTotalStatistics();
	LeakDetection();
	return iResult;
}

