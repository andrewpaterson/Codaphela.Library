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
#ifndef __C_P_P_INDEX_H__
#define __C_P_P_INDEX_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "BaseLib/HashMapPrimitiveTemplate.h"
#include "BaseLib/HashSetString.h"
#include "CPPSymbolKey.h"
#include "CPPIndexBodies.h"
#include "CPPSymbol.h"
#include "CPPSyntax.h"
#include "CPPSyntaxTree.h"


class CCPPSemanticPass;
struct SCPPResolvedName;
class CCPPSyntaxDeclarator;
class CCPPSyntaxParameter;
class CCPPSyntaxLinkageSpecification;
class CSourceFile;
struct SMacroExpansion;


enum ECPPIndexRole
{
	CPPIR_Declaration,
	CPPIR_Definition,		//A function with its body, a class or enum with its members.
	CPPIR_Reference,
};


//How a reference uses its symbol: what is around it in the syntax tree (CCPPIndex::FindUsageTypes), as IntelliJ
//IDEA's Find Usages groups usages.  A declaration's or definition's is what it is in too.
enum ECPPUsageType
{
	CPPUT_Other,				//Nothing more is known.
	CPPUT_Call,					//The function a call calls.
	CPPUT_Read,					//In an expression, read.
	CPPUT_Write,				//Assigned to, incremented or decremented, or a member a constructor initialises.
	CPPUT_TypeInExpression,		//A type in an expression: a cast, new, sizeof or a value constructed.
	CPPUT_TemplateArgument,		//In a template's arguments (CHolder<CFoo>, New<CFoo>()), or a type parameter's default.
	CPPUT_BaseClass,
	CPPUT_Field,				//In a data member's declaration (as its type).
	CPPUT_Local,				//In a local variable's declaration.
	CPPUT_Global,				//In a variable's declaration outside any class or function.
	CPPUT_Parameter,			//In a parameter's declaration.
	CPPUT_Function,				//In a function's declaration or definition: its return type, or its class in C::F.
	CPPUT_Alias,				//In a typedef, an alias or a using declaration.
	CPPUT_Documentation,		//Named by a reference in a documentation page, [`CShape::Init`].
	CPPUT_MacroUse,				//A macro expanded, or named in another macro's replacement list.
	CPPUT_MacroTest,			//A macro tested by #ifdef, #ifndef or defined().
	CPPUT_MacroUndef,			//A macro #undef'd.
	CPPUT_NumUsageTypes
};


//SCPPIndexLocation::uiFlags
#define CPPIF_AMBIGUOUS		0x01	//A call the parser can't tell the overload of: it is a reference of each it could be.
#define CPPIF_MACRO			0x02	//A name a macro made, where the macro was used: the text there is the macro's name,
//ARRAY_BLOCK, not the symbol's, CArrayBlock (as BaseLib's arrays were made).
#define CPPIF_C_LINKAGE		0x04	//A declaration inside extern "C": a function's or variable's label is only its name.
#define CPPIF_INTERNAL		0x10	//A declaration of a free function with internal linkage: static, or in an unnamed namespace.  Only its own unit can call it, and another unit's of the same name has the same key.
#define CPPIF_PRIVATE		0x20	//A declaration of a class's private member, in its class: only the class and its friends can use it.
#define CPPIF_WRITE_READ	0x40	//A write whose expression's value is used, so a read too: if (i++ > 3), while ((c = Next()) != 0).
#define CPPIF_INSTANCE		0x08	//A name in a template's declaration that the type checker resolved, which it does in the
//template's instances: mp->Init() in CHolder<M> is CFoo::Init in CHolder<CFoo>, and a
//reference of whatever else it is in another instance (CCPPIndex::FindFamily).
#define CPPIF_MACRO_BODY	0x80	//A name a macro's body gives its expansions, at the body's token in the #define:
//what the expansion resolved it to.  Where expansions resolve it differently, each symbol has the place and
//they are a family (CCPPIndex::FindFamily), as a template's names are.
#define CPPIF_TYPEDEF		0x100	//A typedef's or an alias's declaration: the index makes a typedef and a class of the same key
//one symbol, of the kind of the unit it read first, so a file that declares the name so is told by this
//(TestMap.cpp's typedef CMapIntInt isn't a reason to #include MapIntInt.h).


