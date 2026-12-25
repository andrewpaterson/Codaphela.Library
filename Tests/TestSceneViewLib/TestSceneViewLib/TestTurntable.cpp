#include <math.h>
#include "SceneViewLib/Turntable.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// A matrix's x, y, z or pos as a vector.
//
//////////////////////////////////////////////////////////////////////////
static SFloat32Vec3 TurntableRow(SFloat32Vec4* psRow)
{
	SFloat32Vec3	sRow;

	sRow.Init(psRow->x, psRow->y, psRow->z);
	return sRow;
}


//////////////////////////////////////////////////////////////////////////
//
// As made, the view is a unit back along z from the origin, level.
//
//////////////////////////////////////////////////////////////////////////
void TestTurntableInit(void)
{
	STurntable		sView;
	SFloat4x4		sWorld;
	SFloat32Vec3	sRow;

	sView.Init();
	AssertFloat(TURNTABLE_FOV, sView.fFOV, 4);
	sView.World(&sWorld);

	sRow = TurntableRow(&sWorld.x);
	AssertFloat3(SFloat32Vec3(1, 0, 0), &sRow, 4);
	sRow = TurntableRow(&sWorld.y);
	AssertFloat3(SFloat32Vec3(0, 1, 0), &sRow, 4);
	sRow = TurntableRow(&sWorld.z);
	AssertFloat3(SFloat32Vec3(0, 0, 1), &sRow, 4);
	sRow = TurntableRow(&sWorld.pos);
	AssertFloat3(SFloat32Vec3(0, 0, 1), &sRow, 4);
	AssertFloat(1.0f, sWorld.pos.w, 4);
}


//////////////////////////////////////////////////////////////////////////
//
// Framed, a sphere just fits the shorter way of a 4 by 3 view: its edge
// is at the half angle that way from the view's middle.
//
//////////////////////////////////////////////////////////////////////////
void TestTurntableFrame(void)
{
	STurntable		sView;
	SFloat32Vec3	sCentre;
	float32			fHalfDown;

	sCentre.Init(1, 2, 3);
	sView.Init();
	sView.Orbit(40, -30);
	sView.Frame(&sCentre, 2.0f);

	AssertFloat3(SFloat32Vec3(1, 2, 3), &sView.sTarget, 4);
	AssertFloat(0.0f, sView.fYaw, 4);
	AssertFloat(0.0f, sView.fPitch, 4);
	fHalfDown = atanf(tanf(sView.fFOV * 0.5f) * 0.75f);
	AssertFloat(2.0f, sView.fDistance * sinf(fHalfDown), 4);
}


//////////////////////////////////////////////////////////////////////////
//
// A view taken from another's matrix is that view, when what it's
// centred on is what the other looked at.  A matrix with no z isn't a
// camera's, and a centre behind the camera puts the target a radius in
// front.
//
//////////////////////////////////////////////////////////////////////////
void TestTurntableFrom(void)
{
	STurntable		sView;
	STurntable		sFrom;
	SFloat4x4		sWorld;
	SFloat32Vec3	sCentre;
	SFloat32Vec3	sExpected;

	sView.Init();
	sView.sTarget.Init(3, -1, 2);
	sView.fDistance = 5.0f;
	sView.fFOV = 1.2f;
	sView.Orbit(-70, 45);
	sView.World(&sWorld);

	sFrom.Init();
	AssertTrue(sFrom.From(&sWorld, 1.2f, &sView.sTarget, 1.0f));
	AssertFloat(sView.fYaw, sFrom.fYaw, 4);
	AssertFloat(sView.fPitch, sFrom.fPitch, 4);
	AssertFloat(5.0f, sFrom.fDistance, 4);
	AssertFloat(1.2f, sFrom.fFOV, 4);
	AssertFloat3(SFloat32Vec3(3, -1, 2), &sFrom.sTarget, 3);

	//The centre 20 behind the camera along its z.
	sCentre.Init(sWorld.pos.x + sWorld.z.x * 20, sWorld.pos.y + sWorld.z.y * 20, sWorld.pos.z + sWorld.z.z * 20);
	AssertTrue(sFrom.From(&sWorld, 1.2f, &sCentre, 1.5f));
	AssertFloat(1.5f, sFrom.fDistance, 4);
	sExpected.Init(sWorld.pos.x - sWorld.z.x * 1.5f, sWorld.pos.y - sWorld.z.y * 1.5f, sWorld.pos.z - sWorld.z.z * 1.5f);
	AssertFloat3(sExpected, &sFrom.sTarget, 3);

	sWorld.z.Init(0, 0, 0, 0);
	AssertFalse(sFrom.From(&sWorld, 1.2f, &sCentre, 1.5f));
}


