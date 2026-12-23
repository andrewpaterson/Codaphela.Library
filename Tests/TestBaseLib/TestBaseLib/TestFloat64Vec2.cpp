#include "BaseLib/Float64Vec2.h"
#include "BaseLib/Float4x4.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFloat64Vec2Add(void)
{
	SFloat64Vec2 sfa;
	SFloat64Vec2 sfb;

	sfa.Init(1, 2);
	sfb.Init(4, 3);

	sfa += sfb;

	AssertDouble(5, sfa.x, 13);
	AssertDouble(5, sfa.y, 13);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFloat64Vec2Print(void)
{
	SFloat64Vec2	sf;
	CChars			sz;

	sf.Init(345.342359, 0.0002345);
	sz.Init();
	sf.Print(&sz);
	AssertString("[ 345.34,   0.00]", sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFloat64Vec2Magnitude(void)
{
	SFloat64Vec2	sf;

	sf.Init(345.0, 464.0);
	AssertDouble(578.2049809539866, sf.Magnitude(), 13);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFloat64Vec2TransformInPlace(void)
{
	SFloat64Vec2	sVec;
	SFloat4x4	sMatrix;

	//A quarter turn about z, then (10, 20, 30) along.
	Float4x4Identity(&sMatrix);
	//noinspection DuplicatedCode: the same matrix, of each type of vector.
	sMatrix.x.x = 0.0f;
	sMatrix.x.y = 1.0f;
	sMatrix.y.x = -1.0f;
	sMatrix.y.y = 0.0f;
	sMatrix.pos.x = 10.0f;
	sMatrix.pos.y = 20.0f;
	sMatrix.pos.z = 30.0f;

	sVec.Init(1.0f, 2.0f);
	Float64Vec2TransformCoord(&sVec, &sVec, &sMatrix);
	AssertTrue(sVec == SFloat64Vec2(8.0f, 21.0f));

	sVec.Init(1.0f, 2.0f);
	Float64Vec2TransformNormal(&sVec, &sVec, &sMatrix);
	AssertTrue(sVec == SFloat64Vec2(-2.0f, 1.0f));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFloat64Vec2(void)
{
	BeginTests();
	NumberInit();

	TestFloat64Vec2Add();
	TestFloat64Vec2Print();
	TestFloat64Vec2Magnitude();
	TestFloat64Vec2TransformInPlace();

	NumberKill();
	TestStatistics();
}

