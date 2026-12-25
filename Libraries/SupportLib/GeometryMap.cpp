/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SupportLib

Codaphela SupportLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SupportLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SupportLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <math.h>
#include "BaseLib/FixedPoint.h"
#include "BaseLib/Logger.h"
#include "BaseLib/LogString.h"
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"
#include "StandardLib/ClassDefines.h"
#include "ImageAccessorCreator.h"
#include "ColourBlend.h"
#include "VectorShapes.h"
#include "ImageCel.h"
#include "GeometryMap.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGeometryMap::Init(void)
{
	PreInit();
	CBaseMap::Init();
	masCommands.Init();
	masPoints.Init();
	maCels.Init();
	mcCelIndices.Init();
	mpViewport = NULL;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGeometryMap::Free(void)
{
	mcCelIndices.Kill();
	masPoints.Kill();
	masCommands.Kill();
	CBaseMap::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGeometryMap::Class(void)
{
	CBaseMap::Class();
	U_Unknown(CArrayGeometryCommand, masCommands);
	U_Unknown(CArrayGeometryPoint, masPoints);
	M_Embedded(maCels);
	U_Unknown(CMapImageCelIndex, mcCelIndices);
	M_TransientPointer(mpViewport);  //Given back by its CMaps (SetCacheAndViewport).
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGeometryMap::Save(CObjectWriter* pcFile)
{
	size				ui;
	SGeometryCommand*	psCommand;
	SFloat64Vec2*		psPoint;

	ReturnOnFalse(CBaseMap::Save(pcFile));
	ReturnOnFalse(pcFile->WriteSize(masCommands.NumElements()));
	for (ui = 0; ui < masCommands.NumElements(); ui++)
	{
		psCommand = masCommands.Get(ui);
		ReturnOnFalse(pcFile->WriteInt32((int32)psCommand->eType));
		ReturnOnFalse(pcFile->WriteInt32(psCommand->cBounds.msTopLeft.x));
		ReturnOnFalse(pcFile->WriteInt32(psCommand->cBounds.msTopLeft.y));
		ReturnOnFalse(pcFile->WriteInt32(psCommand->cBounds.msBottomRight.x));
		ReturnOnFalse(pcFile->WriteInt32(psCommand->cBounds.msBottomRight.y));
		ReturnOnFalse(pcFile->WriteInt32((uint32)psCommand->sColour));
		ReturnOnFalse(pcFile->WriteFloat(psCommand->sStart.x));
		ReturnOnFalse(pcFile->WriteFloat(psCommand->sStart.y));
		ReturnOnFalse(pcFile->WriteFloat(psCommand->sEnd.x));
		ReturnOnFalse(pcFile->WriteFloat(psCommand->sEnd.y));
		ReturnOnFalse(pcFile->WriteFloat(psCommand->fRadius));
		ReturnOnFalse(pcFile->WriteFloat(psCommand->fThickness));
		ReturnOnFalse(pcFile->WriteInt32((int32)psCommand->eCap));
		ReturnOnFalse(pcFile->WriteSize(psCommand->uiFirstPoint));
		ReturnOnFalse(pcFile->WriteSize(psCommand->uiNumPoints));
		ReturnOnFalse(pcFile->WriteBool(psCommand->bClosed));
		ReturnOnFalse(pcFile->WriteSize(psCommand->uiCel));
	}
	ReturnOnFalse(pcFile->WriteSize(masPoints.NumElements()));
	for (ui = 0; ui < masPoints.NumElements(); ui++)
	{
		psPoint = masPoints.Get(ui);
		ReturnOnFalse(pcFile->WriteFloat(psPoint->x));
		ReturnOnFalse(pcFile->WriteFloat(psPoint->y));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGeometryMap::Load(CObjectReader* pcFile)
{
	size				ui;
	size				uiNumCommands;
	size				uiNumPoints;
	SGeometryCommand*	psCommand;
	SFloat64Vec2*		psPoint;
	int32				iEnum;

	masCommands.Init();
	masPoints.Init();
	mcCelIndices.Init();
	ReturnOnFalse(CBaseMap::Load(pcFile));
	ReturnOnFalse(pcFile->ReadSize(&uiNumCommands));
	for (ui = 0; ui < uiNumCommands; ui++)
	{
		psCommand = masCommands.Add();
		memset(psCommand, 0, sizeof(SGeometryCommand));
		ReturnOnFalse(pcFile->ReadInt32(&iEnum));
		psCommand->eType = (EGeometryCommand)iEnum;
		ReturnOnFalse(pcFile->ReadInt32(&psCommand->cBounds.msTopLeft.x));
		ReturnOnFalse(pcFile->ReadInt32(&psCommand->cBounds.msTopLeft.y));
		ReturnOnFalse(pcFile->ReadInt32(&psCommand->cBounds.msBottomRight.x));
		ReturnOnFalse(pcFile->ReadInt32(&psCommand->cBounds.msBottomRight.y));
		ReturnOnFalse(pcFile->ReadInt32(&psCommand->sColour));
		ReturnOnFalse(pcFile->ReadFloat(&psCommand->sStart.x));
		ReturnOnFalse(pcFile->ReadFloat(&psCommand->sStart.y));
		ReturnOnFalse(pcFile->ReadFloat(&psCommand->sEnd.x));
		ReturnOnFalse(pcFile->ReadFloat(&psCommand->sEnd.y));
		ReturnOnFalse(pcFile->ReadFloat(&psCommand->fRadius));
		ReturnOnFalse(pcFile->ReadFloat(&psCommand->fThickness));
		ReturnOnFalse(pcFile->ReadInt32(&iEnum));
		psCommand->eCap = (EGeometryLineCap)iEnum;
		ReturnOnFalse(pcFile->ReadSize(&psCommand->uiFirstPoint));
		ReturnOnFalse(pcFile->ReadSize(&psCommand->uiNumPoints));
		ReturnOnFalse(pcFile->ReadBool(&psCommand->bClosed));
		ReturnOnFalse(pcFile->ReadSize(&psCommand->uiCel));
		if (((psCommand->eType == GC_Sprite) || (psCommand->eType == GC_Tile)) && (psCommand->uiCel >= maCels.NumElements()))
		{
			return gcLogger.Error2(__METHOD__, " Command [", SizeToString(ui), "] draws cel [", SizeToString(psCommand->uiCel), "] of a map with [", SizeToString(maCels.NumElements()), "] cels.", NULL);
		}
	}
	ReturnOnFalse(pcFile->ReadSize(&uiNumPoints));
	for (ui = 0; ui < uiNumPoints; ui++)
	{
		psPoint = masPoints.Add();
		ReturnOnFalse(pcFile->ReadFloat(&psPoint->x));
		ReturnOnFalse(pcFile->ReadFloat(&psPoint->y));
	}
	for (ui = 0; ui < uiNumCommands; ui++)
	{
		psCommand = masCommands.Get(ui);
		if ((psCommand->uiNumPoints > 0) && ((psCommand->uiFirstPoint > uiNumPoints) || (psCommand->uiNumPoints > uiNumPoints - psCommand->uiFirstPoint)))
		{
			return gcLogger.Error2(__METHOD__, " Command [", SizeToString(ui), "] names points past the map's [", SizeToString(uiNumPoints), "].", NULL);
		}
	}
	//The cels aren't pointed to yet: the lookup is made when a cel is next added (AddImageCel).
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGeometryMap::Clear(void)
{
	masCommands.ReInit();
	masPoints.ReInit();
	maCels.RemoveAll();
	mcCelIndices.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// A command with only its type and colour set, and its bounds still to be.
//
//////////////////////////////////////////////////////////////////////////
SGeometryCommand* CGeometryMap::AddCommand(EGeometryCommand eType, ARGB32 sColour)
{
	SGeometryCommand*	psCommand;

	psCommand = masCommands.Add();
	psCommand->eType = eType;
	psCommand->sColour = sColour;
	psCommand->sStart.Init(0, 0);
	psCommand->sEnd.Init(0, 0);
	psCommand->fRadius = 0;
	psCommand->fThickness = 0;
	psCommand->eCap = GLC_Butt;
	psCommand->uiFirstPoint = 0;
	psCommand->uiNumPoints = 0;
	psCommand->bClosed = false;
	psCommand->uiCel = 0;
	return psCommand;
}


//////////////////////////////////////////////////////////////////////////
//
// A filled rectangle in map pixels.  An empty rectangle isn't kept.
//
//////////////////////////////////////////////////////////////////////////
void CGeometryMap::AddRectangle(int32 iLeft, int32 iTop, int32 iWidth, int32 iHeight, ARGB32 sColour)
{
	SGeometryCommand*	psCommand;

	if ((iWidth <= 0) || (iHeight <= 0))
	{
		return;
	}
	psCommand = AddCommand(GC_Rectangle, sColour);
	psCommand->cBounds.Init(iLeft, iTop, iLeft + iWidth, iTop + iHeight);
}


//////////////////////////////////////////////////////////////////////////
//
// A rectangle in map pixels filled as a row of dots, which is a dotted
// line: from its left, iDot pixels are filled, the next iGap aren't, and
// so on across it, the last dot cut off at its right.  One with no size, or
// a dot with no width, isn't kept.
//
//////////////////////////////////////////////////////////////////////////
void CGeometryMap::AddDots(int32 iLeft, int32 iTop, int32 iWidth, int32 iHeight, int32 iDot, int32 iGap, ARGB32 sColour)
{
	SGeometryCommand*	psCommand;

	if ((iWidth <= 0) || (iHeight <= 0) || (iDot <= 0) || (iGap < 0))
	{
		return;
	}
	psCommand = AddShape(GC_Dots, 0, 0, 0, 0, sColour);
	psCommand->cBounds.Init(iLeft, iTop, iLeft + iWidth, iTop + iHeight);
	psCommand->sStart.Init(iDot, iGap);
}


//////////////////////////////////////////////////////////////////////////
//
// A line fThickness pixels thick centred on the points from fX0, fY0 to
// fX1, fY1.  A line with no thickness isn't kept, nor is a butt capped line
// with no length.  A square or round capped line with no length is a dot.
//
//////////////////////////////////////////////////////////////////////////
void CGeometryMap::AddLine(float64 fX0, float64 fY0, float64 fX1, float64 fY1, float64 fThickness, ARGB32 sColour, EGeometryLineCap eCap)
{
	SGeometryCommand*	psCommand;
	float64				fExtent;

	if (fThickness <= 0)
	{
		return;
	}
	if ((eCap == GLC_Butt) && (fX0 == fX1) && (fY0 == fY1))
	{
		return;
	}

	//A square cap's corner can be half the thickness out along both axes.
	fExtent = fThickness / 2;
	if (eCap == GLC_Square)
	{
		fExtent *= sqrt(2.0);
	}

	psCommand = AddShape(GC_Line,
						 ((fX0 < fX1) ? fX0 : fX1) - fExtent, ((fY0 < fY1) ? fY0 : fY1) - fExtent,
						 ((fX0 > fX1) ? fX0 : fX1) + fExtent, ((fY0 > fY1) ? fY0 : fY1) + fExtent,
						 sColour);
	psCommand->sStart.Init(fX0, fY0);
	psCommand->sEnd.Init(fX1, fY1);
	psCommand->fThickness = fThickness;
	psCommand->eCap = eCap;
}


//////////////////////////////////////////////////////////////////////////
//
// The outline of a circle, fThickness pixels thick centred on the radius.
// An outline thicker than the circle is wide fills it.
//
//////////////////////////////////////////////////////////////////////////
void CGeometryMap::AddCircle(float64 x, float64 y, float64 fRadius, float64 fThickness, ARGB32 sColour)
{
	SGeometryCommand*	psCommand;
	float64				fOuter;

	if ((fThickness <= 0) || (fRadius < 0))
	{
		return;
	}

	fOuter = fRadius + fThickness / 2;
	psCommand = AddShape(GC_Circle, x - fOuter, y - fOuter, x + fOuter, y + fOuter, sColour);
	psCommand->sStart.Init(x, y);
	psCommand->fRadius = fRadius;
	psCommand->fThickness = fThickness;
}


//////////////////////////////////////////////////////////////////////////
//
// A filled circle, such as the junction where traces meet.
//
//////////////////////////////////////////////////////////////////////////
void CGeometryMap::AddFilledCircle(float64 x, float64 y, float64 fRadius, ARGB32 sColour)
{
	SGeometryCommand*	psCommand;

	if (fRadius <= 0)
	{
		return;
	}

	psCommand = AddShape(GC_FilledCircle, x - fRadius, y - fRadius, x + fRadius, y + fRadius, sColour);
	psCommand->sStart.Init(x, y);
	psCommand->fRadius = fRadius;
}


//////////////////////////////////////////////////////////////////////////
//
// The polygon is filled with the non-zero rule; it may wind either way.
//
//////////////////////////////////////////////////////////////////////////
void CGeometryMap::AddPolygon(SFloat64Vec2* asPoints, size uiNumPoints, ARGB32 sColour)
{
	if (uiNumPoints < 3)
	{
		return;
	}
	AddPointsShape(GC_Polygon, asPoints, uiNumPoints, sColour);
}


//////////////////////////////////////////////////////////////////////////
//
// A closed polyline joins its last point back to its first.
//
//////////////////////////////////////////////////////////////////////////
void CGeometryMap::AddPolyline(SFloat64Vec2* asPoints, size uiNumPoints, bool bClosed, float64 fThickness, ARGB32 sColour)
{
	SGeometryCommand*	psCommand;
	CVectorPath			cPath;
	SFloat64Vec2*		psMinimum;
	SFloat64Vec2*		psMaximum;

	if ((uiNumPoints == 0) || (fThickness <= 0))
	{
		return;
	}

	psCommand = AddPointsShape(GC_Polyline, asPoints, uiNumPoints, sColour);
	psCommand->bClosed = bClosed;
	psCommand->fThickness = fThickness;

	//Mitres reach further than the thickness so the bounds come from the stroke itself.
	cPath.Init();
	AddShapePath(&cPath, psCommand);
	cPath.CalculateBounds();
	if (cPath.HasBounds())
	{
		psMinimum = cPath.GetMinimum();
		psMaximum = cPath.GetMaximum();
		psCommand->cBounds.Init((int32)floor(psMinimum->x + 0.5), (int32)floor(psMinimum->y + 0.5), (int32)ceil(psMaximum->x + 0.5), (int32)ceil(psMaximum->y + 0.5));
	}
	else
	{
		psCommand->cBounds.Init(0, 0, 0, 0);
	}
	cPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Adds a sprite command for the cel pcSprite, premultiplied colours and
// opacity, placed as a sprite map would draw it at x, y in map pixels:
// its image rectangle moved by its top left offset.  BlitSprite blits it
// over what is there.  The map holds the cel (IndexOfCel).
//
//////////////////////////////////////////////////////////////////////////
void CGeometryMap::AddSprite(CImageCel* pcSprite, int32 x, int32 y)
{
	AddCel(GC_Sprite, pcSprite, x, y);
}


//////////////////////////////////////////////////////////////////////////
//
// Adds a tile command for the cel pcTile, placed as AddSprite places a
// sprite.  BlitTile copies it over what is under it, its opacity too if
// it has any.  The map holds the cel (IndexOfCel).
//
//////////////////////////////////////////////////////////////////////////
void CGeometryMap::AddTile(CImageCel* pcTile, int32 x, int32 y)
{
	AddCel(GC_Tile, pcTile, x, y);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SGeometryCommand* CGeometryMap::AddCel(EGeometryCommand eType, CImageCel* pcCel, int32 x, int32 y)
{
	SGeometryCommand*	psCommand;
	CSubImage*			pcSubImage;
	int32				iLeft;
	int32				iTop;

	pcSubImage = pcCel->GetSubImage();
	iLeft = x + pcSubImage->msOffsetTopLeft.x;
	iTop = y + pcSubImage->msOffsetTopLeft.y;

	psCommand = masCommands.Add();
	if (psCommand == NULL)
	{
		gcLogger.Error2(__METHOD__, " Could not add a cel's command: the map's commands could not grow.", NULL);
		return NULL;
	}
	memset(psCommand, 0, sizeof(SGeometryCommand));
	psCommand->eType = eType;
	psCommand->cBounds.Init(iLeft, iTop, iLeft + pcSubImage->GetImageWidth(), iTop + pcSubImage->GetImageHeight());
	psCommand->uiCel = IndexOfCel(pcCel);
	return psCommand;
}


//////////////////////////////////////////////////////////////////////////
//
// The index of the cel in maCels, adding it if it isn't there yet: the
// map holds each cel its sprites and tiles draw, once.
//
//////////////////////////////////////////////////////////////////////////
size CGeometryMap::IndexOfCel(CImageCel* pcCel)
{
	bool	bAdded;

	return AddImageCel(&maCels, &mcCelIndices, pcCel, &bAdded);
}


//////////////////////////////////////////////////////////////////////////
//
// The cel a sprite or tile command draws; NULL for any other command.
//
//////////////////////////////////////////////////////////////////////////
CImageCel* CGeometryMap::GetCel(SGeometryCommand* psCommand)
{
	if ((psCommand->eType != GC_Sprite) && (psCommand->eType != GC_Tile))
	{
		return NULL;
	}
	return maCels.GetPlain(psCommand->uiCel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CGeometryMap::NumCels(void)
{
	return maCels.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// Every pixel any shape touches.  Returns false if there are no shapes.
//
//////////////////////////////////////////////////////////////////////////
bool CGeometryMap::GetBounds(CInt32Rect* pcBounds)
{
	size				i;
	SGeometryCommand*	psCommand;
	bool				bAny;

	bAny = false;
	for (i = 0; i < masCommands.NumElements(); i++)
	{
		psCommand = masCommands.Get(i);
		if (!bAny)
		{
			pcBounds->Init(&psCommand->cBounds);
			bAny = true;
		}
		else
		{
			pcBounds->GrowToContain(&psCommand->cBounds);
		}
	}
	return bAny;
}


//////////////////////////////////////////////////////////////////////////
//
// Appends each field that decides what the shapes draw.  Maps with the
// same key draw the same pixels.  Padding isn't included, nor are
// sprites' pixels (only where their images are).
//
//////////////////////////////////////////////////////////////////////////
static void AppendBytes(CArrayTemplate<uint8>* pauiKey, const void* pvData, size uiSize)
{
	pauiKey->InsertBlockAfterEnd((uint8*)pvData, uiSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGeometryMap::AppendKey(CArrayTemplate<uint8>* pauiKey)
{
	size				i;
	SGeometryCommand*	psCommand;
	uint8				uiType;
	uint8				uiCap;
	uint8				uiClosed;
	uint32				uiNumPoints;
	CImageCel*			pcCel;

	for (i = 0; i < masCommands.NumElements(); i++)
	{
		psCommand = masCommands.Get(i);
		uiType = (uint8)psCommand->eType;
		uiCap = (uint8)psCommand->eCap;
		uiClosed = psCommand->bClosed ? 1 : 0;
		uiNumPoints = (uint32)psCommand->uiNumPoints;
		AppendBytes(pauiKey, &uiType, sizeof(uint8));
		AppendBytes(pauiKey, &psCommand->cBounds.msTopLeft.x, sizeof(int32));
		AppendBytes(pauiKey, &psCommand->cBounds.msTopLeft.y, sizeof(int32));
		AppendBytes(pauiKey, &psCommand->cBounds.msBottomRight.x, sizeof(int32));
		AppendBytes(pauiKey, &psCommand->cBounds.msBottomRight.y, sizeof(int32));
		AppendBytes(pauiKey, &psCommand->sColour, sizeof(ARGB32));
		AppendBytes(pauiKey, &psCommand->sStart.x, sizeof(float64));
		AppendBytes(pauiKey, &psCommand->sStart.y, sizeof(float64));
		AppendBytes(pauiKey, &psCommand->sEnd.x, sizeof(float64));
		AppendBytes(pauiKey, &psCommand->sEnd.y, sizeof(float64));
		AppendBytes(pauiKey, &psCommand->fRadius, sizeof(float64));
		AppendBytes(pauiKey, &psCommand->fThickness, sizeof(float64));
		AppendBytes(pauiKey, &uiCap, sizeof(uint8));
		AppendBytes(pauiKey, &uiClosed, sizeof(uint8));
		pcCel = GetCel(psCommand);
		AppendBytes(pauiKey, &pcCel, sizeof(CImageCel*));
		AppendBytes(pauiKey, &uiNumPoints, sizeof(uint32));
		if (psCommand->uiNumPoints > 0)
		{
			AppendBytes(pauiKey, masPoints.Get(psCommand->uiFirstPoint), psCommand->uiNumPoints * sizeof(SFloat64Vec2));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SGeometryCommand* CGeometryMap::AddPointsShape(EGeometryCommand eType, SFloat64Vec2* asPoints, size uiNumPoints, ARGB32 sColour)
{
	SGeometryCommand*	psCommand;
	size				uiFirstPoint;
	size				i;
	float64				fLeft;
	float64				fTop;
	float64				fRight;
	float64				fBottom;

	fLeft = asPoints[0].x;
	fRight = asPoints[0].x;
	fTop = asPoints[0].y;
	fBottom = asPoints[0].y;
	for (i = 1; i < uiNumPoints; i++)
	{
		fLeft = (asPoints[i].x < fLeft) ? asPoints[i].x : fLeft;
		fRight = (asPoints[i].x > fRight) ? asPoints[i].x : fRight;
		fTop = (asPoints[i].y < fTop) ? asPoints[i].y : fTop;
		fBottom = (asPoints[i].y > fBottom) ? asPoints[i].y : fBottom;
	}

	uiFirstPoint = masPoints.NumElements();
	masPoints.InsertBlockAfterEnd(asPoints, uiNumPoints);

	psCommand = AddShape(eType, fLeft, fTop, fRight, fBottom, sColour);
	psCommand->uiFirstPoint = uiFirstPoint;
	psCommand->uiNumPoints = uiNumPoints;
	return psCommand;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec2* CGeometryMap::GetPoint(size uiIndex)
{
	return masPoints.Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// A shape reaching from fLeft, fTop to fRight, fBottom in pixel centre
// points.  The bounds hold the pixels it touches.
//
//////////////////////////////////////////////////////////////////////////
SGeometryCommand* CGeometryMap::AddShape(EGeometryCommand eType, float64 fLeft, float64 fTop, float64 fRight, float64 fBottom, ARGB32 sColour)
{
	SGeometryCommand*	psCommand;

	psCommand = AddCommand(eType, sColour);
	psCommand->cBounds.Init((int32)floor(fLeft + 0.5), (int32)floor(fTop + 0.5), (int32)ceil(fRight + 0.5), (int32)ceil(fBottom + 0.5));
	return psCommand;
}


//////////////////////////////////////////////////////////////////////////
//
// Draws the part of each shape inside pcViewportRect (in map pixels, right
// and bottom exclusive), and pcClip if it isn't NULL, onto the viewport,
// the viewport rectangle's top left at the viewport's top left.
//
//////////////////////////////////////////////////////////////////////////
bool CGeometryMap::BlitClipped(CInt32Rect* pcViewportRect, CInt32Rect* pcClip, bool bEnsureBlitters)
{
	SGeometryPixels			sPixels;
	CVectorRasteriser		cRasteriser;
	bool					bResult;
	size					i;
	SGeometryCommand*		psCommand;
	int32					iLeft;
	int32					iTop;
	int32					iRight;
	int32					iBottom;
	CInt32Rect				cDraw;
	CInt32Rect				cBounds;
	CInt32Rect				cPart;
	size					uiNumElements;

	if (mpViewport.IsNull() || (masCommands.NumElements() == 0))
	{
		return true;
	}

	//The viewport image clips too.  cDraw is in map pixels, cBounds the same in the viewport's.
	cDraw.Init(pcViewportRect->msTopLeft.x, pcViewportRect->msTopLeft.y, pcViewportRect->msTopLeft.x + (int32)mpViewport->GetWidth(), pcViewportRect->msTopLeft.y + (int32)mpViewport->GetHeight());
	cDraw.ClipTo(pcViewportRect);
	if (pcClip)
	{
		cDraw.ClipTo(pcClip);
	}
	if ((cDraw.GetWidth() <= 0) || (cDraw.GetHeight() <= 0))
	{
		return true;
	}
	cBounds.Init(cDraw.msTopLeft.x - pcViewportRect->msTopLeft.x, cDraw.msTopLeft.y - pcViewportRect->msTopLeft.y, cDraw.msBottomRight.x - pcViewportRect->msTopLeft.x, cDraw.msBottomRight.y - pcViewportRect->msTopLeft.y);

	InitPixels(&sPixels);
	cRasteriser.Init();

	bResult = true;
	uiNumElements = masCommands.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		psCommand = masCommands.Get(i);
		iLeft = (psCommand->cBounds.msTopLeft.x > cDraw.msTopLeft.x) ? psCommand->cBounds.msTopLeft.x : cDraw.msTopLeft.x;
		iTop = (psCommand->cBounds.msTopLeft.y > cDraw.msTopLeft.y) ? psCommand->cBounds.msTopLeft.y : cDraw.msTopLeft.y;
		iRight = (psCommand->cBounds.msBottomRight.x < cDraw.msBottomRight.x) ? psCommand->cBounds.msBottomRight.x : cDraw.msBottomRight.x;
		iBottom = (psCommand->cBounds.msBottomRight.y < cDraw.msBottomRight.y) ? psCommand->cBounds.msBottomRight.y : cDraw.msBottomRight.y;
		if ((iLeft < iRight) && (iTop < iBottom))
		{
			if (psCommand->eType == GC_Sprite)
			{
				bResult &= BlitSprite(&sPixels, psCommand, iLeft, iTop, iRight, iBottom, pcViewportRect);
			}
			else if (psCommand->eType == GC_Tile)
			{
				bResult &= BlitTile(&sPixels, psCommand, iLeft, iTop, iRight, iBottom, pcViewportRect);
			}
			else if (psCommand->eType == GC_Rectangle)
			{
				FillRectangle(&sPixels,
							  iLeft - pcViewportRect->msTopLeft.x, iTop - pcViewportRect->msTopLeft.y,
							  iRight - pcViewportRect->msTopLeft.x, iBottom - pcViewportRect->msTopLeft.y,
							  psCommand->sColour);
			}
			else if (psCommand->eType == GC_Dots)
			{
				cPart.Init(iLeft, iTop, iRight, iBottom);
				FillDots(&sPixels, psCommand, &cPart, pcViewportRect->msTopLeft);
			}
			else
			{
				bResult &= FillShape(&sPixels, &cRasteriser, psCommand, pcViewportRect, &cBounds);
			}
		}
	}

	cRasteriser.Kill();
	KillPixels(&sPixels);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The offset of a channel in each pixel if it is a byte that starts on a
// byte.
//
//////////////////////////////////////////////////////////////////////////
static bool GetByteChannelOffset(CImage* pcImage, size iChannel, size* puiOffset)
{
	CChannel*	pcChannel;

	pcChannel = pcImage->GetChannel(iChannel);
	if ((pcChannel == NULL) || (pcChannel->eType != PT_uint8) || !pcChannel->Is8BitAligned())
	{
		return false;
	}
	*puiOffset = pcChannel->miByteOffset;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Blending through an accessor costs two virtual calls and a copy a pixel,
// which is most of filling a large rectangle, so the pixels are blended in
// place when their colours are bytes.
//
//////////////////////////////////////////////////////////////////////////
void CGeometryMap::InitPixels(SGeometryPixels* psPixels)
{
	CImageAccessorCreator	cCreator;
	bool					bDirect;

	psPixels->pcAccessor = NULL;
	psPixels->bOpacity = mpViewport->HasChannel(IMAGE_OPACITY);
	psPixels->puiData = (uint8*)mpViewport->GetData();
	psPixels->uiPixelStride = mpViewport->GetPixelByteStride();
	psPixels->uiRowStride = psPixels->uiPixelStride * mpViewport->GetWidth();
	psPixels->uiOpacity = 0;

	bDirect = (psPixels->puiData != NULL) && (mpViewport->GetPixelBitStride() == psPixels->uiPixelStride * 8);
	bDirect = bDirect && GetByteChannelOffset(&mpViewport, IMAGE_DIFFUSE_RED, &psPixels->uiRed);
	bDirect = bDirect && GetByteChannelOffset(&mpViewport, IMAGE_DIFFUSE_GREEN, &psPixels->uiGreen);
	bDirect = bDirect && GetByteChannelOffset(&mpViewport, IMAGE_DIFFUSE_BLUE, &psPixels->uiBlue);
	if (psPixels->bOpacity)
	{
		bDirect = bDirect && GetByteChannelOffset(&mpViewport, IMAGE_OPACITY, &psPixels->uiOpacity);
	}
	if (bDirect)
	{
		return;
	}

	cCreator.Init(&mpViewport);
	if (psPixels->bOpacity)
	{
		cCreator.AddAccess(IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, IMAGE_OPACITY, PT_uint8);
	}
	else
	{
		cCreator.AddAccess(IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, PT_uint8);
	}
	psPixels->pcAccessor = cCreator.CreateAndKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGeometryMap::KillPixels(SGeometryPixels* psPixels)
{
	if (psPixels->pcAccessor)
	{
		psPixels->pcAccessor->Kill();
		psPixels->pcAccessor = NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Rasterises a command's shape (a line, a circle, a filled circle, a
// polygon or a polyline) and blends its colour by the coverage onto the
// viewport, inside pcBounds (viewport pixels).
//
//////////////////////////////////////////////////////////////////////////
bool CGeometryMap::FillShape(SGeometryPixels* psPixels, CVectorRasteriser* pcRasteriser, SGeometryCommand* psCommand, CInt32Rect* pcViewportRect, CInt32Rect* pcBounds)
{
	CVectorPath		cPath;
	SFloat64Vec2	sOrigin;
	int				iLeft;
	int				iTop;
	int				iRight;
	int				iBottom;
	size			x;
	size			y;
	uint8*			puiCoverage;
	size			uiAlpha;
	size			uiCoverage;

	cPath.Init();
	AddShapePath(&cPath, psCommand);
	cPath.CalculateBounds();

	//Pixel centres are whole numbers so a pixel's edges are half a pixel either side.
	sOrigin.Init(pcViewportRect->msTopLeft.x - 0.5, pcViewportRect->msTopLeft.y - 0.5);
	pcRasteriser->SetTransform(&sOrigin, 1, false);
	if (!pcRasteriser->GetPixelBounds(&cPath, &iLeft, &iTop, &iRight, &iBottom))
	{
		cPath.Kill();
		return true;
	}
	iLeft = (iLeft < pcBounds->msTopLeft.x) ? pcBounds->msTopLeft.x : iLeft;
	iTop = (iTop < pcBounds->msTopLeft.y) ? pcBounds->msTopLeft.y : iTop;
	iRight = (iRight > pcBounds->msBottomRight.x) ? pcBounds->msBottomRight.x : iRight;
	iBottom = (iBottom > pcBounds->msBottomRight.y) ? pcBounds->msBottomRight.y : iBottom;
	if ((iRight <= iLeft) || (iBottom <= iTop))
	{
		cPath.Kill();
		return true;
	}

	if (!pcRasteriser->Rasterise(&cPath, iLeft, iTop, iRight - iLeft, iBottom - iTop))
	{
		cPath.Kill();
		return gcLogger.Error2(__METHOD__, " Could not rasterise shape.", NULL);
	}
	cPath.Kill();

	uiAlpha = Get8BitAlphaColour(psCommand->sColour);
	puiCoverage = pcRasteriser->GetCoverage();
	for (y = 0; y < (size)pcRasteriser->GetHeight(); y++)
	{
		for (x = 0; x < (size)pcRasteriser->GetWidth(); x++)
		{
			uiCoverage = puiCoverage[(lsize)y * pcRasteriser->GetWidth() + x];
			if (uiCoverage > 0)
			{
				BlendPixel(psPixels, pcRasteriser->GetLeft() + (int)x, pcRasteriser->GetTop() + (int)y, psCommand->sColour, (uiAlpha * uiCoverage + 127) / 255);
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The outline of a command's shape (a line, a circle, a filled circle, a
// polygon or a polyline) in map pixels, y down.
//
//////////////////////////////////////////////////////////////////////////
void CGeometryMap::AddShapePath(CVectorPath* pcPath, SGeometryCommand* psCommand)
{
	SFloat64Vec2	asEnds[2];
	EVectorCap		eCap;
	float64			fHalf;

	fHalf = psCommand->fThickness / 2;
	if (psCommand->eType == GC_FilledCircle)
	{
		pcPath->AddCircle(&psCommand->sStart, psCommand->fRadius, false);
	}
	else if (psCommand->eType == GC_Circle)
	{
		AddVectorRing(pcPath, &psCommand->sStart, psCommand->fRadius + fHalf, psCommand->fRadius - fHalf, 0, 360);
	}
	else if (psCommand->eType == GC_Polygon)
	{
		pcPath->AddPolygon(masPoints.Get(psCommand->uiFirstPoint), psCommand->uiNumPoints, false);
	}
	else if (psCommand->eType == GC_Polyline)
	{
		//Mitred, and square capped when open.  A polyline that goes nowhere is a square dot.
		AddVectorPolylineStroke(pcPath, masPoints.Get(psCommand->uiFirstPoint), psCommand->uiNumPoints, psCommand->bClosed, fHalf, VC_Square, VJ_Mitre);
	}
	else if (psCommand->eType == GC_Line)
	{
		//A square or round capped line with no length is a dot (a butt capped one isn't kept).
		eCap = VC_Square;
		if (psCommand->eCap == GLC_Round)
		{
			eCap = VC_Round;
		}
		else if (psCommand->eCap == GLC_Butt)
		{
			eCap = VC_Butt;
		}
		asEnds[0] = psCommand->sStart;
		asEnds[1] = psCommand->sEnd;
		AddVectorPolylineStroke(pcPath, asEnds, 2, false, fHalf, eCap, VJ_Mitre);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Blends the colour over each pixel as a translucent cel's pixel is
// blended (see BlendRGBByteAlphaByte and BlendAlphaByte): the colour by
// lerping with the alpha and the opacity, if there is one, by over.  An
// opaque colour blended in place is just written; the blend would give
// the same bytes.
//
//////////////////////////////////////////////////////////////////////////
void CGeometryMap::FillRectangle(SGeometryPixels* psPixels, int32 iLeft, int32 iTop, int32 iRight, int32 iBottom, ARGB32 sColour)
{
	size	uiAlpha;
	size	x;
	size	y;
	uint8*	puiRow;
	uint8*	puiPixel;
	uint8	uiRed;
	uint8	uiGreen;
	uint8	uiBlue;

	uiAlpha = Get8BitAlphaColour(sColour);
	if (psPixels->pcAccessor || (uiAlpha != 255))
	{
		for (y = (size)iTop; y < (size)iBottom; y++)
		{
			for (x = (size)iLeft; x < (size)iRight; x++)
			{
				BlendPixel(psPixels, (int32)x, (int32)y, sColour, uiAlpha);
			}
		}
		return;
	}

	uiRed = Get8BitRedColour(sColour);
	uiGreen = Get8BitGreenColour(sColour);
	uiBlue = Get8BitBlueColour(sColour);
	puiRow = psPixels->puiData + (lsize)iTop * psPixels->uiRowStride + (size)iLeft * psPixels->uiPixelStride;
	for (y = (size)iTop; y < (size)iBottom; y++)
	{
		puiPixel = puiRow;
		for (x = (size)iLeft; x < (size)iRight; x++)
		{
			puiPixel[psPixels->uiRed] = uiRed;
			puiPixel[psPixels->uiGreen] = uiGreen;
			puiPixel[psPixels->uiBlue] = uiBlue;
			if (psPixels->bOpacity)
			{
				puiPixel[psPixels->uiOpacity] = 255;
			}
			puiPixel += psPixels->uiPixelStride;
		}
		puiRow += psPixels->uiRowStride;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The part of a row of dots that is in pcPart, map pixels inside the row
// and the viewport, whose top left is map pixel sViewport: each of the
// row's dots that reaches in there is a rectangle filled (FillRectangle).
// The dots are counted from the row's left, so they are where they would
// be with the whole row drawn.
//
//////////////////////////////////////////////////////////////////////////
void CGeometryMap::FillDots(SGeometryPixels* psPixels, SGeometryCommand* psCommand, CInt32Rect* pcPart, SInt32Vec2 sViewport)
{
	int32	iDot;
	int32	iPeriod;
	int32	iLeft;
	int32	iRight;
	int32	iStart;
	int32	iEnd;

	iDot = (int32)psCommand->sStart.x;
	iPeriod = iDot + (int32)psCommand->sStart.y;
	iLeft = pcPart->msTopLeft.x;
	iRight = pcPart->msBottomRight.x;
	iStart = psCommand->cBounds.msTopLeft.x + ((iLeft - psCommand->cBounds.msTopLeft.x) / iPeriod) * iPeriod;
	for (; iStart < iRight; iStart += iPeriod)
	{
		iEnd = (iStart + iDot < iRight) ? iStart + iDot : iRight;
		if (iEnd > iLeft)
		{
			FillRectangle(psPixels,
						  ((iStart > iLeft) ? iStart : iLeft) - sViewport.x, pcPart->msTopLeft.y - sViewport.y,
						  iEnd - sViewport.x, pcPart->msBottomRight.y - sViewport.y,
						  psCommand->sColour);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Blends the colour over the pixel by uiAlpha rather than the colour's own
// alpha, so a partly covered pixel of a shape gets less of it.
//
//////////////////////////////////////////////////////////////////////////
void CGeometryMap::BlendPixel(SGeometryPixels* psPixels, int32 x, int32 y, ARGB32 sColour, size uiAlpha)
{
	uint8	auiPixel[4];
	uint8*	puiPixel;

	if (psPixels->pcAccessor == NULL)
	{
		puiPixel = psPixels->puiData + (lsize)y * psPixels->uiRowStride + (size)x * psPixels->uiPixelStride;
		puiPixel[psPixels->uiRed] = BlendLerpByte(puiPixel[psPixels->uiRed], Get8BitRedColour(sColour), uiAlpha);
		puiPixel[psPixels->uiGreen] = BlendLerpByte(puiPixel[psPixels->uiGreen], Get8BitGreenColour(sColour), uiAlpha);
		puiPixel[psPixels->uiBlue] = BlendLerpByte(puiPixel[psPixels->uiBlue], Get8BitBlueColour(sColour), uiAlpha);
		if (psPixels->bOpacity)
		{
			puiPixel[psPixels->uiOpacity] = BlendOverByte(puiPixel[psPixels->uiOpacity], uiAlpha);
		}
		return;
	}

	psPixels->pcAccessor->Get(x, y, auiPixel);
	auiPixel[0] = BlendLerpByte(auiPixel[0], Get8BitRedColour(sColour), uiAlpha);
	auiPixel[1] = BlendLerpByte(auiPixel[1], Get8BitGreenColour(sColour), uiAlpha);
	auiPixel[2] = BlendLerpByte(auiPixel[2], Get8BitBlueColour(sColour), uiAlpha);
	if (psPixels->bOpacity)
	{
		auiPixel[3] = BlendOverByte(auiPixel[3], uiAlpha);
	}
	psPixels->pcAccessor->Set(x, y, auiPixel);
}


//////////////////////////////////////////////////////////////////////////
//
// Blits the part of the command's sprite in iLeft to iRight by iTop to
// iBottom, map pixels clipped to the viewport, over the viewport: its
// premultiplied colours over what is there and, where the viewport has
// opacity, its opacity over the viewport's.  The sprite's pixels are its
// cel's rectangle of its source image.  Returns false, logged, if that
// image has no pixels or its colours or opacity aren't bytes.
//
//////////////////////////////////////////////////////////////////////////
bool CGeometryMap::BlitSprite(SGeometryPixels* psPixels, SGeometryCommand* psCommand, int32 iLeft, int32 iTop, int32 iRight, int32 iBottom, CInt32Rect* pcViewportRect)
{
	CImageCel*	pcCel;
	CImage*		pcSprite;
	CInt32Rect	cSource;
	uint8*		puiSpriteData;
	size		uiSpriteStride;
	lsize		uiSpriteRowStride;
	size		uiRed;
	size		uiGreen;
	size		uiBlue;
	size		uiOpacity;
	int32		x;
	int32		y;
	uint8*		puiSource;
	uint8*		puiDest;
	uint8		auiPixel[4];
	size		uiAlpha;
	size		uiInverse;

	pcCel = GetCel(psCommand);
	pcSprite = &pcCel->GetSourceImage();
	pcCel->GetSubImage()->GetImageSourceBounds(&cSource);
	puiSpriteData = (uint8*)pcSprite->GetData();
	if ((puiSpriteData == NULL) ||
		!GetByteChannelOffset(pcSprite, IMAGE_DIFFUSE_RED, &uiRed) || !GetByteChannelOffset(pcSprite, IMAGE_DIFFUSE_GREEN, &uiGreen) ||
		!GetByteChannelOffset(pcSprite, IMAGE_DIFFUSE_BLUE, &uiBlue) || !GetByteChannelOffset(pcSprite, IMAGE_OPACITY, &uiOpacity))
	{
		return gcLogger.Error2(__METHOD__, " The sprite's image has no pixels, or its colours and opacity aren't bytes: it can't be drawn.", NULL);
	}
	uiSpriteStride = pcSprite->GetPixelByteStride();
	uiSpriteRowStride = uiSpriteStride * pcSprite->GetWidth();

	for (y = iTop; y < iBottom; y++)
	{
		puiSource = puiSpriteData + (lsize)(cSource.msTopLeft.y + y - psCommand->cBounds.msTopLeft.y) * uiSpriteRowStride + (size)(cSource.msTopLeft.x + iLeft - psCommand->cBounds.msTopLeft.x) * uiSpriteStride;
		for (x = iLeft; x < iRight; x++, puiSource += uiSpriteStride)
		{
			uiAlpha = puiSource[uiOpacity];
			if (uiAlpha == 0)
			{
				continue;
			}
			uiInverse = 255 - uiAlpha;

			if (psPixels->pcAccessor == NULL)
			{
				puiDest = psPixels->puiData + (lsize)(y - pcViewportRect->msTopLeft.y) * psPixels->uiRowStride + (size)(x - pcViewportRect->msTopLeft.x) * psPixels->uiPixelStride;
				puiDest[psPixels->uiRed] = BlendPremultipliedByte(puiSource[uiRed], puiDest[psPixels->uiRed], uiInverse);
				puiDest[psPixels->uiGreen] = BlendPremultipliedByte(puiSource[uiGreen], puiDest[psPixels->uiGreen], uiInverse);
				puiDest[psPixels->uiBlue] = BlendPremultipliedByte(puiSource[uiBlue], puiDest[psPixels->uiBlue], uiInverse);
				if (psPixels->bOpacity)
				{
					puiDest[psPixels->uiOpacity] = BlendPremultipliedByte(uiAlpha, puiDest[psPixels->uiOpacity], uiInverse);
				}
				continue;
			}

			psPixels->pcAccessor->Get(x - pcViewportRect->msTopLeft.x, y - pcViewportRect->msTopLeft.y, auiPixel);
			auiPixel[0] = BlendPremultipliedByte(puiSource[uiRed], auiPixel[0], uiInverse);
			auiPixel[1] = BlendPremultipliedByte(puiSource[uiGreen], auiPixel[1], uiInverse);
			auiPixel[2] = BlendPremultipliedByte(puiSource[uiBlue], auiPixel[2], uiInverse);
			if (psPixels->bOpacity)
			{
				auiPixel[3] = BlendPremultipliedByte(uiAlpha, auiPixel[3], uiInverse);
			}
			psPixels->pcAccessor->Set(x - pcViewportRect->msTopLeft.x, y - pcViewportRect->msTopLeft.y, auiPixel);
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Copies the part of the command's tile in iLeft to iRight by iTop to
// iBottom, map pixels clipped to the viewport.  Laid out as the viewport
// is, each row is one copy; otherwise each pixel's colours (and opacity,
// 255 if the tile has none) are copied.  Returns false, logged, if the
// tile's image has no pixels or its colours aren't bytes.
//
//////////////////////////////////////////////////////////////////////////
bool CGeometryMap::BlitTile(SGeometryPixels* psPixels, SGeometryCommand* psCommand, int32 iLeft, int32 iTop, int32 iRight, int32 iBottom, CInt32Rect* pcViewportRect)
{
	CImageCel*	pcCel;
	CImage*		pcTile;
	CInt32Rect	cSource;
	uint8*		puiTileData;
	size		uiTileStride;
	lsize		uiTileRowStride;
	size		uiRed;
	size		uiGreen;
	size		uiBlue;
	size		uiOpacity;
	bool		bOpacity;
	int32		x;
	int32		y;
	uint8*		puiSource;
	uint8*		puiDest;
	uint8		auiPixel[4];
	size		uiRowBytes;

	pcCel = GetCel(psCommand);
	pcTile = &pcCel->GetSourceImage();
	pcCel->GetSubImage()->GetImageSourceBounds(&cSource);
	puiTileData = (uint8*)pcTile->GetData();
	if ((puiTileData == NULL) ||
		!GetByteChannelOffset(pcTile, IMAGE_DIFFUSE_RED, &uiRed) || !GetByteChannelOffset(pcTile, IMAGE_DIFFUSE_GREEN, &uiGreen) ||
		!GetByteChannelOffset(pcTile, IMAGE_DIFFUSE_BLUE, &uiBlue))
	{
		return gcLogger.Error2(__METHOD__, " The tile's image has no pixels, or its colours aren't bytes: it can't be drawn.", NULL);
	}
	bOpacity = GetByteChannelOffset(pcTile, IMAGE_OPACITY, &uiOpacity);
	uiTileStride = pcTile->GetPixelByteStride();
	uiTileRowStride = uiTileStride * pcTile->GetWidth();

	//Laid out as the viewport: whole rows.
	if ((psPixels->pcAccessor == NULL) && (uiTileStride == psPixels->uiPixelStride) &&
		(uiRed == psPixels->uiRed) && (uiGreen == psPixels->uiGreen) && (uiBlue == psPixels->uiBlue) &&
		(bOpacity == psPixels->bOpacity) && (!bOpacity || (uiOpacity == psPixels->uiOpacity)))
	{
		uiRowBytes = (size)(iRight - iLeft) * uiTileStride;
		for (y = iTop; y < iBottom; y++)
		{
			puiSource = puiTileData + (lsize)(cSource.msTopLeft.y + y - psCommand->cBounds.msTopLeft.y) * uiTileRowStride + (size)(cSource.msTopLeft.x + iLeft - psCommand->cBounds.msTopLeft.x) * uiTileStride;
			puiDest = psPixels->puiData + (lsize)(y - pcViewportRect->msTopLeft.y) * psPixels->uiRowStride + (size)(iLeft - pcViewportRect->msTopLeft.x) * psPixels->uiPixelStride;
			memcpy(puiDest, puiSource, uiRowBytes);
		}
		return true;
	}

	for (y = iTop; y < iBottom; y++)
	{
		puiSource = puiTileData + (lsize)(cSource.msTopLeft.y + y - psCommand->cBounds.msTopLeft.y) * uiTileRowStride + (size)(cSource.msTopLeft.x + iLeft - psCommand->cBounds.msTopLeft.x) * uiTileStride;
		for (x = iLeft; x < iRight; x++, puiSource += uiTileStride)
		{
			auiPixel[0] = puiSource[uiRed];
			auiPixel[1] = puiSource[uiGreen];
			auiPixel[2] = puiSource[uiBlue];
			auiPixel[3] = bOpacity ? puiSource[uiOpacity] : 255;
			if (psPixels->pcAccessor == NULL)
			{
				puiDest = psPixels->puiData + (lsize)(y - pcViewportRect->msTopLeft.y) * psPixels->uiRowStride + (size)(x - pcViewportRect->msTopLeft.x) * psPixels->uiPixelStride;
				puiDest[psPixels->uiRed] = auiPixel[0];
				puiDest[psPixels->uiGreen] = auiPixel[1];
				puiDest[psPixels->uiBlue] = auiPixel[2];
				if (psPixels->bOpacity)
				{
					puiDest[psPixels->uiOpacity] = auiPixel[3];
				}
			}
			else
			{
				psPixels->pcAccessor->Set(x - pcViewportRect->msTopLeft.x, y - pcViewportRect->msTopLeft.y, auiPixel);
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGeometryMap::SetViewport(Ptr<CImage> pViewport)
{
	mpViewport = pViewport;
}


Ptr<CImage> CGeometryMap::GetViewport(void) const { return mpViewport; }
size CGeometryMap::NumCommands(void) const { return masCommands.NumElements(); }
SGeometryCommand* CGeometryMap::GetCommand(size uiIndex) { return masCommands.Get(uiIndex); }