//////////////////////////////////////////////////////////////////////////
//
// Turned about a point, that is where it was from the eye, and the target
// as far from it; about the target it's Orbit.
//
//////////////////////////////////////////////////////////////////////////
void TestTurntableOrbitAbout(void)
{
	STurntable		sView;
	STurntable		sPlain;
	SFloat4x4		sBefore;
	SFloat4x4		sAfter;
	SFloat32Vec3	sAbout;
	SFloat32Vec3	sFrom;
	SFloat32Vec3	sTo;

	sView.Init();
	sView.sTarget.Init(1, 2, 3);
	sView.fDistance = 6.0f;
	sView.Orbit(33, 21);
	sPlain = sView;
	sAbout.Init(-2, 0.5f, 4);
	sView.World(&sBefore);
	sView.OrbitAbout(&sAbout, 120, -70);
	sView.World(&sAfter);
	AssertFloat(6.0f, sView.fDistance, 5);

	sFrom.Init(sAbout.x - sBefore.pos.x, sAbout.y - sBefore.pos.y, sAbout.z - sBefore.pos.z);
	sTo.Init(sAbout.x - sAfter.pos.x, sAbout.y - sAfter.pos.y, sAbout.z - sAfter.pos.z);
	AssertFloat(sFrom.x * sBefore.x.x + sFrom.y * sBefore.x.y + sFrom.z * sBefore.x.z, sTo.x * sAfter.x.x + sTo.y * sAfter.x.y + sTo.z * sAfter.x.z, 3);
	AssertFloat(sFrom.x * sBefore.y.x + sFrom.y * sBefore.y.y + sFrom.z * sBefore.y.z, sTo.x * sAfter.y.x + sTo.y * sAfter.y.y + sTo.z * sAfter.y.z, 3);
	AssertFloat(sFrom.x * sBefore.z.x + sFrom.y * sBefore.z.y + sFrom.z * sBefore.z.z, sTo.x * sAfter.z.x + sTo.y * sAfter.z.y + sTo.z * sAfter.z.z, 3);
	AssertTrue(fabsf(sView.sTarget.x - 1.0f) > 0.5f);

	sView = sPlain;
	sAbout = sView.sTarget;
	sView.OrbitAbout(&sAbout, 50, 10);
	sPlain.Orbit(50, 10);
	AssertFloat3(sPlain.sTarget, &sView.sTarget, 4);
	AssertFloat(sPlain.fYaw, sView.fYaw, 5);
	AssertFloat(sPlain.fPitch, sView.fPitch, 5);
}


//////////////////////////////////////////////////////////////////////////
//
// A pixel's drag is TURNTABLE_ORBIT_RADIANS; the pitch stops short of
// straight up and down; the eye stays the distance from the target.
//
//////////////////////////////////////////////////////////////////////////
void TestTurntableOrbit(void)
{
	STurntable		sView;
	SFloat4x4		sWorld;
	SFloat32Vec3	sEye;
	SFloat32Vec3	sOut;

	sView.Init();
	sView.sTarget.Init(1, 1, 1);
	sView.fDistance = 4.0f;
	sView.Orbit(100, 50);
	AssertFloat(-1.0f, sView.fYaw, 4);
	AssertFloat(0.5f, sView.fPitch, 4);

	sView.World(&sWorld);
	sEye = TurntableRow(&sWorld.pos);
	sOut = sEye - sView.sTarget;
	AssertFloat(4.0f, sOut.Magnitude(), 4);
	AssertTrue(sEye.y > 1.0f);  //Tipped towards the view, it's seen from above.

	sView.Orbit(0, 1000);
	AssertFloat(TURNTABLE_PITCH_LIMIT, sView.fPitch, 4);
	sView.Orbit(0, -5000);
	AssertFloat(-TURNTABLE_PITCH_LIMIT, sView.fPitch, 4);
}


