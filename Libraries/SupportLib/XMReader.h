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
#ifndef __XM_READER_H__
#define __XM_READER_H__
#include "XMSong.h"


//Reads FastTracker 2's extended modules, version 1.04 (written by every tracker since FastTracker 2.04): delta coded 8 and
//16 bit samples, and ModPlug's 4 bit ADPCM samples.  Patterns the order list names past the file's are empty 64 row
//patterns, as FastTracker 2 plays them.  Sample data cut off by the end of the file is silence.
//noinspection UnusedLibraryFunction: library API: tests and other programs call it, which the analysed solutions don't build.
Ptr<CXMSong> LoadXM(ELifetime eLifetime, char* szFilename);
Ptr<CXMSong> LoadXM(ELifetime eLifetime, void* pvFile, lsize uiFileSize);


#endif // __XM_READER_H__

