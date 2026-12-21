#ifndef __ASSERT_TRANSIENT_H__
#define __ASSERT_TRANSIENT_H__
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
#include <string.h>
#include "BaseLib/Chars.h"
#include "BaseLib/Logger.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/FileBasic.h"
#include "StandardLib/Objects.h"


//////////////////////////////////////////////////////////////////////////
//
// Makes an object of class M as persistent, but doesn't initialise it: it
// is transient all the same when its class calls Transient(), and the
// allocation is the logged error (CObjects::ValidateLifetime).  Appends
// szClass to pszWrong if either isn't so.  Only StandardLib's headers are
// used, so a suite that includes this links StandardLib already.
//
//////////////////////////////////////////////////////////////////////////
//noinspection UnusedLibraryFunction: the test suites call it (TestTransientTools, TestTransientClasses), which the analysed solutions don't build.
template<class M>
void CheckTransientClass(const char* szClass, CChars* pszWrong)
{
	Ptr<M>		pObject;
	SLogConfig	sLogConfig;
	CMemoryFile	cLog;
	CFileBasic	cBasicLog;
	char		szLog[1024];
	CChars		szError;

	memset(szLog, 0, 1024);
	sLogConfig = gcLogger.SetSilent();
	cLog.Init();
	gcLogger.AddOutput(&cLog);
	pObject = OPMallocNoI<M>();
	gcLogger.RemoveOutput(&cLog);
	gcLogger.SetConfig(&sLogConfig);
	cLog.Open(EFM_Read);
	cBasicLog.Init(&cLog);
	if (cBasicLog.Size() > 0)
	{
		cBasicLog.ReadStringChars(szLog, (size)((cBasicLog.Size() < 1023) ? cBasicLog.Size() : 1023));
	}
	cLog.Close();
	cBasicLog.Kill();
	cLog.Kill();

	szError.Init("Object of transient class [");
	szError.Append(szClass);
	szError.Append("] allocated as persistent.");
	if (pObject.IsNull() || !pObject->IsTransient() || (strstr(szLog, szError.Text()) == NULL))
	{
		pszWrong->Append(" ");
		pszWrong->Append(szClass);
	}
	szError.Kill();
	pObject = NULL;
}


#endif // __ASSERT_TRANSIENT_H__

