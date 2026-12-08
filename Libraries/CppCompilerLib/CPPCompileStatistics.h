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
#ifndef __C_P_P_COMPILE_STATISTICS_H__
#define __C_P_P_COMPILE_STATISTICS_H__
#include "BaseLib/PrimitiveTypes.h"
#include "BaseLib/Chars.h"


//What a unit's compiling time is spent on.  A phase begun inside another takes the time from it until it ends, so
//each phase's time is its own (the types worked out while a body is written aren't the front end's).
enum ECPPCompilePhase
{
	CPPCP_Preprocess,
	CPPCP_Tokenise,
	CPPCP_Parse,
	CPPCP_Declarations,		//The generator outside function bodies: declarations, classes, templates, data.
	CPPCP_Types,			//Expressions' types (CCPP65TypeChecker).
	CPPCP_FrontEnd,			//Function bodies written as IR.
	CPPCP_Inline,			//Inlining and the passes over the whole unit.
	CPPCP_Optimise,			//CIROptimiser.
	CPPCP_BackEnd,			//IR to the target's code.
	CPPCP_CodePasses,		//The passes over the code a back end wrote.
	CPPCP_Assemble,
	CPPCP_Link,
	CPPCP_NumPhases
};


//What is counted while a unit is compiled.
enum ECPPCompileCount
{
	CPPCC_Functions,				//Function bodies written as IR.
	CPPCC_TypeOf,					//CCPP65TypeChecker::TypeOf calls...
	CPPCC_TypeOfWorkedOut,			//...whose answer wasn't remembered.
	CPPCC_QuietTrials,				//CCPPDiagnostics::BeginQuiet calls that weren't inside another...
	CPPCC_QuietTrialsFailed,		//...and how many of them ended with an error noted.
	CPPCC_FindFunction,				//The ways in to choosing a function, each counted as it is called.
	CPPCC_FindNamedFunction,
	CPPCC_FindAddressedFunction,
	CPPCC_FindAssociatedFunction,
	CPPCC_FindOperator,
	CPPCC_FindFreeOperator,
	CPPCC_FindStaticFunction,
	CPPCC_FindConversion,
	CPPCC_FindMemberTemplate,
	CPPCC_ChooseMemberTemplate,
	CPPCC_ChooseTemplate,
	CPPCC_GetCallTemplate,
	CPPCC_Candidates,				//The functions of the name FindFunction looked at...
	CPPCC_CandidatesViable,			//...and those that took the arguments, which it chose between.
	CPPCC_BoundCalls,				//Calls asked what they are (CCPPBinder::Bind)...
	CPPCC_BoundCallsResolved,		//...and those whose answer wasn't remembered.
	CPPCC_FindFunctionAgain,		//FindFunction calls for a node and name it had chosen for before.
	CPPCC_PackExpansions,			//Calls whose pack arguments were expanded (ExpandPackArguments)...
	CPPCC_PackExpansionNodes,		//...and the syntax nodes made for them.
	CPPCC_UnsupportedExits,			//CCPP65IRFrontEnd::Unsupported calls.
	CPPCC_Code65Loaded,				//A 65C64 function's code decoded for a pass over it...
	CPPCC_Code65Refused,			//...and those it couldn't be (the pass leaves the code as it is).
	CPPCC_Dominators,				//CIRDominators::Compute calls by the optimiser, the inliner and the back ends.
	CPPCC_OptimisedFunctions,		//CIROptimiser::Optimise calls...
	CPPCC_OptimiserRounds,			//...and the rounds of passes they ran.
	CPPCC_ClassLayouts,				//Classes laid out (CCPPClasses::LayoutClass)...
	CPPCC_ClassLayoutsWhereDefined,	//...and those of them laid out where they are defined, to check override and final.
	CPPCC_NamedInstanceNodes,		//Syntax nodes CCPPCheck::ReportNamedInstances looked at.
	CPPCC_ErrorsTakenAway,			//Errors made and then taken off the unit's list (CCPPErrors::Truncate).
	CPPCC_ReportedAgain,			//Work done a second time only to say its errors (ReportTypeOf, CCPPFunctionDeclarer::ReportFailed).
	CPPCC_Constants,				//CCPPConstantFolder::Constant calls...
	CPPCC_ConstantsFolded,			//...those the tree folder answered (FoldConstant)...
	CPPCC_ConstantsRun,				//...and those that took RunConstant.
	CPPCC_FloatConstants,			//CCPPConstantFolder::FloatConstant calls...
	CPPCC_FloatConstantsFolded,		//...and those it answered.
	CPPCC_BaseWalks,				//Calls of the unit's functions that walk a class's bases, each call of a walk that calls itself counted.
	CPPCC_PlaceOf,					//CCPP65TypeChecker::PlaceOf calls...
	CPPCC_PlaceWorkedOut,			//...that ran the type checker's Place (CCPP65TypeChecker::PlaceFact).
	CPPCC_IsRvalue,					//CCPP65TypeChecker::IsRvalue, IsObject, MakesObject and IsObjectLvalue calls: what an expression is,
	CPPCC_IsObject,					//asked again each time (SemanticLayerPlan.txt, question 4).
	CPPCC_MakesObject,
	CPPCC_IsObjectLvalue,
	CPPCC_NumCounts
};


//What a pass did (CountPass), for a pass that has a number and a name: the optimiser's.
struct SCPPPassStatistics
{
	const char*		szName;				//NULL for a pass that hasn't run.
	uint64			uiRuns;
	uint64			uiChanged;			//The runs that changed their function...
	uint64			uiChangedFirst;		//...of them, those in the function's first round of passes...
	uint64			uiChangedLate;		//...and those in its third round or a later one.
	int64			lliMicroseconds;	//When the times are kept.
};


#define CPP_MAX_PASSES		64
#define CPP_NO_ROUND		(-1)		//CountPass: the pass didn't run in a round.


//The times and counts of compiling a unit, or of a build (Add).  One is used by one thread at a time.  The counts are
//always kept; the times only when SetTimes(true), as reading the clock costs more than counting.
class CCPPCompileStatistics
{
protected:
	int64				malliMicroseconds[CPPCP_NumPhases];
	uint64				mauiCounts[CPPCC_NumCounts];
	SCPPPassStatistics	masPasses[CPP_MAX_PASSES];
	ECPPCompilePhase	maePhases[16];		//The phases begun and not ended, the last begun last.
	int					miDepth;
	int64				mlliSince;			//When the last of them began, or the one begun in it ended.
	bool				mbTimes;

public:
	void		Init(void);
	void		Kill(void);

	void		SetTimes(bool bTimes);
	bool		IsTimed(void) const;
	void		Begin(ECPPCompilePhase ePhase);
	void		End(ECPPCompilePhase ePhase);
	void		Count(ECPPCompileCount eCount, uint64 uiCount = 1);
	int64		Now(void);
	void		CountPass(int iPass, const char* szName, bool bChanged, int iRound, int64 lliMicroseconds);
	SCPPPassStatistics*	GetPass(int iPass);

	void		Add(CCPPCompileStatistics* pcOther);
	void		Clear(void);
	int64		GetMicroseconds(ECPPCompilePhase ePhase);
	uint64		GetCount(ECPPCompileCount eCount);
	void		Print(CChars* pszDest);

	static const char*	GetPhaseName(ECPPCompilePhase ePhase);
	static const char*	GetCountName(ECPPCompileCount eCount);
};


#endif // __C_P_P_COMPILE_STATISTICS_H__

