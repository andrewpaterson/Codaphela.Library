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
#include "SceneGuides.h"


#define AXIS_TRIPOD_AXIS_WIDTH		2.0f	//Pixels.
#define AXIS_TRIPOD_LETTER_WIDTH	1.25f
#define PLANE_GRID_DEPTH			0.999f	//Where a flat view's grid is, of the way to the far plane: behind everything, and in front of that.
#define PLANE_GRID_HEAVY_NEARER		0.001f	//How much nearer its heavy lines are, of the same, so that they're over the light ones where they cross.
#define PLANE_GRID_MOST				1.0e6f	//Lines from the origin: further off than this no grid is made, as a number holds no more of them exactly.
#define AXIS_TRIPOD_NEARER			0.05f	//How much nearer the eye than the tripod's middle an axis pointing at it ends, of the depth.


//A letter's stroke, in pixels from the letter's middle, y down.
struct SAxisStroke
{
	int32	iAxis;
	float32	fFromX;
	float32	fFromY;
	float32	fToX;
	float32	fToY;
};


static const SAxisStroke	gasAxisStrokes[] =
{
	{ 0, -3.0f, -4.0f,  3.0f,  4.0f },
	{ 0,  3.0f, -4.0f, -3.0f,  4.0f },
	{ 1, -3.0f, -4.0f,  0.0f,  0.0f },
	{ 1,  3.0f, -4.0f,  0.0f,  0.0f },
	{ 1,  0.0f,  0.0f,  0.0f,  4.0f },
	{ 2, -3.0f, -4.0f,  3.0f, -4.0f },
	{ 2,  3.0f, -4.0f, -3.0f,  4.0f },
	{ 2, -3.0f,  4.0f,  3.0f,  4.0f },
};