//////////////////////////////////////////////////////////////////////////
//
// Panning moves the target the other way across the view by what the
// pixels cover there, and zooming by 2 halves the distance.
//
//////////////////////////////////////////////////////////////////////////
void TestTurntablePanAndZoom(void)
{
	STurntable	sView;
	float32		fPerPixel;

	sView.Init();
	sView.fDistance = 10.0f;
	fPerPixel = 2.0f * 10.0f * tanf(sView.fFOV * 0.5f) / 200;

	sView.Pan(10, 0, 200);
	AssertFloat3(SFloat32Vec3(-10 * fPerPixel, 0, 0), &sView.sTarget, 4);
	sView.Pan(-10, 4, 200);
	AssertFloat3(SFloat32Vec3(0, 4 * fPerPixel, 0), &sView.sTarget, 4);

	sView.Pan(10, 10, 0);  //A view with no width.
	AssertFloat3(SFloat32Vec3(0, 4 * fPerPixel, 0), &sView.sTarget, 4);

	sView.Zoom(2.0f);
	AssertFloat(5.0f, sView.fDistance, 4);
	sView.Zoom(0.5f);
	AssertFloat(10.0f, sView.fDistance, 4);
}


//////////////////////////////////////////////////////////////////////////
//
// The middle of the view is the target (but for half a pixel), a point
// is on the plane through the target facing the view however the view is
// turned, and a pixel across is what Pan moves by.
//
//////////////////////////////////////////////////////////////////////////
void TestTurntableScreenToPlane(void)
{
	STurntable		sView;
	SFloat4x4		sWorld;
	SFloat32Vec3	sPoint;
	SFloat32Vec3	sNext;
	SFloat32Vec3	sBack;
	SFloat32Vec3	sOut;
	float32			fPerPixel;

	sView.Init();
	sView.sTarget.Init(2, 0, -3);
	sView.fDistance = 8.0f;
	fPerPixel = 2.0f * 8.0f * tanf(sView.fFOV * 0.5f) / 200;

	AssertTrue(sView.ScreenToPlane(100, 50, 200, 100, &sPoint));
	AssertFloat3(SFloat32Vec3(2 + 0.5f * fPerPixel, -0.5f * fPerPixel, -3), &sPoint, 4);
	AssertTrue(sView.ScreenToPlane(0, 0, 200, 100, &sPoint));
	AssertFloat3(SFloat32Vec3(2 - 99.5f * fPerPixel, 49.5f * fPerPixel, -3), &sPoint, 3);

	sView.Orbit(130, -60);
	sView.World(&sWorld);
	sBack = TurntableRow(&sWorld.z);
	AssertTrue(sView.ScreenToPlane(17, 80, 200, 100, &sPoint));
	sOut = sPoint - sView.sTarget;
	AssertFloat(0.0f, Float32Vec3Dot(&sOut, &sBack), 3);
	AssertTrue(sView.ScreenToPlane(18, 80, 200, 100, &sNext));
	sOut = sNext - sPoint;
	AssertFloat(fPerPixel, sOut.Magnitude(), 4);

	AssertFalse(sView.ScreenToPlane(0, 0, 0, 100, &sPoint));
	AssertFalse(sView.ScreenToPlane(0, 0, 200, 0, &sPoint));
	sView.fFOV = 0;
	AssertFalse(sView.ScreenToPlane(0, 0, 200, 100, &sPoint));
}


//////////////////////////////////////////////////////////////////////////
//
// The ray through a pixel starts at the eye and is on the plane of the
// screen fDistance along.
//
//////////////////////////////////////////////////////////////////////////
void TestTurntableScreenRay(void)
{
	STurntable		sView;
	SFloat4x4		sWorld;
	SFloat32Ray		sRay;
	SFloat32Vec3	sPlane;
	SFloat32Vec3	sPoint;

	sView.Init();
	sView.sTarget.Init(2, 0, -3);
	sView.fDistance = 8.0f;
	sView.Orbit(130, -60);
	sView.World(&sWorld);

	AssertTrue(sView.ScreenRay(17, 80, 200, 100, &sRay));
	AssertFloat3(TurntableRow(&sWorld.pos), &sRay.sOrigin, 4);
	AssertTrue(sView.ScreenToPlane(17, 80, 200, 100, &sPlane));
	sRay.GetPoint(&sPoint, sView.fDistance);
	AssertFloat3(sPlane, &sPoint, 4);

	AssertTrue(sView.ScreenRay(99, 49, 200, 100, &sRay));
	sRay.GetPoint(&sPoint, sView.fDistance);
	sPoint = sPoint - sView.sTarget;
	AssertTrue(sPoint.Magnitude() < 0.1f);

	AssertFalse(sView.ScreenRay(0, 0, 0, 100, &sRay));
	sView.fFOV = 0;
	AssertFalse(sView.ScreenRay(0, 0, 200, 100, &sRay));
}


