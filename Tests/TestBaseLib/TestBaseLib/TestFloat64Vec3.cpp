#include "BaseLib/Float64Vec3.h"
#include "BaseLib/Float64Vec4.h"
#include "BaseLib/Float4x4.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFloat64Vec3Add(void)
{
	SFloat64Vec3 sfa;
	SFloat64Vec3 sfb;

	sfa.Init(1, 2, 3);
	sfb.Init(4, 3, 2);

	sfa += sfb;

	AssertDouble(5, sfa.x, 13);
	AssertDouble(5, sfa.y, 13);
	AssertDouble(5, sfa.z, 13);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFloat64Vec3Print(void)
{
	SFloat64Vec3	sf;
	CChars			sz;

	sf.Init(345.342359, 0.0002345, 7483.09841);
	sz.Init();
	sf.Print(&sz);
	AssertString("[  345.34,    0.00, 7483.10]", sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFloat64Vec3Magnitude(void)
{
	SFloat64Vec3	sf;

	sf.Init(345.0, 464.0, 903.9);
	AssertDouble(1073.0126793286274, sf.Magnitude(), 13);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFloat64Vec3TransformInPlace(void)
{
	SFloat64Vec3	sVec;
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

	sVec.Init(1.0f, 2.0f, 3.0f);
	Float64Vec3TransformCoord(&sVec, &sVec, &sMatrix);
	AssertTrue(sVec == SFloat64Vec3(8.0f, 21.0f, 33.0f));

	sVec.Init(1.0f, 2.0f, 3.0f);
	Float64Vec3TransformNormal(&sVec, &sVec, &sMatrix);
	AssertTrue(sVec == SFloat64Vec3(-2.0f, 1.0f, 3.0f));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFloat64Vec3Copy(void)
{
	SFloat64Vec3	sVec;
	SFloat64Vec4	sFrom;

	//A third, which a float32 vector couldn't have given it whole.
	sFrom.x = 1.0 / 3.0;
	sFrom.y = 2.0;
	sFrom.z = 3.0;
	sFrom.w = 4.0;
	sVec.Copy(&sFrom);
	AssertTrue(sVec.x == 1.0 / 3.0);
	AssertTrue(sVec.y == 2.0);
	AssertTrue(sVec.z == 3.0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFloat64Vec3(void)
{
	BeginTests();
	NumberInit();

	TestFloat64Vec3Add();
	TestFloat64Vec3Print();
	TestFloat64Vec3Magnitude();
	TestFloat64Vec3TransformInPlace();
	TestFloat64Vec3Copy();

	NumberKill();
	TestStatistics();
}

