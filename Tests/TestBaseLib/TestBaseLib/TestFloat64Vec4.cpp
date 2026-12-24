#include "BaseLib/Float64Vec4.h"
#include "BaseLib/Double4x4.h"
#include "BaseLib/Float64Vec3.h"
#include "BaseLib/Numbers.h"
#include "BaseLib/Chars.h"
#include "BaseLib/Float4x4.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFloat64Vec4Add(void)
{
	SFloat64Vec4 sfa;
	SFloat64Vec4 sfb;

	sfa.Init(1, 2, 3, 4);
	sfb.Init(4, 3, 2, 1);

	sfa += sfb;

	AssertDouble(5, sfa.x, 13);
	AssertDouble(5, sfa.y, 13);
	AssertDouble(5, sfa.z, 13);
	AssertDouble(5, sfa.w, 13);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFloat64Vec4Print(void)
{
	SFloat64Vec4	sf;
	CChars			sz;

	sf.Init(345.342359, 0.0002345, 53.0, -90234534.34234234);
	sz.Init();
	sf.Print(&sz);
	AssertString("[      345.34,        0.00,       53.00,-90234534.34]", sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFloat64Vec4Magnitude(void)
{
	SFloat64Vec4	sf;

	sf.Init(345.0, 464.0, 1789.0, 400);
	AssertDouble(1922.1971803121551, sf.Magnitude(), 13);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFloat64Vec4TransformInPlace(void)
{
	SFloat64Vec4	sVec;
	SDouble4x4	sMatrix;

	//A quarter turn about z, then (10, 20, 30) along.
	Double4x4Identity(&sMatrix);
	//noinspection DuplicatedCode: the same matrix, of each type of vector.
	sMatrix.x.x = 0.0f;
	sMatrix.x.y = 1.0f;
	sMatrix.y.x = -1.0f;
	sMatrix.y.y = 0.0f;
	sMatrix.pos.x = 10.0f;
	sMatrix.pos.y = 20.0f;
	sMatrix.pos.z = 30.0f;

	sVec.Init(1.0f, 2.0f, 3.0f, 1.0f);
	Float64Vec4TransformCoord(&sVec, &sVec, &sMatrix);
	AssertTrue(sVec == SFloat64Vec4(8.0f, 21.0f, 33.0f, 1.0f));

	sVec.Init(1.0f, 2.0f, 3.0f, 1.0f);
	Float64Vec4TransformNormal(&sVec, &sVec, &sMatrix);
	AssertTrue(sVec == SFloat64Vec4(-2.0f, 1.0f, 3.0f, 0.0f));
}


//////////////////////////////////////////////////////////////////////////
//
// A matrix of three axes and a position is a transform's.
//
//////////////////////////////////////////////////////////////////////////
void TestDouble4x4FromVectors(void)
{
	SDouble4x4		sMatrix;
	SFloat64Vec3	sX(1.0, 2.0, 3.0);
	SFloat64Vec3	sY(4.0, 5.0, 6.0);
	SFloat64Vec3	sZ(7.0, 8.0, 9.0);
	SFloat64Vec3	sP(10.0, 11.0, 12.0);

	sMatrix.Init(&sX, &sY, &sZ, &sP);
	AssertTrue(sMatrix.x == SFloat64Vec4(1.0, 2.0, 3.0, 0.0));
	AssertTrue(sMatrix.y == SFloat64Vec4(4.0, 5.0, 6.0, 0.0));
	AssertTrue(sMatrix.z == SFloat64Vec4(7.0, 8.0, 9.0, 0.0));
	AssertTrue(sMatrix.pos == SFloat64Vec4(10.0, 11.0, 12.0, 1.0));
}


//////////////////////////////////////////////////////////////////////////
//
// A matrix is printed to the count of whole numbers asked for, and with
// none to the most any element has.
//
//////////////////////////////////////////////////////////////////////////
void TestDouble4x4Print(void)
{
	SDouble4x4	sMatrix;
	SFloat4x4	sFloats;
	CChars		sz;

	NumberInit();
	sMatrix.Init();
	sFloats.Init();
	sz.Init();
	sMatrix.Print(&sz, false, 4, 1);
	AssertString("[   1.0,   0.0,   0.0,   0.0]\n[   0.0,   1.0,   0.0,   0.0]\n[   0.0,   0.0,   1.0,   0.0]\n[   0.0,   0.0,   0.0,   1.0]\n", sz.Text());
	sz.Kill();
	sz.Init();
	sFloats.Print(&sz, false, 4, 1);
	AssertString("[   1.0,   0.0,   0.0,   0.0]\n[   0.0,   1.0,   0.0,   0.0]\n[   0.0,   0.0,   1.0,   0.0]\n[   0.0,   0.0,   0.0,   1.0]\n", sz.Text());
	sz.Kill();
	sz.Init();
	sFloats.Print(&sz, true, -1, 1);
	AssertString("[1.0,0.0,0.0,0.0][0.0,1.0,0.0,0.0][0.0,0.0,1.0,0.0][0.0,0.0,0.0,1.0]", sz.Text());
	sz.Kill();
	NumberKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFloat64Vec4(void)
{
	BeginTests();
	NumberInit();

	TestFloat64Vec4Add();
	TestFloat64Vec4Print();
	TestFloat64Vec4Magnitude();
	TestFloat64Vec4TransformInPlace();

	NumberKill();
	TestDouble4x4FromVectors();
	TestDouble4x4Print();
	TestStatistics();
}

