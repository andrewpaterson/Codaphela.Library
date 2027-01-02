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
#ifndef __C_P_P_UNIT_H__
#define __C_P_P_UNIT_H__
//The memory map (the user, 2026-10-23): 0000:0000 to 0000:FFFF are pseudo registers and
//scratch memory, programs start at 0001:0000 and the stack works down from 001F:FFFC.
#define CPP65_PROGRAM_ADDRESS		0x10000
#define CPP_EXCEPTIONS_LABEL		"R_Exceptions"	//Defined by a program built with exceptions (CCPPUnit::AppendRuntime).
#define CPP65_STACK_TOP				0x1FFFFF
#define CPP65_HEAP_ADDRESS			0x80000		//Libc65's malloc heap (stdlib.cpp HEAP_START); a program ends below it.
#define CPP65_MAX_ASSOCIATED_DEPTH	16		//How deep a type's bases and template arguments are followed for associated namespaces.
#define CPP65_INLINE_MEMCPY			64		//memcpy of at most this many bytes, a constant, is copied in place...
#define CPP65_INLINE_MEMCPY_SIZE	8		//...or, preferring size (CCPPCompileOptions::mePrefer), this many: about what the call's own code is.
#define CPP65_BACKEND_SCRATCH_CHUNK	(256 KB)	//The back end's arena (CCPPUnit::GetBackendScratch) grows by chunks this big.
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ScratchPadAllocator.h"
#include "CPPSyntaxes.h"
#include "CPP65Type.h"
#include "CPPVariable.h"
#include "CPPFunction.h"
#include "CPPTemplate.h"
#include "CPPMangler.h"
#include "CPPContext.h"
#include "CPPDiagnostics.h"
#include "CPPUnitData.h"
#include "CPP65DebugWriter.h"
#include "CPPBinder.h"
#include "CPPDeclarators.h"
#include "CPPFunctionDeclarer.h"
#include "CPPGlobals.h"
#include "CPPClasses.h"
#include "CPPEnums.h"
#include "CPPTemplateHeads.h"
#include "CPPTemplateDefinitions.h"
#include "CPPAttributes.h"
#include "CPPTarget.h"
#include "CPP65Assembly.h"
#include "CPP65TypeChecker.h"
#include "CPPCompileStatistics.h"
#include "CPPLambda.h"
#include "CPPConstantFolder.h"
#include "CPPClosures.h"
#include "CPPClassData.h"
#include "CPPStrings.h"
#include "CPPCheck.h"
#include "CPPUnitObserver.h"
#include "CPPWarnings.h"
#include "CPPBuiltins.h"
#include "CPPExceptions.h"
#include "CPPDesugarings.h"
#include "CPPPacks.h"
#include "CPPArgumentBinder.h"
#include "CPPTemplateEntities.h"
#include "CPPInstantiator.h"


class CCPPSymbol;
class CCPPClass;
class CIRImports;
class CIRImportsUse;
class CAsmProfile;
class CCPPErrors;
class CCPPCompileOptions;
class CCTString;
class CCTUserLiteral;
//How well an argument converts to a parameter, best last.
enum ECPPConversionRank
{
	CPPCR_None,
	CPPCR_RvalueToReference,	//A class rvalue bound to T& that isn't const, as MSVC lets it: worse than any conversion C++
								//allows, ellipsis too, so chosen only when nothing else takes the argument (as MSVC does).
	CPPCR_Ellipsis,
	CPPCR_UserDefined,		//A conversion function whose result then needs a conversion.
	CPPCR_UserDefinedExact,	//A converting constructor, or a conversion function whose result matches (or promotes).
	CPPCR_Boolean,		//A pointer to bool, worse than the other conversions.
	CPPCR_Conversion,
	CPPCR_Promotion,
	CPPCR_FixedPromotion,	//An enum's value to its fixed underlying type, better than to what that promotes to.  [over.ics.rank] 4
	CPPCR_Qualification,	//An exact match but for const or volatile added: worse than the same type.  [over.ics.rank] 3.2.6
	CPPCR_RvalueToConst,	//An object with no name bound to const T&: exact, but T&& takes it better, or a function to T&&, which
								//T& takes better.  [over.ics.rank] 3.2.3, 3.2.4
	CPPCR_Exact,
};


