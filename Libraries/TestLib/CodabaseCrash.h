#ifndef __CODABASE_CRASH_H__
#define __CODABASE_CRASH_H__
/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestLib

Codaphela TestLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TestLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/


//The marks a durable Codabase's commit leaves when the process dies during it, for a test to make one look crashed.
//noinspection UnusedLibraryFunction: TestBaseLib's and TestStandardLib's crash tests call it, in solutions the run doesn't analyse.
void WriteCodabaseCrashMarks(const char* szCodabaseDirectory, bool bRewriteMark);


#endif // __CODABASE_CRASH_H__

