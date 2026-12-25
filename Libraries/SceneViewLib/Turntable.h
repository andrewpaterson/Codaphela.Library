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
#ifndef __TURNTABLE_H__
#define __TURNTABLE_H__
#include "BaseLib/DataOnDisk.h"
#include "BaseLib/Float32Ray.h"
#include "BaseLib/Float32Vec3.h"
#include "BaseLib/Float4x4.h"


#define TURNTABLE_FOV				0.9f	//Radians across the width, when nothing says otherwise.
#define TURNTABLE_ORBIT_RADIANS		0.01f	//For each pixel dragged.
#define TURNTABLE_PITCH_LIMIT		1.55f	//Radians up or down, short of straight, where up would flip.


//What a view is: in perspective, or flat (orthographic), where nothing gets smaller further off.  The named flat ones look straight
//along an axis, as 3D Studio Max's: Top down it from above, with x to the right, and Front along -z, from in front, x to the right again.
//A file may keep one as its number, so a new one goes at the end.
enum ETurntableKind
{
	TTK_Perspective,
	TTK_Flat,		//Whichever way it's turned: Max's Orthographic view.
	TTK_Top,
	TTK_Bottom,
	TTK_Front,
	TTK_Back,
	TTK_Left,		//From the left, -x.
	TTK_Right,
	TTK_Count,
};


//A view that turns about a point by its yaw and pitch, so up (y) stays up but for its roll: where it looks at, from which
//way and how far, how it's rolled, and how wide it sees.  It knows nothing of what draws it: World is the camera's matrix, and the pixels it's told of are
//the view's.  ScreenRay is the ray from the eye through the middle of a pixel, a distance along it as far along the way the
//view looks, so fDistance along it is on the plane ScreenToPlane gives.
//
//A flat view sees as wide everywhere as one in perspective sees at its target (GetWidth), so its distance is how wide it sees and
//not where its eye is: what draws it puts the eye as far back as it needs.  Changed from one to the other (SetKind) what it
//looks at stays the size it was.  SetKind turns it the way a named kind looks, and one turned any other way after is
//TTK_Flat.
struct STurntable
{
	SFloat32Vec3	sTarget;  //What the view turns about.
	float32			fYaw;  //Radians about y, 0 looking along -z.
	float32			fPitch;  //Radians up from level, the view looking down.
	float32			fRoll;  //Radians about the way it looks, its up leaning left: 0 but when walking rolls it.
	float32			fDistance;  //From the target.
	float32			fFOV;  //Radians across the width.
	ETurntableKind	eKind;

	void	Init(void);
	void	SetKind(ETurntableKind eNewKind);
	bool	IsFlat(void) const;
	bool	IsNamed(void) const;  //Top, Front and the others that look along an axis.
	float32	GetWidth(void) const;  //How many units across the view its target's plane is.
	void	Frame(SFloat32Vec3* psCentre, float32 fRadius);
	void	Fit(SFloat32Vec3* psCentre, float32 fRadius, int32 iWidth, int32 iHeight);
	bool	From(SFloat4x4* psWorld, float32 fCameraFOV, SFloat32Vec3* psCentre, float32 fRadius);

	void	Orbit(int32 iRight, int32 iDown);
	void	OrbitAbout(SFloat32Vec3* psAbout, int32 iRight, int32 iDown);
	void	Pan(int32 iRight, int32 iDown, int32 iWidth);
	void	Zoom(float32 fFactor);
	bool	ZoomAbout(float32 fFactor, int32 x, int32 y, int32 iWidth, int32 iHeight);
	void	Look(float32 fYaw, float32 fPitch);
	void	Level(void);
	void	Roll(float32 fRadians);
	void	Walk(float32 fForward, float32 fRight, float32 fUp);

	void	World(SFloat4x4* psWorld);
	bool	ScreenToPlane(int32 x, int32 y, int32 iWidth, int32 iHeight, SFloat32Vec3* psDest);
	bool	ScreenRay(int32 x, int32 y, int32 iWidth, int32 iHeight, SFloat32Ray* psDest);

protected:
	bool	ScreenEye(int32 x, int32 y, int32 iWidth, int32 iHeight, SFloat32Vec3* psEye, SFloat32Vec3* psDirection);
	void	Turned(void);
};


const char*	GetTurntableKindName(ETurntableKind eKind);  //As it's shown: "Perspective", "Orthographic", "Top".


#endif // __TURNTABLE_H__