static const uint8	gaauiAxisColours[3][3] = { { 224, 72, 72 }, { 88, 192, 88 }, { 88, 136, 240 } };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MakeHomeGrid(CRenderLines* pcLines, float32 fSpacing, int32 iEachWay, int32 iHeavy, ARGB32 uiLight, ARGB32 uiHeavy)
{
	SFloat32Vec3	sStart;
	SFloat32Vec3	sEnd;
	ARGB32			uiColour;
	float32			fWhere;
	float32			fReach;
	int32			i;

	pcLines->Clear();
	fReach = fSpacing * (float32)iEachWay;
	for (i = -iEachWay; i <= iEachWay; i++)
	{
		fWhere = fSpacing * (float32)i;
		uiColour = ((i % iHeavy) == 0) ? uiHeavy : uiLight;
		sStart.Init(fWhere, 0.0f, -fReach);
		sEnd.Init(fWhere, 0.0f, fReach);
		pcLines->AddLine(&sStart, &sEnd, uiColour, 1.0f);
		sStart.Init(-fReach, 0.0f, fWhere);
		sEnd.Init(fReach, 0.0f, fWhere);
		pcLines->AddLine(&sStart, &sEnd, uiColour, 1.0f);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The lines across one way of the view: psAcross is the way from one to the
// next and psAlong the way they go.
//
//////////////////////////////////////////////////////////////////////////
static void AddPlaneGridLines(CRenderLines* pcLines, SFloat32Vec3* psMiddle, SFloat32Vec3* psAcross, SFloat32Vec3* psAlong, float32 fHalfAcross, float32 fHalfAlong, float32 fSpacing, int32 iHeavy, bool bHeavy, ARGB32 uiColour)
{
	SFloat32Vec3	sStart;
	SFloat32Vec3	sEnd;
	float32			fMiddle;
	int32			iFirst;
	int32			iLast;
	int32			i;

	fMiddle = Float32Vec3Dot(psMiddle, psAcross);
	iFirst = (int32)ceilf((fMiddle - fHalfAcross) / fSpacing);
	iLast = (int32)floorf((fMiddle + fHalfAcross) / fSpacing);
	for (i = iFirst; i <= iLast; i++)
	{
		if (((i % iHeavy) == 0) == bHeavy)
		{
			sStart = *psMiddle + *psAcross * ((float32)i * fSpacing - fMiddle);
			sEnd = sStart + *psAlong * fHalfAlong;
			sStart -= *psAlong * fHalfAlong;
			pcLines->AddLine(&sStart, &sEnd, uiColour, 1.0f);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The spacing used, 0 for a view that isn't flat, or sees so wide that its
// lines would be past what a number of them can count.
//
//////////////////////////////////////////////////////////////////////////
float32 MakePlaneGrid(CRenderLines* pcLines, SRenderLinesView* psView, float32 fSpacing, int32 iHeavy, ARGB32 uiLight, ARGB32 uiHeavy)
{
	SFloat32Vec3	sMiddle;
	float32			fHalfWidth;
	float32			fHalfHeight;
	float32			fDepth;
	int				i;

	pcLines->Clear();
	if (!psView->bFlat || (fSpacing <= 0.0f))
	{
		return 0.0f;
	}
	while (fSpacing * psView->fPixels < PLANE_GRID_CLOSEST)
	{
		fSpacing *= 10.0f;
	}
	fHalfWidth = (float32)psView->iWidth * 0.5f / psView->fPixels;
	fHalfHeight = (float32)psView->iHeight * 0.5f / psView->fPixels;
	fDepth = psView->fNear + (psView->fFar - psView->fNear) * PLANE_GRID_DEPTH;
	sMiddle = psView->sEye + psView->sForward * fDepth;
	if ((sMiddle.Magnitude() + fHalfWidth + fHalfHeight) / fSpacing > PLANE_GRID_MOST)
	{
		return 0.0f;
	}
	for (i = 0; i < 2; i++)
	{
		sMiddle = psView->sEye + psView->sForward * (fDepth - (float32)i * PLANE_GRID_HEAVY_NEARER * (psView->fFar - psView->fNear));
		AddPlaneGridLines(pcLines, &sMiddle, &psView->sRight, &psView->sUp, fHalfWidth, fHalfHeight, fSpacing, iHeavy, i == 1, (i == 1) ? uiHeavy : uiLight);
		AddPlaneGridLines(pcLines, &sMiddle, &psView->sUp, &psView->sRight, fHalfHeight, fHalfWidth, fSpacing, iHeavy, i == 1, (i == 1) ? uiHeavy : uiLight);
	}
	return fSpacing;
}


ARGB32 GetAxisColour(int32 iAxis) { return Set32BitColour(gaauiAxisColours[iAxis][0], gaauiAxisColours[iAxis][1], gaauiAxisColours[iAxis][2]); }


//////////////////////////////////////////////////////////////////////////
//
// How far an axis goes across and up the picture is how far its unit goes
// the eye's right and up.  One that comes towards the eye ends nearer it,
// so that it's drawn over the others.
//
//////////////////////////////////////////////////////////////////////////
void MakeAxisTripod(CRenderLines* pcLines, SRenderLinesView* psView)
{
	const SAxisStroke*	psStroke;
	SFloat32Vec3		sMiddle;
	SFloat32Vec3		sStart;
	SFloat32Vec3		sEnd;
	float32				afAcross[3];
	float32				afDown[3];
	float32				afDepth[3];
	ARGB32				auiColours[3];
	float32				fDepth;
	float32				fMiddleX;
	float32				fMiddleY;
	float32				fX;
	float32				fY;
	size				i;

	pcLines->Clear();
	if ((psView->iWidth < AXIS_TRIPOD_LEAST) || (psView->iHeight < AXIS_TRIPOD_LEAST))
	{
		return;
	}

	fDepth = sqrtf(psView->fNear * psView->fFar);
	afAcross[0] = psView->sRight.x;
	afAcross[1] = psView->sRight.y;
	afAcross[2] = psView->sRight.z;
	afDown[0] = -psView->sUp.x;
	afDown[1] = -psView->sUp.y;
	afDown[2] = -psView->sUp.z;
	afDepth[0] = fDepth * (1.0f + psView->sForward.x * AXIS_TRIPOD_NEARER);
	afDepth[1] = fDepth * (1.0f + psView->sForward.y * AXIS_TRIPOD_NEARER);
	afDepth[2] = fDepth * (1.0f + psView->sForward.z * AXIS_TRIPOD_NEARER);

	fMiddleX = AXIS_TRIPOD_MIDDLE;
	fMiddleY = (float32)psView->iHeight - AXIS_TRIPOD_MIDDLE;
	psView->Place(&sMiddle, fMiddleX, fMiddleY, fDepth);
	for (i = 0; i < 3; i++)
	{
		auiColours[i] = GetAxisColour((int32)i);
		psView->Place(&sEnd, fMiddleX + afAcross[i] * AXIS_TRIPOD_ARM, fMiddleY + afDown[i] * AXIS_TRIPOD_ARM, afDepth[i]);
		pcLines->AddLine(&sMiddle, &sEnd, auiColours[i], AXIS_TRIPOD_AXIS_WIDTH);
	}
	for (i = 0; i < sizeof(gasAxisStrokes) / sizeof(gasAxisStrokes[0]); i++)
	{
		psStroke = &gasAxisStrokes[i];
		fX = fMiddleX + afAcross[psStroke->iAxis] * AXIS_TRIPOD_LETTER;
		fY = fMiddleY + afDown[psStroke->iAxis] * AXIS_TRIPOD_LETTER;
		psView->Place(&sStart, fX + psStroke->fFromX, fY + psStroke->fFromY, afDepth[psStroke->iAxis]);
		psView->Place(&sEnd, fX + psStroke->fToX, fY + psStroke->fToY, afDepth[psStroke->iAxis]);
		pcLines->AddLine(&sStart, &sEnd, auiColours[psStroke->iAxis], AXIS_TRIPOD_LETTER_WIDTH);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MakePictureRectangle(CRenderLines* pcLines, SRenderLinesView* psView, SInt32Vec2* psFrom, SInt32Vec2* psTo, ARGB32 uiColour)
{
	SFloat32Vec3	asCorners[4];
	float32			fDepth;
	size			i;

	pcLines->Clear();
	fDepth = sqrtf(psView->fNear * psView->fFar);
	for (i = 0; i < 4; i++)
	{
		psView->Place(&asCorners[i], (float32)(((i == 1) || (i == 2)) ? psTo->x : psFrom->x) + 0.5f, (float32)((i >= 2) ? psTo->y : psFrom->y) + 0.5f, fDepth);
	}
	for (i = 0; i < 4; i++)
	{
		pcLines->AddLine(&asCorners[i], &asCorners[(i + 1) % 4], uiColour, 1.0f);
	}
}

