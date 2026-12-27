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
#ifndef __C_P_P_EXCEPTIONS_H__
#define __C_P_P_EXCEPTIONS_H__
#include "CPPSyntaxes.h"
#include "CPPFunction.h"
#include "CPPUnitData.h"


class CCPPExceptionSpec;
class CCPPUnit;
class CCPPDiagnostics;
class CCPPBinder;
class CCPPDeclarators;
class CCPPTokeniser;
class CCPP65Types;
class CCPPConstantFolder;
class CCPPClass;
struct SCPP65Type;
struct SCPPField;


//Exception specifications for the unit (CCPPUnit::GetExceptions): what a function is declared to throw (noexcept and
//throw(...) written, or what an implicit member's parts may throw), what an expression may throw (noexcept(e)), the
//checks that a pointer to a function or a redeclaration allows no more than it should, and what a throw and a try
//block's jumps may not do.  [except.spec]
class CCPPExceptions
{
protected:
	CCPPUnit*				mpcUnit;
	CCPPDiagnostics*		mpcDiagnostics;
	CCPPBinder*				mpcBinder;
	CCPPDeclarators*		mpcDeclarators;
	CCPPTokeniser*			mpcTokeniser;
	CCPP65Types*			mpcTypes;
	CCPPConstantFolder*		mpcFolder;
	CArrayCPPUnitRoutines	masThrownDestroyers;	//The functions that destroy thrown objects, still to write (ThrownDestroyer).

public:
	void					Init(CCPPUnit* pcUnit);
	void					Kill(void);

	bool					CheckThrown(CCPPSyntaxThrowExpression* pcThrow);
	bool					CollectTryJumps(CCPPSyntax* pcNode, CCPPSyntax* pcBody, CArraySyntax* papcLabels, CArraySyntax* papcGotos);
	bool					CheckTryJumps(CCPPSyntax* pcBody);
	CCPPSyntaxExceptionSpecification*	WrittenSpecification(CCPPSyntaxFunctionSuffix* pcSuffix);
	void					WrittenExceptions(CCPPSyntaxExceptionSpecification* pcSpecification, CCPPExceptionSpec* pcDest);
	void					SuffixExceptions(CCPPSyntaxFunctionSuffix* pcSuffix, CCPPExceptionSpec* pcDest);
	void					DeclaredExceptions(CCPPFunction* pcFunction, CCPPSyntaxDeclarator* pcDeclarator, CCPPSyntaxExceptionSpecification* pcSpecification, CCPPExceptionSpec* pcDest);
	void					CheckCondition(CCPPSyntax* pcCondition);
	void					SetDeclaredExceptions(CCPPFunction* pcFunction, CCPPSyntaxDeclarator* pcDeclarator);
	void					SetMemberExceptions(CCPPClass* pcClass);
	void					WaitingExceptions(CCPPFunction* pcFunction);
	bool					CheckRedeclaredExceptions(CCPPFunction* pcFunction, CCPPSyntaxDeclarator* pcDeclarator);
	CCPPExceptionSpec*		ExceptionsOf(CCPPFunction* pcFunction);
	bool					IsNoexcept(CCPPFunction* pcFunction);
	void					ImplicitExceptions(CCPPFunction* pcFunction, CCPPExceptionSpec* pcDest);
	void					PartsExceptions(CCPPClass* pcClass, ECPPSpecialMember eMember, CCPPExceptionSpec* pcDest);
	void					ClassExceptions(SCPP65Type* psObject, SCPP65Type* psSource, ECPPSpecialMember eMember, CCPPExceptionSpec* pcDest);
	bool					ClassMayThrow(SCPP65Type* psSource, ECPPSpecialMember eMember);
	bool					AllowsOnlyWhat(CCPPExceptionSpec* pcTighter, CCPPExceptionSpec* pcLooser);
	bool					PointerExceptions(CCPPSyntax* pcCallee, CCPPExceptionSpec* pcDest);
	bool					CheckPointerExceptions(CCPPSyntaxInitDeclarator* pcInit);
	bool					CheckAssignedExceptions(CCPPSyntaxBinaryExpression* pcAssignment);
	bool					CheckArgumentExceptions(CCPPFunction* pcFunction, CArraySyntax* papcArguments);
	bool					CheckReturnedExceptions(CCPPFunction* pcFunction, CCPPSyntaxReturnStatement* pcReturn);
	bool					CheckFieldExceptions(SCPPField* psField, CCPPSyntax* pcInitialiser, bool bLoud);
	bool					CheckGivenExceptions(CCPPSyntaxFunctionSuffix* pcPointed, SCPP65Type* psType, CCPPSyntax* pcValue, bool bLoud);
	bool					ValueAllowsOnly(CCPPSyntax* pcValue, SCPP65Type* psPointer, CCPPExceptionSpec* pcPointer);
	bool					ConstructionMayThrow(CCPPClass* pcClass, CArraySyntax* papcArguments, CCPPSyntax* pcNode, bool bTemporary);
	bool					ArgumentMayThrow(CCPPSyntax* pcArgument, SCPP65Type* psParameter);
	bool					CastMayThrow(SCPP65Type* psType, CCPPSyntax* pcOperand, CCPPSyntax* pcNode);
	bool					OperandMayThrow(CCPPSyntax* pcOperand, ECPPContextualTypes eWanted);
	bool					OperatorCallMayThrow(CCPPBoundCall* pcBound);
	bool					ConditionMayThrow(CCPPSyntax* pcCondition);
	bool					ConditionalMayThrow(CCPPSyntaxConditionalExpression* pcConditional);
	bool					BuiltinUnaryMayThrow(CCPPSyntaxUnaryExpression* pcUnary);
	bool					BuiltinBinaryMayThrow(CCPPSyntaxBinaryExpression* pcBinary);
	bool					ImplicitAssignmentMayThrow(CCPPClass* pcClass, CCPPSyntax* pcSource);
	bool					CallMayThrow(CCPPSyntaxCallExpression* pcCall);
	bool					NewMayThrow(CCPPSyntaxNewExpression* pcNew);
	bool					DeleteMayThrow(CCPPSyntaxDeleteExpression* pcDelete);
	bool					MayThrow(CCPPSyntax* pcExpression);
	bool					PackExpansionMayThrow(CCPPSyntaxPackExpansionExpression* pcPack);

	CCPPSyntax*				TryRegionOf(CCPPSyntax* pcNode, CCPPSyntax* pcStop);
	SCPP65Type*				HandlerType(CCPPSyntaxCatchHandler* pcHandler);
	bool					HandlerLocal(CCPPSyntaxCatchHandler* pcHandler);
	void					ThrownDestroyer(SCPP65Type* psType, CChars* pszLabel);
	bool					WriteThrownDestroyers(void);

	CCPPSyntaxFunctionSuffix*	PointedFunctionSuffix(CCPPSyntaxDeclarator* pcDeclarator);
	CCPPSyntaxFunctionSuffix*	ReturnedFunctionSuffix(CCPPSyntaxDeclarator* pcDeclarator);
};


#endif // __C_P_P_EXCEPTIONS_H__