//Where a symbol is named in a file.
struct SCPPIndexLocation
{
	//noinspection LockConsistency: an index is merged into and read under its owner's lock (CWorkspaceIndex's mcIndexMutex).
	uint32	uiFile;
	//noinspection LockConsistency: as uiFile.
	int32	iLine;		//0 based.
	//noinspection LockConsistency: as uiFile.
	int32	iColumn;	//0 based.
	//noinspection LockConsistency: as uiFile.
	int32	iLength;
	uint16	uiFlags;	//CPPIF_ (first of the three: the place is 24 bytes, as it was with eight flags).
	//noinspection LockConsistency: as uiFile.
	uint8	uiRole;
	//noinspection LockConsistency: as uiFile.
	uint8	uiUsage;	//ECPPUsageType.
	//noinspection LockConsistency: as uiFile.
	int32	iContainer;	//The symbol of the class or function definition the name is in, -1 if it is in neither.
};


typedef CArrayTemplate<SCPPIndexLocation>	CArrayIndexLocations;


//What the syntax tree says about a name token, while a unit is added.  Zero is nothing known.
struct SCPPIndexToken
{
	CCPPSyntaxDeclarator*	pcDeclarator;	//The function declarator the token names.
	int32					iArguments;		//The callee of a call: its number of arguments plus one.
	bool					bDefinition;	//It names what a definition defines.
	CCPPSyntax*				pcContainer;	//The innermost class or function definition the token is in, NULL if none.
	bool					bTemplate;		//It is in a template's declaration.
	uint8					uiUsage;		//ECPPUsageType (FindUsageTypes).
	bool					bCLinkage;		//It names what a declaration inside extern "C" declares.
	bool					bInternal;		//It names a function a declaration gives internal linkage (CPPIF_INTERNAL).
	bool					bPrivate;		//It names a class's private member where the class declares it (CPPIF_PRIVATE).
	bool					bWriteRead;		//It is written by an expression whose value is used (CPPIF_WRITE_READ).
};


//Where a node is, for the usage types of the names in it (CCPPIndex::FindUsageTypes).
enum ECPPUsageScope
{
	CPPUS_Namespace,
	CPPUS_Class,
	CPPUS_Function,
};


struct SCPPUsageContext
{
	ECPPUsageScope	eScope;
	bool			bExpression;		//In an expression, whose names are read unless something says otherwise.
	bool			bTemplateArgument;	//In a template's argument list: everything in it is a template argument.
};


typedef CArrayTemplate<SCPPIndexToken>	CArrayIndexTokens;


//A name a unit declares or uses, before it is merged into an index.
struct SCPPIndexEntry
{
	uint32			uiKey;		//Index of its key in the unit's keys.
	uint32			uiFile;		//Index of its file in the unit's files.
	int32			iLine;
	int32			iColumn;
	int32			iLength;
	uint16			uiFlags;
	uint8			uiRole;
	uint8			uiUsage;	//ECPPUsageType.
	int32			iContainer;	//Index of the key of the class or function it is in, -1 if neither.
	bool			bKeptIndexed;	//Gathered even in a file another unit indexed (CCPPIndexedFiles): a name the semantic pass
								//resolved or a macro's body's.  CCPPIndex::Merge keeps it where it skips the file.
};


typedef CArrayTemplate<SCPPIndexEntry>	CArrayIndexEntries;


//A "//noinspection Name[, Name]" comment: the checks it names (HCP65-IDE's InspectionLib's, joined by commas) and
//the declaration or statement it applies to, the outermost one whose first token is the comment's next, from that
//token's place to its last token's (all 0 based).  IntelliJ IDEA's suppression comment.
struct SCPPIndexSuppression
{
	uint32	uiFile;
	int32	iFirstLine;
	int32	iFirstColumn;
	int32	iLastLine;
	int32	iLastColumn;
	CChars	szNames;
};


