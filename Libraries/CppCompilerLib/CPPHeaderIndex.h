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
#ifndef __C_P_P_HEADER_INDEX_H__
#define __C_P_P_HEADER_INDEX_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayUint8.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "BaseLib/HashMapTemplate.h"
#include "BaseLib/HashSetString.h"
#include "BaseLib/Mutex.h"


//A header declaration seen in a unit: its tokens and the names it declares in its
//namespace.  bLazy if later units may leave it unparsed until one of its names is used.
struct SCPPHeaderDeclaration
{
	//noinspection LockConsistency: New is called, and what it found followed, with the index locked by its caller; one doesn't change once it is in the index.
	uint32		uiTokens;
	//noinspection LockConsistency: as uiTokens.
	uint64		uiHash;
	bool		bLazy;
	//noinspection LockConsistency: filled in by the thread that made it, before Publish adds it under the index's lock; it doesn't change after.
	CArrayChars	aszNames;
	//noinspection LockConsistency: as aszNames.
	CArrayInt	aiKinds;		//ECPPSymbolKind of each name.
	CChars		szClass;		//A member function defined outside its class (which is in the same namespace): the class.
	//noinspection LockConsistency: as aszNames.
	CArrayUint8	auiBlock;		//A lazy one as parsed (CPPSyntaxBlock), read where it is used, or empty to parse it there.

	//noinspection LockConsistency: as uiTokens.
	SCPPHeaderDeclaration*	psNext;		//Another declaration starting at the same place (a header included again with other macros).
};


//Where a header declaration starts: its header (an index into CCPPHeaderIndex's mcFiles) and the line and column of its
//first token.  (No padding: a size then two int32s.)
struct SCPPHeaderPlace
{
	size	uiFile;
	int32	iLine;
	int32	iColumn;
};


//The header declarations the units compiled so far parsed, by where they start (the
//header and the line and column of their first token).  A later unit whose tokens there
//are the same (a header can be included with different macros, so there may be more than
//one declaration at a place) can skip the declaration and declare its names as lazy
//symbols (CCPPParser).  Kept by the builder for all its units.
//
//Units parsed at the same time share it: Get, and following psNext, only while it is locked (Lock).  A declaration
//is made whole (New) before it is added (Publish), and doesn't change after.
class CCPPHeaderIndex
{
protected:
	CHashSetString<>											mcFiles;			//The headers' full names (SCPPHeaderPlace's uiFile).
	CHashMapTemplate<SCPPHeaderPlace, SCPPHeaderDeclaration*>	mcDeclarations;		//The first declaration starting at each place.
	CArrayTemplatePtr<SCPPHeaderDeclaration>					mapsDeclarations;
	CMutex														mcMutex;

public:
	void					Init(void);
	void					Kill(void);

	void					Lock(void);
	void					Unlock(void);
	SCPPHeaderDeclaration*	Get(const char* szFile, int iLine, int iColumn);	//The first declaration starting there; the rest follow psNext.
	SCPPHeaderDeclaration*	New(void);
	void					Publish(const char* szFile, int iLine, int iColumn, SCPPHeaderDeclaration* psDeclaration);
	size					NumDeclarations(void);
	size					NumBytes(void);

protected:
	static void				Free(SCPPHeaderDeclaration* psDeclaration);
};


#endif // __C_P_P_HEADER_INDEX_H__
