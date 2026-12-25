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
#include "Rasteriser.h"


//How many edges are one job.
#define RASTER_JOB_EDGES	32768

//A line's place across its columns, or rows, is a subpixel with this many bits of fraction more, and its depth has its own.
#define RASTER_LINE_BITS	16
#define RASTER_LINE_PIXEL	(RASTER_LINE_BITS + 4)
#define RASTER_LINE_DEPTH	8


//A line of pixels, one in each column from iFirst to iLast (bAcross), or in each row if it's steeper: which row or column of the
//first and how much it changes from each to the next, RASTER_LINE_PIXEL bits of fraction, and its depth the same way.
struct SRasterLine
{
	int64	iPlace;
	int64	iPlaceStep;
	int64	iDepth;
	int64	iDepthStep;
	int32	iFirst;
	int32	iLast;
	bool	bAcross;
};


//How far it is across and down the screen from one vertex to another, in subpixels.
static void RasterScreenBetween(int64* piAcross, int64* piDown, SRasterScreenVertex* psFrom, SRasterScreenVertex* psTo)
{
	*piAcross = (int64)psTo->sPosition.x.miRaw - psFrom->sPosition.x.miRaw;
	*piDown = (int64)psTo->sPosition.y.miRaw - psFrom->sPosition.y.miRaw;
}