typedef CArrayTemplate<SCPPIndexSuppression>	CArrayIndexSuppressions;
void KillIndexSuppressions(CArrayIndexSuppressions* pasSuppressions);


//The marks of BaseLib's ThreadRole.h, for HCP65-IDE's InspectionLib's ThreadRole check.
enum ECPPThreadMark
{
	CPPTM_Role,		//THREAD_ROLE: a thread object.
	CPPTM_Runs,		//THREAD_RUNS: a function handing a job on to the thread.
	CPPTM_Waits,	//THREAD_WAITS: a function waiting for the thread.
	CPPTM_On,		//THREAD_ON: a function that runs on the thread.
	CPPTM_Resumes,	//THREAD_RESUMES: a function letting a thread it waited for go on (step 27).

	CPPTM_NumMarks
};


//A ThreadRole.h mark: the thread it names (SThreadName_Edits, THREAD_NAME's, is Edits), where the mark is written,
//the declaration it applies to (as a //noinspection comment's: the outermost one whose first token is the next after
//the mark and its semicolon, from that token's place to its last token's), and the symbol that declaration declares
//(the first name declared or defined in it).  A mark in a function's body marks nothing: it is kept, with no symbol,
//for the check to report.  All 0 based.
struct SCPPIndexThreadMark
{
	uint32	uiFile;
	int32	iLine;
	int32	iColumn;
	int32	iFirstLine;
	int32	iFirstColumn;
	int32	iLastLine;
	int32	iLastColumn;
	int32	iSymbol;		//In a unit, its key in the unit's keys; in an index, the symbol's index.  -1 if neither.
	uint8	uiKind;			//ECPPThreadMark.
	bool	bInBody;		//It is in a function's body, where a mark isn't allowed.
	CChars	szThread;
};


typedef CArrayTemplate<SCPPIndexThreadMark>	CArrayIndexThreadMarks;
void		KillIndexThreadMarks(CArrayIndexThreadMarks* pasMarks);
const char*	GetCPPThreadMarkName(ECPPThreadMark eKind);


//What a check of a unit found at a place (0 based) as the unit was gathered (CCPPIndexUnit::AddFinding): HCP65-IDE's
//InspectionLib's checks of a unit's syntax tree and of what its check said, which the index keeps for them (the index
//keeps no tree), each named by its check.
struct SCPPIndexFinding
{
	uint32	uiFile;
	int32	iLine;
	int32	iColumn;
	CChars	szCheck;
	CChars	szMessage;
};


typedef CArrayTemplate<SCPPIndexFinding>	CArrayIndexFindings;
void		KillIndexFindings(CArrayIndexFindings* pasFindings);


//What one translation unit declares and uses, gathered without touching an index (so units can be gathered on
//several threads at once) and then merged into one (CCPPIndex::Merge).
class CCPPIndexUnit
{
public:
	CArrayIndexEntries	masEntries;
	CHashSetString<>	mcKeys;			//The different keys, each by its index.
	CArrayInt			maiKinds;		//Each key's ECPPSymbolKind.
	CHashSetString<>	mcFiles;		//The files' names, each by its index.
	int32				miContainer;	//The key of the class or function the names added are in, -1 for neither.
	CArrayInt			maiBaseLinks;	//Triples: a class's key, one of its base classes' key and the file (in mcFiles) saying so.
	CArrayInt			maiVirtuals;	//Pairs: the key of a member function declared virtual, override or final, and the file.
	CArrayIndexSuppressions	masSuppressions;	//The //noinspection comments, their files in mcFiles.
	CArrayIndexThreadMarks	masThreadMarks;		//The ThreadRole.h marks, their files in mcFiles.
	CArrayIndexFindings		masFindings;		//What checks of the unit found, their files in mcFiles.
	CCPPIndexBodies		mcBodies;		//The function bodies, their files in mcFiles.
	CHashMapLongTemplate<int32>	mcCachedKeys;	//A symbol's (or a function declarator's) key, by its address: -1 if it has none.
	CSourceFile*		mpcLastFile;	//The file the last name added was in,
	int					miLastFile;		//and its index in mcFiles.

