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
#ifndef __FILE_DISTRIBUTOR_H__
#define __FILE_DISTRIBUTOR_H__
#include <stdarg.h>
#include "FileBasic.h"
#include "FileUtil.h"
#include "DurableFile.h"
#include "DurableSet.h"
#include "DurableSync.h"


//The durable files of a directory, changed together at End or not at all.
class CDurableFileController
{
private:
	CDurableSet		mcDurableSet;
	CChars			mszDirectory;
	CChars			mszRewriteDirectory;
	bool			mbDurable;
	bool			mbSync;

public:
	bool			Init(const char* szDirectory);
	bool			Init(const char* szDirectory, const char* szRewriteDirectory, const char* szMarkWrite = NULL, const char* szMarkRewrite = NULL);
	void			Kill(void);

	bool			Begin(void);
	bool			Begin(CDurableFile* pcFirst, ...);
	bool			End(void);
	bool			StartEnd(bool bKeepReading);
	bool			WriteFiles(void);
	void			FinishEnd(void);
	void			Abort(void);
	void			StopEndAfter(size uiSteps);
	bool			Recover(void);
	bool			Recover(CDurableFile* pcFirst, ...);
	bool			Check(bool bThorough, bool bLogError);

	bool			AddFile(CDurableFile* pcFile);
	size			NumFiles(void);
	CDurableFile*	GetFile(size iIndex);

	bool			IsBegun(void) const;
	bool			IsEnding(void) const;
	const char*		GetDirectory(void) const;
	const char*		GetRewriteDirectory(void) const;
	bool			IsDurable(void) const;
	void			SetSync(EDurableSync eSync);
	bool			IsSync(void) const;
	CDurableSet*	GetDurableSet(void);

protected:
	bool			AddFiles(CDurableFile* pcFile, va_list vaMarker);
};


#endif // __FILE_DISTRIBUTOR_H__

