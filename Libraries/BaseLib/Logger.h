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
#ifndef __LOGGER_H__
#define __LOGGER_H__
#include "LogConfig.h"
#include "Validation.h"
#include "LogString.h"
#include "ArrayTemplatePtr.h"
#include "AbstractFile.h"
#include "RecursiveLock.h"


typedef CArrayTemplatePtr<CAbstractFile> CArrayFile;


#define LOG_ERROR(error)	gcLogger.Error2(__METHOD__, " " error, NULL)


class CAbstractFile;
//Writes messages to a log file, the console and any other file added.
//Design page: Docs/libraries/baselib/errors.md
class CLogger
{
	friend class CUserError;	//Holds the lock over a message written in parts.
protected:
	CArrayFile		mapcFiles;
	SLogConfig		msConfig;
	CAbstractFile*	mpcDebugOutputFile;
	CRecursiveMutex	mcLock;			//The logger is re-entered from its own outputs (a CLogFile logs its errors).

public:
	void		Init(void);
	void		Init(const char* szName);
	void		Init(CAbstractFile* pcFile, const char* szName);
	void		Kill(void);

	void		Add(const char* szText);
	void		Add(const char* szErrorLevel, const char* szText);
	bool		Error(const char* szText);
	bool		Error2(const char* szText, ...);
	bool		Warning(const char* szText);
	bool		Warning2(const char* szText, ...);
	void		Info(const char* szText);
	void		Info2(const char* szText, ...);
	void		Debug(const char* szText);
	void		Debug2(const char* szText, ...);

	void		Disable(void);
	void		Enable(void);
	void		SetBreakOnError(bool bBreakOnError);
	void		SetBreakOnWarning(bool bBreakOnWarning);
	void		ApplyBreakSwitch(EBreakSwitch eSwitch);
	SLogConfig	SetSilent(bool bBreakOnError = false);
	void		SetConfig(SLogConfig* psConfig);
	void		GetConfig(SLogConfig* psConfig);

	void		AddOutput(CAbstractFile* pcFile);
	void		RemoveOutput(CAbstractFile* pcFile);

	void		Break(void);

protected:
	void		Lock(void);
	void		Unlock(void);
};


extern CLogger	gcLogger;


#endif // __LOGGER_H__

