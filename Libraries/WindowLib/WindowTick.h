/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2025 Andrew Paterson

This file is part of The Codaphela Project: Codaphela WindowLib

Codaphela WindowLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela WindowLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela WindowLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __WINDOW_TICK_H__
#define __WINDOW_TICK_H__
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"


class CWindow;


//What a window does each frame: Tick is called with the window, the time since the last tick and the time since the
//first.  Tick posts what shows a dialog (CWindow::Post) rather than showing it: ticks go on while the platform drags
//the window's frame, and a dialog can't be shown under that (see CWindow::ShowModal).  A script's tick, a test's that
//drives the window as a person would, says so with IsScript and may show them.
class CWindowTick : public CObject
{
CONSTRUCTABLE(CWindowTick);
DESTRUCTABLE(CWindowTick);
protected:
public:
			void	Init(void);
			void	Class(void) override;
			void	Free(void) override;

			bool	Save(CObjectWriter* pcFile) override;
			bool	Load(CObjectReader* pcFile) override;

	virtual void	Tick(Ptr<CWindow> pWindow, int64 iUpdateTimeInMillieconds, int64 iTotalTimeInMillieconds) =0;
	virtual bool	IsScript(void);
};


#endif // __WINDOW_TICK_H__

