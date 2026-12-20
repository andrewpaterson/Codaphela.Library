/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2009 Andrew Paterson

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

libpng is Copyright Glenn Randers-Pehrson
zlib is Copyright Jean-loup Gailly and Mark Adler

** ------------------------------------------------------------------------ **/
#ifndef __IMAGE_READER_H__
#define __IMAGE_READER_H__
#include "ImageFileType.h"
#include "Image.h"


Ptr<CImage> ReadImage(ELifetime eLifetime, const char* szFilename, EImageType eType = IT_Unknown, bool bAddDebug = false, const char* szObjectName = NULL);  //szObjectName names the image (NULL: unnamed).

bool ReadRawImage(Ptr<CImage> pImage, char* szFilename);


#endif // __IMAGE_READER_H__

