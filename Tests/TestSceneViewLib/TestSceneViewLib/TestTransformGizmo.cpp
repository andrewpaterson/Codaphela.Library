#include <math.h>
#include "StandardLib/Objects.h"
#include "SceneViewLib/SceneGuides.h"
#include "SceneViewLib/TransformGizmo.h"
#include "TestLib/Assert.h"


#define TEST_GIZMO_PIXELS	500.0f	//A unit's at a depth of one.


//////////////////////////////////////////////////////////////////////////
//
// A view of 1,000 by 800 pixels from psEye, looking down z.
//
//////////////////////////////////////////////////////////////////////////
static void TestTransformGizmoView(SRenderLinesView* psView, float32 fEyeX, float32 fEyeY, float32 fEyeZ)
{
	psView->sEye.Init(fEyeX, fEyeY, fEyeZ);
	psView->sRight.Init(1.0f, 0.0f, 0.0f);
	psView->sUp.Init(0.0f, 1.0f, 0.0f);
	psView->sForward.Init(0.0f, 0.0f, -1.0f);
	psView->fPixels = TEST_GIZMO_PIXELS;
	psView->fNear = 0.1f;
	psView->fFar = 1000.0f;
	psView->iWidth = 1000;
	psView->iHeight = 800;
	psView->bFlat = false;
}


//////////////////////////////////////////////////////////////////////////
//
// One seen from its x, y and z sides alike: looking down on the origin
// from fFrom along each axis.
//
//////////////////////////////////////////////////////////////////////////
static void TestTransformGizmoCorner(SRenderLinesView* psView, float32 fFrom)
{
	TestTransformGizmoView(psView, fFrom, fFrom, fFrom);
	psView->sForward = psView->sEye * -1.0f;
	Float32Vec3Normalise(&psView->sForward, &psView->sForward);
	psView->sUp.Init(0.0f, 1.0f, 0.0f);
	Float32Vec3Cross(&psView->sRight, &psView->sForward, &psView->sUp);
	Float32Vec3Normalise(&psView->sRight, &psView->sRight);
	Float32Vec3Cross(&psView->sUp, &psView->sRight, &psView->sForward);
}


//////////////////////////////////////////////////////////////////////////
//
// The pixel a point of the world is at.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 TestTransformGizmoPixel(SRenderLinesView* psView, float32 x, float32 y, float32 z)
{
	SFloat32Vec3	sWorld;
	SFloat32Vec3	sSeen;
	float32			fX;
	float32			fY;

	sWorld.Init(x, y, z);
	psView->ToView(&sSeen, &sWorld);
	psView->Screen(&fX, &fY, &sSeen);
	return SInt32Vec2((int32)floorf(fX), (int32)floorf(fY));
}


