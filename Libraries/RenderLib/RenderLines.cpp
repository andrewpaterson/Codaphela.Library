/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela RenderLib

Codaphela RenderLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela RenderLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela RenderLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <math.h>
#include "StandardLib/ClassDefines.h"
#include "CookedMesh.h"
#include "RenderLines.h"


#define RENDER_LINE_NEAR	0.001f	//How near the eye a line is drawn with a camera that has no near plane.
#define RENDER_LINE_BEYOND	1.1f	//How far from the picture's middle, in halves of the picture, a line is cut.
#define RENDER_LINE_POINT	0.001f	//A line shorter than this on the screen, in pixels, is drawn as a point.


const int32	gaaiRibbonFaces[2][3] = { { 0, 1, 2 }, { 0, 2, 3 } };


//////////////////////////////////////////////////////////////////////////
//
// The camera looks along its connection's -z with y up, its field of view
// across the picture, as both renderers' frames have it.
//
//////////////////////////////////////////////////////////////////////////
//noinspection FeatureEnvy: it fills this from the camera, which knows nothing of pictures or pixels.
bool SRenderLinesView::Init(CCamera* pcCamera, int32 iPictureWidth, int32 iPictureHeight)
{
	SFloat4x4*	psWorld;

	if ((pcCamera == NULL) || pcCamera->mpConnection.IsNull() || (iPictureWidth <= 0) || (iPictureHeight <= 0))
	{
		return false;
	}
	bFlat = pcCamera->IsFlat();
	if (!bFlat && ((pcCamera->meCameraType == CAT_Orthonormal) || (pcCamera->mfFOV <= 0.0f)))
	{
		return false;
	}

	psWorld = &pcCamera->mpConnection->msWorldMatrix;
	sEye.Init(psWorld->pos.x, psWorld->pos.y, psWorld->pos.z);
	sRight.Init(psWorld->x.x, psWorld->x.y, psWorld->x.z);
	sUp.Init(psWorld->y.x, psWorld->y.y, psWorld->y.z);
	sForward.Init(-psWorld->z.x, -psWorld->z.y, -psWorld->z.z);
	sRight.Normalize();
	sUp.Normalize();
	sForward.Normalize();
	fPixels = bFlat ? ((float32)iPictureWidth / pcCamera->mfWidth) : ((float32)iPictureWidth * 0.5f / tanf(pcCamera->mfFOV * 0.5f));
	fNear = (pcCamera->mfNear > 0.0f) ? pcCamera->mfNear : RENDER_LINE_NEAR;
	fFar = pcCamera->mfFar;
	iWidth = iPictureWidth;
	iHeight = iPictureHeight;
	return true;
}


