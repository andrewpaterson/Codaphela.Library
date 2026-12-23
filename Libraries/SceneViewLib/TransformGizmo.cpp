/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SceneViewLib

Codaphela SceneViewLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SceneViewLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SceneViewLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <math.h>
#include "BaseLib/Numbers.h"
#include "StandardLib/Objects.h"
#include "SceneGuides.h"
#include "TransformGizmo.h"


//Shares of the arm.
#define TRANSFORM_GIZMO_GAP			0.15f	//Between the middle and the start of an axis's line, so that its middle isn't all three's.
#define TRANSFORM_GIZMO_CORNER		0.35f	//How far along its axes Move's corners are.
#define TRANSFORM_GIZMO_HEAD		0.2f	//An arrow's head's length,
#define TRANSFORM_GIZMO_HEAD_WIDTH	0.06f	//and how far its sides are from its middle.
#define TRANSFORM_GIZMO_ACROSS		0.6f	//How far along its axes Scale's lines across are.
#define TRANSFORM_GIZMO_OUTER		1.15f	//The radius of Rotate's outer ring.

#define TRANSFORM_GIZMO_RING_LINES	48		//In a whole ring.
#define TRANSFORM_GIZMO_WIDTH		2.0f	//Pixels: a line's,
#define TRANSFORM_GIZMO_SQUARE		9.0f	//and a square of Scale's.
#define TRANSFORM_GIZMO_FURTHEST	1000.0f	//Arms: a drag that goes further says nothing.
#define TRANSFORM_GIZMO_LEAST_ANGLE	0.02f	//The sine of the least angle between the way the pointer looks and an axis, or a plane, being dragged along.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void STransformGizmo::Init(ETransformGizmo eWhich, SFloat32Vec3* psCentre)
{
	eKind = eWhich;
	sCentre = *psCentre;
	asAxes[0].Init(1.0f, 0.0f, 0.0f);
	asAxes[1].Init(0.0f, 1.0f, 0.0f);
	asAxes[2].Init(0.0f, 0.0f, 1.0f);
}


