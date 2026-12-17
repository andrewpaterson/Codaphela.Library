/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela EmulatorLib

Codaphela EmulatorLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela EmulatorLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela EmulatorLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __EMULATOR_SCREEN_DRAW_H__
#define __EMULATOR_SCREEN_DRAW_H__
#include "SupportLib/Image.h"
#include "WindowLib/CanvasDraw.h"
#include "WindowLib/ImageCanvasDraw.h"


class CEmulatorScreen;


//An emulated computer's screen: its last whole frame (CEmulatorScreen) in the middle of the canvas, on the background,
//made as big as fits by a whole number so that its pixels stay square and sharp.  Just the background while there is no
//screen or it has no picture.  Update, on the window's thread, takes a new frame when the computer has drawn one (it
//draws on a thread of its own and hands frames over under a lock).
class CEmulatorScreenDraw : public CCanvasDraw
{
CONSTRUCTABLE(CEmulatorScreenDraw);
DESTRUCTABLE(CEmulatorScreenDraw);
protected:
	Ptr<CImageCanvasDraw>	mpImageDraw;
	Ptr<CImage>				mpImage;		//NULL until there is a frame.
	Ptr<CImage>				mpScaled;		//mpImage muiScale times as big, NULL while muiScale is 1.
	uint32					muiScale;		//0 until there is a frame to scale.
	bool					mbScaledStale;	//mpImage has changed since mpScaled was made from it.
	ARGB32					msBackground;
	CEmulatorScreen*		mpcScreen;
	uint64					muiFrames;		//The screen's frame count when its frame was last taken.
	bool					mbSignal;

public:
	void	Init(ARGB32 sBackground);
	void	Class(void) override;
	void	Free(void) override;

	bool	Save(CObjectWriter* pcFile) override;
	bool	Load(CObjectReader* pcFile) override;

	bool	Draw(Ptr<CCanvas> pCanvas) override;

	void	SetBackground(ARGB32 sBackground);
	void	SetScreen(CEmulatorScreen* pcScreen);
	bool	PicturePoint(SInt32Vec2 sCanvasSize, int x, int y, int* piX, int* piY);
	bool	InPicture(SInt32Vec2 sCanvasSize, int x, int y);
	bool	Update(void);

protected:
	void	Scale(SInt32Vec2 sSize);
	uint32	FitScale(SInt32Vec2 sSize);
	int		PicturePlace(SInt32Vec2 sCanvasSize, int* piLeft, int* piTop);
};


#endif // __EMULATOR_SCREEN_DRAW_H__
