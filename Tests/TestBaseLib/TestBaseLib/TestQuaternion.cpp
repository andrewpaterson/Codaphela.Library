#include <math.h>
#include "BaseLib/Float4x4.h"
#include "BaseLib/Float32Vec3.h"
#include "BaseLib/Quaternion.h"
#include "BaseLib/Double4x4.h"
#include "TestLib/Assert.h"


#define TEST_QUATERNION_PI		3.14159265358979f


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AssertTestQuaternionMatrix(SFloat4x4* psExpected, SFloat4x4* psActual)
{
	AssertFloat(psExpected->x.x, psActual->x.x, 4);
	AssertFloat(psExpected->x.y, psActual->x.y, 4);
	AssertFloat(psExpected->x.z, psActual->x.z, 4);
	AssertFloat(psExpected->y.x, psActual->y.x, 4);
	AssertFloat(psExpected->y.y, psActual->y.y, 4);
	AssertFloat(psExpected->y.z, psActual->y.z, 4);
	AssertFloat(psExpected->z.x, psActual->z.x, 4);
	AssertFloat(psExpected->z.y, psActual->z.y, 4);
	AssertFloat(psExpected->z.z, psActual->z.z, 4);
	AssertFloat(psExpected->pos.x, psActual->pos.x, 4);
	AssertFloat(psExpected->pos.y, psActual->pos.y, 4);
	AssertFloat(psExpected->pos.z, psActual->pos.z, 4);
	AssertFloat(psExpected->pos.w, psActual->pos.w, 4);
}


//////////////////////////////////////////////////////////////////////////
//
// A turn about z is (0, 0, sin(a / 2), cos(a / 2)), and goes to the same
// matrix as Float4x4RotationZ and back again.
//
//////////////////////////////////////////////////////////////////////////
void TestQuaternionRotation(void)
{
	SQuaternion	sRotation;
	SQuaternion	sBack;
	SFloat4x4	sExpected;
	SFloat4x4	sMatrix;
	float		fAngle;

	fAngle = TEST_QUATERNION_PI / 3.0f;
	sRotation = SQuaternion(0.0f, 0.0f, sinf(fAngle / 2.0f), cosf(fAngle / 2.0f));
	Float4x4RotationZ(&sExpected, fAngle);
	Float4x4RotationQuaternion(&sMatrix, &sRotation);
	AssertTestQuaternionMatrix(&sExpected, &sMatrix);

	QuaternionRotationMatrix(&sBack, &sMatrix);
	AssertFloat(1.0f, fabsf(QuaternionDot(&sRotation, &sBack)), 4);

	//A half turn about each axis, where w is 0, comes back too.
	Float4x4RotationX(&sMatrix, TEST_QUATERNION_PI);
	QuaternionRotationMatrix(&sBack, &sMatrix);
	AssertFloat(1.0f, fabsf(sBack.x), 4);
	Float4x4RotationY(&sMatrix, TEST_QUATERNION_PI);
	QuaternionRotationMatrix(&sBack, &sMatrix);
	AssertFloat(1.0f, fabsf(sBack.y), 4);
	Float4x4RotationZ(&sMatrix, TEST_QUATERNION_PI);
	QuaternionRotationMatrix(&sBack, &sMatrix);
	AssertFloat(1.0f, fabsf(sBack.z), 4);
}


