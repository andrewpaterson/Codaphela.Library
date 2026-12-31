#ifndef __PATTERN_CANVAS_DRAW_H__
#define __PATTERN_CANVAS_DRAW_H__
#include "WindowLib/CanvasDraw.h"


//Gives each pixel of its canvas a colour of its own, by where it is in the canvas, so a pixel drawn in the wrong place
//shows.  It writes them itself (CCanvas::BeginPixels), all of its paint clip.
class CPatternCanvasDraw : public CCanvasDraw
{
CONSTRUCTABLE(CPatternCanvasDraw);
DESTRUCTABLE(CPatternCanvasDraw);
protected:
	uint8	muiShade;

public:
	void	Init(uint8 uiShade);
	void	Class(void) override;

	bool	Draw(Ptr<CCanvas> pCanvas) override;
	bool	CanDrawPart(Ptr<CCanvas> pCanvas) override;

	void	SetShade(uint8 uiShade);
};


#endif // __PATTERN_CANVAS_DRAW_H__

