#include "BaseLib/Float32Vec2.h"
#include "BaseLib/Float4x4.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFloat32Vec2Add(void)
{
	SFloat32Vec2 sfa;
	SFloat32Vec2 sfb;

	sfa.Init(1, 2);
	sfb.Init(4, 3);

	sfa += sfb;

	AssertFloat(5, sfa.x, 13);
	AssertFloat(5, sfa.y, 13);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFloat32Vec2Print(void)
{
	SFloat32Vec2	sf;
	CChars			sz;

	sf.Init(345.342359f, 0.0002345f);
	sz.Init();
	sf.Print(&sz);
	AssertString("[ 345.34,   0.00]", sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFloat32Vec2Magnitude(void)
{
	SFloat32Vec2	sf;

	sf.Init(345.0f, 432.0f);
	AssertFloat(552.8552856445312f, sf.Magnitude(), 13);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFloat32Vec2TransformInPlace(void)
{
	SFloat32Vec2	sVec;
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
	Float32Vec2TransformCoord(&sVec, &sVec, &sMatrix);
	AssertTrue(sVec == SFloat32Vec2(8.0f, 21.0f));

	sVec.Init(1.0f, 2.0f);
	Float32Vec2TransformNormal(&sVec, &sVec, &sMatrix);
	AssertTrue(sVec == SFloat32Vec2(-2.0f, 1.0f));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFloat32Vec2(void)
{
	BeginTests();
	NumberInit();

	TestFloat32Vec2Add();
	TestFloat32Vec2Print();
	TestFloat32Vec2Magnitude();
	TestFloat32Vec2TransformInPlace();

	NumberKill();
	TestStatistics();
}