float32 SRenderLinesView::Spread(float32 fDepth) { return bFlat ? 1.0f : fDepth; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SRenderLinesView::ToEye(SFloat32Vec3* psDest, SFloat32Vec3* psWorld)
{
	if (bFlat)
	{
		*psDest = sForward * -1.0f;
		return;
	}
	*psDest = sEye - *psWorld;
	Float32Vec3Normalise(psDest, psDest);
}


//////////////////////////////////////////////////////////////////////////
//
// Across, up and in front of the eye.
//
//////////////////////////////////////////////////////////////////////////
void SRenderLinesView::ToView(SFloat32Vec3* psDest, SFloat32Vec3* psWorld)
{
	SFloat32Vec3	sFrom;

	sFrom = *psWorld - sEye;
	psDest->x = sFrom.x * sRight.x + sFrom.y * sRight.y + sFrom.z * sRight.z;
	psDest->y = sFrom.x * sUp.x + sFrom.y * sUp.y + sFrom.z * sUp.z;
	psDest->z = sFrom.x * sForward.x + sFrom.y * sForward.y + sFrom.z * sForward.z;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SRenderLinesView::ToWorld(SFloat32Vec3* psDest, SFloat32Vec3* psView)
{
	*psDest = sEye + sRight * psView->x + sUp * psView->y + sForward * psView->z;
}


//////////////////////////////////////////////////////////////////////////
//
// The middle of pixel x, y is at x + 0.5, y + 0.5.  The point must be in
// front of the eye.
//
//////////////////////////////////////////////////////////////////////////
void SRenderLinesView::Screen(float32* pfX, float32* pfY, SFloat32Vec3* psView)
{
	*pfX = (float32)iWidth * 0.5f + psView->x / Spread(psView->z) * fPixels;
	*pfY = (float32)iHeight * 0.5f - psView->y / Spread(psView->z) * fPixels;
}


//////////////////////////////////////////////////////////////////////////
//
// Cuts the part of a line from *pfFrom to *pfTo along it to where what's
// fStart at its start and fEnd at its end isn't negative: false for
// nowhere.
//
//////////////////////////////////////////////////////////////////////////
static bool RenderLineCut(float32* pfFrom, float32* pfTo, float32 fStart, float32 fEnd)
{
	float32	fWhere;

	if ((fStart < 0.0f) && (fEnd < 0.0f))
	{
		return false;
	}
	if ((fStart >= 0.0f) && (fEnd >= 0.0f))
	{
		return true;
	}

	fWhere = fStart / (fStart - fEnd);
	if ((fStart < 0.0f) && (fWhere > *pfFrom))
	{
		*pfFrom = fWhere;
	}
	if ((fEnd < 0.0f) && (fWhere < *pfTo))
	{
		*pfTo = fWhere;
	}
	return *pfFrom <= *pfTo;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SRenderLinesView::Place(SFloat32Vec3* psWorld, float32 fX, float32 fY, float32 fDepth)
{
	SFloat32Vec3	sView;
	float32			fSpread;

	fSpread = Spread(fDepth);
	sView.Init((fX - (float32)iWidth * 0.5f) / fPixels * fSpread, ((float32)iHeight * 0.5f - fY) / fPixels * fSpread, fDepth);
	ToWorld(psWorld, &sView);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SRenderLinesView::Ray(float32 fX, float32 fY, SFloat32Vec3* psFrom, SFloat32Vec3* psAlong)
{
	if (bFlat)
	{
		Place(psFrom, fX, fY, 0.0f);
		*psAlong = sForward;
		return;
	}
	*psFrom = sEye;
	Place(psAlong, fX, fY, 1.0f);
	*psAlong -= sEye;
	Float32Vec3Normalise(psAlong, psAlong);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SRenderLinesView::Clip(SFloat32Vec3* psStart, SFloat32Vec3* psEnd, SRenderLine* psLine)
{
	SFloat32Vec3	sStart;
	SFloat32Vec3	sEnd;
	SFloat32Vec3	sAlong;
	float32			fAcross;
	float32			fHigh;
	float32			fFrom;
	float32			fTo;
	float32			fStart;
	float32			fEnd;

	ToView(&sStart, &psLine->sStart);
	ToView(&sEnd, &psLine->sEnd);
	fStart = Spread(sStart.z);
	fEnd = Spread(sEnd.z);
	fAcross = (float32)iWidth * 0.5f / fPixels * RENDER_LINE_BEYOND;
	fHigh = (float32)iHeight * 0.5f / fPixels * RENDER_LINE_BEYOND;
	fFrom = 0.0f;
	fTo = 1.0f;
	if (!RenderLineCut(&fFrom, &fTo, sStart.z - fNear, sEnd.z - fNear) ||
		((fFar > fNear) && !RenderLineCut(&fFrom, &fTo, fFar - sStart.z, fFar - sEnd.z)) ||
		!RenderLineCut(&fFrom, &fTo, fStart * fAcross - sStart.x, fEnd * fAcross - sEnd.x) ||
		!RenderLineCut(&fFrom, &fTo, fStart * fAcross + sStart.x, fEnd * fAcross + sEnd.x) ||
		!RenderLineCut(&fFrom, &fTo, fStart * fHigh - sStart.y, fEnd * fHigh - sEnd.y) ||
		!RenderLineCut(&fFrom, &fTo, fStart * fHigh + sStart.y, fEnd * fHigh + sEnd.y))
	{
		return false;
	}

	sAlong = sEnd - sStart;
	*psStart = sStart + sAlong * fFrom;
	*psEnd = sStart + sAlong * fTo;

	//Rounding could leave an end that was cut at the near plane a little behind it.
	if (psStart->z < fNear)
	{
		psStart->z = fNear;
	}
	if (psEnd->z < fNear)
	{
		psEnd->z = fNear;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Each end is moved half the line's width to its sides on the screen, at
// the end's own depth: across the picture and not towards the eye, so it's
// as wide in pixels at both, and all the way between.  A line on the
// screen for no length has no sides, and is drawn as a point.
//
//////////////////////////////////////////////////////////////////////////
bool SRenderLinesView::Corners(SFloat32Vec3* asCorners, SRenderLine* psLine)
{
	static const float32	aafSquare[4][2] = { { -1.0f, -1.0f }, { 1.0f, -1.0f }, { 1.0f, 1.0f }, { -1.0f, 1.0f } };
	SFloat32Vec3			sStart;
	SFloat32Vec3			sEnd;
	SFloat32Vec3			sCorner;
	float32					fHalf;
	float32					fAlongX;
	float32					fAlongY;
	float32					fLength;
	float32					fSide;
	float32					fSpread;
	int						i;

	if (!Clip(&sStart, &sEnd, psLine))
	{
		return false;
	}

	fHalf = ((psLine->fWidth > RENDER_LINE_NARROWEST) ? psLine->fWidth : RENDER_LINE_NARROWEST) * 0.5f / fPixels;
	fSpread = Spread(sStart.z);
	fAlongX = sEnd.x / Spread(sEnd.z) - sStart.x / fSpread;
	fAlongY = sEnd.y / Spread(sEnd.z) - sStart.y / fSpread;
	fLength = sqrtf(fAlongX * fAlongX + fAlongY * fAlongY);
	if (fLength * fPixels < RENDER_LINE_POINT)
	{
		for (i = 0; i < 4; i++)
		{
			sCorner.Init(sStart.x + aafSquare[i][0] * fHalf * fSpread, sStart.y + aafSquare[i][1] * fHalf * fSpread, sStart.z);
			ToWorld(&asCorners[i], &sCorner);
		}
		return true;
	}

	//Along its right side from the start to the end, and back along its left.
	fAlongX *= fHalf / fLength;
	fAlongY *= fHalf / fLength;
	for (i = 0; i < 4; i++)
	{
		sCorner = ((i == 1) || (i == 2)) ? sEnd : sStart;
		fSide = (i < 2) ? -Spread(sCorner.z) : Spread(sCorner.z);
		sCorner.x -= fAlongY * fSide;
		sCorner.y += fAlongX * fSide;
		ToWorld(&asCorners[i], &sCorner);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRenderLines::Init(bool bOnTop)
{
	PreInit();
	masLines.Init();
	mbOnTop = bOnTop;
	mbShown = true;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRenderLines::Class(void)
{
	Transient();  //A view's own: never saved.
	U_Unknown(CArrayRenderLine, masLines);
	U_Bool(mbOnTop);
	//noinspection RepeatedExpression: the field described, as each class describes its own.
	U_Bool(mbShown);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRenderLines::Free(void)
{
	masLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRenderLines::Clear(void)
{
	masLines.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRenderLines::AddLine(SFloat32Vec3* psStart, SFloat32Vec3* psEnd, ARGB32 uiColour, float32 fWidth, int32 iHandle)
{
	SRenderLine*	psLine;

	psLine = masLines.Add();
	psLine->sStart = *psStart;
	psLine->sEnd = *psEnd;
	psLine->uiColour = uiColour;
	psLine->fWidth = fWidth;
	psLine->iHandle = iHandle;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRenderLines::AddPoint(SFloat32Vec3* psWhere, ARGB32 uiColour, float32 fWidth, int32 iHandle)
{
	AddLine(psWhere, psWhere, uiColour, fWidth, iHandle);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRenderLines::SetShown(bool bShown) { mbShown = bShown; }
bool CRenderLines::IsShown(void) const { return mbShown; }
bool CRenderLines::IsOnTop(void) const { return mbOnTop; }
size CRenderLines::NumLines(void) const { return masLines.NumElements(); }
SRenderLine* CRenderLines::GetLine(size uiLine) { return masLines.Get(uiLine); }


//////////////////////////////////////////////////////////////////////////
//
// How far along a line on the screen the point nearest fX, fY is, 0 at its
// start and 1 at its end.
//
//////////////////////////////////////////////////////////////////////////
static float32 RenderLineNearest(float32 fStartX, float32 fStartY, float32 fEndX, float32 fEndY, float32 fX, float32 fY)
{
	float32	fAlongX;
	float32	fAlongY;
	float32	fSquare;
	float32	fWhere;

	fAlongX = fEndX - fStartX;
	fAlongY = fEndY - fStartY;
	fSquare = fAlongX * fAlongX + fAlongY * fAlongY;
	if (fSquare < RENDER_LINE_POINT * RENDER_LINE_POINT)
	{
		return 0.0f;
	}
	fWhere = ((fX - fStartX) * fAlongX + (fY - fStartY) * fAlongY) / fSquare;
	if (fWhere < 0.0f)
	{
		return 0.0f;
	}
	return (fWhere > 1.0f) ? 1.0f : fWhere;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float32 CRenderLines::FarthestFrom(SFloat32Vec3* psWhere)
{
	SRenderLine*	psLine;
	SFloat32Vec3	sTo;
	float32			fFarthest;
	float32			fDistance;
	size			i;

	fFarthest = 0.0f;
	for (i = 0; i < masLines.NumElements(); i++)
	{
		psLine = masLines.Get(i);
		sTo = psLine->sStart - *psWhere;
		fDistance = sTo.Magnitude();
		fFarthest = (fDistance > fFarthest) ? fDistance : fFarthest;
		sTo = psLine->sEnd - *psWhere;
		fDistance = sTo.Magnitude();
		fFarthest = (fDistance > fFarthest) ? fDistance : fFarthest;
	}
	return fFarthest;
}


//////////////////////////////////////////////////////////////////////////
//
// False, leaving psHit as it was, if none is near enough.  It's one over
// the depth that changes evenly along a line on the screen, or in a flat
// view the depth.
//
//////////////////////////////////////////////////////////////////////////
bool CRenderLines::Hit(SRenderLinesView* psView, int32 x, int32 y, float32 fWithin, SRenderLinesHit* psHit)
{
	SRenderLine*	psLine;
	SFloat32Vec3	sStart;
	SFloat32Vec3	sEnd;
	float32			fStartX;
	float32			fStartY;
	float32			fEndX;
	float32			fEndY;
	float32			fWhere;
	float32			fAwayX;
	float32			fAwayY;
	float32			fPixels;
	float32			fDepth;
	size			i;
	bool			bHit;

	bHit = false;
	for (i = 0; i < masLines.NumElements(); i++)
	{
		psLine = masLines.Get(i);
		if ((psLine->iHandle == RENDER_LINE_NO_HANDLE) || !psView->Clip(&sStart, &sEnd, psLine))
		{
			continue;
		}
		psView->Screen(&fStartX, &fStartY, &sStart);
		psView->Screen(&fEndX, &fEndY, &sEnd);
		fWhere = RenderLineNearest(fStartX, fStartY, fEndX, fEndY, (float32)x + 0.5f, (float32)y + 0.5f);
		fAwayX = fStartX + (fEndX - fStartX) * fWhere - ((float32)x + 0.5f);
		fAwayY = fStartY + (fEndY - fStartY) * fWhere - ((float32)y + 0.5f);
		fPixels = sqrtf(fAwayX * fAwayX + fAwayY * fAwayY) - psLine->fWidth * 0.5f;
		if (fPixels < 0.0f)
		{
			fPixels = 0.0f;
		}
		fDepth = psView->bFlat ? (sStart.z + (sEnd.z - sStart.z) * fWhere) : 1.0f / ((1.0f - fWhere) / sStart.z + fWhere / sEnd.z);
		if (fPixels > fWithin)
		{
			continue;
		}
		if (!bHit || (fPixels < psHit->fPixels) || ((fPixels == psHit->fPixels) && (fDepth < psHit->fDepth)))
		{
			psHit->pcLines = this;
			psHit->uiLine = i;
			psHit->iHandle = psLine->iHandle;
			psHit->fPixels = fPixels;
			psHit->fDepth = fDepth;
			bHit = true;
		}
	}
	return bHit;
}


//////////////////////////////////////////////////////////////////////////
//
// The corners of the ribbons of those in view, four for each, and each
// corner's colour, in place of what the arrays had: how many ribbons.
//
//////////////////////////////////////////////////////////////////////////
size CRenderLines::MakeRibbons(CArrayFloat32Vec3* pasCorners, CArrayRenderColour* pauiColours, SRenderLinesView* psView)
{
	SRenderLine*	psLine;
	ARGB32			uiColour;
	size			uiNumLines;
	size			uiMade;
	size			i;
	int				k;

	uiNumLines = masLines.NumElements();
	pasCorners->Resize(uiNumLines * 4);
	pauiColours->Resize(uiNumLines * 4);
	uiMade = 0;
	for (i = 0; i < uiNumLines; i++)
	{
		psLine = masLines.Get(i);
		if (psView->Corners(pasCorners->Get(uiMade * 4), psLine))
		{
			uiColour = psLine->uiColour | Set8BitAlphaColour((uint8)255);
			for (k = 0; k < 4; k++)
			{
				pauiColours->SetValue(uiMade * 4 + k, uiColour);
			}
			uiMade++;
		}
	}
	pasCorners->Resize(uiMade * 4);
	pauiColours->Resize(uiMade * 4);
	return uiMade;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CookLineRibbons(CCookedMesh* pcCooked, size uiNumLines)
{
	SCookedSubmesh*	psSubmesh;
	SFloat32Vec3	sNone;
	size			i;
	int				iFace;
	int				k;

	sNone.Init(0, 0, 0);
	for (i = 0; i < uiNumLines * 4; i++)
	{
		*pcCooked->masPositions.Add() = sNone;
		*pcCooked->masNormals.Add() = sNone;
		pcCooked->mauiColours.Add(0xFFFFFFFF);
		pcCooked->maiCorners.Add((int32)i);
	}
	for (i = 0; i < uiNumLines; i++)
	{
		for (iFace = 0; iFace < 2; iFace++)
		{
			for (k = 0; k < 3; k++)
			{
				pcCooked->mauiIndices.Add((uint32)(i * 4) + (uint32)gaaiRibbonFaces[iFace][k]);
			}
		}
	}

	psSubmesh = pcCooked->masSubmeshes.Add();
	psSubmesh->iSlot = -1;
	psSubmesh->uiColour = 0xFFFFFFFF;
	psSubmesh->uiFirstIndex = 0;
	psSubmesh->uiNumIndices = (uint32)(uiNumLines * 6);
	psSubmesh->bTransparent = false;
	psSubmesh->bAdditive = false;
	psSubmesh->bUnlit = true;
	psSubmesh->bTangentBump = false;
	psSubmesh->bTwoSided = false;
	pcCooked->mapMaterials.Add(Ptr<CMaterial>());
	pcCooked->msMin = sNone;
	pcCooked->msMax = sNone;
}

