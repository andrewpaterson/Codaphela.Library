#ifndef __IMAGE_DRAW_H__
#define __IMAGE_DRAW_H__
#include "StandardLib/Pointer.h"
#include "ImageColour.h"
#include "ColourARGB32.h"
#include "ImageBlitter.h"
#include "VectorRasteriser.h"
#include "VectorShapes.h"


class CInt32Rect;
class CImage;
class CImageAccessor;


//Design page: Docs/libraries/supportlib/images.md
class CImageDraw
{
protected:
	CImage*					mpcImage;
	CImageAccessor*			mpcAccessor;
	CImageAccessor*			mpcBlendAccessor;  //Opacity, red, green and blue bytes, made the first time an anti-aliased shape is blended.
	SImageColour			msColour;
	float32					mfOpacity;  //The colour's channels, kept for drawing anti-aliased edges.
	float32					mfRed;
	float32					mfGreen;
	float32					mfBlue;
	CVectorRasteriser		mcRasteriser;

public:
	void	Init(CImage* pcImage);  //A (*) pointer instead of Ptr pointer because CImageDraw is not an object.  Note that the Image should be added into FreeObjects to ensure it's not evicted whilst this pointer is in use.
	void	Kill(void);

	void	SetColour(CImageColour* pcColour);
	void	SetColour(ARGB32 sColour);

	void	DrawPixel(int x, int y);

	void	DrawBox(CInt32Rect* pcRetangle, bool bFilled);
	void	DrawBox(int iLeft, int iTop, int iRight, int iBottom, bool bFilled);
	void	DrawBox(bool bFilled);

	void	DrawLine(int iX0, int iY0, int iX1, int iY1);

	bool	DrawSemicircle(int x, int y, int iDiameter, int iStartAngle, int iEndAngle, bool bFilled);  //Angles in degrees, 0 right and 90 up, anticlockwise from start to end.

	//Anti-aliased shapes.  Positions are pixels from the image's top left, y down; pixel x, y covers x to x + 1.
	//Angles are degrees, 0 right and 90 up, anticlockwise from start to end.  The image must have opacity.
	bool	DrawPath(CVectorPath* pcPath);
	bool	DrawPath(CVectorPath* pcPath, SFloat64Vec2* psOrigin, float64 fPixelsPerUnit, bool bYUp);
	bool	DrawCircle(float64 x, float64 y, float64 fRadius);
	bool	DrawSector(float64 x, float64 y, float64 fRadius, float64 fStartAngle, float64 fEndAngle);
	bool	DrawRing(float64 x, float64 y, float64 fOuterRadius, float64 fInnerRadius, float64 fStartAngle, float64 fEndAngle);
	bool	DrawStroke(float64 fX0, float64 fY0, float64 fX1, float64 fY1, float64 fWidth);
	bool	DrawPolyline(SFloat64Vec2* asPoints, size uiNumPoints, bool bClosed, float64 fWidth, EVectorCap eCap, EVectorJoin eJoin);
	bool	DrawPolygon(SFloat64Vec2* asPoints, size uiNumPoints);
	bool	DrawRectangle(float64 fLeft, float64 fTop, float64 fRight, float64 fBottom);
	bool	DrawRoundedRectangle(float64 fLeft, float64 fTop, float64 fRight, float64 fBottom, float64 fRadius);
	bool	DrawRoundedRectangle(float64 fLeft, float64 fTop, float64 fRight, float64 fBottom, float64 fTopRadius, float64 fBottomRadius);

	bool	DrawCel(int x, int y, Ptr<CImageCel> pCel, CInt32Rect* pcClip = NULL);
	bool	DrawCel(int x, int y, int iWidth, int iHeight, Ptr<CImageCel> pCel, CInt32Rect* pcClip = NULL);

protected:
	void	FillBox(int iLeft, int iTop, int iRight, int iBottom);
	void	FillRow(uint8* puiRow, size uiWidth, size uiPixelStride, size uiPixelBytes);
	bool	DrawCentredPath(CVectorPath* pcPath, float64 x, float64 y);
	bool	BlendCoverage(void);
};


#endif // __IMAGE_DRAW_H__

