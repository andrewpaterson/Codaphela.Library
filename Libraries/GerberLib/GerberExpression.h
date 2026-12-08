#ifndef __GERBER_EXPRESSION_H__
#define __GERBER_EXPRESSION_H__
#include "BaseLib/Calculator.h"
#include "BaseLib/CalculatorSymbols.h"


class CGerberMacroVariables;


class CGerberExpression
{
public:
	CCalculator			mcCalculator;
	CCalcExpression*	mpcExpression;

public:
	void			Init(CCalculatorSymbols* pcSymbols, bool bSkipWhitespace, bool bUseUserError);
	void			Kill(void);

	CCalculator*	GetCalculator(void);
	void			SetCalcExpression(CCalcExpression* pcExpression);
	CNumber*		GetConstNumber(void) const;
	float64			DoubleValue(void);

	bool			Evaluate(CGerberMacroVariables* pcVariables, CNumber* pcResult);
	bool			IsSet(void) const;
	bool			Print(CChars* psz);
	bool			Parse(const char* szText, CCalculatorSymbols* pcSymbols);  //Replaces the expression.  The symbols the expression was parsed with may be gone.
};


#endif // __GERBER_EXPRESSION_H__

