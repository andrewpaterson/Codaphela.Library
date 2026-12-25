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
#ifndef __P_P_HEADER_CACHE_H__
#define __P_P_HEADER_CACHE_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "BaseLib/MemoryStackExtended.h"
#include "BaseLib/HashMapTemplate.h"
#include "BaseLib/HashSetTemplate.h"
#include "BaseLib/Mutex.h"
#include "PreprocessedTokens.h"
#include "SourceFile.h"
#include "PPDirective.h"


class CPPDirective;
class CHeaderFiles;


//Which macro a name was when a header looked it up: none (pcFile NULL and uiHash 0), the one #defined at a line and
//column of a file (any unit's #define there is the same), or a predefined one (no file) with these contents.
struct SPPDefineIdentity
{
	CSourceFile*	pcFile;
	int32			iLine;
	int32			iColumn;
	uint64			uiHash;

	void	Init(void);
	bool	Equals(SPPDefineIdentity* psOther);
};


//A macro name a header looked up before it defined (or undefined) it itself, and what it was.
struct SPPHeaderQuery
{
	const char*			szName;		//Not NULL terminated.
	uint32				uiLength;
	SPPDefineIdentity	sIdentity;
};


//A file with #pragma once a header included before it pragma'd it itself, and whether it was skipped.
struct SPPHeaderPragmaQuery
{
	CSourceFile*	pcFile;
	bool			bOnce;
};


enum EPPHeaderEvent
{
	PPHE_Define,
	PPHE_Undef,
	PPHE_PragmaOnce,
};


//What a header did besides output tokens, done again when it is replayed: a #define or #undef (the directive, in the
//file, read again) or a #pragma once.
struct SPPHeaderEvent
{
	uint8			eType;			//EPPHeaderEvent.
	CSourceFile*	pcFile;
	CPPDirective*	pcDirective;	//PPHE_Define and PPHE_Undef.
};


//A name a header defined or undefined (its includer's later look ups of it don't depend on the includer's macros).
struct SPPHeaderName
{
	const char*		szName;			//Not NULL terminated.
	uint32			uiLength;
};


struct SPPCachedHeader;


//A run of a header's own output, or a header it included (psChild, cached on its own).
struct SPPHeaderSegment
{
	//noinspection LockConsistency: filled in by the thread that makes the header and not changed once it is published; Forget is called with no unit being preprocessed.
	SPPCachedHeader*	psChild;
	uint32				uiFirstToken;
	uint32				uiNumTokens;
	uint32				uiFirstExpansion;
	uint32				uiNumExpansions;
	uint32				uiFirstInactive;
	uint32				uiNumInactive;
	uint32				uiFirstDirective;
	uint32				uiNumDirectives;
	uint32				uiFirstPlace;
	uint32				uiNumPlaces;
	uint32				uiFirstEvent;
	uint32				uiNumEvents;
};


typedef CArrayTemplate<SPPHeaderQuery>			CArrayPPHeaderQueries;
typedef CArrayTemplate<SPPHeaderPragmaQuery>	CArrayPPHeaderPragmaQueries;
typedef CArrayTemplate<SPPHeaderEvent>			CArrayPPHeaderEvents;
typedef CArrayTemplate<SPPHeaderName>			CArrayPPHeaderNames;
typedef CArrayTemplate<SPPHeaderSegment>		CArrayPPHeaderSegments;
typedef CArrayTemplate<CSourceFile*>			CArrayPPHeaderFiles;
typedef CHashSetTemplate<CSourceFile*>			CHashSetPPHeaderFiles;


//A header's preprocessed output, as one unit made it (with what it included), which another unit that includes the
//header with the same macros (asQueries, asPragmaQueries) gets without preprocessing it (CCPPPreprocessor's
//ReplayHeader).  The tokens' and expansions' text that isn't in a source file is in mcStrings; expansion indices are
//relative to the segment's first expansion.
struct SPPCachedHeader
{
	CSourceFile*					pcFile;
	CHeaderFiles*					pcHeaderNameMap;		//Where it was found (#include_next goes on from there).
	uint64							uiContext;				//The include directories and the includers' directories, hashed.

