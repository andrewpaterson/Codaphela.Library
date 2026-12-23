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
#ifndef __C_P_P_CONSTANT_FOLDER_H__
#define __C_P_P_CONSTANT_FOLDER_H__
#include "BaseLib/PrimitiveTypes.h"
#include "CPP65Type.h"
#include "CPPSyntaxes.h"
#include "CppTokens.h"


class CCPPUnit;
class CCPPDiagnostics;
class CCPPContext;
class CCPP65Types;
class CCPPConstants;
class CCPPBinder;
class CCPPDeclarators;
class CCPPTokeniser;
class CCPPToken;
class CCPPFunction;
class CCPPVariable;
class CCPPSymbol;
class CCPPClass;


//What folding a constant expression's tree answers (CCPPConstantFolder::Fold).
enum ECPPFold
{
	CPPFO_Folded,		//Its value.
	CPPFO_NotConstant,	//It isn't a constant.
	CPPFO_Run,			//It didn't fold, and by its kind running it may give its value (RunConstant).
};


//A constant's value (CCPPConstantFolder::Evaluate): an integer's, or a floating point number's with its type.
struct SCPPConstant
{
	SCPP65Type*	psFloat;	//The floating point type, NULL for an integer.
	int64		lliValue;	//An integer's value.
	double		dValue;		//A floating point number's, as its type keeps it.

	void		AsDouble(double* pfValue) const;  //Not returned: a 32-bit x86 build's x87 would quieten a signalling NaN.
	void		SetFloat(SCPP65Type* psType, double d);
	void		SetFloatOf(SCPP65Type* psType, const SCPPConstant* psFrom);
	void		SetInteger(int64 lli);
};


//Works out the value of a constant expression for the unit (CCPPUnit::GetFolder): an integer's or a floating point
//number's (SCPPConstant), by folding its syntax tree in one walk (Fold), or, for what the tree can't give, by running
//it (RunConstant: CCPPConstants, the IR interpreter).  An integer is kept as its type keeps it, and a float rounded
//to a float: as the target would.  Why a constant had no value is kept for its error (ConstantError).
class CCPPConstantFolder
{
protected:
	CCPPUnit*				mpcUnit;
	CCPPDiagnostics*		mpcDiagnostics;
	CCPPContext*			mpcContext;
	CCPP65Types*			mpcTypes;
	CCPPConstants*			mpcConstants;
	CCPPBinder*				mpcBinder;
	CCPPDeclarators*		mpcDeclarators;
	CCPPTokeniser*			mpcTokeniser;

public:
	void					Init(CCPPUnit* pcUnit);
	void					Kill(void);

	bool					Evaluate(CCPPSyntax* pcExpression, SCPPConstant* psValue);
	bool					Constant(CCPPSyntax* pcExpression, int64* plliValue);
	bool					FloatConstant(CCPPSyntax* pcExpression, double* pfValue);
	ECPPFold				Fold(CCPPSyntax* pcExpression, SCPPConstant* psValue);
	bool					BinaryFloat(ECppTokens eOperator, SCPPConstant* psLeft, SCPPConstant* psRight, SCPPConstant* psValue);
	bool					CastConstant(CCPPSyntaxTypeId* pcType, CCPPSyntax* pcOperand, SCPPConstant* psValue);
	bool					ConstexprFloat(CCPPSyntaxIdExpression* pcId, SCPPConstant* psValue);
	CCPPSyntax*				ConstexprInitialiser(CCPPVariable* pcVariable);
	bool					ConstexprVariable(CCPPVariable* pcVariable, SCPPConstant* psValue);
	bool					NameConstant(CCPPSyntaxIdExpression* pcId, int64* plliValue);
	bool					ConstInteger(CCPPSymbol* pcSymbol, CCPPClass* pcClass, int64* plliValue);
	bool					MemberConstant(CCPPVariable* pcVariable, SCPPConstant* psValue);
	bool					UnaryConstant(CCPPSyntaxUnaryExpression* pcUnary, int64 lliOperand, int64* plliValue);
	bool					ConstantError(CCPPSyntax* pcNode, const char* szMessage);
	bool					DeferredConstant(CCPPSyntax* pcExpression, const char* szMessage, int64* plliValue, bool* pbConstant);
	bool					ReportedConstant(CCPPSyntax* pcExpression, const char* szMessage, int64* plliValue, bool* pbConstant);
	bool					CheckedConstant(CCPPSyntax* pcExpression, const char* szMessage, int64* plliValue, bool* pbConstant, bool bDefer);
	void					ConstantMessage(const char* szMessage, CChars* pszDest);
	bool					RunConstant(CCPPSyntax* pcExpression, SCPPConstant* psValue);
	bool					IsRunnableType(SCPP65Type* psType);
	bool					FoldTree(CCPPSyntax* pcExpression, SCPPConstant* psValue, bool* pbRunnable);
	SCPP65Type*				ObjectConstantType(CCPPSyntax* pcExpression);
	bool					NamesConstexpr(CCPPSyntax* pcNode);
	bool					CallsOperator(CCPPSyntax* pcExpression);
	SCPP65Type*				ConstantTypeOf(CCPPSyntax* pcExpression);
	bool					ConstexprCall(CCPPSyntaxCallExpression* pcCall, SCPPConstant* psValue);
	bool					ConstexprResult(CCPPFunction* pcFunction, CCPPSyntax* pcExpression, SCPPConstant* psValue);
	int64					ConstantOfType(SCPP65Type* psType, int64 lliValue);
	bool					BinaryConstant(CCPPSyntaxBinaryExpression* pcBinary, int64 lliLeft, int64 lliRight, int64* plliValue);
	bool					IsSignedOverflow(ECppTokens eOperator, int iBits, int64 lliLeft, int64 lliRight, int64 lliResult);
	void					ConstantOverflow(CCPPSyntax* pcExpression, int64 lliValue, bool bUnsignedWraps);
	bool					TokenConstant(CCPPToken* pcToken, int64* plliValue);
	bool					TokenFloat(CCPPToken* pcToken, double* pfValue, SCPP65Type** ppsType);
	bool					FloatBuiltin(CCPPSyntax* pcExpression, double* pfValue, SCPP65Type** ppsType);
	int64					FloatBits(SCPP65Type* psType, double fValue);

	bool					VariableTemplateValue(CCPPSyntaxIdExpression* pcId, int64* plliValue);
	bool					QuietConstant(CCPPSyntax* pcExpression, int64* plliValue);
};


#endif // __C_P_P_CONSTANT_FOLDER_H__