//////////////////////////////////////////////////////////////////////////
//
// The pixels of the line from one place on the screen to another that are in
// the target's columns, or rows if it's steeper.  Those have their middles
// between its ends, the start's side in and the end's out.  False if there are
// none.  Everything is worked out from the ends, so that the pixels are the
// same whichever band draws them.
//
//////////////////////////////////////////////////////////////////////////
static bool RasterLineInit(SRasterLine* psLine, CRasterTarget* pcTarget, SRasterScreenVertex* psStart, SRasterScreenVertex* psEnd)
{
	SRasterScreenVertex*	psSwap;
	int64					iAcross;
	int64					iDown;
	int64					iLength;
	int64					iOver;
	int64					iOffset;
	int64					iMost;
	int32					iStart;
	int32					iEnd;

	RasterScreenBetween(&iAcross, &iDown, psStart, psEnd);
	psLine->bAcross = ((iAcross < 0) ? -iAcross : iAcross) >= ((iDown < 0) ? -iDown : iDown);
	if ((psLine->bAcross ? iAcross : iDown) < 0)
	{
		psSwap = psStart;
		psStart = psEnd;
		psEnd = psSwap;
		iAcross = -iAcross;
		iDown = -iDown;
	}
	iLength = psLine->bAcross ? iAcross : iDown;
	iOver = psLine->bAcross ? iDown : iAcross;
	if (iLength == 0)
	{
		return false;
	}

	iStart = psLine->bAcross ? psStart->sPosition.x.miRaw : psStart->sPosition.y.miRaw;
	iEnd = psLine->bAcross ? psEnd->sPosition.x.miRaw : psEnd->sPosition.y.miRaw;
	iMost = (psLine->bAcross ? pcTarget->miWidth : pcTarget->miHeight) - 1;
	psLine->iFirst = (iStart + 7) >> 4;
	psLine->iLast = ((iEnd + 7) >> 4) - 1;
	psLine->iFirst = (psLine->iFirst < 0) ? 0 : psLine->iFirst;
	psLine->iLast = (psLine->iLast > iMost) ? (int32)iMost : psLine->iLast;
	if (psLine->iFirst > psLine->iLast)
	{
		return false;
	}

	iOffset = ((int64)psLine->iFirst * 16) + 8 - iStart;
	psLine->iPlace = ((int64)(psLine->bAcross ? psStart->sPosition.y.miRaw : psStart->sPosition.x.miRaw) << RASTER_LINE_BITS) + (iOffset * iOver * (1 << RASTER_LINE_BITS)) / iLength;
	psLine->iPlaceStep = (iOver * (1 << RASTER_LINE_PIXEL)) / iLength;
	psLine->iDepth = ((int64)psStart->iDepth << RASTER_LINE_DEPTH) + (iOffset * ((int64)psEnd->iDepth - psStart->iDepth) * (1 << RASTER_LINE_DEPTH)) / iLength;
	psLine->iDepthStep = (((int64)psEnd->iDepth - psStart->iDepth) * (16 << RASTER_LINE_DEPTH)) / iLength;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Division rounded down, and rounded up, by a positive number.
//
//////////////////////////////////////////////////////////////////////////
static int64 RasterLineFloor(int64 iValue, int64 iBy) { return (iValue >= 0) ? iValue / iBy : -((-iValue + iBy - 1) / iBy); }
static int64 RasterLineCeiling(int64 iValue, int64 iBy) { return -RasterLineFloor(-iValue, iBy); }


//////////////////////////////////////////////////////////////////////////
//
// Narrows a line to its pixels whose place is from iLeast to iMost: rows for
// one that goes across, or columns.  False if there are none.
//
//////////////////////////////////////////////////////////////////////////
static bool RasterLineNarrow(SRasterLine* psLine, int32 iLeast, int32 iMost)
{
	int64	iFrom;
	int64	iTo;
	int64	iFirst;
	int64	iLast;

	iFrom = ((int64)iLeast << RASTER_LINE_PIXEL) - psLine->iPlace;
	iTo = (((int64)iMost + 1) << RASTER_LINE_PIXEL) - 1 - psLine->iPlace;
	iFirst = 0;
	iLast = (int64)psLine->iLast - psLine->iFirst;
	if (psLine->iPlaceStep > 0)
	{
		iFrom = RasterLineCeiling(iFrom, psLine->iPlaceStep);
		iTo = RasterLineFloor(iTo, psLine->iPlaceStep);
	}
	else if (psLine->iPlaceStep < 0)
	{
		iFirst = RasterLineCeiling(-iTo, -psLine->iPlaceStep);
		iTo = RasterLineFloor(-iFrom, -psLine->iPlaceStep);
		iFrom = iFirst;
		iFirst = 0;
	}
	else if ((iFrom > 0) || (iTo < 0))
	{
		return false;
	}
	else
	{
		return true;
	}
	iFirst = (iFrom > iFirst) ? iFrom : iFirst;
	iLast = (iTo < iLast) ? iTo : iLast;
	if (iFirst > iLast)
	{
		return false;
	}
	psLine->iLast = psLine->iFirst + (int32)iLast;
	psLine->iFirst += (int32)iFirst;
	psLine->iPlace += psLine->iPlaceStep * iFirst;
	psLine->iDepth += psLine->iDepthStep * iFirst;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A line narrowed to the target, and to rows iTop to iBottom of it.
//
//////////////////////////////////////////////////////////////////////////
static bool RasterLineRows(SRasterLine* psLine, CRasterTarget* pcTarget, int32 iTop, int32 iBottom)
{
	int64	iSkip;

	if (psLine->bAcross)
	{
		return RasterLineNarrow(psLine, iTop, iBottom);
	}
	psLine->iLast = (psLine->iLast > iBottom) ? iBottom : psLine->iLast;
	if (psLine->iFirst < iTop)
	{
		iSkip = (int64)iTop - psLine->iFirst;
		psLine->iFirst = iTop;
		psLine->iPlace += psLine->iPlaceStep * iSkip;
		psLine->iDepth += psLine->iDepthStep * iSkip;
	}
	return (psLine->iFirst <= psLine->iLast) && RasterLineNarrow(psLine, 0, pcTarget->miWidth - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// An instance's edges as one job, for all of them.  False if it hasn't its
// edges drawn, or has none.
//
//////////////////////////////////////////////////////////////////////////
bool CRasteriser::InitEdgeJob(SRasterEdgeJob* psJob, SRasterInstance* psInstance, SRasterScreenVertex* psScreen, CRasterTarget* pcTarget)
{
	if (!psInstance->bEdges || (psInstance->pcMesh->NumEdges() == 0))
	{
		return false;
	}
	psJob->pcRasteriser = this;
	psJob->pcTarget = pcTarget;
	psJob->puiEdges = psInstance->pcMesh->mauiEdges.GetData();
	psJob->uiNumEdges = psInstance->pcMesh->NumEdges();
	psJob->psScreen = psScreen;
	psJob->psView = masView.GetData() + (psScreen - masScreen.GetData());
	psJob->uiColour = psInstance->uiEdgeColour | 0xFF000000;
	psJob->psDrawables = NULL;
	psJob->uiNumDrawables = 0;
	psJob->iTop = 0x7FFFFFFF;
	psJob->iBottom = -0x7FFFFFFF;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Every instance's edges, so many a job, with room for their drawables.
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::AddEdgeJobs(SRasterInstance* asInstances, size uiNumInstances, CRasterTarget* pcTarget)
{
	SRasterScreenVertex*	psScreen;
	SRasterEdgeJob*			psJob;
	SRasterEdgeJob			sWhole;
	size					uiNumEdges;
	size					uiFirst;
	size					i;

	masEdgeJobs.Resize(0);
	uiNumEdges = 0;
	psScreen = masScreen.GetData();
	for (i = 0; i < uiNumInstances; i++)
	{
		if (InitEdgeJob(&sWhole, &asInstances[i], psScreen, pcTarget))
		{
			for (uiFirst = 0; uiFirst < sWhole.uiNumEdges; uiFirst += RASTER_JOB_EDGES)
			{
				psJob = masEdgeJobs.Add();
				*psJob = sWhole;
				psJob->puiEdges += uiFirst * 2;
				psJob->uiNumEdges = ((sWhole.uiNumEdges - uiFirst) < RASTER_JOB_EDGES) ? (sWhole.uiNumEdges - uiFirst) : RASTER_JOB_EDGES;
			}
			uiNumEdges += sWhole.uiNumEdges;
		}
		psScreen += asInstances[i].pcMesh->NumScreenVertices();
	}
	if (masEdgeDrawables.NumElements() < uiNumEdges)
	{
		masEdgeDrawables.Resize(uiNumEdges);
	}
	uiNumEdges = 0;
	for (i = 0; i < masEdgeJobs.NumElements(); i++)
	{
		psJob = masEdgeJobs.Get(i);
		psJob->psDrawables = masEdgeDrawables.GetData() + uiNumEdges;
		uiNumEdges += psJob->uiNumEdges;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How much farther a triangle is drawn while edges are: as much as its depth
// changes across a pixel, the way it changes most.  Its edge's pixels are up
// to half a pixel off the edge, where it may be that much nearer.  It leaves
// every depth at least 1, as 0 is nothing drawn.
//
//////////////////////////////////////////////////////////////////////////
int32 CRasteriser::FacePush(SRasterScreenVertex* psA, SRasterScreenVertex* psB, SRasterScreenVertex* psC)
{
	int64	iBX;
	int64	iBY;
	int64	iCX;
	int64	iCY;
	int64	iB;
	int64	iC;
	int64	iArea;
	int64	iAcross;
	int64	iDown;
	int32	iMost;

	RasterScreenBetween(&iBX, &iBY, psA, psB);
	RasterScreenBetween(&iCX, &iCY, psA, psC);
	iB = (int64)psB->iDepth - psA->iDepth;
	iC = (int64)psC->iDepth - psA->iDepth;
	iArea = iBX * iCY - iCX * iBY;
	iArea = (iArea < 0) ? -iArea : iArea;
	if (iArea == 0)
	{
		return 0;
	}
	iAcross = ((iB * iCY - iC * iBY) * 16) / iArea;
	iDown = ((iC * iBX - iB * iCX) * 16) / iArea;
	iAcross = (iAcross < 0) ? -iAcross : iAcross;
	iDown = (iDown < 0) ? -iDown : iDown;
	iAcross = (iDown > iAcross) ? iDown : iAcross;
	iMost = (psB->iDepth < psA->iDepth) ? psB->iDepth : psA->iDepth;
	iMost = ((psC->iDepth < iMost) ? psC->iDepth : iMost) - 1;
	return (iAcross > iMost) ? iMost : (int32)iAcross;
}


//////////////////////////////////////////////////////////////////////////
//
// Where an edge's ends are on the screen, pulled nearer the eye.  One behind
// the near plane is put where the edge crosses it, as ClipNear cuts a
// triangle; false if both are.
//
//////////////////////////////////////////////////////////////////////////
bool CRasteriser::EdgeEnds(SRasterEdgeJob* psJob, uint32 uiEdge, SRasterScreenVertex* asEnds)
{
	SRasterViewVertex*	psFront;
	SRasterViewVertex*	psBehind;
	SRasterViewVertex	sCut;
	uint32*				puiEdge;
	int64				iNear;
	int64				iAlong;
	int					iBehind;

	puiEdge = &psJob->puiEdges[uiEdge * 2];
	asEnds[0] = psJob->psScreen[puiEdge[0]];
	asEnds[1] = psJob->psScreen[puiEdge[1]];
	if ((asEnds[0].iDepth == 0) || (asEnds[1].iDepth == 0))
	{
		if ((asEnds[0].iDepth == asEnds[1].iDepth) || !mbPerspective)
		{
			return false;
		}
		iBehind = (asEnds[0].iDepth == 0) ? 0 : 1;
		psBehind = &psJob->psView[puiEdge[iBehind]];
		psFront = &psJob->psView[puiEdge[1 - iBehind]];
		iNear = mpcCamera->GetNearDistance();
		iAlong = ((iNear - psFront->iDistance) * RASTER_CLIP_ONE) / (psBehind->iDistance - psFront->iDistance);
		sCut.iX = psFront->iX + (((psBehind->iX - psFront->iX) * iAlong) / RASTER_CLIP_ONE);
		sCut.iY = psFront->iY + (((psBehind->iY - psFront->iY) * iAlong) / RASTER_CLIP_ONE);
		sCut.iDistance = iNear;
		mpcCamera->FromView(&asEnds[iBehind], &sCut);
	}
	asEnds[0].iDepth = mpcCamera->Nearer(asEnds[0].iDepth, miEdgePixels);
	asEnds[1].iDepth = mpcCamera->Nearer(asEnds[1].iDepth, miEdgePixels);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// An edge's pixels on rows iTop to iBottom of the target, where nothing
// nearer is.
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::DrawEdge(SRasterEdgeJob* psJob, uint32 uiEdge, int32 iTop, int32 iBottom)
{
	CRasterTarget*		pcTarget;
	SRasterScreenVertex	asEnds[2];
	SRasterLine			sLine;
	int32*				piDepth;
	int64				iX;
	int64				iY;
	int32				iDepth;
	int32				i;

	pcTarget = psJob->pcTarget;
	if (!EdgeEnds(psJob, uiEdge, asEnds) || !RasterLineInit(&sLine, pcTarget, &asEnds[0], &asEnds[1]) || !RasterLineRows(&sLine, pcTarget, iTop, iBottom))
	{
		return;
	}
	for (i = sLine.iFirst; i <= sLine.iLast; i++)
	{
		iX = sLine.bAcross ? i : (sLine.iPlace >> RASTER_LINE_PIXEL);
		iY = sLine.bAcross ? (sLine.iPlace >> RASTER_LINE_PIXEL) : i;
		piDepth = &pcTarget->mpiDepths[(lsize)(iY * pcTarget->miWidth + iX)];
		iDepth = (int32)(sLine.iDepth >> RASTER_LINE_DEPTH);
		if (iDepth > *piDepth)
		{
			*piDepth = iDepth;
			pcTarget->mpuiPixels[(lsize)(iY * pcTarget->miStride + iX)] = psJob->uiColour;
		}
		sLine.iPlace += sLine.iPlaceStep;
		sLine.iDepth += sLine.iDepthStep;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Writes only to its own drawables.
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::EdgeJob(void* pvJob)
{
	SRasterEdgeJob*			psJob;
	SRasterEdgeDrawable*	psDrawable;
	SRasterScreenVertex		asEnds[2];
	SRasterLine				sLine;
	int32					iStart;
	int32					iEnd;
	uint32					i;

	psJob = (SRasterEdgeJob*)pvJob;
	for (i = 0; i < psJob->uiNumEdges; i++)
	{
		if (!psJob->pcRasteriser->EdgeEnds(psJob, i, asEnds) || !RasterLineInit(&sLine, psJob->pcTarget, &asEnds[0], &asEnds[1]) || !RasterLineRows(&sLine, psJob->pcTarget, 0, psJob->pcTarget->miHeight - 1))
		{
			continue;
		}
		iStart = sLine.iFirst;
		iEnd = sLine.iLast;
		if (sLine.bAcross)
		{
			iStart = (int32)(sLine.iPlace >> RASTER_LINE_PIXEL);
			iEnd = (int32)((sLine.iPlace + sLine.iPlaceStep * ((int64)sLine.iLast - sLine.iFirst)) >> RASTER_LINE_PIXEL);
		}
		psDrawable = &psJob->psDrawables[psJob->uiNumDrawables];
		psJob->uiNumDrawables++;
		psDrawable->uiEdge = i;
		psDrawable->iTop = (iStart < iEnd) ? iStart : iEnd;
		psDrawable->iBottom = (iStart < iEnd) ? iEnd : iStart;
		psJob->iTop = (psDrawable->iTop < psJob->iTop) ? psDrawable->iTop : psJob->iTop;
		psJob->iBottom = (psDrawable->iBottom > psJob->iBottom) ? psDrawable->iBottom : psJob->iBottom;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The band's rows of every edge.
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::BandEdges(SRasterBandJob* psJob)
{
	SRasterEdgeJob*			psEdges;
	SRasterEdgeDrawable*	psDrawable;
	size					i;
	size					j;

	for (i = 0; i < masEdgeJobs.NumElements(); i++)
	{
		psEdges = masEdgeJobs.Get(i);
		if ((psEdges->iBottom < psJob->iTop) || (psEdges->iTop > psJob->iBottom))
		{
			continue;
		}
		for (j = 0; j < psEdges->uiNumDrawables; j++)
		{
			psDrawable = &psEdges->psDrawables[j];
			if ((psDrawable->iBottom >= psJob->iTop) && (psDrawable->iTop <= psJob->iBottom))
			{
				DrawEdge(psEdges, psDrawable->uiEdge, psJob->iTop, psJob->iBottom);
			}
		}
	}
}