	CArrayPPHeaderQueries			asQueries;
	CArrayPPHeaderPragmaQueries		asPragmaQueries;
	CArrayPPHeaderNames				asDefined;				//Names it (or a header it included) defined or undefined.
	CArrayPPHeaderFiles				apcPragmaOnced;			//Files it (or a header it included) pragma'd once.

	//noinspection LockConsistency: filled in by the thread that makes the header and not changed once it is published; Forget is called with no unit being preprocessed.
	CArrayPPHeaderSegments			asSegments;
	CArrayPreprocessedTokens		asTokens;
	CArrayMacroExpansions			asExpansions;
	CArrayInactiveRegions			asInactiveRegions;
	CArrayDirectiveLines			asDirectiveLines;
	CArrayMacroPlaces				asMacroPlaces;			//Their names' text in mcStrings.
	CArrayPPHeaderEvents			asEvents;
	uint8							uiEndPendingFlags;		//Spacing of a macro at its end that expanded to nothing.
	size							uiTotalTokens;			//With its children's.
	CMemoryStackExtended			mcStrings;

	//noinspection LockConsistency: set as the header is published, holding the cache's lock, and not changed after; Forget is called with no unit being preprocessed.
	SPPCachedHeader*				psNext;					//Another kept with the same key (SPPHeaderCacheKey), older.
	CArrayPPHeaderFiles				apcFiles;				//The files its own records refer to, each once (NoteFiles).
	bool							bForget;				//Depends on the file being forgotten (CPPHeaderCache::Forget).

	void	Init(CSourceFile* pcFile, CHeaderFiles* pcHeaderNameMap, uint64 uiContext);
	void	Kill(void);
	char*	AddString(const char* szText, size uiLength);
	void	NoteFiles(void);
	bool	Refers(CHashSetPPHeaderFiles* pcFiles);
	void	AddFile(CSourceFile* pcFile);
};


//Where a header kept is found again: the header, where it was found and the context.  (No padding: two pointers then
//a uint64.)
struct SPPHeaderCacheKey
{
	CSourceFile*	pcFile;
	CHeaderFiles*	pcHeaderNameMap;
	uint64			uiContext;

	void	Init(CSourceFile* pcFile, CHeaderFiles* pcHeaderNameMap, uint64 uiContext);
};


//Headers' preprocessed output (SPPCachedHeader) kept by the builder for all its units, by the header and context.
//Units preprocessed at the same time share it: Get, and following psNext, only while it is locked (Lock).  A header
//is made whole before it is added (Publish), and doesn't change after.  They are freed by Kill.
class CPPHeaderCache
{
protected:
	CHashMapTemplate<SPPHeaderCacheKey, SPPCachedHeader*>	mcHeaders;	//The newest kept with a key; the rest follow psNext.
	//noinspection LockConsistency: only NumHeaders reads it without the lock, which is asked once the threads are done.
	CArrayTemplatePtr<SPPCachedHeader>	mapsHeaders;
	CMutex								mcMutex;
	size								muiHits;
	size								muiMisses;
	size								muiReplayedTokens;

public:
	void				Init(void);
	void				Kill(void);

	void				Lock(void);
	void				Unlock(void);
	SPPCachedHeader*	Get(CSourceFile* pcFile, CHeaderFiles* pcHeaderNameMap, uint64 uiContext);
	SPPCachedHeader*	New(CSourceFile* pcFile, CHeaderFiles* pcHeaderNameMap, uint64 uiContext);
	void				Publish(SPPCachedHeader* psHeader);
	void				Discard(SPPCachedHeader* psHeader);
	void				Count(size uiHits, size uiMisses, size uiReplayedTokens);
	void				Forget(CSourceFile* pcFile);
	void				Forget(CArrayPPHeaderFiles* papcFiles);

	size				NumHeaders(void) const;
	size				NumHits(void) const;
	size				NumReplayedTokens(void) const;

protected:
	void				Unlink(SPPCachedHeader* psHeader);
};


#endif // __P_P_HEADER_CACHE_H__
