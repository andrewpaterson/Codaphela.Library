#ifndef __GERBER_APERTURE_MACRO_VARIABLE_DEFINITION_H__
#define __GERBER_APERTURE_MACRO_VARIABLE_DEFINITION_H__
#include "BaseLib/CalculatorSymbols.h"
#include "GerberApertureMacro.h"
#include "GerberExpression.h"


//$n=expression
class CGerberApertureMacroVariableDefinition : public CGerberApertureMacro
{
protected:
	uint32				muiVariable;
	CGerberExpression	mcExpression;

public:
	void				Init(uint32 uiVariable, CCalculatorSymbols* pcSymbols, bool bSkipWhitespace, bool bUseUserError);
	void				Kill(void);

	bool				IsVariableDefinition(void) const;

	bool				Evaluate(CGerberMacroVariables* pcVariables, CGerberEvaluatedPrimitives* pcPrimitives);

	uint32				GetVariable(void) const;
	CGerberExpression*	GetExpression(void);
};


#endif // __GERBER_APERTURE_MACRO_VARIABLE_DEFINITION_H__