//////////////////////////////////////////////////////////////////////////
//
// From no turn to a quarter turn about z, slerp is the turn that far along,
// and goes the shorter way when the second is given as its negative.
//
//////////////////////////////////////////////////////////////////////////
void TestQuaternionSlerp(void)
{
	SQuaternion	sFrom;
	SQuaternion	sTo;
	SQuaternion	sNegativeTo;
	SQuaternion	sHalf;
	float		fAngle;

	fAngle = TEST_QUATERNION_PI / 2.0f;
	sFrom = SQuaternion(0.0f, 0.0f, 0.0f, 1.0f);
	sTo = SQuaternion(0.0f, 0.0f, sinf(fAngle / 2.0f), cosf(fAngle / 2.0f));

	QuaternionSlerp(&sHalf, &sFrom, &sTo, 0.5f);
	AssertFloat(sinf(fAngle / 4.0f), sHalf.z, 4);
	AssertFloat(cosf(fAngle / 4.0f), sHalf.w, 4);

	QuaternionSlerp(&sHalf, &sFrom, &sTo, 0.0f);
	AssertFloat(1.0f, sHalf.w, 4);
	QuaternionSlerp(&sHalf, &sFrom, &sTo, 1.0f);
	AssertFloat(sTo.z, sHalf.z, 4);

	sNegativeTo = -sTo;
	QuaternionSlerp(&sHalf, &sFrom, &sNegativeTo, 0.5f);
	AssertFloat(sinf(fAngle / 4.0f), sHalf.z, 4);
	AssertFloat(cosf(fAngle / 4.0f), sHalf.w, 4);

	//Almost the same, they're blended straight.
	sTo = SQuaternion(0.0f, 0.0f, 0.001f, 1.0f);
	QuaternionSlerp(&sHalf, &sFrom, &sTo, 0.5f);
	AssertFloat(0.0005f, sHalf.z, 5);
	AssertFloat(1.0f, QuaternionDot(&sHalf, &sHalf), 4);
}


//////////////////////////////////////////////////////////////////////////
//
// A matrix scaled along each axis, turned and moved splits into its parts
// and goes back together, a mirrored one with a negative z scale.
//
//////////////////////////////////////////////////////////////////////////
void TestQuaternionDecompose(void)
{
	SFloat4x4		sRotation;
	SFloat4x4		sMatrix;
	SFloat4x4		sBack;
	SFloat32Vec3	sScale;
	SFloat32Vec3	sPosition;
	SQuaternion		sTurn;

	Float4x4RotationY(&sRotation, 0.7f);
	sMatrix = sRotation;
	sMatrix.x.x *= 2.0f;	sMatrix.x.y *= 2.0f;	sMatrix.x.z *= 2.0f;
	sMatrix.y.x *= 3.0f;	sMatrix.y.y *= 3.0f;	sMatrix.y.z *= 3.0f;
	sMatrix.z.x *= 0.5f;	sMatrix.z.y *= 0.5f;	sMatrix.z.z *= 0.5f;
	sMatrix.pos.Init(1.0f, -2.0f, 5.0f, 1.0f);

	Float4x4Decompose(&sScale, &sTurn, &sPosition, &sMatrix);
	AssertFloat(2.0f, sScale.x, 4);
	AssertFloat(3.0f, sScale.y, 4);
	AssertFloat(0.5f, sScale.z, 4);
	AssertFloat(sinf(0.35f), sTurn.y, 4);
	AssertFloat(cosf(0.35f), sTurn.w, 4);
	AssertFloat(-2.0f, sPosition.y, 4);
	Float4x4Compose(&sBack, &sScale, &sTurn, &sPosition);
	AssertTestQuaternionMatrix(&sMatrix, &sBack);

	//Mirrored in z.
	sMatrix.z.x = -sMatrix.z.x;	sMatrix.z.y = -sMatrix.z.y;	sMatrix.z.z = -sMatrix.z.z;
	Float4x4Decompose(&sScale, &sTurn, &sPosition, &sMatrix);
	AssertFloat(-0.5f, sScale.z, 4);
	AssertFloat(sinf(0.35f), sTurn.y, 4);
	Float4x4Compose(&sBack, &sScale, &sTurn, &sPosition);
	AssertTestQuaternionMatrix(&sMatrix, &sBack);

	//The identity has no scale, turn or position to speak of.
	sMatrix.Identity();
	Float4x4Decompose(&sScale, &sTurn, &sPosition, &sMatrix);
	AssertFloat(1.0f, sScale.x, 4);
	AssertFloat(1.0f, sTurn.w, 4);
	AssertFloat(0.0f, sPosition.x, 4);
}