	void	Init(void);
	void	Kill(void);
	void	AddBase(const char* szClass, ECPPSymbolKind eClassKind, const char* szBase, ECPPSymbolKind eBaseKind, CSourceFile* pcFile);
	void	AddVirtual(const char* szFunction, ECPPSymbolKind eKind, CSourceFile* pcFile);
	int		AddFile(CSourceFile* pcFile);
	//noinspection DataClump: a finding is its place and its text, given as the checks have them (CCPPErrors's place and message); a struct would be made only to be taken apart.
	void	AddFinding(CSourceFile* pcFile, int32 iLine, int32 iColumn, const char* szCheck, const char* szMessage);

	void	Add(const char* szKey, ECPPSymbolKind eKind, SPreprocessedToken* psSource, ECPPIndexRole eRole, uint16 uiFlags, ECPPUsageType eUsage = CPPUT_Other);
	void	AddEntry(int iKey, SPreprocessedToken* psSource, ECPPIndexRole eRole, uint16 uiFlags, ECPPUsageType eUsage = CPPUT_Other);
	void	KeepIndexed(size uiFirst);
	void	AddDocumentationPlace(const char* szKey, ECPPSymbolKind eKind, const char* szPage, int32 iLine, int32 iColumn, int32 iLength);
	void	SetContainer(const char* szKey, ECPPSymbolKind eKind);
	int		AddKey(const char* szKey, ECPPSymbolKind eKind);
};


//Says which files another unit has already indexed, so a unit gathering names skips theirs (CCPPIndex::Gather): a
//header's names are the same in every unit that includes it, and an index keeps them once.
class CCPPIndexedFiles
{
public:
	virtual bool	IsIndexed(CSourceFile* pcFile) =0;
};


//Checks of a unit made as it is gathered, while its syntax tree and its check are there (the index keeps neither):
//HCP65-IDE's InspectionLib's (CUnitInspections), which this library doesn't know.  Each adds what it finds with
//CCPPIndexUnit::AddFinding, but in the files pcIndexed says are indexed already.  Called on the gathering threads, so
//it keeps nothing between units.
class CCPPIndexUnitChecks
{
public:
	virtual void	CheckUnit(CCPPTokeniser* pcTokeniser, CCPPSyntaxTree* pcTree, CCPPSemanticPass* pcPass, CCPPIndexUnit* pcDest, CCPPIndexedFiles* pcIndexed) =0;
};


//A class's base class, as a file says (its definition's file): forgotten with the file (CCPPIndex::RemoveFile).
struct SCPPIndexBaseLink
{
	int32	iClass;
	int32	iBase;
	uint32	uiFile;
};


//A member function declared virtual, override or final, in a file.
struct SCPPIndexVirtual
{
	int32	iFunction;
	uint32	uiFile;
};


typedef CArrayTemplate<SCPPIndexBaseLink>	CArrayIndexBaseLinks;
typedef CArrayTemplate<SCPPIndexVirtual>	CArrayIndexVirtuals;


//A symbol of the whole solution: the same in every translation unit that declares or uses it.
class CCPPIndexSymbol
{
public:
	CChars					mszKey;
	ECPPSymbolKind			meKind;
	CArrayIndexLocations	masLocations;
	//noinspection LockConsistency: an index is merged into and read under its owner's lock (CWorkspaceIndex's mcIndexMutex).
	CArrayInt				maiBases;		//A class's base classes, by symbol index (from CCPPIndex::masBaseLinks).
	//noinspection LockConsistency: as maiBases.
	CArrayInt				maiDerived;		//The classes that have it as a base, by symbol index.
	bool					mbVirtual;		//A member function a file declares virtual (masVirtuals); override and final don't make it one.

	void	Init(const char* szKey, ECPPSymbolKind eKind);
	void	Kill(void);

	size				NumLocations(void) const;
	SCPPIndexLocation*	GetLocation(size uiIndex);
	SCPPIndexLocation*	GetDefinition(void);
	SCPPIndexLocation*	GetDeclaration(void);
	SCPPIndexLocation*	GetDeclarationOrDefinition(void);
};