//////////////////////////////////////////////////////////////////////////
//
// Fitted, the view looks the way it did at the centre from as far as
// Frame would; zoomed about a pixel, what was under it still is, and the
// distance is divided by the factor.
//
//////////////////////////////////////////////////////////////////////////
void TestTurntableFitAndZoomAbout(void)
{
	STurntable		sView;
	STurntable		sFramed;
	SFloat32Vec3	sCentre;
	SFloat32Vec3	sPoint;
	SFloat32Vec3	sAfter;

	sCentre.Init(1, 2, 3);
	sFramed.Init();
	sFramed.Frame(&sCentre, 2.0f);

	sView.Init();
	sView.Orbit(40, -30);
	sView.Pan(7, 3, 200);
	sView.Fit(&sCentre, 2.0f, 200, 150);
	AssertFloat3(SFloat32Vec3(1, 2, 3), &sView.sTarget, 4);
	AssertFloat(-40 * TURNTABLE_ORBIT_RADIANS, sView.fYaw, 4);
	AssertFloat(-30 * TURNTABLE_ORBIT_RADIANS, sView.fPitch, 4);
	AssertFloat(sFramed.fDistance, sView.fDistance, 4);
	sView.Fit(&sCentre, 2.0f, 0, 0);  //No size is 4 by 3.
	AssertFloat(sFramed.fDistance, sView.fDistance, 4);
	sView.Fit(&sCentre, 2.0f, 300, 100);  //Wide, the height is the shorter way.
	AssertFloat(2.0f / sinf(atanf(tanf(sView.fFOV * 0.5f) / 3.0f)), sView.fDistance, 4);
	sView.Fit(&sCentre, 2.0f, 100, 300);  //Tall, the width is.
	AssertFloat(2.0f / sinf(sView.fFOV * 0.5f), sView.fDistance, 4);
	sView.Fit(&sCentre, 2.0f, 200, 150);

	AssertTrue(sView.ScreenToPlane(30, 20, 200, 100, &sPoint));
	AssertTrue(sView.ZoomAbout(2.0f, 30, 20, 200, 100));
	AssertFloat(sFramed.fDistance * 0.5f, sView.fDistance, 4);
	AssertTrue(sView.ScreenToPlane(30, 20, 200, 100, &sAfter));
	AssertFloat3(sPoint, &sAfter, 4);

	AssertTrue(sView.ScreenToPlane(170, 90, 200, 100, &sPoint));
	AssertTrue(sView.ZoomAbout(0.25f, 170, 90, 200, 100));
	AssertFloat(sFramed.fDistance * 2.0f, sView.fDistance, 4);
	AssertTrue(sView.ScreenToPlane(170, 90, 200, 100, &sAfter));
	AssertFloat3(sPoint, &sAfter, 3);

	sCentre = sView.sTarget;
	AssertFalse(sView.ZoomAbout(2.0f, 0, 0, 0, 100));  //A view with no width zooms towards the target.
	AssertFloat(sFramed.fDistance, sView.fDistance, 4);
	AssertFloat3(sCentre, &sView.sTarget, 4);
}