//////////////////////////////////////////////////////////////////////////
//
// It's as many pixels long wherever it is, each part is found where it's
// drawn, and the one that's hot is yellow.
//
//////////////////////////////////////////////////////////////////////////
void TestTransformGizmoHandles(void)
{
	ObjectsInit();
	{
		STransformGizmo		sGizmo;
		SRenderLinesView	sView;
		SFloat32Vec3		sCentre;
		SFloat32Vec3		sWhere;
		Ptr<CRenderLines>	pLines;
		SInt32Vec2			sPixel;
		float32				fArm;
		float32				fFar;
		size				i;
		int32				iKind;
		bool				bYellow;

		sCentre.Init(0.0f, 0.0f, 0.0f);
		fArm = 0.0f;
		for (iKind = TG_Move; iKind <= TG_Scale; iKind++)
		{
			sGizmo.Init((ETransformGizmo)iKind, &sCentre);
			TestTransformGizmoCorner(&sView, 10.0f);
			AssertTrue(sGizmo.GetArm(&sView, &fArm));
			AssertFloat(sqrtf(300.0f) * TRANSFORM_GIZMO_ARM / TEST_GIZMO_PIXELS, fArm, 3);
			TestTransformGizmoCorner(&sView, 100.0f);
			AssertTrue(sGizmo.GetArm(&sView, &fFar));
			AssertFloat(fArm * 10.0f, fFar, 2);
			TestTransformGizmoCorner(&sView, 10.0f);

			pLines = OTMalloc<CRenderLines>(true);
			sGizmo.AddLines(&pLines, &sView, TRANSFORM_GIZMO_Y);
			AssertTrue(pLines->NumLines() > 0);
			for (i = 0; i < pLines->NumLines(); i++)
			{
				bYellow = (pLines->GetLine(i)->uiColour == Set32BitColour((uint8)255, (uint8)255, (uint8)0));
				AssertBool(pLines->GetLine(i)->iHandle == TRANSFORM_GIZMO_Y, bYellow);
			}
			pLines = NULL;

			//Behind the eye there's nothing of it.
			sView.sForward = sView.sForward * -1.0f;
			pLines = OTMalloc<CRenderLines>(true);
			sGizmo.AddLines(&pLines, &sView, TRANSFORM_GIZMO_NONE);
			AssertSize(0, pLines->NumLines());
			AssertInt(TRANSFORM_GIZMO_NONE, sGizmo.HandleAt(&sView, 500, 400));
			pLines = NULL;
			TestTransformGizmoCorner(&sView, 10.0f);

			sPixel = TestTransformGizmoPixel(&sView, fArm * ((iKind == TG_Rotate) ? 2.0f : 1.3f), 0.0f, 0.0f);
			AssertInt(TRANSFORM_GIZMO_NONE, sGizmo.HandleAt(&sView, sPixel.x, sPixel.y));
		}

		sGizmo.Init(TG_Move, &sCentre);
		sPixel = TestTransformGizmoPixel(&sView, fArm * 0.7f, 0.0f, 0.0f);
		AssertInt(TRANSFORM_GIZMO_X, sGizmo.HandleAt(&sView, sPixel.x, sPixel.y, &sWhere));
		AssertFloat(fArm * 0.7f, sWhere.x, 1);
		sPixel = TestTransformGizmoPixel(&sView, 0.0f, fArm * 0.7f, 0.0f);
		AssertInt(TRANSFORM_GIZMO_Y, sGizmo.HandleAt(&sView, sPixel.x, sPixel.y));
		sPixel = TestTransformGizmoPixel(&sView, 0.0f, 0.0f, fArm * 0.7f);
		AssertInt(TRANSFORM_GIZMO_Z, sGizmo.HandleAt(&sView, sPixel.x, sPixel.y));
		sPixel = TestTransformGizmoPixel(&sView, fArm * 0.35f, 0.0f, fArm * 0.35f);
		AssertInt(TRANSFORM_GIZMO_X | TRANSFORM_GIZMO_Z, sGizmo.HandleAt(&sView, sPixel.x, sPixel.y));

		sGizmo.Init(TG_Scale, &sCentre);
		AssertInt(TRANSFORM_GIZMO_ALL, sGizmo.HandleAt(&sView, 500, 400));
		sPixel = TestTransformGizmoPixel(&sView, 0.0f, fArm, 0.0f);
		AssertInt(TRANSFORM_GIZMO_Y, sGizmo.HandleAt(&sView, sPixel.x, sPixel.y));
		sPixel = TestTransformGizmoPixel(&sView, fArm * 0.3f, fArm * 0.3f, 0.0f);
		AssertInt(TRANSFORM_GIZMO_X | TRANSFORM_GIZMO_Y, sGizmo.HandleAt(&sView, sPixel.x, sPixel.y));

		//A ring's nearer half is drawn alone, and inside them all is the ball.
		sGizmo.Init(TG_Rotate, &sCentre);
		sPixel = TestTransformGizmoPixel(&sView, fArm * 0.7071f, 0.0f, fArm * 0.7071f);
		AssertInt(TRANSFORM_GIZMO_Y, sGizmo.HandleAt(&sView, sPixel.x, sPixel.y));
		AssertInt(TRANSFORM_GIZMO_FREE, sGizmo.HandleAt(&sView, 500, 400));
		sPixel = TestTransformGizmoPixel(&sView, fArm * -0.7071f, 0.0f, fArm * -0.7071f);
		AssertInt(TRANSFORM_GIZMO_FREE, sGizmo.HandleAt(&sView, sPixel.x, sPixel.y));
		AssertInt(TRANSFORM_GIZMO_SCREEN, sGizmo.HandleAt(&sView, 500 + 92, 400));
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// What's moved stays under the pointer: along one axis, and over the plane
// of two; and nothing where the pointer says nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestTransformGizmoMove(void)
{
	ObjectsInit();
	{
		STransformGizmo		sGizmo;
		STransformDrag		sDrag;
		SRenderLinesView	sView;
		SFloat32Vec3		sCentre;
		SFloat32Vec3		sMoved;
		SInt32Vec2			sFrom;
		SInt32Vec2			sTo;

		sCentre.Init(1.0f, 2.0f, 3.0f);
		sGizmo.Init(TG_Move, &sCentre);
		TestTransformGizmoCorner(&sView, 10.0f);
		sFrom = TestTransformGizmoPixel(&sView, 1.5f, 2.0f, 3.0f);
		sTo = TestTransformGizmoPixel(&sView, 4.5f, 2.0f, 3.0f);
		sDrag.Init(&sGizmo, &sView, TRANSFORM_GIZMO_X, sFrom.x, sFrom.y);
		AssertTrue(sDrag.Move(&sView, sFrom.x, sFrom.y, &sMoved));
		AssertFloat3(SFloat32Vec3(0.0f, 0.0f, 0.0f), &sMoved, 5);
		AssertTrue(sDrag.Move(&sView, sTo.x, sTo.y, &sMoved));
		AssertFloat3(SFloat32Vec3(3.0f, 0.0f, 0.0f), &sMoved, 1);

		sTo = TestTransformGizmoPixel(&sView, 3.5f, 2.0f, -1.0f);
		sDrag.Init(&sGizmo, &sView, TRANSFORM_GIZMO_X | TRANSFORM_GIZMO_Z, sFrom.x, sFrom.y);
		AssertTrue(sDrag.Move(&sView, sTo.x, sTo.y, &sMoved));
		AssertFloat3(SFloat32Vec3(2.0f, 0.0f, -4.0f), &sMoved, 1);

		//Along axes turned a quarter about y: x's the world's -z, and z its x.
		sGizmo.asAxes[0].Init(0.0f, 0.0f, -1.0f);
		sGizmo.asAxes[2].Init(1.0f, 0.0f, 0.0f);
		sDrag.Init(&sGizmo, &sView, TRANSFORM_GIZMO_X | TRANSFORM_GIZMO_Z, sFrom.x, sFrom.y);
		AssertTrue(sDrag.Move(&sView, sTo.x, sTo.y, &sMoved));
		AssertFloat3(SFloat32Vec3(4.0f, 0.0f, 2.0f), &sMoved, 1);

		//The axis the eye looks along has no distance, nor a plane past its horizon.
		sCentre.Init(0.0f, 0.0f, 0.0f);
		sGizmo.Init(TG_Move, &sCentre);
		TestTransformGizmoView(&sView, 0.0f, 0.0f, 10.0f);
		sDrag.Init(&sGizmo, &sView, TRANSFORM_GIZMO_Z, 500, 400);
		AssertFalse(sDrag.bStarted);
		sMoved.Init(7.0f, 7.0f, 7.0f);
		AssertFalse(sDrag.Move(&sView, 500, 400, &sMoved));
		AssertFloat(7.0f, sMoved.z, 5);
		TestTransformGizmoView(&sView, 0.0f, 1.0f, 10.0f);
		sFrom = TestTransformGizmoPixel(&sView, 0.0f, 0.0f, 0.0f);
		sDrag.Init(&sGizmo, &sView, TRANSFORM_GIZMO_X | TRANSFORM_GIZMO_Z, sFrom.x, sFrom.y);
		AssertTrue(sDrag.Move(&sView, sFrom.x + 50, sFrom.y, &sMoved));
		AssertFloat(1.0f, sMoved.x, 1);
		AssertFalse(sDrag.Move(&sView, sFrom.x, 100, &sMoved));
		AssertFloat(1.0f, sMoved.x, 1);
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A ring goes the way the pointer does along it, by the right hand's rule,
// and a size up its axis.
//
//////////////////////////////////////////////////////////////////////////
void TestTransformGizmoTurnAndScale(void)
{
	ObjectsInit();
	{
		STransformGizmo		sGizmo;
		STransformDrag		sDrag;
		SRenderLinesView	sView;
		SFloat32Vec3		sCentre;
		SFloat32Vec3		sAxis;
		SFloat32Vec3		sFactors;
		SFloat32Vec3		sPoint;
		SFloat32Vec3		sTurned;
		SInt32Vec2			sFrom;
		SInt32Vec2			sTo;
		float32				fArm;
		float32				fRadians;

		sCentre.Init(0.0f, 0.0f, 0.0f);
		sGizmo.Init(TG_Rotate, &sCentre);
		TestTransformGizmoCorner(&sView, 10.0f);
		AssertTrue(sGizmo.GetArm(&sView, &fArm));

		//Round y from where it's nearest the eye, to the right: from z towards x, which is a turn the right way.
		sPoint.Init(fArm * 0.7071f, 0.0f, fArm * 0.7071f);
		sFrom = TestTransformGizmoPixel(&sView, sPoint.x, sPoint.y, sPoint.z);
		sDrag.Init(&sGizmo, &sView, TRANSFORM_GIZMO_Y, sFrom.x, sFrom.y);
		sDrag.Turn(&sView, sFrom.x + 40, sFrom.y, &sAxis, &fRadians);
		AssertFloat3(SFloat32Vec3(0.0f, 1.0f, 0.0f), &sAxis, 5);
		AssertFloat(0.5f, fRadians, 2);
		Float32Vec3RotateAboutNormalisedAxis(&sTurned, sPoint, fRadians, sAxis);
		sTo = TestTransformGizmoPixel(&sView, sTurned.x, sTurned.y, sTurned.z);
		AssertTrue(sTo.x > sFrom.x + 20);
		sDrag.Turn(&sView, sFrom.x - 80, sFrom.y, &sAxis, &fRadians);
		AssertFloat(-1.0f, fRadians, 2);

		//Dragged without being on it, the same.
		sDrag.Init(&sGizmo, &sView, TRANSFORM_GIZMO_Y, 100, 100);
		sDrag.Turn(&sView, 140, 100, &sAxis, &fRadians);
		AssertFloat(0.5f, fRadians, 2);

		//The outer ring turns what's at the right of the middle up as the pointer goes up there.
		sDrag.Init(&sGizmo, &sView, TRANSFORM_GIZMO_SCREEN, 500 + 92, 400);
		sDrag.Turn(&sView, 500 + 92, 360, &sAxis, &fRadians);
		AssertFloat(0.5f, fRadians, 2);
		sPoint = sView.sRight;
		Float32Vec3RotateAboutNormalisedAxis(&sTurned, sPoint, fRadians, sAxis);
		AssertTrue(Float32Vec3Dot(&sTurned, &sView.sUp) > 0.4f);

		//The ball turns with the pointer: what's nearest the eye goes right, and down.
		sDrag.Init(&sGizmo, &sView, TRANSFORM_GIZMO_FREE, 500, 400);
		sDrag.Turn(&sView, 540, 400, &sAxis, &fRadians);
		AssertFloat(0.5f, fRadians, 4);
		sPoint = sView.sForward * -1.0f;
		Float32Vec3RotateAboutNormalisedAxis(&sTurned, sPoint, fRadians, sAxis);
		AssertTrue(Float32Vec3Dot(&sTurned, &sView.sRight) > 0.4f);
		sDrag.Turn(&sView, 500, 440, &sAxis, &fRadians);
		Float32Vec3RotateAboutNormalisedAxis(&sTurned, sPoint, fRadians, sAxis);
		AssertTrue(Float32Vec3Dot(&sTurned, &sView.sUp) < -0.4f);
		sDrag.Turn(&sView, 500, 400, &sAxis, &fRadians);
		AssertFloat(0.0f, fRadians, 6);

		//Up y doubles it an arm on, and halves it an arm back; the middle scales them all, up the picture.
		sGizmo.Init(TG_Scale, &sCentre);
		sDrag.Init(&sGizmo, &sView, TRANSFORM_GIZMO_Y, 500, 380);
		sDrag.Scale(500, 300, &sFactors);
		AssertFloat3(SFloat32Vec3(1.0f, 2.0f, 1.0f), &sFactors, 3);
		sDrag.Scale(500, 460, &sFactors);
		AssertFloat3(SFloat32Vec3(1.0f, 0.5f, 1.0f), &sFactors, 3);
		sDrag.Init(&sGizmo, &sView, TRANSFORM_GIZMO_ALL, 500, 400);
		sDrag.Scale(900, 320, &sFactors);
		AssertFloat3(SFloat32Vec3(2.0f, 2.0f, 2.0f), &sFactors, 3);
		sDrag.Init(&sGizmo, &sView, TRANSFORM_GIZMO_X | TRANSFORM_GIZMO_Y, 500, 400);
		sDrag.Scale(500, 400, &sFactors);
		AssertFloat3(SFloat32Vec3(1.0f, 1.0f, 1.0f), &sFactors, 5);
		sTo = TestTransformGizmoPixel(&sView, 1.0f, 1.0f, 0.0f);
		sDrag.Scale(sTo.x, sTo.y, &sFactors);
		AssertTrue(sFactors.x > 1.0f);
		AssertFloat(sFactors.x, sFactors.y, 6);
		AssertFloat(1.0f, sFactors.z, 6);
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// In a flat view it's as long however far off it is and whatever's behind
// the eye, its ring about the view's way is round, and what's moved goes
// as far as the pointer.
//
//////////////////////////////////////////////////////////////////////////
void TestTransformGizmoFlat(void)
{
	ObjectsInit();
	{
		STransformGizmo		sGizmo;
		STransformDrag		sDrag;
		SRenderLinesView	sView;
		SFloat32Vec3		sCentre;
		SFloat32Vec3		sMoved;
		SInt32Vec2			sPixel;
		float32				fArm;
		float32				fNear;

		//Ten pixels a unit.
		sCentre.Init(1.0f, 2.0f, 3.0f);
		TestTransformGizmoView(&sView, 0.0f, 0.0f, 10.0f);
		sView.bFlat = true;
		sView.fPixels = 10.0f;
		sGizmo.Init(TG_Move, &sCentre);
		AssertTrue(sGizmo.GetArm(&sView, &fNear));
		AssertFloat(TRANSFORM_GIZMO_ARM / 10.0f, fNear, 4);
		sView.sEye.z = 500.0f;
		AssertTrue(sGizmo.GetArm(&sView, &fArm));
		AssertFloat(fNear, fArm, 4);

		sPixel = TestTransformGizmoPixel(&sView, 1.0f, 2.0f, 3.0f);
		AssertInt(510, sPixel.x);
		AssertInt(380, sPixel.y);
		sPixel = TestTransformGizmoPixel(&sView, 1.0f + fArm * 0.7f, 2.0f, 3.0f);
		AssertInt(TRANSFORM_GIZMO_X, sGizmo.HandleAt(&sView, sPixel.x, sPixel.y));
		sDrag.Init(&sGizmo, &sView, TRANSFORM_GIZMO_X, sPixel.x, sPixel.y);
		AssertTrue(sDrag.bStarted);
		AssertTrue(sDrag.Move(&sView, sPixel.x + 30, sPixel.y + 50, &sMoved));
		AssertFloat3(SFloat32Vec3(3.0f, 0.0f, 0.0f), &sMoved, 3);
		sDrag.Init(&sGizmo, &sView, TRANSFORM_GIZMO_X | TRANSFORM_GIZMO_Y, sPixel.x, sPixel.y);
		AssertTrue(sDrag.Move(&sView, sPixel.x + 30, sPixel.y + 50, &sMoved));
		AssertFloat3(SFloat32Vec3(3.0f, -5.0f, 0.0f), &sMoved, 3);

		//The axis it looks along says nothing, as in perspective.
		sDrag.Init(&sGizmo, &sView, TRANSFORM_GIZMO_Z, 510, 380);
		AssertFalse(sDrag.bStarted);

		//The outer ring is a circle, turned about the way the view looks.
		sGizmo.Init(TG_Rotate, &sCentre);
		AssertInt(TRANSFORM_GIZMO_SCREEN, sGizmo.HandleAt(&sView, 510 + 92, 380));
		AssertInt(TRANSFORM_GIZMO_SCREEN, sGizmo.HandleAt(&sView, 510, 380 - 92));
		sDrag.Init(&sGizmo, &sView, TRANSFORM_GIZMO_SCREEN, 510 + 92, 380);
		AssertFloat3(SFloat32Vec3(0.0f, 0.0f, 1.0f), &sDrag.sAxis, 5);
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTransformGizmo(void)
{
	BeginTests();

	TestTransformGizmoHandles();
	TestTransformGizmoMove();
	TestTransformGizmoTurnAndScale();
	TestTransformGizmoFlat();

	TestStatistics();
}