typedef CArrayTemplatePtr<CCPPIndexSymbol>	CArrayIndexSymbols;


//What every translation unit added to it declares and uses, by symbol (CCPPSymbolKey): for Go to Definition, Find All
//References and the refactorings built on them.  A header seen by many units is only indexed once.
//Design page: HCP65-IDE's HCP65IDE/HCP65IDE/Docs/ide/design/code-model.md

//What CCPPIndex::AnyBase asks of a class and of each class it derives from.
typedef bool (*FCPPIndexClassTest)(CCPPIndexSymbol* pcClass, const void* pvWith);

//How many classes up CCPPIndex::AnyBase follows the base links (a cycle a broken parse made would go round).
#define CPP_INDEX_MOST_BASE_DEPTH	32

class CCPPIndex
{
friend class CCPPIndexNameChildren;
friend class CCPPIndexContainerChildren;
friend class CCPPIndexHierarchyChildren;
friend class CCPPIndexUsageChildren;
friend class CCPPIndexSuppressedChildren;
friend class CCPPBodyBlocksFinder;
protected:
	CHashSetString<>		mcFiles;		//The files' names, each by its index (SCPPIndexLocation's uiFile).
	CArrayIndexSymbols		mapcSymbols;
	CHashSetString<>		mcKeys;			//The symbols' keys, each by its symbol's index in mapcSymbols.
	CHashMapLongTemplate<int32>	mcLocations;	//A name's place (LocationKey) to its symbol's index.
	CHashMapLongTemplate<int32>	mcSharedPlaces;	//The places more than one symbol is named at: a template's or a macro's body.
	CArrayIndexBaseLinks	masBaseLinks;	//Each class's base classes, by the files saying so; the symbols' maiBases and
	CArrayIndexVirtuals		masVirtuals;	//maiDerived and mbVirtual are made from these.
	CArrayIndexSuppressions	masSuppressions;	//The files' //noinspection comments (GatherSuppressions).
	CArrayIndexThreadMarks	masThreadMarks;		//The files' ThreadRole.h marks (GatherThreadMarks).
	CArrayIndexFindings		masFindings;		//What checks of the units found in the files (CCPPIndexUnit::AddFinding).
	CCPPIndexBodies			mcBodies;		//The files' function bodies (CCPPIndexBodies::Gather).
	CHashMapLongTemplate<int32>	mcHierarchyKeys;	//Each link's and virtual's key (GetHierarchyKey): each is kept once.

public:
	void				Init(void);
	void				Kill(void);

	void				AddUnit(CCPPTokeniser* pcTokeniser, CCPPSyntaxTree* pcTree, CCPPSemanticPass* pcPass = NULL, CCPPIndexUnitChecks* pcChecks = NULL);
	//noinspection DataClump: a unit's tokens, its tree and the files indexed are what each of its passes is given, as the parser gives them, not a record of their own.
	static void			Gather(CCPPTokeniser* pcTokeniser, CCPPSyntaxTree* pcTree, CCPPIndexUnit* pcDest, CCPPSemanticPass* pcPass = NULL, CCPPIndexedFiles* pcIndexed = NULL, CCPPIndexUnitChecks* pcChecks = NULL);
	void				Merge(CCPPIndexUnit* pcUnit);
	void				Merge(CCPPIndexUnit* pcUnit, CArrayInt* paiSkipped);
	void				RemoveFile(const char* szFileName);

