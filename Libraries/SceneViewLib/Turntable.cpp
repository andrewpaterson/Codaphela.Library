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
#include "Turntable.h"


//What a kind is called, and which way a named one looks.
struct STurntableKind
{
	const char*	szName;
	float32		fYaw;
	float32		fPitch;
};


static const STurntableKind	gasTurntableKinds[TTK_Count] =
{
	{ "Perspective",	0.0f,			0.0f },
	{ "Orthographic",	0.0f,			0.0f },
	{ "Top",			0.0f,			N_PI * 0.5f },
	{ "Bottom",			0.0f,			-N_PI * 0.5f },
	{ "Front",			0.0f,			0.0f },
	{ "Back",			N_PI,			0.0f },
	{ "Left",			-N_PI * 0.5f,	0.0f },
	{ "Right",			N_PI * 0.5f,	0.0f },
};


const char* GetTurntableKindName(ETurntableKind eKind) { return gasTurntableKinds[eKind].szName; }


//////////////////////////////////////////////////////////////////////////
//
// A unit from the origin, looking along -z.
//
//////////////////////////////////////////////////////////////////////////
void STurntable::Init(void)
{
	sTarget.Init(0, 0, 0);
	fYaw = 0;
	fPitch = 0;
	fRoll = 0;
	fDistance = 1.0f;
	fFOV = TURNTABLE_FOV;
	eKind = TTK_Perspective;
}


bool STurntable::IsFlat(void) const { return eKind != TTK_Perspective; }
bool STurntable::IsNamed(void) const { return eKind >= TTK_Top; }
float32 STurntable::GetWidth(void) const { return 2.0f * fDistance * tanf(fFOV * 0.5f); }


