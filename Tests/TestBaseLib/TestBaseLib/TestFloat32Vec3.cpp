#include "BaseLib/Float32Vec3.h"
#include "BaseLib/Int32Vec3.h"
#include "BaseLib/Float64Vec4.h"
#include "BaseLib/Float64Vec3.h"
#include "BaseLib/Float64Vec2.h"
#include "BaseLib/Float32Vec4.h"
#include "BaseLib/Float32Vec2.h"
#include "BaseLib/GeometricTypes.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFloat32Vec3Add(void)
{
	SFloat32Vec3 sfa;
	SFloat32Vec3 sfb;

	sfa.Init(1, 2, 3);
	sfb.Init(4, 3, 2);

	sfa += sfb;

	AssertFloat(5, sfa.x, 13);
	AssertFloat(5, sfa.y, 13);
	AssertFloat(5, sfa.z, 13);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFloat32Vec3Print(void)
{
	SFloat32Vec3	sf;
	CChars			sz;

	sf.Init(345.342359f, 0.0002345f, 53.0f);
	sz.Init();
	sf.Print(&sz);
	AssertString("[ 345.34,   0.00,  53.00]", sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFloat32Vec3Magnitude(void)
{
	SFloat32Vec3	sf;

	sf.Init(345.0f, 432.0f, 1789.0f);
	AssertFloat(1872.4769287109375f, sf.Magnitude(), 13);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFloat32Vec3GetIndex(void)
{
	struct SPoint
	{
		SFloat32Vec3	sPosition;
		float32			fOther;
	};
	SFloat32Vec3	asVecs[15];
	SPoint			asPoints[15];

	AssertInt(14, GetIndex(asVecs, sizeof(SFloat32Vec3), &asVecs[14]));
	AssertInt(0, GetIndex(asVecs, sizeof(SFloat32Vec3), asVecs));
	AssertInt(13, GetIndex(&asPoints[0].sPosition, sizeof(SPoint), &asPoints[13].sPosition));
}


//////////////////////////////////////////////////////////////////////////
//
// A number times a vector is the vector times the number.
//
//////////////////////////////////////////////////////////////////////////
void TestFloat32Vec3NumberTimes(void)
{
	SFloat32Vec2	sVec2(1.0f, -2.0f);
	SFloat32Vec3	sVec3(1.0f, -2.0f, 3.0f);
	SFloat32Vec4	sVec4(1.0f, -2.0f, 3.0f, -4.0f);
	SInt32Vec3		sInts(1, -2, 3);

	AssertTrue((2.0f * sVec2) == (sVec2 * 2.0f));
	AssertTrue((2.0f * sVec3) == (sVec3 * 2.0f));
	AssertTrue((2.0f * sVec4) == (sVec4 * 2.0f));
	AssertTrue(((int32)3 * sInts) == SInt32Vec3(3, -6, 9));
}


//////////////////////////////////////////////////////////////////////////
//
// A vector of no length has no direction to keep: it normalises to itself.
//
//////////////////////////////////////////////////////////////////////////
void TestFloat32Vec3NoLength(void)
{
	SFloat32Vec2	sZero2(0.0f, 0.0f);
	SFloat32Vec3	sZero3(0.0f, 0.0f, 0.0f);
	SFloat32Vec4	sZero4(0.0f, 0.0f, 0.0f, 0.0f);
	SFloat64Vec2	sDouble2(0.0, 0.0);
	SFloat64Vec3	sDouble3(0.0, 0.0, 0.0);
	SFloat64Vec4	sDouble4(0.0, 0.0, 0.0, 0.0);
	SFloat32Vec2	sOut2;
	SFloat32Vec3	sOut3;
	SFloat32Vec4	sOut4;
	SFloat64Vec2	sDoubleOut2;
	SFloat64Vec3	sDoubleOut3;
	SFloat64Vec4	sDoubleOut4;

	Float32Vec2Normalise(&sOut2, &sZero2);
	AssertTrue(sOut2 == sZero2);
	Float32Vec3Normalise(&sOut3, &sZero3);
	AssertTrue(sOut3 == sZero3);
	Float32Vec4Normalise(&sOut4, &sZero4);
	AssertTrue(sOut4 == sZero4);
	Float64Vec2Normalise(&sDoubleOut2, &sDouble2);
	AssertTrue(sDoubleOut2 == sDouble2);
	Float64Vec3Normalise(&sDoubleOut3, &sDouble3);
	AssertTrue(sDoubleOut3 == sDouble3);
	Float64Vec4Normalise(&sDoubleOut4, &sDouble4);
	AssertTrue(sDoubleOut4 == sDouble4);

	sZero3.Init(0.0f, 3.0f, 4.0f);
	Float32Vec3Normalise(&sOut3, &sZero3);
	AssertFloat(0.6f, sOut3.y, 5);
	AssertFloat(0.8f, sOut3.z, 5);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFloat32Vec3(void)
{
	BeginTests();
	NumberInit();

	TestFloat32Vec3Add();
	TestFloat32Vec3Print();
	TestFloat32Vec3Magnitude();
	TestFloat32Vec3GetIndex();

	NumberKill();
	TestFloat32Vec3NumberTimes();
	TestFloat32Vec3NoLength();
	TestStatistics();
}

