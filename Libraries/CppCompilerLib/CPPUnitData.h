/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela CppCompilerLib

Codaphela CppCompilerLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela CppCompilerLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela CppCompilerLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __C_P_P_UNIT_DATA_H__
#define __C_P_P_UNIT_DATA_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/HashMapString.h"


typedef CArrayTemplate<CChars>	CArrayCPPStrings;


struct SCPP65Type;


//A routine the unit writes once its functions are: a static local's R_Finalise (CCPPGlobals::WriteExitRoutines) or the function
//that destroys a thrown object (WriteThrownDestroyers).
struct SCPPUnitRoutine
{
	CChars			szLabel;	//The static local's, for its R_Finalise; the destroyer's own.
	SCPP65Type*		psType;		//What it destroys.
	bool			bShared;	//A shared function's static local: its R_Finalise is a COMDAT.
	bool			bThread;	//A thread_local's: it is the running thread's copy that is destroyed.
};


typedef CArrayTemplate<SCPPUnitRoutine>	CArrayCPPUnitRoutines;


//What a unit has other than its code, as the assembly it is written in: each global in a section of its own
//(data.label, or bss.label for one that starts as zeros), the entries of the init and fini tables for the globals
//that are constructed and destroyed, whatever else the unit puts with them (vtables and type infos, through
//GetText), and the string literals, which are kept apart until the unit is finished (AppendStrings), one copy of
//each: C++ leaves it unspecified whether string literals are distinct objects ([lex.string]), and MSVC and GCC merge
//them too.  It needs nothing of the unit.
//An exit list node's alignment; its size is two pointers' (CCPPGlobals::ExitNodeBytes): the next node and the routine
//that destroys its object.
#define CPP65_EXIT_NODE_ALIGNMENT	4


class CCPPUnitData
{
protected:
	CChars				mszData;
	CChars				mszClasses;		//The vtables and type infos written since the last BeginData, which may be in the middle of an object's bytes: put after it (FlushClasses).
	CArrayCPPStrings	maszStrings;
	CArrayTemplate<bool>	mabSharedStrings;	//Whether each of maszStrings is one every unit shares (StringLabel).
	CHashMapString<int32>	mmStrings;		//Each of maszStrings the unit has for itself to its number, so a string is written once (no limit to a key's length).
	CHashMapString<int32>	mmSharedStrings;	//Each shared one to its.
	int					miStartUps;		//R_Initialise and R_Finalise routines written.
	CChars::Count		muiDataKind;	//Where the last BeginData's kind is in mszData.
	const char*			mszDataKind;	//The last BeginData's section kind (data, bss or tdata): the global's start up routines associate with <kind>.label.

public:
	void		Init(void);
	void		Kill(void);

	void		BeginData(CChars* pszLabel, int iAlignment, bool bGlobal, const char* szOptions, bool bBss = false, bool bThread = false);
	void		SetReadOnly(void);
	void		AppendSpace(int iBytes);
	void		AppendData(int iBytes, int64 lliValue);
	void		AppendZeros(int iBytes);
	void		AppendAddress(CChars* pszLabel, int iOffset, int iBytes);
	void		AppendStartUpEntry(const char* szTable, CChars* pszLabel, CChars* pszData, bool bKeep = false);
	void		AppendExitNode(CChars* pszLabel, CChars* pszData, int iBytes, bool bThread = false);
	int			GetStartUp(void) const;
	const char*	GetDataKind(void) const;
	void		SetDataKind(const char* szDataKind);
	void		NextStartUp(void) { miStartUps++; }
	CChars*		GetText(void);
	CChars*		GetClassText(void);
	void		FlushClasses(void);

	int			AddString(char* szBytes, size uiLength, bool bShared = false);
	int			AppendString(char* szBytes, size uiLength, bool bShared = false);
	int			FindString(CChars* pszText, bool bShared = false);
	static void	StringLabel(int iString, CChars* pszText, bool bShared, CChars* pszLabel);
	size		NumStrings(void) const;
	static void	StringText(char* szBytes, size uiLength, CChars* pszDest);
	void		AppendStrings(CChars* pszDest);

	static void	AppendSection(CChars* psz, const char* szKind, CChars* pszName, const char* szOptions);
	static void	AppendGlobal(CChars* psz, CChars* pszLabel);
	static void	AppendRoutineSection(CChars* psz, CChars* pszLabel, bool bShared);
	static void	AddRoutine(CArrayCPPUnitRoutines* pasRoutines, const char* szLabel, SCPP65Type* psType, bool bShared, bool bThread = false);
	static void	KillRoutines(CArrayCPPUnitRoutines* pasRoutines);
};


#endif // __C_P_P_UNIT_DATA_H__
