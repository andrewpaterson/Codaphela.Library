#include "BaseLib/Double4x4.h"
#include "BaseLib/Float64Vec3.h"
#include "BaseLib/Float64Vec4.h"
#include "TestLib/Assert.h"


#define QUARTER_TURN	1.5707963267948966


//////////////////////////////////////////////////////////////////////////
//
// Whether psMatrix moves the point 1, 2, 3 to x, y, z.
//
//////////////////////////////////////////////////////////////////////////
static bool IsDouble4x4Moving(SDouble4x4* psMatrix, float64 x, float64 y, float64 z)
{
	SFloat64Vec4	sPoint(1.0, 2.0, 3.0, 1.0);
	SFloat64Vec4	sExpected(x, y, z, 1.0);

	Float64Vec4TransformCoord(&sPoint, &sPoint, psMatrix);
	return sPoint.CloselyEqual(&sExpected);
}


//////////////////////////////////////////////////////////////////////////
//
// Anticlockwise seen from the axis's positive end.
//
//////////////////////////////////////////////////////////////////////////
void TestDouble4x4Rotations(void)
{
	SDouble4x4		sMatrix;
	SFloat64Vec3	sAxis;

	Double4x4RotationX(&sMatrix, QUARTER_TURN);
	AssertTrue(IsDouble4x4Moving(&sMatrix, 1.0, -3.0, 2.0));
	Double4x4RotationY(&sMatrix, QUARTER_TURN);
	AssertTrue(IsDouble4x4Moving(&sMatrix, 3.0, 2.0, -1.0));
	Double4x4RotationZ(&sMatrix, QUARTER_TURN);
	AssertTrue(IsDouble4x4Moving(&sMatrix, -2.0, 1.0, 3.0));

	sAxis.Init(0.0, 0.0, 1.0);
	Double4x4RotationVector(&sMatrix, &sAxis, QUARTER_TURN);
	AssertTrue(IsDouble4x4Moving(&sMatrix, -2.0, 1.0, 3.0));

	//A third of a turn about the diagonal takes x to y, y to z and z to x.
	sAxis.Init(0.57735026918962576, 0.57735026918962576, 0.57735026918962576);
	Double4x4RotationVector(&sMatrix, &sAxis, QUARTER_TURN * 4.0 / 3.0);
	AssertTrue(IsDouble4x4Moving(&sMatrix, 3.0, 1.0, 2.0));
}


//////////////////////////////////////////////////////////////////////////
//
// The left matrix moves a point first, and the answer may go where either
// is.
//
//////////////////////////////////////////////////////////////////////////
void TestDouble4x4Multiply(void)
{
	SDouble4x4		sMove;
	SDouble4x4		sTurn;
	SDouble4x4		sOut;

	Double4x4Translation(&sMove, 10.0, 20.0, 30.0);
	AssertTrue(IsDouble4x4Moving(&sMove, 11.0, 22.0, 33.0));
	Double4x4RotationZ(&sTurn, QUARTER_TURN);

	AssertTrue(Double4x4Multiply(&sOut, &sMove, &sTurn) == &sOut);
	AssertTrue(IsDouble4x4Moving(&sOut, -22.0, 11.0, 33.0));
	Double4x4Multiply(&sOut, &sTurn, &sMove);
	AssertTrue(IsDouble4x4Moving(&sOut, 8.0, 21.0, 33.0));

	sOut = sMove;
	Double4x4Multiply(&sOut, &sOut, &sTurn);
	AssertTrue(IsDouble4x4Moving(&sOut, -22.0, 11.0, 33.0));
	sOut = sTurn;
	Double4x4Multiply(&sOut, &sMove, &sOut);
	AssertTrue(IsDouble4x4Moving(&sOut, -22.0, 11.0, 33.0));
}


//////////////////////////////////////////////////////////////////////////
//
// A matrix whose axes are in one plane has no inverse.
//
//////////////////////////////////////////////////////////////////////////
void TestDouble4x4Inverse(void)
{
	SDouble4x4		sMove;
	SDouble4x4		sMatrix;
	SDouble4x4		sInverse;
	float64			fDeterminant;

	Double4x4RotationZ(&sMatrix, QUARTER_TURN);
	sMatrix.x *= 2.0;
	Double4x4Translation(&sMove, 10.0, 20.0, 30.0);
	Double4x4Multiply(&sMatrix, &sMatrix, &sMove);

	AssertTrue(Double4x4Inverse(&sInverse, &fDeterminant, &sMatrix));
	AssertDouble(2.0, fDeterminant, 6);
	Double4x4Multiply(&sMatrix, &sMatrix, &sInverse);
	AssertTrue(IsDouble4x4Moving(&sMatrix, 1.0, 2.0, 3.0));

	Double4x4Identity(&sMatrix);
	sMatrix.y = sMatrix.x;
	AssertFalse(Double4x4Inverse(&sInverse, &fDeterminant, &sMatrix));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDouble4x4Equals(void)
{
	SDouble4x4		sLeft;
	SDouble4x4		sRight;

	Double4x4Translation(&sLeft, 10.0, 20.0, 30.0);
	Double4x4Translation(&sRight, 10.0, 20.0, 30.0);
	AssertTrue(Double4x4Equals(&sLeft, &sRight));
	sRight.pos.z = 31.0;
	AssertFalse(Double4x4Equals(&sLeft, &sRight));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDouble4x4(void)
{
	BeginTests();
	NumberInit();

	TestDouble4x4Rotations();
	TestDouble4x4Multiply();
	TestDouble4x4Inverse();
	TestDouble4x4Equals();

	NumberKill();
	TestStatistics();
}