//////////////////////////////////////////////////////////////////////////
//
// A matrix of three axes and a position takes each axis's unit to it,
// and the origin to the position.
//
//////////////////////////////////////////////////////////////////////////
void TestFloat4x4OfAxes(void)
{
	SFloat4x4		sMatrix;
	SFloat32Vec3	sX;
	SFloat32Vec3	sY;
	SFloat32Vec3	sZ;
	SFloat32Vec3	sPosition;
	SFloat32Vec3	sPoint;

	sX.Init(1, 2, 3);
	sY.Init(4, 5, 6);
	sZ.Init(7, 8, 10);
	sPosition.Init(-1, -2, -3);
	sMatrix.Init(&sX, &sY, &sZ, &sPosition);
	sPoint.Init(0, 0, 0);
	Float32Vec3TransformCoord(&sPoint, &sPoint, &sMatrix);
	AssertFloat3(sPosition, &sPoint, 4);
	sPoint.Init(1, 1, 1);
	Float32Vec3TransformCoord(&sPoint, &sPoint, &sMatrix);
	AssertFloat3(SFloat32Vec3(11, 13, 16), &sPoint, 4);
	AssertFloat(-3, sMatrix.Determinant(), 4);
}


//////////////////////////////////////////////////////////////////////////
//
// A sound matrix is inverted however small it is, and one with its axes in one plane isn't.
//
//////////////////////////////////////////////////////////////////////////
void TestMatrixInverseSmall(void)
{
	SFloat4x4		sMatrix;
	SFloat4x4		sInverse;
	SDouble4x4		sDouble;
	SDouble4x4		sDoubleInverse;
	SFloat32Vec3	sX;
	SFloat32Vec3	sY;
	SFloat32Vec3	sZ;
	SFloat32Vec3	sPosition;
	SFloat32Vec3	sPoint;

	sX.Init(0.001f, 0, 0);
	sY.Init(0, 0.001f, 0);
	sZ.Init(0, 0, 0.002f);
	sPosition.Init(5, 6, 7);
	sMatrix.Init(&sX, &sY, &sZ, &sPosition);
	AssertTrue(sMatrix.Inverse(&sInverse, NULL));
	sPoint.Init(1, 2, 3);
	Float32Vec3TransformCoord(&sPoint, &sPoint, &sMatrix);
	Float32Vec3TransformCoord(&sPoint, &sPoint, &sInverse);
	AssertFloat3(SFloat32Vec3(1, 2, 3), &sPoint, 2);

	//Far from the origin it is as sound.
	sMatrix.pos.Init(2e8f, 0, 0, 1);
	AssertTrue(sMatrix.Inverse(&sInverse, NULL));
	AssertFloat(1000.0f, sInverse.x.x, 2);

	sX.Init(0.001f, 0.002f, 0);
	sY.Init(0.002f, 0.004f, 0);
	sMatrix.Init(&sX, &sY, &sZ, &sPosition);
	AssertFalse(sMatrix.Inverse(&sInverse, NULL));
	sX.Init(1, 2, 3);
	sY.Init(4, 5, 6);
	sZ.Init(7, 8, 9);
	sMatrix.Init(&sX, &sY, &sZ, &sPosition);
	AssertFalse(sMatrix.Inverse(&sInverse, NULL));
	sMatrix.Zero();
	AssertFalse(sMatrix.Inverse(&sInverse, NULL));

	sDouble.Init();
	sDouble.x.x = 1e-6;
	sDouble.y.y = 1e-6;
	sDouble.z.z = 1e-6;
	AssertTrue(sDouble.Inverse(&sDoubleInverse, NULL));
	AssertDouble(1.0, sDoubleInverse.x.x / 1e6, 8);
	sDouble.pos.x = 2e8;
	AssertTrue(sDouble.Inverse(&sDoubleInverse, NULL));
	AssertDouble(1.0, sDoubleInverse.x.x / 1e6, 8);
	sDouble.x.x = 0;
	AssertFalse(sDouble.Inverse(&sDoubleInverse, NULL));
}