//What a function has while it is entered (CCPPUnit::EnterFunction): its parameters and locals, and the function
//parameter packs it can expand.  The unit's first is no function's: what is asked of when none is entered.
struct SCPPFunctionScope
{
	CArrayCPPVariables	apcLocals;
	CCPPFunctionPacks	cFunctionPacks;
};


typedef CArrayTemplatePtr<SCPPFunctionScope>	CArrayCPPFunctionScopes;




#define CPP65_BUILTIN_PREFIX			"__builtin_"
#define CPP65_BUILTIN_PREFIX_LENGTH		10


class CCPP65IRFrontEnd;
class CCPPConstants;
class CCTInt;
class CCPPSemanticPass;


class CCPPTokenMarks;


//A header declaration left unparsed, and what it was in where it was passed: once it is parsed it is declared there.
struct SCPPLazyPlace
{
	CCPPSyntaxLazyDeclaration*	pcLazy;
	CCPPScope*					pcNamespace;
	bool						bCLinkage;
	bool						bExtern;
};


typedef CArrayTemplate<SCPPLazyPlace>	CArrayCPPLazyPlaces;


//Generates 65C64 or W65C816 assembly (Assembler65Lib syntax) from a parsed translation unit: the declarations,
//types, globals and start up here, and every function body as IR (CPP65IRFrontEnd, IR.txt) generated by the
//target's IR back end.  The calling convention and the parts of C++ that are supported are in CPP65Generator.txt.
//
//Check only works out the types of the unit's expressions, for CCPPSemanticPass: no code is generated and it keeps
//going past what it can't type (CCPPCheck).
class CCPPUnit : public CCPPRuntimeWriter
{
protected:
	CCPPPacks				mcPacks;			//The parameter packs, and what expands them.
	CCPPTemplateEntities	mcTemplateEntities;	//What templates' arguments name by address.
	CCPPArgumentBinder		mcArgumentBinder;	//The arguments bound to templates' parameters.
	CCPPInstantiator		mcInstantiator;		//The templates and their instances.
	CCPPDesugarings			mcDesugarings;		//What the compiler makes once for a node.
	CCPPExceptions			mcExceptions;		//Exception specifications.
	CCPPBuiltins			mcBuiltins;			//The builtins the compiler does.
	CCPPWarnings			mcWarnings;			//Warns of what a 16 bit int makes wrong.
	CCPPUnitObserver		mcNoObserver;		//Hears nothing: the observer when code is made.
	CCPPUnitObserver*		mpcObserver;		//Told what the unit works out: the semantic pass when it checks.
	CCPPCheck				mcCheck;			//The IDE's check of the unit as written.
	CCPPStrings				mcStrings;			//Decodes string literals.
	CCPPClassData			mcClassData;		//Writes classes' vtables, VTTs and type info.
	CCPPClosures			mcClosures;			//The lambdas' closures.
	CCPPConstantFolder		mcFolder;			//Works out constant expressions' values.
	CCPPSyntaxTree*			mpcTree;
	CCPPTokeniser*			mpcTokeniser;
	CCPP65Types				mcTypes;
	CCPPTarget*				mpcTarget;

	CChars					mszCode;
	CArrayChars				maszRuntime;		//The runtime routines' labels the unit calls: linked (soft float), or written into the unit (AppendRuntime).
	CCPPDiagnostics			mcDiagnostics;		//The errors, the warnings, and when nothing is said.

	CArrayCPPVariables		mapcGlobals;
	CArrayCPPFunctions		mapcFunctions;
	CMapCPPFunctionsOfNames	mcFunctionsOfNames;	//mapcFunctions by name (FirstFunctionOfName).
	CArrayCPPFunctions		mapcQueue;			//Functions to generate, first queued first...
	size					muiQueueNext;		//...from this one: those before it have been.
	CArrayChars				maszEmitted;		//Labels of the functions, vtables, thunks and runtime routines written.
	bool					mbBadCast;			//A dynamic_cast to a reference calls R_BadCast (UseBadCast).
	bool					mbRecursiveInit;	//A guarded static local calls R_RecursiveInit if it is reached again while being made.

