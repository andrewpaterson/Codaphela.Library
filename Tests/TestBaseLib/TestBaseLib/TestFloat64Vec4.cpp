#include "BaseLib/Float64Vec4.h"
#include "BaseLib/Double4x4.h"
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
	TestStatistics();
}