//////////////////////////////////////////////////////////////////////////
//
// A matrix with rows of no length goes back together as it was.
//
//////////////////////////////////////////////////////////////////////////
void TestQuaternionDecomposeFlat(void)
{
	SFloat4x4		sRotation;
	SFloat4x4		sMatrix;
	SFloat4x4		sBack;
	SFloat32Vec3	sScale;
	SFloat32Vec3	sPosition;
	SQuaternion		sTurn;
	int				i;

	sPosition.Init(1, 2, 3);
	Float4x4RotationY(&sRotation, 0.7f);
	for (i = 0; i < 8; i++)
	{
		sMatrix = sRotation;
		if (i & 1)	sMatrix.x.Init(0, 0, 0, 0);
		if (i & 2)	sMatrix.y.Init(0, 0, 0, 0);
		if (i & 4)	sMatrix.z.Init(0, 0, 0, 0);
		Float4x4Decompose(&sScale, &sTurn, &sPosition, &sMatrix);
		AssertFloat((i & 1) ? 0.0f : 1.0f, sScale.x, 4);
		AssertFloat((i & 2) ? 0.0f : 1.0f, sScale.y, 4);
		AssertFloat((i & 4) ? 0.0f : 1.0f, sScale.z, 4);
		Float4x4Compose(&sBack, &sScale, &sTurn, &sPosition);
		AssertTestQuaternionMatrix(&sMatrix, &sBack);
	}
	AssertFloat(1.0f, sTurn.w, 4);

	//The y row's own axis is where the x row is.
	sMatrix.Identity();
	sMatrix.x.Init(0, 2, 0, 0);
	sMatrix.y.Init(0, 0, 0, 0);
	Float4x4Decompose(&sScale, &sTurn, &sPosition, &sMatrix);
	Float4x4Compose(&sBack, &sScale, &sTurn, &sPosition);
	AssertTestQuaternionMatrix(&sMatrix, &sBack);

	//The x row's is where the y row is.
	sMatrix.Identity();
	sMatrix.x.Init(0, 0, 0, 0);
	sMatrix.y.Init(3, 0, 0, 0);
	Float4x4Decompose(&sScale, &sTurn, &sPosition, &sMatrix);
	AssertFloat(3.0f, sScale.y, 4);
	Float4x4Compose(&sBack, &sScale, &sTurn, &sPosition);
	AssertTestQuaternionMatrix(&sMatrix, &sBack);
}


//////////////////////////////////////////////////////////////////////////
//
// A row along the one before it has no scale of its own, for all that its floats are rounded.
//
//////////////////////////////////////////////////////////////////////////
void TestQuaternionDecomposeParallel(void)
{
	SFloat4x4		sMatrix;
	SFloat32Vec3	sScale;
	SFloat32Vec3	sPosition;
	SQuaternion		sTurn;

	sMatrix.Identity();
	sMatrix.x.Init(0.1f, 0.2f, 0.3f, 0);
	sMatrix.y.Init(0.1f * 0.7f, 0.2f * 0.7f, 0.3f * 0.7f, 0);
	sMatrix.z.Init(0.3f, 0, -0.1f, 0);
	Float4x4Decompose(&sScale, &sTurn, &sPosition, &sMatrix);
	AssertFloat(0.374166f, sScale.x, 4);
	AssertTrue(sScale.y == 0.0f);
	AssertFloat(0.316228f, sScale.z, 4);
	AssertFloat(1.0f, sTurn.x * sTurn.x + sTurn.y * sTurn.y + sTurn.z * sTurn.z + sTurn.w * sTurn.w, 4);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestQuaternion(void)
{
	BeginTests();

	TestQuaternionRotation();
	TestQuaternionSlerp();
	TestQuaternionDecompose();
	TestFloat4x4OfAxes();
	TestMatrixInverseSmall();
	TestQuaternionDecomposeFlat();
	TestQuaternionDecomposeParallel();

	TestStatistics();
}
