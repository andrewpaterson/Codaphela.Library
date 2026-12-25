/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela RasterLib

Codaphela RasterLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela RasterLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela RasterLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __RASTER_CAMERA_H__
#define __RASTER_CAMERA_H__
#include "BaseLib/FixedPoint.h"
#include "BaseLib/Float4x4.h"
#include "BaseLib/Int32Vec2.h"
#include "BaseLib/Int32Vec3.h"
#include "BaseLib/Vec2.h"
#include "BaseLib/Vec3.h"
#include "RasterMesh.h"


//A screen position: 16 subpixels to a pixel, y down.
typedef SFixed<int32, int64, 4>		SRasterSubpixel;
typedef SVec2<SRasterSubpixel, int64>	SRasterSubpixelVec2;

//A part of one of the camera's axes.
typedef SFixed<int32, int64, 16>	SRasterAxis;
typedef SVec3<SRasterAxis, int64>	SRasterAxisVec3;
#define RASTER_AXIS_BITS	SRasterAxis::Bits  //SRasterInstance's axes hold their raw values.

//How near the eye a vertex may be and be drawn: unless set, and at least.
#define RASTER_NEAR_DISTANCE		(1 << 10)
#define RASTER_MIN_NEAR_DISTANCE	((1 << 9) + 1)

//A whole number of the mesh's units, or pixels, for multiplying by.
typedef SFixed<int32, int64, 0>		SRasterWhole;


enum ERasterProjection
{
	RP_Perspective,
	RP_Orthographic,
};


//A vertex on the screen.  A larger iDepth is nearer the viewer and an iDepth of 0 is not drawable (behind the near plane).
struct SRasterScreenVertex
{
	SRasterSubpixelVec2	sPosition;
	int32		iDepth;
	int32		aiShade[3];  //Red, green and blue, each 0 .. 256.
};


//A vertex in the eye's space with a perspective camera, as Project finds it before dividing: across and up (in the mesh's
//units, the pan added) and how far in front of the eye.  What a triangle crossing the near plane is cut with.
struct SRasterViewVertex
{
	int64	iX;
	int64	iY;
	int64	iDistance;
};


//The eye looks along -Z from miDistance away, with the mesh turned around msPivot by a rotation held in BaseLib's float
//matrix.  Prepare converts it to fixed point once a frame and Project's results are then exact integers.
//
//SetOrthographicScale is how many pixels a unit is with an orthographic camera.  Unless it's set, and once it's set to 0, that's
//what a perspective one has at the pivot.
//
//Drag, Pan, PanStep, Zoom and LookAtScreen move the camera as KiCad's 3D viewer does: a virtual trackball, a pan that
//keeps what is at the pivot's depth under the pointer, and zooming by moving the eye (so a very close eye can cut
//off triangles, see Project).
//
//SetNearDistance is how near the eye a vertex may be and still be drawn (RASTER_NEAR_DISTANCE, 1,024, unless set): a
//triangle with a corner nearer isn't drawn.  It's no less than RASTER_MIN_NEAR_DISTANCE, as a depth (RASTER_DEPTH_NUMERATOR
//over the distance) must fit 31 bits.
//
//FitOrbit is for a view that spins by itself: a box turns around its middle with SetOrbit's yaw and stays on the screen.
//A mesh is y up (SupportLib's Mesh.h), so SetOrbit's yaw turns it around its Y and its pitch tilts it around the screen's X.
//
//Nearer is the depth of what's nearer than iDepth by as far as iPixels pixels are wide there: how an edge is kept in front of the
//faces it's the edge of.
//
//SetView puts the camera somewhere: what turns the mesh onto the screen's axes, the point it turns around, and how far the eye is
//from it.  The Get functions read it back.  NumChanges goes up whenever what it shows changes, so that what set it can tell the
//controls have moved it.
class CRasterCamera
{
protected:
	ERasterProjection	meProjection;
	SFloat4x4			msRotation;
	SInt32Vec3			msPivot;  //The point in the mesh the rotation turns it around.
	SInt32Vec2			msPan;
	int32				miDistance;
	int32				miInitialDistance;  //What the limits on zooming are relative to.
	int32				miFocalLength;  //Pixels.
	int32				miNearDistance;
	SFixed<int64, int64, 32>	msOrthographicScale;  //Pixels per unit.  At the pivot both projections are the same size.
	SFixed<int64, int64, 32>	msSetScale;  //What SetOrthographicScale set, 0 for none.
	SRasterSubpixelVec2	msScreenCentre;
	SRasterAxisVec3		masAxes[3];  //What the mesh's position is dotted with for the screen's x (right), y (up) and z (out).
	size				muiChanges;

public:
	void				Init(void);

	void				SetProjection(ERasterProjection eProjection);
	void				SetOrbit(float32 fYaw, float32 fPitch);
	void				SetPan(int32 iX, int32 iY);
	void				SetPerspective(int32 iDistance, int32 iFocalLength);
	void				Fit(int32 iWidth, int32 iHeight);
	void				FitOrbit(SInt32Vec3* psMin, SInt32Vec3* psMax, float32 fPitch, int32 iWidth, int32 iHeight, int32 iMargin);
	void				Resize(int32 iHeight);
	void				SetView(SFloat4x4* psRotation, SInt32Vec3* psPivot, int32 iDistance);
	void				SetFocalLength(int32 iFocalLength);
	void				SetNearDistance(int32 iNearDistance);
	void				SetOrthographicScale(float64 fPixelsPerUnit);

	void				Drag(int32 iLastX, int32 iLastY, int32 iX, int32 iY, int32 iWidth, int32 iHeight);
	void				Pan(int32 iRight, int32 iDown);
	void				PanStep(int32 iRight, int32 iUp);
	void				Zoom(float32 fFactor);
	bool				LookAtScreen(int32 iX, int32 iY, SInt32Vec3* psMin, SInt32Vec3* psMax);

	void				Prepare(int32 iWidth, int32 iHeight);
	void				Project(SRasterScreenVertex* psDest, SInt32Vec3* psPosition);
	void				ToView(SRasterViewVertex* psDest, SInt32Vec3* psPosition);
	void				FromView(SRasterScreenVertex* psDest, SRasterViewVertex* psView);
	void				ViewToMesh(SRasterUnitVec3* psDest, SRasterUnitVec3* psView);
	int32				Nearer(int32 iDepth, int32 iPixels) const;

	ERasterProjection	GetProjection(void) const;
	SFloat4x4*			GetRotation(void);
	SInt32Vec3*			GetPivot(void);
	SInt32Vec2*			GetPan(void);
	int32				GetDistance(void) const;
	int32				GetFocalLength(void) const;
	int32				GetNearDistance(void) const;
	size				NumChanges(void) const;

protected:
	void				Changed(void);
};


#endif // __RASTER_CAMERA_H__

