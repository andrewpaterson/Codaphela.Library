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
#ifndef __GEOMETRY_MAP_H__
#define __GEOMETRY_MAP_H__
#include "BaseLib/ArrayTemplate.h"
#include "StandardLib/Array.h"
#include "BaseLib/Float64Vec2.h"
#include "ColourARGB32.h"
#include "ImageAccessor.h"
#include "VectorRasteriser.h"
#include "ImageCel.h"
#include "BaseMap.h"


enum EGeometryCommand
{
	GC_Rectangle,
	GC_Line,
	GC_Circle,
	GC_FilledCircle,
	GC_Polygon,
	GC_Polyline,
	GC_Sprite,
	GC_Tile,
	GC_Dots,  //A rectangle filled as a row of dots: a dotted line.
};


//How the ends of a line are drawn.  Square extends the line by half its thickness (Java's BasicStroke default), round
//adds a half circle and butt stops at the end points.
enum EGeometryLineCap
{
	GLC_Square,
	GLC_Round,
	GLC_Butt,
};


//A shape to draw.
struct SGeometryCommand
{
	EGeometryCommand	eType;
	CInt32Rect			cBounds;
	ARGB32				sColour;
	SFloat64Vec2		sStart;			//Line start or circle centre.  A row of dots: x how wide a dot is and y how wide the gap after it.
	SFloat64Vec2		sEnd;			//Line end.
	float64				fRadius;		//Circle.
	float64				fThickness;		//Line or circle outline, centred on the line or the radius.
	EGeometryLineCap	eCap;			//Line.
	size				uiFirstPoint;	//Polygon or polyline points in the map's point array.
	size				uiNumPoints;
	bool				bClosed;		//Polyline.
	size				uiCel;			//Sprite or tile: its cel's index in the map's cels (CGeometryMap::GetCel).
};


//The viewport's pixels while a map blits onto it.
struct SGeometryPixels
{
	CImageAccessor*		pcAccessor;		//NULL when the pixels are blended in place.
	uint8*				puiData;
	size				uiPixelStride;
	lsize				uiRowStride;
	size				uiRed;			//Byte offsets in a pixel.
	size				uiGreen;
	size				uiBlue;
	size				uiOpacity;
	bool				bOpacity;
};


typedef CArrayTemplate<SGeometryCommand>	CArrayGeometryCommand;
typedef CArrayTemplate<SFloat64Vec2>		CArrayGeometryPoint;


//Design page: Docs/libraries/supportlib/images.md
//A map of coloured shapes, such as the lines under text or a circuit's wires.
class CGeometryMap : public CBaseMap
{
CONSTRUCTABLE(CGeometryMap);
DESTRUCTABLE(CGeometryMap);
protected:
	CArrayGeometryCommand	masCommands;
	CArrayGeometryPoint		masPoints;
	CArray<CImageCel>		maCels;			//Each cel a sprite or tile draws, once: the map holds them.
	CMapImageCelIndex		mcCelIndices;	//A cel's index in maCels, by the cel's OIndex.
	Ptr<CImage>				mpViewport;

public:
	void				Init(void);
	void				Free(void) override;
	void				Class(void) override;

	bool				Save(CObjectWriter* pcFile) override;
	bool				Load(CObjectReader* pcFile) override;

	void				Clear(void);
	void				AddRectangle(int32 iLeft, int32 iTop, int32 iWidth, int32 iHeight, ARGB32 sColour);
	void				AddDots(int32 iLeft, int32 iTop, int32 iWidth, int32 iHeight, int32 iDot, int32 iGap, ARGB32 sColour);
	void				AddLine(float64 fX0, float64 fY0, float64 fX1, float64 fY1, float64 fThickness, ARGB32 sColour, EGeometryLineCap eCap = GLC_Square);
	void				AddCircle(float64 x, float64 y, float64 fRadius, float64 fThickness, ARGB32 sColour);
	void				AddFilledCircle(float64 x, float64 y, float64 fRadius, ARGB32 sColour);
	void				AddPolygon(SFloat64Vec2* asPoints, size uiNumPoints, ARGB32 sColour);
	void				AddPolyline(SFloat64Vec2* asPoints, size uiNumPoints, bool bClosed, float64 fThickness, ARGB32 sColour);
	void				AddSprite(CImageCel* pcSprite, int32 x, int32 y);
	void				AddTile(CImageCel* pcTile, int32 x, int32 y);
	bool				GetBounds(CInt32Rect* pcBounds);
	void				AppendKey(CArrayTemplate<uint8>* pauiKey);
	SFloat64Vec2*		GetPoint(size uiIndex);
	size				NumCommands(void) const;
	SGeometryCommand*	GetCommand(size uiIndex);
	CImageCel*			GetCel(SGeometryCommand* psCommand);
	//noinspection UnusedLibraryFunction: used by TestSupportLib's TestGeometryMap and TestMaps, which the analysed solutions don't build.
	size				NumCels(void);

	bool				BlitClipped(CInt32Rect* pcViewportRect, CInt32Rect* pcClip, bool bEnsureBlitters) override;
	void				SetViewport(Ptr<CImage> pViewport) override;
	Ptr<CImage>			GetViewport(void) const;

protected:
	SGeometryCommand*	AddCommand(EGeometryCommand eType, ARGB32 sColour);
	SGeometryCommand*	AddShape(EGeometryCommand eType, float64 fLeft, float64 fTop, float64 fRight, float64 fBottom, ARGB32 sColour);
	void				InitPixels(SGeometryPixels* psPixels);
	void				KillPixels(SGeometryPixels* psPixels);
	void				FillRectangle(SGeometryPixels* psPixels, int32 iLeft, int32 iTop, int32 iRight, int32 iBottom, ARGB32 sColour);
	void				FillDots(SGeometryPixels* psPixels, SGeometryCommand* psCommand, CInt32Rect* pcPart, SInt32Vec2 sViewport);
	bool				FillShape(SGeometryPixels* psPixels, CVectorRasteriser* pcRasteriser, SGeometryCommand* psCommand, CInt32Rect* pcViewportRect, CInt32Rect* pcBounds);
	void				AddShapePath(CVectorPath* pcPath, SGeometryCommand* psCommand);
	SGeometryCommand*	AddPointsShape(EGeometryCommand eType, SFloat64Vec2* asPoints, size uiNumPoints, ARGB32 sColour);
	void				BlendPixel(SGeometryPixels* psPixels, int32 x, int32 y, ARGB32 sColour, size uiAlpha);
	bool				BlitSprite(SGeometryPixels* psPixels, SGeometryCommand* psCommand, int32 iLeft, int32 iTop, int32 iRight, int32 iBottom, CInt32Rect* pcViewportRect);
	bool				BlitTile(SGeometryPixels* psPixels, SGeometryCommand* psCommand, int32 iLeft, int32 iTop, int32 iRight, int32 iBottom, CInt32Rect* pcViewportRect);
	SGeometryCommand*	AddCel(EGeometryCommand eType, CImageCel* pcCel, int32 x, int32 y);
	size				IndexOfCel(CImageCel* pcCel);
};


#endif // __GEOMETRY_MAP_H__