	size				NumSymbols(void) const;
	CCPPIndexSymbol*	GetSymbol(size uiIndex);
	CCPPIndexSymbol*	FindSymbol(const char* szKey);
	int					FindSymbolIndex(const char* szKey);
	CCPPIndexSymbol*	FindSymbolAt(const char* szFileName, int iLine, int iColumn);
	bool				FindOverrides(CCPPIndexSymbol* pcFunction, CArrayInt* paiDest);
	bool				AnyBase(CCPPIndexSymbol* pcClass, FCPPIndexClassTest fTest, const void* pvWith);
	bool				IsDerivedFrom(CCPPIndexSymbol* pcClass, CCPPIndexSymbol* pcBase);
	size				FindFamily(CCPPIndexSymbol* pcSymbol, CArrayInt* paiDest, SCPPIndexLocation* psWhere = NULL);
	bool				IsSharedPlace(SCPPIndexLocation* psLocation);
	size				NumFiles(void) const;
	const char*			GetFileName(size uiFile);
	int					FindFileIndex(const char* szFileName);
	char*				Print(CChars* pszDest);
	size				NumSuppressions(void) const;
	SCPPIndexSuppression*	GetSuppression(size uiIndex);
	size				NumThreadMarks(void) const;
	SCPPIndexThreadMark*	GetThreadMark(size uiIndex);
	size				NumFindings(void) const;
	SCPPIndexFinding*	GetFinding(size uiIndex);
	CCPPIndexBodies*	GetBodies(void);

