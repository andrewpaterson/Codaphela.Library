#include <string.h>
#include "BaseLib/Logger.h"
#include "ImageAccessorCreator.h"
#include "ColourBlend.h"
#include "ImageDraw.h"
#include "ImageCelBlitterCache.h"
#include "VectorShapes.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageDraw::Init(CImage* pcImage)
{
	CImageColourRGB	cColour;

	mpcImage = pcImage;
	mpcAccessor = NULL;
	mpcBlendAccessor = NULL;

	cColour.Init(1.0f, 1.0f, 1.0f);
	SetColour(&cColour);
	cColour.Kill();

	mcRasteriser.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageDraw::Kill(void)
{
	if (mpcAccessor)
	{
		mpcAccessor->Kill();
		mpcAccessor = NULL;
	}
	if (mpcBlendAccessor)
	{
		mpcBlendAccessor->Kill();
		mpcBlendAccessor = NULL;
	}
	mcRasteriser.Kill();
	mpcImage = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageDraw::SetColour(CImageColour* pcColour)
{
	if (mpcAccessor)
	{
		mpcAccessor->Kill();
		mpcAccessor = NULL;
	}

	mpcAccessor = CImageAccessorCreator::Create(mpcImage, pcColour);
	mpcAccessor->MakeColour(&msColour, pcColour);

	//A colour without opacity is opaque and one without red, green or blue has none of them.
	mfOpacity = pcColour->GetValue(IMAGE_OPACITY);
	if (IsNotANumber(&mfOpacity))
	{
		mfOpacity = 1.0f;
	}
	mfRed = pcColour->GetValue(IMAGE_DIFFUSE_RED);
	if (IsNotANumber(&mfRed))
	{
		mfRed = 0.0f;
	}
	mfGreen = pcColour->GetValue(IMAGE_DIFFUSE_GREEN);
	if (IsNotANumber(&mfGreen))
	{
		mfGreen = 0.0f;
	}
	mfBlue = pcColour->GetValue(IMAGE_DIFFUSE_BLUE);
	if (IsNotANumber(&mfBlue))
	{
		mfBlue = 0.0f;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The colour as 8 bit alpha, red, green and blue.
//
//////////////////////////////////////////////////////////////////////////
void CImageDraw::SetColour(ARGB32 sColour)
{
	CImageColourARGB	cColour;

	cColour.Init(Get8BitAlphaColour(sColour) / 255.0f, Get8BitRedColour(sColour) / 255.0f, Get8BitGreenColour(sColour) / 255.0f, Get8BitBlueColour(sColour) / 255.0f);
	SetColour(&cColour);
	cColour.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageDraw::DrawPixel(int x, int y)
{
	mpcAccessor->SafeSet(x, y, &msColour);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageDraw::DrawBox(CInt32Rect* pcRetangle, bool bFilled)
{
	DrawBox(pcRetangle->msTopLeft.x, pcRetangle->msTopLeft.y, pcRetangle->msBottomRight.x, pcRetangle->msBottomRight.y, bFilled);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageDraw::DrawBox(int iLeft, int iTop, int iRight, int iBottom, bool bFilled)
{
	if (bFilled)
	{
		FillBox(iLeft, iTop, iRight, iBottom);
	}
	else
	{
		FillBox(iLeft, iTop, iRight, iTop);
		FillBox(iLeft, iBottom, iRight, iBottom);
		FillBox(iLeft, iTop, iLeft, iBottom);
		FillBox(iRight, iTop, iRight, iBottom);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The pixels from iLeft to iRight of the rows iTop to iBottom, both of
// each included, that are on the image.  Where the colour is all of a
// pixel the rows after the first are copies of it.
//
//////////////////////////////////////////////////////////////////////////
void CImageDraw::FillBox(int iLeft, int iTop, int iRight, int iBottom)
{
	int					x;
	int					y;
	size				uiWidth;
	size				uiPixelStride;
	size				uiPixelBytes;
	uint8*				puiFirst;
	uint8*				puiRow;
	CChannelsAccessor*	pcAccessor;

	iLeft = (iLeft < 0) ? 0 : iLeft;
	iTop = (iTop < 0) ? 0 : iTop;
	iRight = (iRight >= (int)mpcImage->GetImageWidth()) ? (int)mpcImage->GetImageWidth() - 1 : iRight;
	iBottom = (iBottom >= (int)mpcImage->GetImageHeight()) ? (int)mpcImage->GetImageHeight() - 1 : iBottom;
	if ((iRight < iLeft) || (iBottom < iTop))
	{
		return;
	}

	pcAccessor = mpcAccessor->GetAccessor();
	if (!pcAccessor->IsContiguous())
	{
		for (y = iTop; y <= iBottom; y++)
		{
			for (x = iLeft; x <= iRight; x++)
			{
				mpcAccessor->Set(x, y, &msColour);
			}
		}
		return;
	}

	uiWidth = (size)(iRight - iLeft + 1);
	uiPixelStride = pcAccessor->GetChannels()->GetByteStride();
	uiPixelBytes = pcAccessor->GetByteSize();
	puiFirst = (uint8*)mpcAccessor->Get(iLeft, iTop);
	FillRow(puiFirst, uiWidth, uiPixelStride, uiPixelBytes);
	for (y = iTop + 1; y <= iBottom; y++)
	{
		puiRow = (uint8*)mpcAccessor->Get(iLeft, y);
		if (uiPixelBytes == uiPixelStride)
		{
			memcpy(puiRow, puiFirst, (lsize)uiWidth * uiPixelStride);
		}
		else
		{
			FillRow(puiRow, uiWidth, uiPixelStride, uiPixelBytes);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// uiWidth pixels from puiRow.  Where the colour is all of a pixel what is
// filled is copied after itself, twice as much each time.
//
//////////////////////////////////////////////////////////////////////////
void CImageDraw::FillRow(uint8* puiRow, size uiWidth, size uiPixelStride, size uiPixelBytes)
{
	size	i;
	size	uiFilled;
	size	uiCopied;

	if (uiPixelBytes != uiPixelStride)
	{
		for (i = 0; i < uiWidth; i++)
		{
			memcpy(puiRow, &msColour, uiPixelBytes);
			puiRow += uiPixelStride;
		}
		return;
	}

	memcpy(puiRow, &msColour, uiPixelBytes);
	for (uiFilled = 1; uiFilled < uiWidth; uiFilled += uiCopied)
	{
		uiCopied = (uiWidth - uiFilled < uiFilled) ? uiWidth - uiFilled : uiFilled;
		memcpy(puiRow + (lsize)uiFilled * uiPixelStride, puiRow, (lsize)uiCopied * uiPixelStride);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageDraw::DrawBox(bool bFilled)
{
	DrawBox(0, 0, mpcImage->GetWidth() - 1, mpcImage->GetHeight() - 1, bFilled);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageDraw::DrawLine(int iX0, int iY0, int iX1, int iY1)
{
	int	dx;
	int	dy;
	int	sx;
	int	sy;
	int	err;

	dx = IntAbs(iX1 - iX0);
	dy = IntAbs(iY1 - iY0);
	sx = (iX0 < iX1) ? 1 : -1;
	sy = (iY0 < iY1) ? 1 : -1;
	err = dx - dy;

	while (true)
	{
		mpcAccessor->SafeSet(iX0, iY0, &msColour);

		if ((iX0 == iX1) && (iY0 == iY1))
		{
			break;
		}

		int e2 = 2 * err;
		if (e2 > -dy)
		{
			err -= dy;
			iX0 += sx;
		}
		if (e2 < dx)
		{
			err += dx;
			iY0 += sy;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Draws the part of a circle iDiameter across between two angles.  The
// whole circle fits in the square with its top left at x, y and sides
// iDiameter long, so its centre is on a pixel corner when iDiameter is even
// and in a pixel's middle when it is odd.  Angles are in degrees, 0 to the
// right and 90 up, and the part drawn goes anticlockwise from iStartAngle
// to iEndAngle.  90 to 180 is the top left quarter and 90 to 270 the left
// half.  An end angle 360 or more past the start draws the whole circle.
// Only the image's pixels are drawn so a circle can be clipped by the
// image's edges.  If bFilled is false only the curved edge is drawn, one
// pixel thick; the straight sides are left open.
//
// The edge is anti-aliased by the exact area of each pixel inside the part
// of the circle (or the one pixel thick ring when not filled); see
// BlendCoverage.
//
//////////////////////////////////////////////////////////////////////////
bool CImageDraw::DrawSemicircle(int x, int y, int iDiameter, int iStartAngle, int iEndAngle, bool bFilled)
{
	int			iSweep;
	float64		fRadius;
	float64		fInnerRadius;

	if (iDiameter <= 0)
	{
		return true;
	}

	iSweep = ((iEndAngle - iStartAngle) % 360 + 360) % 360;
	if ((iEndAngle - iStartAngle) >= 360)
	{
		iSweep = 360;
	}
	else if (iSweep == 0)
	{
		return true;
	}

	fRadius = iDiameter / 2.0;
	fInnerRadius = 0;
	if (!bFilled)
	{
		fInnerRadius = fRadius - 1;
	}
	return DrawRing(x + fRadius, y + fRadius, fRadius, fInnerRadius, iStartAngle, iStartAngle + iSweep);
}


//////////////////////////////////////////////////////////////////////////
//
// Fills pcPath, in pixels from the image's top left with y down.
//
//////////////////////////////////////////////////////////////////////////
bool CImageDraw::DrawPath(CVectorPath* pcPath)
{
	SFloat64Vec2	sOrigin;

	sOrigin.Init(0, 0);
	return DrawPath(pcPath, &sOrigin, 1, false);
}


//////////////////////////////////////////////////////////////////////////
//
// Fills pcPath placed on the image by an origin and a scale; pixel x is
// (x - origin) * scale and pixel y is (origin - y) * scale when y is up or
// (y - origin) * scale when it is down.
//
//////////////////////////////////////////////////////////////////////////
bool CImageDraw::DrawPath(CVectorPath* pcPath, SFloat64Vec2* psOrigin, float64 fPixelsPerUnit, bool bYUp)
{
	int		iLeft;
	int		iTop;
	int		iRight;
	int		iBottom;

	if (!mpcImage->HasChannel(IMAGE_OPACITY))
	{
		return gcLogger.Error2(__METHOD__, " Cannot draw an anti-aliased shape on an image without an opacity channel.", NULL);
	}

	pcPath->CalculateBounds();
	mcRasteriser.SetTransform(psOrigin, fPixelsPerUnit, bYUp);
	if (!mcRasteriser.GetPixelBounds(pcPath, &iLeft, &iTop, &iRight, &iBottom))
	{
		return true;
	}
	if (iLeft < 0)
	{
		iLeft = 0;
	}
	if (iTop < 0)
	{
		iTop = 0;
	}
	if (iRight > (int)mpcImage->GetWidth())
	{
		iRight = (int)mpcImage->GetWidth();
	}
	if (iBottom > (int)mpcImage->GetHeight())
	{
		iBottom = (int)mpcImage->GetHeight();
	}
	if ((iRight <= iLeft) || (iBottom <= iTop))
	{
		return true;
	}

	if (!mcRasteriser.Rasterise(pcPath, iLeft, iTop, iRight - iLeft, iBottom - iTop))
	{
		return gcLogger.Error2(__METHOD__, " Could not rasterise path.", NULL);
	}
	return BlendCoverage();
}


//////////////////////////////////////////////////////////////////////////
//
// Fills pcPath made with y up around 0, 0 with that point at pixel x, y.
//
//////////////////////////////////////////////////////////////////////////
bool CImageDraw::DrawCentredPath(CVectorPath* pcPath, float64 x, float64 y)
{
	SFloat64Vec2	sOrigin;

	sOrigin.Init(-x, y);
	return DrawPath(pcPath, &sOrigin, 1, true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageDraw::DrawCircle(float64 x, float64 y, float64 fRadius)
{
	return DrawSector(x, y, fRadius, 0, 360);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageDraw::DrawSector(float64 x, float64 y, float64 fRadius, float64 fStartAngle, float64 fEndAngle)
{
	return DrawRing(x, y, fRadius, 0, fStartAngle, fEndAngle);
}


//////////////////////////////////////////////////////////////////////////
//
// The part of a ring between two radii from the start angle anticlockwise
// to the end angle.  No inner radius is a sector of a circle and an end 360
// or more past the start is all the way round.
//
//////////////////////////////////////////////////////////////////////////
bool CImageDraw::DrawRing(float64 x, float64 y, float64 fOuterRadius, float64 fInnerRadius, float64 fStartAngle, float64 fEndAngle)
{
	CVectorPath		cPath;
	SFloat64Vec2	sCentre;
	bool			bResult;

	cPath.Init();
	sCentre.Init(0, 0);
	AddVectorRing(&cPath, &sCentre, fOuterRadius, fInnerRadius, fStartAngle, fEndAngle);
	bResult = DrawCentredPath(&cPath, x, y);
	cPath.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A line fWidth wide from fX0, fY0 to fX1, fY1 with round ends.
//
//////////////////////////////////////////////////////////////////////////
bool CImageDraw::DrawStroke(float64 fX0, float64 fY0, float64 fX1, float64 fY1, float64 fWidth)
{
	CVectorPath		cPath;
	SFloat64Vec2	sStart;
	SFloat64Vec2	sEnd;
	bool			bResult;

	cPath.Init();
	sStart.Init(fX0, fY0);
	sEnd.Init(fX1, fY1);
	AddVectorStroke(&cPath, &sStart, &sEnd, fWidth / 2);
	bResult = DrawPath(&cPath);
	cPath.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A line fWidth wide through the points, one path, so where its pieces
// overlap it is blended once (see AddVectorPolylineStroke).
//
//////////////////////////////////////////////////////////////////////////
bool CImageDraw::DrawPolyline(SFloat64Vec2* asPoints, size uiNumPoints, bool bClosed, float64 fWidth, EVectorCap eCap, EVectorJoin eJoin)
{
	CVectorPath		cPath;
	bool			bResult;

	cPath.Init();
	AddVectorPolylineStroke(&cPath, asPoints, uiNumPoints, bClosed, fWidth / 2, eCap, eJoin);
	bResult = DrawPath(&cPath);
	cPath.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageDraw::DrawPolygon(SFloat64Vec2* asPoints, size uiNumPoints)
{
	CVectorPath		cPath;
	bool			bResult;

	cPath.Init();
	cPath.AddPolygon(asPoints, uiNumPoints, false);
	bResult = DrawPath(&cPath);
	cPath.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageDraw::DrawRectangle(float64 fLeft, float64 fTop, float64 fRight, float64 fBottom)
{
	return DrawRoundedRectangle(fLeft, fTop, fRight, fBottom, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// A rectangle with quarter circle corners fRadius across; the radius is
// limited to half the shorter side.
//
//////////////////////////////////////////////////////////////////////////
bool CImageDraw::DrawRoundedRectangle(float64 fLeft, float64 fTop, float64 fRight, float64 fBottom, float64 fRadius)
{
	return DrawRoundedRectangle(fLeft, fTop, fRight, fBottom, fRadius, fRadius);
}


//////////////////////////////////////////////////////////////////////////
//
// The top corners are fTopRadius round and the bottom ones fBottomRadius,
// limited as AddVectorRoundedRectangle limits them.
//
//////////////////////////////////////////////////////////////////////////
bool CImageDraw::DrawRoundedRectangle(float64 fLeft, float64 fTop, float64 fRight, float64 fBottom, float64 fTopRadius, float64 fBottomRadius)
{
	CVectorPath		cPath;
	SFloat64Vec2	sMinimum;
	SFloat64Vec2	sMaximum;
	bool			bResult;

	if ((fRight <= fLeft) || (fBottom <= fTop))
	{
		return true;
	}
	cPath.Init();
	sMinimum.Init(fLeft, fTop);
	sMaximum.Init(fRight, fBottom);
	AddVectorRoundedRectangle(&cPath, &sMinimum, &sMaximum, fTopRadius, fBottomRadius);
	bResult = DrawPath(&cPath);
	cPath.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Blends the colour over the rasteriser's pixels.  A pixel's opacity is
// the colour's opacity times the part of the pixel covered.  Its colour is
// not multiplied by its opacity.  The image must have opacity, red, green
// and blue channels.  A pixel is blended over the one already there, so
// pieces drawn one on top of another (a border then the face inside it)
// mix along their edges.  Pixels not covered are left alone.  The coverage
// and blending are worked out with integers so every build draws the same
// pixels.
//
//////////////////////////////////////////////////////////////////////////
bool CImageDraw::BlendCoverage(void)
{
	CImageAccessorCreator	cCreator;
	uint8					auiSource[4];  //Opacity, red, green then blue.
	uint8*					puiDest;
	uint8*					puiCoverage;
	size					x;
	size					y;
	int						iWidth;
	size					uiCoverage;
	CChannelsAccessor*		pcChannels;
	lsize					uiRow;

	auiSource[0] = (uint8)(mfOpacity * 255.0f + 0.5f);
	auiSource[1] = (uint8)(mfRed * 255.0f + 0.5f);
	auiSource[2] = (uint8)(mfGreen * 255.0f + 0.5f);
	auiSource[3] = (uint8)(mfBlue * 255.0f + 0.5f);

	if (mpcBlendAccessor == NULL)
	{
		cCreator.Init(mpcImage);
		cCreator.AddAccess(IMAGE_OPACITY, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, PT_uint8);
		mpcBlendAccessor = cCreator.CreateAndKill();
	}

	//A pixel's four bytes are reached by its position in the image's channels, a row's first worked out once: the
	//accessor's own Get(x, y) and Set(x, y) work it out twice a pixel (its pixels aren't one byte, so it is never
	//CImageAccessorByte, whose differ).
	pcChannels = mpcBlendAccessor->GetAccessor();
	puiCoverage = mcRasteriser.GetCoverage();
	iWidth = mcRasteriser.GetWidth();
	for (y = 0; y < (size)mcRasteriser.GetHeight(); y++)
	{
		uiRow = (lsize)(mcRasteriser.GetTop() + (int)y) * mpcBlendAccessor->GetWidth() + mcRasteriser.GetLeft();
		for (x = 0; x < (size)iWidth; x++)
		{
			uiCoverage = puiCoverage[(lsize)y * iWidth + x];
			if (uiCoverage > 0)
			{
				puiDest = (uint8*)pcChannels->Get(uiRow + x);
				BlendStraightOverPixel(puiDest, auiSource, uiCoverage);
				pcChannels->Set(uiRow + x, puiDest);
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageDraw::DrawCel(int x, int y, Ptr<CImageCel> pCel, CInt32Rect* pcClip)
{
	Ptr<CImageBlitter>	pBlitter;

	//The destination image keeps the blitters that draw onto it.  The blitter clips to the destination image and to pcClip if it is not NULL.
	pBlitter = mpcImage->GetBlitterCache()->CreateImageBlitter(pCel);
	if (pBlitter.IsNull())
	{
		gcLogger.Error2(__METHOD__, " Cannot draw cel, the source and destination image formats do not match.", NULL);
		return false;
	}

	return pBlitter->Blit(x, y, pcClip);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageDraw::DrawCel(int x, int y, int iWidth, int iHeight, Ptr<CImageCel> pCel, CInt32Rect* pcClip)
{
	Ptr<CImageBlitter>	pBlitter;

	//The whole cel is stretched or shrunk to iWidth by iHeight.
	pBlitter = mpcImage->GetBlitterCache()->CreateSizingImageBlitter(pCel);
	if (pBlitter.IsNull())
	{
		gcLogger.Error2(__METHOD__, " Cannot draw cel, the source and destination image formats do not match.", NULL);
		return false;
	}

	return pBlitter->Blit(x, y, iWidth, iHeight, pcClip);
}