//////////////////////////////////////////////////////////////////////////
//
// How long TRANSFORM_GIZMO_ARM pixels are at the middle, in the world's
// units.  False if that isn't in front of the eye.
//
//////////////////////////////////////////////////////////////////////////
bool STransformGizmo::GetArm(SRenderLinesView* psView, float32* pfArm)
{
	SFloat32Vec3	sView;

	psView->ToView(&sView, &sCentre);
	if (sView.z <= psView->fNear)
	{
		return false;
	}
	*pfArm = TRANSFORM_GIZMO_ARM * sView.z / psView->fPixels;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void STransformGizmo::AddLines(CRenderLines* pcLines, SRenderLinesView* psView, int32 iHot)
{
	float32	fArm;

	if (!GetArm(psView, &fArm))
	{
		return;
	}
	switch (eKind)
	{
	case TG_Move:	AddMove(pcLines, psView, fArm, iHot); break;
	case TG_Rotate:	AddRotate(pcLines, psView, fArm, iHot); break;
	case TG_Scale:	AddScale(pcLines, fArm, iHot); break;
	}
}


//The world's point that far along each axis from the middle.
void STransformGizmo::Point(SFloat32Vec3* psDest, float32 fX, float32 fY, float32 fZ)
{
	*psDest = sCentre + asAxes[0] * fX + asAxes[1] * fY + asAxes[2] * fZ;
}


//An axis's part's colour: its own, or the hot one's.
static ARGB32 GizmoColour(int32 iAxis, int32 iHandle, int32 iHot)
{
	return (iHandle == iHot) ? Set32BitColour((uint8)255, (uint8)255, (uint8)0) : GetAxisColour(iAxis);
}


//////////////////////////////////////////////////////////////////////////
//
// An arrow's head is four lines from its point.  Each side of a corner
// is the colour of the axis it's at right angles to, as Max's.
//
//////////////////////////////////////////////////////////////////////////
void STransformGizmo::AddMove(CRenderLines* pcLines, SRenderLinesView* psView, float32 fArm, int32 iHot)
{
	SFloat32Vec3	sStart;
	SFloat32Vec3	sEnd;
	SFloat32Vec3	sSide;
	ARGB32			uiColour;
	int32			iAxis;
	int32			iNext;
	int32			iHandle;
	int32			i;

	for (iAxis = 0; iAxis < 3; iAxis++)
	{
		iNext = (iAxis + 1) % 3;
		iHandle = 1 << iAxis;
		uiColour = GizmoColour(iAxis, iHandle, iHot);
		sStart = sCentre + asAxes[iAxis] * (fArm * TRANSFORM_GIZMO_GAP);
		sEnd = sCentre + asAxes[iAxis] * fArm;
		pcLines->AddLine(&sStart, &sEnd, uiColour, TRANSFORM_GIZMO_WIDTH, iHandle);
		for (i = 0; i < 4; i++)
		{
			sSide = (i < 2) ? asAxes[iNext] : asAxes[(iAxis + 2) % 3];
			sStart = sEnd - asAxes[iAxis] * (fArm * TRANSFORM_GIZMO_HEAD) + sSide * (((i % 2 == 0) ? fArm : -fArm) * TRANSFORM_GIZMO_HEAD_WIDTH);
			pcLines->AddLine(&sEnd, &sStart, uiColour, TRANSFORM_GIZMO_WIDTH, iHandle);
		}

		iHandle = (1 << iAxis) | (1 << iNext);
		sEnd = sCentre + (asAxes[iAxis] + asAxes[iNext]) * (fArm * TRANSFORM_GIZMO_CORNER);
		sStart = sCentre + asAxes[iAxis] * (fArm * TRANSFORM_GIZMO_CORNER);
		pcLines->AddLine(&sStart, &sEnd, GizmoColour(iAxis, iHandle, iHot), TRANSFORM_GIZMO_WIDTH, iHandle);
		sStart = sCentre + asAxes[iNext] * (fArm * TRANSFORM_GIZMO_CORNER);
		pcLines->AddLine(&sStart, &sEnd, GizmoColour(iNext, iHandle, iHot), TRANSFORM_GIZMO_WIDTH, iHandle);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void STransformGizmo::AddRotate(CRenderLines* pcLines, SRenderLinesView* psView, float32 fArm, int32 iHot)
{
	SFloat32Vec3	sToEye;
	ARGB32			uiGrey;
	int32			iAxis;

	uiGrey = Set32BitColour((uint8)160, (uint8)160, (uint8)160);
	for (iAxis = 0; iAxis < 3; iAxis++)
	{
		AddRing(pcLines, psView, &asAxes[iAxis], fArm, true, GizmoColour(iAxis, 1 << iAxis, iHot), 1 << iAxis);
	}
	sToEye = psView->sEye - sCentre;
	Float32Vec3Normalise(&sToEye, &sToEye);
	AddRing(pcLines, psView, &sToEye, fArm * TRANSFORM_GIZMO_OUTER, false, (iHot == TRANSFORM_GIZMO_SCREEN) ? GizmoColour(0, iHot, iHot) : uiGrey, TRANSFORM_GIZMO_SCREEN);
}


//////////////////////////////////////////////////////////////////////////
//
// A ring about psAxis; with bHalf only what's no further off than the
// middle, as the rest would be behind a ball there.
//
//////////////////////////////////////////////////////////////////////////
void STransformGizmo::AddRing(CRenderLines* pcLines, SRenderLinesView* psView, SFloat32Vec3* psAxis, float32 fRadius, bool bHalf, ARGB32 uiColour, int32 iHandle)
{
	SFloat32Vec3	sFirst;
	SFloat32Vec3	sSecond;
	SFloat32Vec3	sToEye;
	SFloat32Vec3	sFrom;
	SFloat32Vec3	sTo;
	SFloat32Vec3	sMiddle;
	float32			fAngle;
	int32			i;

	sFirst.Init(0.0f, 0.0f, 0.0f);
	if (fabsf(psAxis->x) < 0.6f)
	{
		sFirst.x = 1.0f;
	}
	else
	{
		sFirst.y = 1.0f;
	}
	Float32Vec3Cross(&sSecond, psAxis, &sFirst);
	Float32Vec3Normalise(&sSecond, &sSecond);
	Float32Vec3Cross(&sFirst, &sSecond, psAxis);
	sToEye = psView->sEye - sCentre;
	Float32Vec3Normalise(&sToEye, &sToEye);

	sFrom = sFirst * fRadius;
	for (i = 1; i <= TRANSFORM_GIZMO_RING_LINES; i++)
	{
		fAngle = (float32)i * (2.0f * N_PI / (float32)TRANSFORM_GIZMO_RING_LINES);
		sTo = sFirst * (fRadius * cosf(fAngle)) + sSecond * (fRadius * sinf(fAngle));
		sMiddle = sFrom + sTo;
		if (!bHalf || (Float32Vec3Dot(&sMiddle, &sToEye) >= -0.05f * fRadius))
		{
			sFrom += sCentre;
			sMiddle = sTo + sCentre;
			pcLines->AddLine(&sFrom, &sMiddle, uiColour, TRANSFORM_GIZMO_WIDTH, iHandle);
		}
		sFrom = sTo;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void STransformGizmo::AddScale(CRenderLines* pcLines, float32 fArm, int32 iHot)
{
	SFloat32Vec3	sStart;
	SFloat32Vec3	sEnd;
	SFloat32Vec3	sMiddle;
	ARGB32			uiColour;
	int32			iAxis;
	int32			iNext;
	int32			iHandle;

	for (iAxis = 0; iAxis < 3; iAxis++)
	{
		iNext = (iAxis + 1) % 3;
		iHandle = 1 << iAxis;
		uiColour = GizmoColour(iAxis, iHandle, iHot);
		sStart = sCentre + asAxes[iAxis] * (fArm * TRANSFORM_GIZMO_GAP);
		sEnd = sCentre + asAxes[iAxis] * fArm;
		pcLines->AddLine(&sStart, &sEnd, uiColour, TRANSFORM_GIZMO_WIDTH, iHandle);
		pcLines->AddPoint(&sEnd, uiColour, TRANSFORM_GIZMO_SQUARE, iHandle);

		iHandle = (1 << iAxis) | (1 << iNext);
		sStart = sCentre + asAxes[iAxis] * (fArm * TRANSFORM_GIZMO_ACROSS);
		sEnd = sCentre + asAxes[iNext] * (fArm * TRANSFORM_GIZMO_ACROSS);
		sMiddle = (sStart + sEnd) * 0.5f;
		pcLines->AddLine(&sStart, &sMiddle, GizmoColour(iAxis, iHandle, iHot), TRANSFORM_GIZMO_WIDTH, iHandle);
		pcLines->AddLine(&sMiddle, &sEnd, GizmoColour(iNext, iHandle, iHot), TRANSFORM_GIZMO_WIDTH, iHandle);
	}
	uiColour = (iHot == TRANSFORM_GIZMO_ALL) ? GizmoColour(0, iHot, iHot) : Set32BitColour((uint8)200, (uint8)200, (uint8)200);
	pcLines->AddPoint(&sCentre, uiColour, TRANSFORM_GIZMO_SQUARE, TRANSFORM_GIZMO_ALL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 STransformGizmo::HandleAt(SRenderLinesView* psView, int32 x, int32 y, SFloat32Vec3* psWhere)
{
	Ptr<CRenderLines>	pLines;
	SRenderLinesHit		sHit;
	SFloat32Vec3		sView;
	float32				fArm;
	float32				fX;
	float32				fY;

	if (!GetArm(psView, &fArm))
	{
		return TRANSFORM_GIZMO_NONE;
	}
	pLines = OTMalloc<CRenderLines>(true);
	AddLines(&pLines, psView, TRANSFORM_GIZMO_NONE);
	if (pLines->Hit(psView, x, y, TRANSFORM_GIZMO_WITHIN, &sHit))
	{
		if (psWhere != NULL)
		{
			psView->Place(psWhere, (float32)x, (float32)y, sHit.fDepth);
		}
		return sHit.iHandle;
	}
	if (eKind != TG_Rotate)
	{
		return TRANSFORM_GIZMO_NONE;
	}

	psView->ToView(&sView, &sCentre);
	psView->Screen(&fX, &fY, &sView);
	fX -= (float32)x;
	fY -= (float32)y;
	if (fX * fX + fY * fY > TRANSFORM_GIZMO_ARM * TRANSFORM_GIZMO_ARM)
	{
		return TRANSFORM_GIZMO_NONE;
	}
	if (psWhere != NULL)
	{
		psView->Place(psWhere, (float32)x, (float32)y, sView.z);
	}
	return TRANSFORM_GIZMO_FREE;
}


//////////////////////////////////////////////////////////////////////////
//
// Taken hold of by its part iPart with the pointer at x, y.
//
//////////////////////////////////////////////////////////////////////////
void STransformDrag::Init(STransformGizmo* psGizmo, SRenderLinesView* psView, int32 iPart, int32 x, int32 y)
{
	SFloat32Vec3	sTo;
	float32			fArm;

	sGizmo = *psGizmo;
	iHandle = iPart;
	sFrom.Init(x, y);
	sStart.Init(0.0f, 0.0f, 0.0f);
	sAxis = sGizmo.asAxes[0];
	fAcross = 0.0f;
	fDown = -1.0f;
	bStarted = sGizmo.GetArm(psView, &fArm);
	if (!bStarted)
	{
		return;
	}
	if (sGizmo.eKind == TG_Move)
	{
		bStarted = FindDistances(psView, x, y, &sStart);
	}
	else if (sGizmo.eKind == TG_Rotate)
	{
		FindTurn(psView, x, y);
	}
	else if (iHandle != TRANSFORM_GIZMO_ALL)
	{
		sTo = sGizmo.sCentre;
		if ((iHandle & TRANSFORM_GIZMO_X) != 0)
		{
			sTo += sGizmo.asAxes[0] * fArm;
		}
		if ((iHandle & TRANSFORM_GIZMO_Y) != 0)
		{
			sTo += sGizmo.asAxes[1] * fArm;
		}
		if ((iHandle & TRANSFORM_GIZMO_Z) != 0)
		{
			sTo += sGizmo.asAxes[2] * fArm;
		}
		SetWay(psView, &sGizmo.sCentre, &sTo);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The way on the picture from one point to another.  False, and it's left
// as it was, if one's nearly in front of the other.
//
//////////////////////////////////////////////////////////////////////////
bool STransformDrag::SetWay(SRenderLinesView* psView, SFloat32Vec3* psFrom, SFloat32Vec3* psTo)
{
	SFloat32Vec3	sView;
	float32			fFromX;
	float32			fFromY;
	float32			fToX;
	float32			fToY;
	float32			fLength;

	psView->ToView(&sView, psFrom);
	psView->Screen(&fFromX, &fFromY, &sView);
	psView->ToView(&sView, psTo);
	if (sView.z <= psView->fNear)
	{
		return false;
	}
	psView->Screen(&fToX, &fToY, &sView);
	fToX -= fFromX;
	fToY -= fFromY;
	fLength = sqrtf(fToX * fToX + fToY * fToY);
	if (fLength < 1.0f)
	{
		return false;
	}
	fAcross = fToX / fLength;
	fDown = fToY / fLength;
	return true;
}


//How many arms the pointer has gone the way that turns or scales up.
float32 STransformDrag::Along(int32 x, int32 y)
{
	return ((float32)(x - sFrom.x) * fAcross + (float32)(y - sFrom.y) * fDown) / TRANSFORM_GIZMO_ARM;
}


//////////////////////////////////////////////////////////////////////////
//
// The ring's axis, and the way on the picture it goes where it was taken
// hold of: at the point of it nearest the eye, if the pointer wasn't on
// it.
//
//////////////////////////////////////////////////////////////////////////
void STransformDrag::FindTurn(SRenderLinesView* psView, int32 x, int32 y)
{
	SFloat32Vec3	sOut;
	SFloat32Vec3	sAlong;
	SFloat32Vec3	sFar;
	SFloat32Vec3	sNear;
	float32			fArm;

	if (iHandle == TRANSFORM_GIZMO_FREE)
	{
		return;  //Its axis is as it's dragged.
	}
	sGizmo.GetArm(psView, &fArm);
	if (sGizmo.HandleAt(psView, x, y, &sOut) != iHandle)
	{
		sOut = psView->sEye;
	}
	sOut -= sGizmo.sCentre;
	if (iHandle == TRANSFORM_GIZMO_SCREEN)
	{
		sAxis = psView->sEye - sGizmo.sCentre;
		Float32Vec3Normalise(&sAxis, &sAxis);
	}
	else
	{
		sAxis = sGizmo.asAxes[(iHandle == TRANSFORM_GIZMO_X) ? 0 : ((iHandle == TRANSFORM_GIZMO_Y) ? 1 : 2)];
	}
	sOut -= sAxis * Float32Vec3Dot(&sOut, &sAxis);
	if (sOut.Magnitude() < fArm * 0.01f)
	{
		sOut = psView->sUp;
		sOut -= sAxis * Float32Vec3Dot(&sOut, &sAxis);
	}
	Float32Vec3Normalise(&sOut, &sOut);
	Float32Vec3Cross(&sAlong, &sAxis, &sOut);
	sNear = sGizmo.sCentre + sOut * fArm;
	sFar = sNear + sAlong * (fArm * 0.5f);
	if (!SetWay(psView, &sNear, &sFar))
	{
		fAcross = 1.0f;
		fDown = 0.0f;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far along each axis dragged what the pointer is over is from the
// middle: the point of one axis nearest the pointer's ray, or of the plane
// of two that it goes through.
//
//////////////////////////////////////////////////////////////////////////
bool STransformDrag::FindDistances(SRenderLinesView* psView, int32 x, int32 y, SFloat32Vec3* psDistances)
{
	SFloat32Vec3	sAlong;
	SFloat32Vec3	sEye;
	SFloat32Vec3	sPoint;
	SFloat32Vec3	sAmounts;
	SFloat32Vec3	sNormal;
	float32			fArm;
	float32			fAlong;
	float32			fAcrossRay;
	float32			fRay;
	int32			iAxis;

	if (!sGizmo.GetArm(psView, &fArm))
	{
		return false;
	}
	psView->Place(&sAlong, (float32)x, (float32)y, 1.0f);
	sAlong -= psView->sEye;
	Float32Vec3Normalise(&sAlong, &sAlong);
	sEye = psView->sEye - sGizmo.sCentre;

	if ((iHandle == TRANSFORM_GIZMO_X) || (iHandle == TRANSFORM_GIZMO_Y) || (iHandle == TRANSFORM_GIZMO_Z))
	{
		iAxis = (iHandle == TRANSFORM_GIZMO_X) ? 0 : ((iHandle == TRANSFORM_GIZMO_Y) ? 1 : 2);
		fAlong = Float32Vec3Dot(&sAlong, &sGizmo.asAxes[iAxis]);
		fAcrossRay = 1.0f - fAlong * fAlong;
		if (fAcrossRay < TRANSFORM_GIZMO_LEAST_ANGLE * TRANSFORM_GIZMO_LEAST_ANGLE)
		{
			return false;
		}
		fRay = (fAlong * Float32Vec3Dot(&sEye, &sGizmo.asAxes[iAxis]) - Float32Vec3Dot(&sEye, &sAlong)) / fAcrossRay;
		sPoint = sEye + sAlong * fRay;
	}
	else
	{
		iAxis = ((iHandle & TRANSFORM_GIZMO_X) == 0) ? 0 : (((iHandle & TRANSFORM_GIZMO_Y) == 0) ? 1 : 2);
		sNormal = sGizmo.asAxes[iAxis];
		fAlong = Float32Vec3Dot(&sAlong, &sNormal);
		if (fabsf(fAlong) < TRANSFORM_GIZMO_LEAST_ANGLE)
		{
			return false;
		}
		fRay = -Float32Vec3Dot(&sEye, &sNormal) / fAlong;
		sPoint = sEye + sAlong * fRay;
	}
	if ((fRay <= 0.0f) || (sPoint.Magnitude() > fArm * TRANSFORM_GIZMO_FURTHEST))
	{
		return false;
	}

	sAmounts.x = ((iHandle & TRANSFORM_GIZMO_X) != 0) ? Float32Vec3Dot(&sPoint, &sGizmo.asAxes[0]) : 0.0f;
	sAmounts.y = ((iHandle & TRANSFORM_GIZMO_Y) != 0) ? Float32Vec3Dot(&sPoint, &sGizmo.asAxes[1]) : 0.0f;
	sAmounts.z = ((iHandle & TRANSFORM_GIZMO_Z) != 0) ? Float32Vec3Dot(&sPoint, &sGizmo.asAxes[2]) : 0.0f;
	*psDistances = sAmounts;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The first pointer that says anything is what the rest are from, if the
// one it was taken hold of with didn't.
//
//////////////////////////////////////////////////////////////////////////
bool STransformDrag::Move(SRenderLinesView* psView, int32 x, int32 y, SFloat32Vec3* psDistances)
{
	SFloat32Vec3	sNow;

	if (!FindDistances(psView, x, y, &sNow))
	{
		return false;
	}
	if (!bStarted)
	{
		sStart = sNow;
		bStarted = true;
	}
	*psDistances = sNow - sStart;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Dragged freely it turns as a ball under the pointer would.
//
//////////////////////////////////////////////////////////////////////////
bool STransformDrag::Turn(SRenderLinesView* psView, int32 x, int32 y, SFloat32Vec3* psAxis, float32* pfRadians)
{
	SFloat32Vec3	sFree;
	float32			fPixels;

	if (iHandle != TRANSFORM_GIZMO_FREE)
	{
		*psAxis = sAxis;
		*pfRadians = Along(x, y);
		return true;
	}
	sFree = psView->sUp * (float32)(x - sFrom.x) + psView->sRight * (float32)(y - sFrom.y);
	fPixels = (float32)sFree.Magnitude();
	if (fPixels == 0.0f)
	{
		*psAxis = psView->sUp;
		*pfRadians = 0.0f;
		return true;
	}
	*psAxis = sFree * (1.0f / fPixels);
	*pfRadians = fPixels / TRANSFORM_GIZMO_ARM;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// An arm further doubles the size and an arm back halves it.
//
//////////////////////////////////////////////////////////////////////////
void STransformDrag::Scale(int32 x, int32 y, SFloat32Vec3* psFactors)
{
	float32	fAlong;
	float32	fFactor;

	fAlong = Along(x, y);
	fFactor = (fAlong >= 0.0f) ? 1.0f + fAlong : 1.0f / (1.0f - fAlong);
	psFactors->x = ((iHandle & TRANSFORM_GIZMO_X) != 0) ? fFactor : 1.0f;
	psFactors->y = ((iHandle & TRANSFORM_GIZMO_Y) != 0) ? fFactor : 1.0f;
	psFactors->z = ((iHandle & TRANSFORM_GIZMO_Z) != 0) ? fFactor : 1.0f;
}