//////////////////////////////////////////////////////////////////////////
//
// Looking about keeps the eye where it is and the distance; Level looks
// level from there; walking moves the eye and the target together, level
// forward and across however the view is pitched or rolled, and up along
// y; rolling turns the view's x and y about the way it looks.
//
//////////////////////////////////////////////////////////////////////////
void TestTurntableLookAndWalk(void)
{
	STurntable		sView;
	SFloat4x4		sWorld;
	SFloat32Vec3	sEye;
	SFloat32Vec3	sAfter;
	SFloat32Vec3	sTarget;
	SFloat32Vec3	sOut;

	sView.Init();
	sView.sTarget.Init(1, 2, 3);
	sView.fDistance = 5.0f;
	sView.Orbit(30, 20);
	sView.World(&sWorld);
	sEye = TurntableRow(&sWorld.pos);

	sView.Look(0.3f, -0.1f);
	AssertFloat(-30 * TURNTABLE_ORBIT_RADIANS + 0.3f, sView.fYaw, 4);
	AssertFloat(20 * TURNTABLE_ORBIT_RADIANS - 0.1f, sView.fPitch, 4);
	AssertFloat(5.0f, sView.fDistance, 4);
	sView.World(&sWorld);
	sAfter = TurntableRow(&sWorld.pos);
	AssertFloat3(sEye, &sAfter, 4);
	sOut = sView.sTarget - sEye;
	AssertFloat(5.0f, sOut.Magnitude(), 4);

	sView.Look(0, 10.0f);  //Kept short of straight down.
	AssertFloat(TURNTABLE_PITCH_LIMIT, sView.fPitch, 4);
	sView.Level();
	AssertFloat(0.0f, sView.fPitch, 4);
	sView.World(&sWorld);
	sAfter = TurntableRow(&sWorld.pos);
	AssertFloat3(sEye, &sAfter, 4);

	sView.Init();
	sView.Orbit(0, 40);  //Looking down: walking forward stays level.
	sView.Walk(2.0f, 0, 0);
	AssertFloat3(SFloat32Vec3(0, 0, -2), &sView.sTarget, 4);
	sView.Walk(0, 3.0f, 0);
	AssertFloat3(SFloat32Vec3(3, 0, -2), &sView.sTarget, 4);
	sView.Walk(0, 0, -1.0f);
	AssertFloat3(SFloat32Vec3(3, -1, -2), &sView.sTarget, 4);

	sView.Init();
	sView.fYaw = -1.5707963f;  //Looking along +x: forward is +x and right is +z.
	sTarget = sView.sTarget;
	sView.Walk(1.0f, 2.0f, 0);
	AssertFloat3(SFloat32Vec3(sTarget.x + 1, 0, sTarget.z + 2), &sView.sTarget, 4);

	//Rolled a quarter left, the view's up is the world's left and its right the world's up; it still looks along -z,
	//and walking right stays level.  Level unrolls it.
	sView.Init();
	sView.Roll(1.5707963f);
	AssertFloat(1.5707963f, sView.fRoll, 4);
	sView.World(&sWorld);
	sOut = TurntableRow(&sWorld.x);
	AssertFloat3(SFloat32Vec3(0, 1, 0), &sOut, 4);
	sOut = TurntableRow(&sWorld.y);
	AssertFloat3(SFloat32Vec3(-1, 0, 0), &sOut, 4);
	sOut = TurntableRow(&sWorld.z);
	AssertFloat3(SFloat32Vec3(0, 0, 1), &sOut, 4);
	sView.Walk(0, 1.0f, 0);
	AssertFloat3(SFloat32Vec3(1, 0, 0), &sView.sTarget, 4);
	sView.Level();
	AssertFloat(0.0f, sView.fRoll, 4);
}