	static bool			GetMacroUse(CCPPTokeniser* pcTokeniser, SPreprocessedToken* psSource, SPreprocessedToken* psDest);
	static CCPPSyntax*	FindAppliedTo(CCPPTokeniser* pcTokeniser, CCPPSyntaxTree* pcTree, CSourceFile* pcFile, int32 iFirst, SPreprocessedToken** ppsLast);
	static bool			ReadSuppressedNames(const char* szComment, int32 iLength, CChars* pszDest, int32* piEnd = NULL);

protected:
	void				PrintPlace(CChars* pszDest, uint32 uiFile, int32 iLine, int32 iColumn);
	void				PrintRange(CChars* pszDest, uint32 uiFile, int32 iFirstLine, int32 iFirstColumn, int32 iLastLine, int32 iLastColumn);
	bool				AnyBaseFrom(CCPPIndexSymbol* pcClass, FCPPIndexClassTest fTest, const void* pvWith, int iDepth);
	static void			GatherMacros(CCPPTokeniser* pcTokeniser, CCPPIndexUnit* pcDest, CCPPIndexedFiles* pcIndexed);
	static void			GatherSuppressions(CCPPTokeniser* pcTokeniser, CCPPSyntaxTree* pcTree, CCPPIndexUnit* pcDest, CCPPIndexedFiles* pcIndexed);
	static void			GatherSuppression(CCPPTokeniser* pcTokeniser, CCPPSyntaxTree* pcTree, CSourceFile* pcFile, const char* szNames, int32 iEnd, CCPPIndexUnit* pcDest);
	static CCPPSyntax*	FindSuppressed(CCPPSyntax* pcNode, int32 iToken, bool bRoot);
	static void			GatherThreadMarks(CCPPTokeniser* pcTokeniser, CCPPSyntaxTree* pcTree, CArrayIndexTokens* pasTokens, size uiFirstEntry, CCPPIndexUnit* pcDest, CCPPIndexedFiles* pcIndexed);
	static void			GatherThreadMark(CCPPTokeniser* pcTokeniser, CCPPSyntaxTree* pcTree, CArrayIndexTokens* pasTokens, size uiFirstEntry, size uiFirst, size uiEnd, ECPPThreadMark eKind, SMacroExpansion* psExpansion, CCPPIndexUnit* pcDest);
	static int			FindThreadMarkKind(SMacroExpansion* psExpansion);
	static int32		FindMarkedKey(CArrayIndexTokens* pasTokens, size uiFirstEntry, int32 iFirst, SCPPIndexThreadMark* psMark, CCPPIndexUnit* pcDest);
	void				MergeFindings(CCPPIndexUnit* pcUnit, CArrayInt* paiFiles, CArrayInt* paiSkipped);
	static void			GatherToken(CCPPSymbolKey* pcKeys, SCPPTokenSymbol* psSymbol, SCPPIndexToken* psToken, SPreprocessedToken* psSource, uint16 uiFlags, CCPPIndexUnit* pcDest);
	static bool			IsResolvedAsBound(SCPPTokenSymbol* psSymbol, SCPPResolvedName* psResolved, CCPPSemanticPass* pcPass);
	static void			GatherResolved(CCPPSymbolKey* pcKeys, SCPPResolvedName* psResolved, SPreprocessedToken* psSource, uint16 uiFlags, ECPPUsageType eUsage, CCPPIndexUnit* pcDest);
	static int			GetUnitKey(CCPPSymbolKey* pcKeys, CCPPSymbol* pcSymbol, CCPPSyntaxDeclarator* pcDeclarator, CCPPIndexUnit* pcDest);
	static void			GatherReferenceToOverload(CCPPSymbolKey* pcKeys, CCPPSymbol* pcSymbol, int iArguments, SPreprocessedToken* psSource, ECPPUsageType eUsage, CCPPIndexUnit* pcDest);
	static void			FindNames(CCPPTokeniser* pcTokeniser, CCPPSyntax* pcNode, CArrayIndexTokens* pasTokens, bool bInDefinition, bool bCLinkage);
	static bool			IsCLinkage(CCPPTokeniser* pcTokeniser, CCPPSyntaxLinkageSpecification* pcLinkage);
	static void			FindContainers(CCPPSyntax* pcNode, CArrayIndexTokens* pasTokens);
	static bool			IsOfFunctionType(CCPPSyntaxParameter* pcParameter, CCPPSyntax* pcContainer);
	static void			FindUsageTypes(CCPPSyntax* pcNode, CArrayIndexTokens* pasTokens, SCPPUsageContext* psContext);
	static void			FillUsageType(CCPPSyntax* pcNode, CArrayIndexTokens* pasTokens, ECPPUsageType eUsage);
	static SCPPIndexToken*	SetNameUsageType(CCPPSyntax* pcExpression, CArrayIndexTokens* pasTokens, ECPPUsageType eUsage);
	static bool			IsValueUsed(CCPPSyntax* pcExpression);
	static ECPPUsageType	GetDeclarationUsageType(CCPPSyntax* pcNode, ECPPUsageScope eScope);
	static ECPPUsageType	GetSymbolUsageType(CCPPSymbol* pcSymbol, ECPPUsageType eUsage);
	static void			FindHierarchy(CCPPTokeniser* pcTokeniser, CCPPSymbolKey* pcKeys, CCPPSyntaxTree* pcTree, CCPPSyntax* pcNode, CCPPIndexUnit* pcDest);
	static void			GatherVirtual(CCPPTokeniser* pcTokeniser, CCPPSymbolKey* pcKeys, CCPPSyntaxTree* pcTree, CCPPSyntaxDeclarator* pcDeclarator, bool bVirtual, CCPPIndexUnit* pcDest);
	static CSourceFile*	GetTokenFile(CCPPTokeniser* pcTokeniser, int32 iToken);
	static int64		GetHierarchyKey(int32 iFirst, int32 iSecond, uint32 uiFile);
	void				AddBaseLink(int32 iClass, int32 iBase, uint32 uiFile);
	void				AddVirtual(int32 iFunction, uint32 uiFile);
	void				RemakeHierarchy(void);
	static void			AddClosure(CArrayIndexSymbols* papcSymbols, int iSymbol, bool bBases, CArrayInt* paiDest);
	static bool			GetContainerKey(CCPPSymbolKey* pcKeys, CCPPSyntaxTree* pcTree, CCPPSyntax* pcContainer, CChars* pszDest, ECPPSymbolKind* peKind);
	int					GetSymbolIndex(const char* szKey, ECPPSymbolKind eKind);
	void				AddKeptSymbols(CCPPIndexUnit* pcUnit, CArrayInt* paiSkipped, CArrayInt* paiSymbols);
	void				AddKeptSymbol(CCPPIndexUnit* pcUnit, CArrayInt* paiSymbols, size uiKey);
	uint32				GetFileIndex(const char* szFileName);
	void				AddLocation(int iSymbol, SCPPIndexLocation* psLocation);
};


int64 GetCPPIndexLocationKey(uint32 uiFile, int iLine, int iColumn);
size FindCPPMemberNameStart(const char* szKey);
size FindCPPKeyNameEnd(const char* szKey, size uiStart);


#endif // __C_P_P_INDEX_H__

