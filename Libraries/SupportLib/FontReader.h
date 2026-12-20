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
#ifndef __FONT_READER_H__
#define __FONT_READER_H__
#include "Font.h"


//Reads a text descriptor written by FontWriter and, with CelsReader, the cels and source image it names.  A source
//image that is grey alone (FontOpacityImageWriter's) is the glyphs' opacity: the font's image is made from it in a
//colour, white unless one is given.
//noinspection UnusedLibraryFunction: library API: tests and other programs call it, which the analysed solutions don't build.
Ptr<CFont> FontReader(ELifetime eLifetime, char* szPathName);
Ptr<CFont> FontReader(ELifetime eLifetime, char* szPathName, uint8 uiRed, uint8 uiGreen, uint8 uiBlue);


#endif // __FONT_READER_H__
