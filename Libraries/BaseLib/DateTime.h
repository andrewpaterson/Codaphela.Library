/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#ifndef __DATE_TIME_H__
#define __DATE_TIME_H__
#include <time.h>
#include "Date.h"
#include "Chars.h"


//A date and the nanoseconds since its midnight.
class CDateTime
{
NAMED_CLASS(CDateTime)
public:
	CDate		mcDate;
	int64		miNanosecondsInDay;

	void	Init(void);  //Sets date/time to now, to the second.
	void	Init(time_t tTime);
	bool	Save(CFileWriter* pcFileWriter);
	bool	Load(CFileReader* pcFileReader);
};


#endif // __DATE_H__