	CCPPUnitData			mcData;				//What the unit has other than code: globals, the init and fini tables, strings.
	CCPP65DebugWriter		mcDebugWriter;		//With a line table: its debug directives' types and its globals.
	CCPPContext				mcContext;			//Where the compiler is: the template arguments, the namespace, the linkage, the function.
	CCPPBinder				mcBinder;			//What each call, name and member is, worked out in one place.
	CCPPDeclarators			mcDeclarators;
	CCPPFunctionDeclarer	mcFunctionDeclarer;	//Declares the functions.
	CCPPAttributes			mcAttributes;		//The attributes declarations are written with.
	CCPPTemplateDefinitions	mcTemplateDefinitions;	//That each definition that begins with template<...> is the only one of what it defines.
	CCPPTemplateHeads		mcTemplateHeads;	//That a declaration outside a class begins with the template<...> its name needs.
	CCPPEnums				mcEnums;			//The enums: their types and their enumerators' values.
	CCPPClasses				mcClasses;			//The classes: made, laid out and checked.
	CCPPGlobals				mcGlobals;			//The data of static storage, and what makes and destroys it.
	CCPPMangler				mcMangler;			//Makes the labels.
	CArrayCPPFunctionScopes	mapsFunctionScopes;	//The functions entered, the last the one being written (GetLocals, GetFunctionPacks).
	int						miLabels;
	CCPP65IRFrontEnd*		mpcIRFrontEnd;		//Writes every function body as IR.
	CCPPConstants*			mpcConstants;		//Works out the constants that take running the IR (constexpr).
	CCPP65TypeChecker		mcTypeChecker;		//Works out expressions' types (TypeOf).
	CIRImports*				mpcImports;			//Other units' functions the IR inliner may use (SetImports), NULL for none.
	size					muiImportsTurn;		//The unit's turn with them (CIRImports::BeginTurn).
	bool					mbMissedImports;	//The unit must be generated again (MissedImports).
	CAsmProfile*			mpcFrameProfile;	//Measured functions, for the W65C816's aligned frames (SetFrameProfile), or NULL.
	bool					mbListing;			//The code has comments with the C++ source lines it is for (SetListing).
	bool					mbLineTable;		//The code has .line and .fingerprint directives, for the linker's line table (SetLineTable).
	bool					mbNoFloats;			//Floating point in the code it writes is an error (SetNoFloats): a kernal's units.
	bool					mbCompiledBefore;	//The same text was compiled before with no error (SetCompiledBefore): nothing is done only to report.
	int64					mlliCompileTime;	//When the unit was compiled (seconds since 1970), for .fingerprint.
	CSpillStore*			mpcSpillStore;		//Where the functions' code waits until the unit is assembled (SetSpillStore),
	uint32					muiSpillUnit;		//by the unit's number.
	CMemorySpillStore		mcMemorySpillStore;	//The spill store when none is set.
	CScratchPadAllocator	mcBackendScratch;	//The W65C816 back end's working arrays and strings, for one function at a time (CIRW65C816Backend::SetScratch).
	CArrayLargeTemplate<uint16>	mauiCodePieces;	//Per function written by the IR front end: how many pieces its code is in.
	CCPPSemanticPass*		mpcSemanticPass;	//Check only: what names resolved to goes here.  NULL when generating.
	CArrayCPPLazyPlaces		masLazyPlaces;		//The header declarations Declarations passed unparsed, in their order, but those declared since (DeclareLoaded)...
	CArraySyntax			mapcLoaded;			//...which are here, for the check to go on from (GetLoadedDeclarations).
	CCPPCompileStatistics*	mpcStatistics;		//What compiling the unit is counted and timed in (SetStatistics): the builder's for the unit...
	CCPPCompileStatistics	mcOwnStatistics;	//...or the unit's own when none is set.
	CCPPCompileOptions*		mpcOptions;			//How the unit is compiled where there is a choice (SetOptions): the builder's, or the defaults.

public:
	//What the classes that work for the unit ask it for.
	CCPP65Types*			GetTypes(void);
	CCPPContext*			GetContext(void);
	CCPPDiagnostics*		GetDiagnostics(void);
	CCPPBinder*				GetBinder(void);
	CCPPConstants*			GetConstants(void) const;
	CCPPConstantFolder*		GetFolder(void);
	CCPPClosures*			GetClosures(void);
	CCPPClassData*			GetClassData(void);
	CCPPStrings*			GetStrings(void);
	CCPPCheck*				GetCheck(void);
	CCPPUnitObserver*		GetObserver(void);
	CCPPWarnings*			GetWarner(void);
	CCPPBuiltins*			GetBuiltins(void);
	CCPPExceptions*			GetExceptions(void);
	CCPPDesugarings*		GetDesugarings(void);
	CCPPPacks*				GetPacks(void);
	CCPPTemplateEntities*	GetTemplateEntities(void);
	CCPPArgumentBinder*		GetArgumentBinder(void);
	CCPPInstantiator*		GetInstantiator(void);
	CCPPDeclarators*		GetDeclarators(void);
	CCPPFunctionDeclarer*	GetFunctionDeclarer(void);
	CCPPNames*				GetNames(void);
	CCPPGlobals*			GetGlobals(void);
	CCPPClasses*			GetClasses(void);
	CCPPEnums*				GetEnums(void);
	CCPPTemplateHeads*		GetTemplateHeads(void);
	CCPPTemplateDefinitions*	GetTemplateDefinitions(void);
	CCPPAttributes*			GetAttributes(void);
	CArrayCPPVariables*		GetGlobalVariables(void);
	CArrayCPPFunctions*		GetFunctions(void);
	CCPP65IRFrontEnd*		GetIRFrontEnd(void) const;
	CCPPMangler*			GetMangler(void);
	CCPPUnitData*			GetData(void);
	CCPP65DebugWriter*		GetDebugWriter(void);
	CCPP65TypeChecker*		GetTypeChecker(void);
	CChars*					GetCode(void);
	CArrayCPPTemplates*		GetTemplates(void);
	CArrayCPPVariables*		GetLocals(void);
	CCPPFunctionPacks*		GetFunctionPacks(void);
	CArrayLargeTemplate<uint16>*	GetCodePieces(void);
	int*					GetLabelCounter(void);
	CCPPTarget*				GetTarget(void) const;
	CIRImports*				GetImports(void) const;
	CCPPTokeniser*			GetTokeniser(void) const;
	CCPPSyntaxTree*			GetTree(void) const;
	CSpillStore*			GetSpillStore(void) const;
	CCPPSemanticPass*		GetSemanticPass(void) const;
	CAsmProfile*			GetFrameProfile(void) const;
	uint32					GetSpillUnit(void) const;
	size					GetImportsTurn(void) const;
	bool					HasLineTable(void) const;
	bool					HasListing(void) const;
	bool					HasNoFloats(void) const;
	int64					GetCompileTime(void) const;

