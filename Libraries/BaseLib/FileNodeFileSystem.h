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
#ifndef __FILE_NODE_SYSTEM_FILE_H__
#define __FILE_NODE_SYSTEM_FILE_H__
#include "Chars.h"


//What a CFileSystem keeps for each file: its full path and its extension.
class CFileNodeSystemFile
{
protected:
	CChars		mszFullPath;
	size		miExtensionIndex;

public:
	void		Init(void);
	void		Kill(void);

	const char*	GetFullName(void) const;
	void		SetFullName(char* szFullName);

	const char*	GetExtension(void) const;
};


#endif // __FILE_NODE_SYSTEM_FILE_H__

