#ifndef __BOX_FILL_CANVAS_DRAW_H__
#define __BOX_FILL_CANVAS_DRAW_H__
#include "SupportLib/ColourARGB32.h"
#include "WindowLib/CanvasDraw.h"


//Fills its canvas with one colour as CClearCanvasDraw does, but doesn't say so (see CCanvasDraw::GetSolidColour), so
//its canvas is drawn into a native canvas and copied.  SetColour changes the colour without invalidating the canvas,
//as a careless draw would.  It can draw part of its canvas, unless told it can't (SetCanDrawPart), and counts how
//often it draws.  As a window's background it says it's solid (SetSolid), so the window can draw partially.
class CBoxFillCanvasDraw : public CCanvasDraw
{
CONSTRUCTABLE(CBoxFillCanvasDraw);
DESTRUCTABLE(CBoxFillCanvasDraw);
protected:
	ARGB32	msColour;
	bool	mbCanDrawPart;
	bool	mbSolid;
	int32	miDraws;

public:
	void	Init(ARGB32 sColour);
	void	Class(void) override;

	bool	Draw(Ptr<CCanvas> pCanvas) override;
	bool	CanDrawPart(Ptr<CCanvas> pCanvas) override;

	void	SetColour(ARGB32 sColour);
	bool	GetSolidColour(ARGB32* psColour) override;
	void	SetCanDrawPart(bool bCanDrawPart);
	void	SetSolid(bool bSolid);
	int32	NumDraws(void) const;
};


#endif // __BOX_FILL_CANVAS_DRAW_H__