	void					Init(CCPPSyntaxTree* pcTree, CCPPTarget* pcTarget = NULL);
	void					Kill(void);

	bool					Generate(CChars* pszDest);
	bool					Generate(CCPP65Assembly* pcDest);
	bool					GenerateProgram(CChars* pszDest);
	CCPPErrors*				GetErrors(void);
	CCPPErrors*				GetWarnings(void);
	int						NumErrors(void) const;
	void					GetExternals(CArrayChars* paszLabels);
	void					SetImports(CIRImports* pcImports, size uiTurn);
	bool					MissedImports(void);
	bool					GenerateBeforeTurn(void);
	void					CheckContext(void);
	bool					GenerateAfterTurn(CCPP65Assembly* pcDest);
	CIRImportsUse*			GetImportsUse(void) const;
	void					SetFrameProfile(CAsmProfile* pcProfile);
	void					SetListing(bool bListing);
	void					SetLayouts(bool bLayouts);
	void					SetLineTable(bool bLineTable, int64 lliCompileTime);
	void					SetNoFloats(bool bNoFloats);
	void					SetCompiledBefore(bool bCompiledBefore);
	bool					IsCompiledBefore(void) const;
	bool					IsCSource(void) const;
	void					SetSpillStore(CSpillStore* pcStore, uint32 uiUnit = 0);
	void					SetStatistics(CCPPCompileStatistics* pcStatistics);
	void					SetOptions(CCPPCompileOptions* pcOptions);
	void					SetSemanticPass(CCPPSemanticPass* pcPass);
	CCPPCompileOptions*		GetOptions(void) const;
	CCPPCompileStatistics*	GetStatistics(void) const;
	CScratchPadAllocator*	GetBackendScratch(void);
	void					GetMissingCallees(CArrayChars* paszNames);
	void					GetTestedCallees(CArrayChars* paszNames);
	void					GetLayouts(CArrayChars* paszLines);