//////////////////////////////////////////////////////////////////////////
//
// Looking at what it looked at, as large in the view as it was: a named
// kind the way it looks, the others the way it looked.
//
//////////////////////////////////////////////////////////////////////////
void STurntable::SetKind(ETurntableKind eNewKind)
{
	eKind = eNewKind;
	if (IsNamed())
	{
		fYaw = gasTurntableKinds[eKind].fYaw;
		fPitch = gasTurntableKinds[eKind].fPitch;
		fRoll = 0.0f;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It may not look along its kind's axis any more.
//
//////////////////////////////////////////////////////////////////////////
void STurntable::Turned(void)
{
	if (IsNamed())
	{
		eKind = TTK_Flat;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Looking along -z at psCentre from far enough away to see all of a
// sphere of fRadius about it across the shorter way of a 4 by 3 view.
//
//////////////////////////////////////////////////////////////////////////
void STurntable::Frame(SFloat32Vec3* psCentre, float32 fRadius)
{
	fFOV = TURNTABLE_FOV;
	eKind = TTK_Perspective;
	fYaw = 0;
	fPitch = 0;
	fRoll = 0;
	Fit(psCentre, fRadius, 4, 3);
}


//////////////////////////////////////////////////////////////////////////
//
// Looking at psCentre the way it looks now, with its field of view, from
// far enough away to see all of a sphere of fRadius about it across the
// shorter way of a view iWidth by iHeight (4 by 3 if it has no size): 3D
// Studio Max's Zoom Extents.  A flat view sees the sphere as a circle of
// its radius.
//
//////////////////////////////////////////////////////////////////////////
void STurntable::Fit(SFloat32Vec3* psCentre, float32 fRadius, int32 iWidth, int32 iHeight)
{
	float32	fHalfFOV;

	if ((iWidth <= 0) || (iHeight <= 0))
	{
		iWidth = 4;
		iHeight = 3;
	}
	fHalfFOV = atanf(tanf(fFOV * 0.5f) * (float32)iHeight / (float32)iWidth);
	if (iHeight > iWidth)
	{
		fHalfFOV = fFOV * 0.5f;
	}
	fDistance = fRadius / (IsFlat() ? tanf(fHalfFOV) : sinf(fHalfFOV));
	sTarget = *psCentre;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a camera with the matrix psWorld is, with its field of view,
// looking the way it does about the point in front of it nearest
// psCentre (fRadius in front if that's behind it), its roll left out as
// up stays up, in perspective.  False if the matrix has no z.
//
//////////////////////////////////////////////////////////////////////////
bool STurntable::From(SFloat4x4* psWorld, float32 fCameraFOV, SFloat32Vec3* psCentre, float32 fRadius)
{
	SFloat32Vec3	sBack;
	SFloat32Vec3	sEye;
	SFloat32Vec3	sToCamera;
	float32			fLength;

	sBack.Init(psWorld->z.x, psWorld->z.y, psWorld->z.z);
	fLength = sBack.Magnitude();
	if (fLength <= 0)
	{
		return false;
	}
	sBack = sBack / fLength;
	sEye.Init(psWorld->pos.x, psWorld->pos.y, psWorld->pos.z);

	sToCamera = sEye - *psCentre;
	fDistance = Float32Vec3Dot(&sToCamera, &sBack);
	if (fDistance <= 0)
	{
		fDistance = fRadius;
	}
	fFOV = fCameraFOV;
	eKind = TTK_Perspective;
	fRoll = 0;
	fPitch = asinf(fmaxf(-1.0f, fminf(1.0f, sBack.y)));
	fYaw = atan2f(sBack.x, sBack.z);
	sTarget = sEye - (sBack * fDistance);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Dragging right turns what's seen right, and dragging down tips it
// towards the view.
//
//////////////////////////////////////////////////////////////////////////
void STurntable::Orbit(int32 iRight, int32 iDown)
{
	if ((iRight == 0) && (iDown == 0))
	{
		return;
	}
	Turned();
	fYaw -= iRight * TURNTABLE_ORBIT_RADIANS;
	fPitch += iDown * TURNTABLE_ORBIT_RADIANS;
	fPitch = fmaxf(-TURNTABLE_PITCH_LIMIT, fminf(TURNTABLE_PITCH_LIMIT, fPitch));
}


//////////////////////////////////////////////////////////////////////////
//
// Turned as Orbit does, but about psAbout, which stays where it is in the
// view: what's looked at goes round it, as far from it as it was.
//
//////////////////////////////////////////////////////////////////////////
void STurntable::OrbitAbout(SFloat32Vec3* psAbout, int32 iRight, int32 iDown)
{
	SFloat4x4		sWorld;
	SFloat32Vec3	sOut;
	float32			fAcross;
	float32			fUpward;
	float32			fBack;

	World(&sWorld);
	sOut.Init(sTarget.x - psAbout->x, sTarget.y - psAbout->y, sTarget.z - psAbout->z);
	fAcross = sOut.x * sWorld.x.x + sOut.y * sWorld.x.y + sOut.z * sWorld.x.z;
	fUpward = sOut.x * sWorld.y.x + sOut.y * sWorld.y.y + sOut.z * sWorld.y.z;
	fBack = sOut.x * sWorld.z.x + sOut.y * sWorld.z.y + sOut.z * sWorld.z.z;
	Orbit(iRight, iDown);
	World(&sWorld);
	sTarget.x = psAbout->x + sWorld.x.x * fAcross + sWorld.y.x * fUpward + sWorld.z.x * fBack;
	sTarget.y = psAbout->y + sWorld.x.y * fAcross + sWorld.y.y * fUpward + sWorld.z.y * fBack;
	sTarget.z = psAbout->z + sWorld.x.z * fAcross + sWorld.y.z * fUpward + sWorld.z.z * fBack;
}


//////////////////////////////////////////////////////////////////////////
//
// What's seen follows the pointer in a view iWidth pixels wide: a pixel
// is what a pixel covers at the target.
//
//////////////////////////////////////////////////////////////////////////
void STurntable::Pan(int32 iRight, int32 iDown, int32 iWidth)
{
	SFloat4x4	sWorld;
	float32		fPerPixel;

	if (iWidth <= 0)
	{
		return;
	}
	World(&sWorld);
	fPerPixel = GetWidth() / iWidth;
	sTarget.x += (-sWorld.x.x * iRight + sWorld.y.x * iDown) * fPerPixel;
	sTarget.y += (-sWorld.x.y * iRight + sWorld.y.y * iDown) * fPerPixel;
	sTarget.z += (-sWorld.x.z * iRight + sWorld.y.z * iDown) * fPerPixel;
}


//////////////////////////////////////////////////////////////////////////
//
// More than 1 is closer.
//
//////////////////////////////////////////////////////////////////////////
void STurntable::Zoom(float32 fFactor)
{
	fDistance /= fFactor;
}


//////////////////////////////////////////////////////////////////////////
//
// Closer by fFactor towards the point of the target's plane under the
// pixel x, y of a view iWidth by iHeight (ScreenToPlane), which stays
// under that pixel: the eye and the target both move towards it, as 3D
// Studio Max's wheel zooms about the mouse point.  False, and zoomed
// towards the target, for a view with no size or no field of view.
//
//////////////////////////////////////////////////////////////////////////
bool STurntable::ZoomAbout(float32 fFactor, int32 x, int32 y, int32 iWidth, int32 iHeight)
{
	SFloat32Vec3	sPoint;

	if (!ScreenToPlane(x, y, iWidth, iHeight, &sPoint))
	{
		Zoom(fFactor);
		return false;
	}
	sTarget = sPoint + ((sTarget - sPoint) / fFactor);
	fDistance /= fFactor;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Turns the view by fYaw and fPitch radians (as Orbit adds them) about the
// eye, which stays where it is: the target moves round it, as far away as
// it was.  3D Studio Max's Walkthrough looks about this way.
//
//////////////////////////////////////////////////////////////////////////
void STurntable::Look(float32 fYawBy, float32 fPitchBy)
{
	SFloat4x4		sWorld;
	SFloat32Vec3	sEye;
	SFloat32Vec3	sBack;

	World(&sWorld);
	sEye.Init(sWorld.pos.x, sWorld.pos.y, sWorld.pos.z);
	Turned();
	fYaw += fYawBy;
	fPitch += fPitchBy;
	fPitch = fmaxf(-TURNTABLE_PITCH_LIMIT, fminf(TURNTABLE_PITCH_LIMIT, fPitch));
	World(&sWorld);
	sBack.Init(sWorld.z.x, sWorld.z.y, sWorld.z.z);
	sTarget = sEye - (sBack * fDistance);
}


//////////////////////////////////////////////////////////////////////////
//
// Looking level and not rolled, the eye where it is: Max's Walkthrough's
// Level.
//
//////////////////////////////////////////////////////////////////////////
void STurntable::Level(void)
{
	Look(0, -fPitch);
	fRoll = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Rolls the view about the way it looks: more than 0 leans its up left,
// so what's seen turns clockwise.
//
//////////////////////////////////////////////////////////////////////////
void STurntable::Roll(float32 fRadians)
{
	Turned();
	fRoll += fRadians;
}


//////////////////////////////////////////////////////////////////////////
//
// The eye and the target move together: fForward the way the view looks
// but level, fRight across it, and fUp along y, as walking (and climbing)
// does.
//
//////////////////////////////////////////////////////////////////////////
void STurntable::Walk(float32 fForward, float32 fRight, float32 fUp)
{
	float32	fSinYaw;
	float32	fCosYaw;

	fSinYaw = sinf(fYaw);
	fCosYaw = cosf(fYaw);
	sTarget.x += -fSinYaw * fForward + fCosYaw * fRight;
	sTarget.y += fUp;
	sTarget.z += -fCosYaw * fForward - fSinYaw * fRight;
}


//////////////////////////////////////////////////////////////////////////
//
// The camera's matrix: its z, which it looks away from, is towards it
// from the target, its x is level and its y is z across x, both then
// turned about z by the roll.
//
//////////////////////////////////////////////////////////////////////////
void STurntable::World(SFloat4x4* psWorld)
{
	float32			fCosPitch;
	float32			fBackX;
	float32			fBackY;
	float32			fBackZ;
	float32			fSinYaw;
	float32			fCosYaw;
	float32			fSinRoll;
	float32			fCosRoll;
	SFloat32Vec3	sX;
	SFloat32Vec3	sY;

	fCosPitch = cosf(fPitch);
	fSinYaw = sinf(fYaw);
	fCosYaw = cosf(fYaw);
	fBackX = fCosPitch * fSinYaw;
	fBackY = sinf(fPitch);
	fBackZ = fCosPitch * fCosYaw;

	sX.Init(fCosYaw, 0, -fSinYaw);
	sY.Init(-fBackY * fSinYaw, fCosPitch, -fBackY * fCosYaw);
	fSinRoll = sinf(fRoll);
	fCosRoll = cosf(fRoll);
	psWorld->x.Init(sX.x * fCosRoll + sY.x * fSinRoll, sX.y * fCosRoll + sY.y * fSinRoll, sX.z * fCosRoll + sY.z * fSinRoll, 0);
	psWorld->y.Init(sY.x * fCosRoll - sX.x * fSinRoll, sY.y * fCosRoll - sX.y * fSinRoll, sY.z * fCosRoll - sX.z * fSinRoll, 0);
	psWorld->z.Init(fBackX, fBackY, fBackZ, 0);
	psWorld->pos.Init(sTarget.x + fBackX * fDistance, sTarget.y + fBackY * fDistance, sTarget.z + fBackZ * fDistance, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The eye, and the way from it through the middle of the pixel x, y of a
// view iWidth by iHeight, one along it as far as one along the way the
// view looks.  In a flat view the way is the same through every pixel, and
// where it's from is the point of the eye's plane there.  The focal length is as the renderers have it, half the
// width over the tangent of half the field of view.  False for a view
// with no size or no field of view.
//
//////////////////////////////////////////////////////////////////////////
bool STurntable::ScreenEye(int32 x, int32 y, int32 iWidth, int32 iHeight, SFloat32Vec3* psEye, SFloat32Vec3* psDirection)
{
	SFloat4x4		sWorld;
	SFloat32Vec3	sRight;
	SFloat32Vec3	sUp;
	SFloat32Vec3	sBack;
	SFloat32Vec3	sAcross;
	float32			fFocal;

	if ((iWidth <= 0) || (iHeight <= 0) || (fFOV <= 0.0f))
	{
		return false;
	}

	World(&sWorld);
	sRight.Init(sWorld.x.x, sWorld.x.y, sWorld.x.z);
	sUp.Init(sWorld.y.x, sWorld.y.y, sWorld.y.z);
	sBack.Init(sWorld.z.x, sWorld.z.y, sWorld.z.z);
	psEye->Init(sWorld.pos.x, sWorld.pos.y, sWorld.pos.z);

	//The pixel is fFocal along -z from the eye, in pixels.
	fFocal = ((float32)iWidth * 0.5f) / tanf(fFOV * 0.5f);
	if (IsFlat())
	{
		sAcross = (sRight * ((float32)x + 0.5f - ((float32)iWidth * 0.5f))) + (sUp * (((float32)iHeight * 0.5f) - (float32)y - 0.5f));
		*psEye += sAcross * (fDistance / fFocal);
		*psDirection = sBack * -1.0f;
		return true;
	}
	*psDirection = (sRight * ((float32)x + 0.5f - ((float32)iWidth * 0.5f))) + (sUp * (((float32)iHeight * 0.5f) - (float32)y - 0.5f)) - (sBack * fFocal);
	*psDirection = *psDirection / fFocal;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the ray through the middle of the pixel meets the plane through
// the target facing the view: the plane of the screen, fDistance along.
//
//////////////////////////////////////////////////////////////////////////
bool STurntable::ScreenToPlane(int32 x, int32 y, int32 iWidth, int32 iHeight, SFloat32Vec3* psDest)
{
	SFloat32Vec3	sEye;
	SFloat32Vec3	sDirection;

	if (!ScreenEye(x, y, iWidth, iHeight, &sEye, &sDirection))
	{
		return false;
	}
	*psDest = sEye + (sDirection * fDistance);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool STurntable::ScreenRay(int32 x, int32 y, int32 iWidth, int32 iHeight, SFloat32Ray* psDest)
{
	SFloat32Vec3	sEye;
	SFloat32Vec3	sDirection;

	return ScreenEye(x, y, iWidth, iHeight, &sEye, &sDirection) && psDest->Init(&sEye, &sDirection);
}