//////////////////////////////////////////////////////////////////////////
//
// What each named kind has to its right, up and towards it, as Max's have.
// Changed to a flat one and back what's looked at is as wide, and one
// turned is no longer the named one.
//
//////////////////////////////////////////////////////////////////////////
void TestTurntableKinds(void)
{
	static const float32	aafRight[TTK_Count][3] = { { 0, 0, 0 }, { 0, 0, 0 }, { 1, 0, 0 }, { 1, 0, 0 }, { 1, 0, 0 }, { -1, 0, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
	static const float32	aafUp[TTK_Count][3] = { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, -1 }, { 0, 0, 1 }, { 0, 1, 0 }, { 0, 1, 0 }, { 0, 1, 0 }, { 0, 1, 0 } };
	static const float32	aafTowards[TTK_Count][3] = { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 }, { -1, 0, 0 }, { 1, 0, 0 } };
	STurntable		sView;
	STurntable		sWas;
	SFloat4x4		sWorld;
	SFloat32Vec3	sRow;
	SFloat32Vec3	sPoint;
	SFloat32Vec3	sAfter;
	SFloat32Ray		sRay;
	SFloat32Ray		sOther;
	int32			i;

	sView.Init();
	AssertFalse(sView.IsFlat());
	sView.fDistance = 5.0f;
	sView.fRoll = 0.3f;
	for (i = TTK_Top; i < TTK_Count; i++)
	{
		sView.SetKind((ETurntableKind)i);
		AssertTrue(sView.IsFlat());
		AssertTrue(sView.IsNamed());
		sView.World(&sWorld);
		sRow = TurntableRow(&sWorld.x);
		AssertFloat3(SFloat32Vec3(aafRight[i][0], aafRight[i][1], aafRight[i][2]), &sRow, 5);
		sRow = TurntableRow(&sWorld.y);
		AssertFloat3(SFloat32Vec3(aafUp[i][0], aafUp[i][1], aafUp[i][2]), &sRow, 5);
		sRow = TurntableRow(&sWorld.z);
		AssertFloat3(SFloat32Vec3(aafTowards[i][0], aafTowards[i][1], aafTowards[i][2]), &sRow, 5);
	}
	AssertString("Perspective", GetTurntableKindName(TTK_Perspective));
	AssertString("Right", GetTurntableKindName(TTK_Right));

	//A point of the target's plane is under the same pixel flat or not.
	sView.SetKind(TTK_Perspective);
	sView.fYaw = 0.4f;
	sView.fPitch = 0.6f;
	sView.sTarget.Init(1, 2, 3);
	AssertTrue(sView.ScreenToPlane(30, 20, 200, 100, &sPoint));
	sView.SetKind(TTK_Flat);
	AssertFloat(0.4f, sView.fYaw, 5);
	AssertFalse(sView.IsNamed());
	AssertFloat(2.0f * 5.0f * tanf(TURNTABLE_FOV * 0.5f), sView.GetWidth(), 4);
	AssertTrue(sView.ScreenToPlane(30, 20, 200, 100, &sAfter));
	AssertFloat3(sPoint, &sAfter, 4);

	//Every ray goes the same way, from the point of the eye's plane.
	AssertTrue(sView.ScreenRay(30, 20, 200, 100, &sRay));
	AssertTrue(sView.ScreenRay(170, 90, 200, 100, &sOther));
	AssertFloat3(sRay.sDirection, &sOther.sDirection, 6);
	sRay.GetPoint(&sAfter, sView.fDistance);
	AssertFloat3(sPoint, &sAfter, 4);

	//Zoomed about a pixel, what's there stays there.
	AssertTrue(sView.ZoomAbout(2.0f, 30, 20, 200, 100));
	AssertFloat(2.5f, sView.fDistance, 5);
	AssertTrue(sView.ScreenToPlane(30, 20, 200, 100, &sAfter));
	AssertFloat3(sPoint, &sAfter, 4);

	//Fitted, a sphere is as high as the view.
	sView.Fit(&sPoint, 3.0f, 200, 100);
	AssertFloat(12.0f, sView.GetWidth(), 4);

	sView.SetKind(TTK_Top);
	sWas = sView;
	sView.Orbit(0, 0);
	sView.Pan(10, 5, 200);
	sView.Zoom(2.0f);
	AssertInt(TTK_Top, sView.eKind);
	sView.Orbit(1, 0);
	AssertInt(TTK_Flat, sView.eKind);
	AssertFloat(-TURNTABLE_ORBIT_RADIANS, sView.fYaw, 5);
	sWas.Roll(0.1f);
	AssertInt(TTK_Flat, sWas.eKind);

	//A camera's, and a framed view, are in perspective.
	sView.Frame(&sPoint, 1.0f);
	AssertInt(TTK_Perspective, sView.eKind);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTurntable(void)
{
	BeginTests();

	TestTurntableInit();
	TestTurntableFrame();
	TestTurntableFrom();
	TestTurntableOrbit();
	TestTurntableOrbitAbout();
	TestTurntablePanAndZoom();
	TestTurntableScreenToPlane();
	TestTurntableScreenRay();
	TestTurntableFitAndZoomAbout();
	TestTurntableLookAndWalk();
	TestTurntableKinds();

	TestStatistics();
}