	//Declarations, functions and statements.  CPPUnit.cpp

	CChars*					Line(const char* szText);
	void					AppendName(CChars* psz, int64 lliName);
	int64					GetName(CCPPSyntaxDeclarator* pcDeclarator);

	void					EnterFunction(CCPPFunction* pcFunction);
	void					LeaveFunction(void);
	void					PushFunctionScope(void);
	void					PopFunctionScope(void);
	CCPPFunction*			AddFunction(CCPPClass* pcClass, int64 lliName, ECPPFunctionKind eKind, SCPP65Type* psReturn);
	CCPPFunction*			AddUnlistedFunction(CCPPClass* pcClass, int64 lliName, ECPPFunctionKind eKind, SCPP65Type* psReturn);
	CCPPFunction*			FirstFunctionOfName(int64 lliName);
	void					RequireFunction(CCPPFunction* pcFunction);
	void					Unqueue(CCPPFunction* pcFunction);
	bool					Emit(CChars* pszLabel);
	bool					Declarations(CArraySyntax* papcDeclarations);
	bool					Declaration(CCPPSyntax* pcDeclaration, bool bOutside);
	bool					DeclareLoaded(void);
	void					DeclareNamed(CCPPScope* pcNamespace, int64 lliName);
	CArraySyntax*			GetLoadedDeclarations(void);
	bool					IsScopeDeclaration(CCPPSyntax* pcDeclaration);
	CCPPVariable*			AddVariable(CArrayCPPVariables* papcVariables, CCPPSymbol* pcSymbol, SCPP65Type* psType, ECPPStorage eStorage, int iOffset);
	void					FreeVariables(CArrayCPPVariables* papcVariables);
	CCPPVariable*			GetVariable(CCPPSymbol* pcSymbol);

	bool					Function(CCPPSyntaxFunctionDefinition* pcDefinition, CCPPClass* pcClass);
	void					GenerateFunction(CCPPFunction* pcFunction);
	void					GenerateFunctionAsNeeded(CCPPFunction* pcFunction);
	bool					GenerateQueued(void);
	bool					GenerateDefinition(CCPPFunction* pcFunction);
	bool					WriteBody(CCPPFunction* pcFunction);
	void					AddParameters(CCPPFunction* pcFunction, CCPPSyntaxDeclarator* pcDeclarator = NULL);
	void					AppendUnsupported(CChars* psz);
	bool					Supported(SCPP65Type* psType, CCPPSyntax* pcNode);
	bool					AllocateLocals(CCPPSyntax* pcNode);
	bool					CheckTypedefs(CCPPSyntaxSimpleDeclaration* pcDeclaration);
	bool					CheckDeclaredTypes(CCPPSyntax* pcDeclaration, bool bObjects);
	bool					AnonymousLocal(CCPPSyntaxClassSpecifier* pcSpecifier);
	bool					StaticAssert(CCPPSyntaxStaticAssert* pcAssert);
	bool					ClassStaticAsserts(CCPPSyntaxClassSpecifier* pcSpecifier);
	bool					IsCLinkage(CCPPSyntaxLinkageSpecification* pcLinkage);
	void					AppendRuntime(void);
	void					UseBadCast(void) { mbBadCast = true; }
	void					UseRecursiveInit(void) { mbRecursiveInit = true; }
	CArrayChars*			GetRuntimeCalls(void) override;
	bool					BeginRuntime(const char* szName) override;
	CChars*					GetRuntimeCode(void) override;
	void					RuntimeError(const char* szMessage) override;
	bool					IsRestrictPointer(CCPPSyntaxDeclarator* pcDeclarator);
	SCPP65Type*				QualifiedPointer(SCPP65Type* psType, CCPPSyntaxPointerOperator* pcPointer);
	SCPP65Type*				ParameterVariableType(SCPP65Type* psType, CCPPSyntaxParameter* pcParameter);


	//The names of a function's and a name's components.  CPPUnitLabels.cpp
	int64					GetFunctionName(CCPPSyntaxNameComponent* pcComponent);
	int64					GetFunctionName(CCPPSyntaxName* pcName);
	int64					GetOperatorName(ECppTokens eToken, bool bArray);
	int64					GetComponentName(CCPPSyntaxNameComponent* pcComponent);
};


#endif // __C_P_P_UNIT_H__
