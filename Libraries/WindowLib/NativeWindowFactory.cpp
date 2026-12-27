/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2014 Andrew Paterson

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
#include "NativeWindowFactory.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNativeWindowFactory::Init(CMallocator* pcMallocator)
{
	PreInit();
	mpcMallocator = pcMallocator;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNativeWindowFactory::Class(void)
{
	Transient();  //The UI is built by code: never saved.
	U_Pointer(mpcMallocator);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNativeWindowFactory::Free(void)
{
	mpcMallocator = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNativeWindowFactory::DestroyNativeWindow(CNativeWindow* pcWindow)
{
	return NativeFree(pcWindow);
}


//////////////////////////////////////////////////////////////////////////
//
// Makes the pixels of a native canvas a factory has allocated and
// initialised.  If they can't be made it is destroyed, and NULL returned.
//
//////////////////////////////////////////////////////////////////////////
CNativeCanvas* CNativeWindowFactory::MakeNativeCanvas(CNativeCanvas* pcCanvas)
{
	if (!pcCanvas->CreateNativeCanvas())
	{
		DestroyNativeCanvas(pcCanvas);
		return NULL;
	}
	return pcCanvas;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNativeWindowFactory::DestroyNativeCanvas(CNativeCanvas* pcCanvas)
{
	return NativeFree(pcCanvas);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNativeWindowFactory::DestroyNativeClipboard(CNativeClipboard* pcClipboard)
{
	return NativeFree(pcClipboard);
}
