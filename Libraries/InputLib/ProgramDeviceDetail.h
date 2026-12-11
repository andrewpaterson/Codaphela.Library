/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2012 Andrew Paterson

This file is part of The Codaphela Project: Codaphela InputLib

Codaphela InputLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela InputLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela InputLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#ifndef __PROGRAM_DEVICE_DETAIL_H__
#define __PROGRAM_DEVICE_DETAIL_H__
#include "BaseLib/Chars.h"
#include "NativeDetail.h"


class CProgramDeviceSourceValue
{
public:
	CChars	mszName;
	int32	miName;  //Compared with an event's iName, which the format reads as 32 bits.

	void	Init(const char* szName, int32 iName);
	void	Kill(void);
};


struct SProgramDeviceValue
{
	int32	iName;  //As CProgramInput::AddFormat describes them: an int is 16 bits on the W65C816.
	float	fValue;
};


typedef CArrayTemplate<CProgramDeviceSourceValue>	CArrayProgramDeviceSourceValue;
typedef CArrayTemplate<SProgramDeviceValue>			CArrayProgramDeviceValue;


class CInputCategory;
class CProgramDeviceDetail : public CNativeDetail
{
public:
	CChars							mszID;
	CChars							mszFriendlyName;
	CArrayProgramDeviceSourceValue	macSources;
	CArrayProgramDeviceValue		macValues;

	void							Init(const char* szID, const char* szFriendlyName);
	void							Kill(void);
	void							AddSource(const char* szName);
	void							AddEvent(const char* szName, float fValue);
	int32							GetSourceID(const char* szName);
	void							ClearEvents(void);
	const char*						GetFriendlyName(void) const;
	const char*						GetID(void) const;
};


typedef CArrayTemplate<CProgramDeviceDetail>	CArrayProgramDeviceDetail;


#endif // __PROGRAM_DEVICE_DETAIL_H__

