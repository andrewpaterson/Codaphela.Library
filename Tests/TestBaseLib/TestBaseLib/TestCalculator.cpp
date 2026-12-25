#include "BaseLib/TypeConverter.h"
#include "BaseLib/Calculator.h"
#include "BaseLib/CalculatorParser.h"
#include "BaseLib/CalculatorSymbols.h"
#include "TestLib/Assert.h"
#include "ParserCustomIdentifier.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorBinaryOperator(void)
{
	CCalculator			cCalculator;
	CCalculatorParser	cParser;
	CNumber				cResult;
	CCalcExpression*	pcExpression;
	CChars				sz;
	CCalculatorSymbols	cSymbols;

	cSymbols.Init(false);
	cCalculator.Init(&cSymbols, true);
	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("7.5 / 2.3");
	cParser.Kill();

	sz.Init();
	pcExpression->Print(&sz);
	AssertString("(7.5 / 2.3)", sz.Text());
	sz.Kill();

	AssertFalse(cCalculator.HasError());
	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("3.2608695652173913", &cResult);
	SafeKill(pcExpression);
	cCalculator.Kill();
	cSymbols.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorAddition(void)
{	
	CCalculator			cCalculator;
	CCalculatorParser	cParser;
	CNumber				cResult;
	CCalcExpression*	pcExpression;
	CCalculatorSymbols	cSymbols;

	cSymbols.Init(false);
	cCalculator.Init(&cSymbols);
	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("-1 - 44 + 45");
	cParser.Kill();

	AssertFalse(cCalculator.HasError());
	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("0", &cResult);
	SafeKill(pcExpression);
	cCalculator.Kill();
	cSymbols.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorSingleNegative(void)
{
	CCalculator			cCalculator;
	CCalculatorParser	cParser;
	CNumber				cResult;
	CCalcExpression*	pcExpression;
	CCalculatorSymbols	cSymbols;

	cSymbols.Init(false);
	cCalculator.Init(&cSymbols);
	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("-1");
	cParser.Kill();

	AssertFalse(cCalculator.HasError());
	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("-1", &cResult);
	cCalculator.Kill();
	SafeKill(pcExpression);
	cSymbols.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorPositiveEquality(void)
{
	CCalculator			cCalculator;
	CCalculatorParser	cParser;
	CNumber				cResult;
	CCalcExpression*	pcExpression;
	CCalculatorSymbols	cSymbols;

	cSymbols.Init(false);
	cCalculator.Init(&cSymbols);
	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("(3 == 3)");
	cParser.Kill();

	AssertFalse(cCalculator.HasError());
	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("1", &cResult);
	cCalculator.Kill();
	SafeKill(pcExpression);

	cCalculator.Init(&cSymbols);
	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("(2 == 3)");
	cParser.Kill();

	AssertFalse(cCalculator.HasError());
	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("0", &cResult);
	cCalculator.Kill();
	SafeKill(pcExpression);
	
	cSymbols.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorNegativeEquality(void)
{
	CCalculator			cCalculator;
	CCalculatorParser	cParser;
	CNumber				cResult;
	CCalcExpression*	pcExpression;
	CCalculatorSymbols	cSymbols;

	cSymbols.Init(false);
	cCalculator.Init(&cSymbols);
	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("1 == -1");
	cParser.Kill();

	AssertFalse(cCalculator.HasError());
	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("0", &cResult);
	cCalculator.Kill();
	SafeKill(pcExpression);

	cCalculator.Init(&cSymbols);
	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("(1 == -1)");
	cParser.Kill();

	AssertFalse(cCalculator.HasError());
	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("0", &cResult);
	cCalculator.Kill();
	SafeKill(pcExpression);


	cCalculator.Init(&cSymbols);
	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("43 == -1 - 44 + 45 + 43");
	cParser.Kill();

	AssertFalse(cCalculator.HasError());
	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("1", &cResult);
	cCalculator.Kill();
	SafeKill(pcExpression);

	cSymbols.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorIdentifiers(void)
{
	CCalculator			cCalculator;
	CCalculatorParser	cParser;
	CCalcExpression*	pcExpression;
	CChars				sz;
	CCalculatorSymbols	cSymbols;

	cSymbols.Init(false);
	cCalculator.Init(&cSymbols, false);
	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("2.57 * x");
	cParser.Kill();

	sz.Init();
	pcExpression->Print(&sz);
	AssertString("(2.57 * x)", sz.Text());
	sz.Kill();

	AssertFalse(cCalculator.HasError());
	cCalculator.Eval(pcExpression);
	AssertTrue(cCalculator.HasError());
	AssertString("Variable [x] is not assigned.", cCalculator.GetError());
	SafeKill(pcExpression);
	cCalculator.Kill();

	cSymbols.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorAssignment(void)
{
	CCalculator					cCalculator;
	CCalculatorParser			cParser;
	CNumber						cResult;
	CCalcVariableDefinition*	pcVariableDefinition;
	CChars						sz;
	CCalculatorSymbols			cSymbols;

	cSymbols.Init(false);
	cCalculator.Init(&cSymbols);
	cParser.Init(&cCalculator);
	pcVariableDefinition = (CCalcVariableDefinition*)cParser.Parse("x = 3 * 2");
	cCalculator.Add(pcVariableDefinition);
	cParser.Kill();

	sz.Init();
	pcVariableDefinition->Print(&sz);
	AssertString("x = (3 * 2)", sz.Text());
	sz.Kill();

	AssertFalse(cCalculator.HasError());
	cResult = cCalculator.Eval(pcVariableDefinition->GetExpression());
	AssertFalse(cCalculator.HasError());
	AssertNumber("6", &cResult);
	cCalculator.Kill();

	cSymbols.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorVariableEvaluation(void)
{
	CCalculator					cCalculator;
	CCalculatorParser			cParser;
	CNumber						cResult;
	CCalcVariableDefinition*	pcVariableDefinition;
	CCalcExpression*			pcExpression;
	CCalculatorSymbols	cSymbols;

	cSymbols.Init(false);
	cCalculator.Init(&cSymbols);
	cParser.Init(&cCalculator);
	pcVariableDefinition = (CCalcVariableDefinition*)cParser.Parse("x = 3 * 2");
	cCalculator.Add(pcVariableDefinition);
	pcExpression = (CCalcExpression*)cParser.Parse("4 + x");
	cCalculator.Add(pcExpression);
	cParser.Kill();

	AssertFalse(cCalculator.HasError());
	cResult = cCalculator.Eval(pcExpression);
	AssertFalse(cCalculator.HasError());
	AssertNumber("10", &cResult);
	cCalculator.Kill();

	cSymbols.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorUnaryOperator(void)
{
	CCalculator			cCalculator;
	CCalculatorParser	cParser;
	CNumber				cResult;
	CCalcExpression*	pcExpression;
	CChars				sz;
	CCalculatorSymbols	cSymbols;

	cSymbols.Init(false);
	cCalculator.Init(&cSymbols);

	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("-7.5 * 2.3");
	cParser.Kill();

	sz.Init();
	pcExpression->Print(&sz);
	AssertString("((-7.5) * 2.3)", sz.Text());
	sz.Kill();

	AssertFalse(cCalculator.HasError());
	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("-17.25", &cResult);
	SafeKill(pcExpression);

	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("2 * -3");
	cParser.Kill();

	sz.Init();
	pcExpression->Print(&sz);
	AssertString("(2 * (-3))", sz.Text());
	sz.Kill();

	AssertFalse(cCalculator.HasError());
	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("-6", &cResult);
	SafeKill(pcExpression);

	cCalculator.Kill();

	cSymbols.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorExternalParser(void)
{
	CCalculator			cCalculator;
	CCalculatorParser	cParser;
	CNumber				cResult;
	CCalcObject*		pcObject;
	CChars				sz;
	CTextParser			cTextParser;
	ETristate			tResult;
	CCalculatorSymbols	cSymbols;

	cSymbols.Init(false);
	cCalculator.Init(&cSymbols, false);

	cTextParser.Init("x = y + 4;\ny = 6 / 5;\n x * y;");
	cParser.Init(&cCalculator);
	for (;;)
	{
		cCalculator.ClearError();

		pcObject = cParser.Parse(&cTextParser, false);
		if (pcObject != NULL)
		{
			cCalculator.Add(pcObject);
		}
		else
		{
			if (cCalculator.HasError())
			{
				Fail();
			}
			else
			{
				break;
			}
		}

		tResult = cTextParser.GetExactCharacter(';');
		if (tResult != TRITRUE)
		{
			Fail();
		}
	}
	cParser.Kill();
	cTextParser.Kill();

	sz.Init();
	cCalculator.Print(&sz);
	AssertString("\
x = (y + 4)\n\
y = (6 / 5)\n\
(x * y)\n", sz.Text());
	sz.Kill();

	AssertFalse(cCalculator.HasError());
	cResult = cCalculator.Eval();
	AssertNumber("6.24", &cResult);

	cCalculator.Kill();
	cSymbols.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorMinimalParser()
{
	CCalculator			cCalculator;
	CCalculatorParser	cParser;
	CNumber				cResult;
	CCalcObject*		pcObject;
	CChars				sz;
	CTextParser			cTextParser;
	ETristate			tResult;
	CCalculatorSymbols* pcSymbols;
	CCalculatorSymbols	cSymbols;

	cSymbols.Init(true);
	cCalculator.Init(&cSymbols, false, true);

	pcSymbols = cCalculator.GetSymbols();
	pcSymbols->SetOperator("+", CO_Add, 4);
	pcSymbols->SetOperator("-", CO_Subtract, 4);
	pcSymbols->SetOperator("x", CO_Multiply, 3);
	pcSymbols->SetOperator("/", CO_Divide, 2);
	pcSymbols->SetOperator("=", CO_Assignment, 5);

	cTextParser.Init("$1=$2+4*$2=6/5*$1x$2*");
	cTextParser.SetIdentifierParser(ParseCustomIdentifier);
	cParser.Init(&cCalculator);
	for (;;)
	{
		cCalculator.ClearError();

		pcObject = cParser.Parse(&cTextParser, false);
		if (pcObject != NULL)
		{
			cCalculator.Add(pcObject);
		}
		else
		{
			if (cCalculator.HasError())
			{
				Fail();
			}
			else
			{
				break;
			}
		}

		tResult = cTextParser.GetExactCharacter('*');
		if (tResult != TRITRUE)
		{
			Fail();
		}
	}
	cParser.Kill();
	cTextParser.Kill();

	sz.Init();
	cCalculator.Print(&sz);
	AssertString("\
$1=($2+4)\n\
$2=(6/5)\n\
($1x$2)\n", sz.Text());
	sz.Kill();

	AssertFalse(cCalculator.HasError());
	cResult = cCalculator.Eval();
	AssertNumber("6.24", &cResult);

	cCalculator.Kill();
	cSymbols.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorComparision()
{
	CCalculator			cCalculator;
	CCalculatorParser	cParser;
	CNumber				cResult;
	CCalcExpression*	pcExpression;
	CCalculatorSymbols	cSymbols;

	cSymbols.Init(false);
	cCalculator.Init(&cSymbols);

	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("2 > 3");
	cParser.Kill();

	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("0", &cResult);
	SafeKill(pcExpression);

	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("2 > 2");
	cParser.Kill();

	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("0", &cResult);
	SafeKill(pcExpression);

	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("3 > 2");
	cParser.Kill();

	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("1", &cResult);
	SafeKill(pcExpression);

	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("2 < 3");
	cParser.Kill();

	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("1", &cResult);
	SafeKill(pcExpression);

	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("2 < 2");
	cParser.Kill();

	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("0", &cResult);
	SafeKill(pcExpression);

	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("3 < 2");
	cParser.Kill();

	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("0", &cResult);
	SafeKill(pcExpression);

	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("2 >= 3");
	cParser.Kill();

	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("0", &cResult);
	SafeKill(pcExpression);

	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("2 >= 2");
	cParser.Kill();

	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("1", &cResult);
	SafeKill(pcExpression);

	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("3 >= 2");
	cParser.Kill();

	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("1", &cResult);
	SafeKill(pcExpression);

	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("2 <= 3");
	cParser.Kill();

	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("1", &cResult);
	SafeKill(pcExpression);

	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("2 <= 2");
	cParser.Kill();

	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("1", &cResult);
	SafeKill(pcExpression);

	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("3 <= 2");
	cParser.Kill();

	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("0", &cResult);
	SafeKill(pcExpression);

	cCalculator.Kill();
	cSymbols.Kill(); 
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorCrement(void)
{
	CCalculator			cCalculator;
	CCalculatorParser	cParser;
	CNumber				cResult;
	CCalcExpression*	pcExpression;
	CCalculatorSymbols	cSymbols;

	cSymbols.Init(false);
	cCalculator.Init(&cSymbols);

	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("++2");
	cParser.Kill();

	AssertFalse(cCalculator.HasError());
	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("3", &cResult);
	SafeKill(pcExpression);

	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("++(++2)");
	cParser.Kill();

	AssertFalse(cCalculator.HasError());
	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("4", &cResult);
	SafeKill(pcExpression);

	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("--0");
	cParser.Kill();

	AssertFalse(cCalculator.HasError());
	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("-1", &cResult);
	SafeKill(pcExpression);

	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("--0.78");
	cParser.Kill();

	AssertFalse(cCalculator.HasError());
	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("-0.22", &cResult);
	SafeKill(pcExpression);

	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("-- -2");
	cParser.Kill();

	AssertFalse(cCalculator.HasError());
	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("-3", &cResult);
	SafeKill(pcExpression);

	cCalculator.Kill();
	cSymbols.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorPrecedence(void)
{
	CCalculator			cCalculator;
	CCalculatorParser	cParser;
	CNumber				cResult;
	CCalcExpression*	pcExpression;
	CChars				sz;
	CCalculatorSymbols	cSymbols;

	cSymbols.Init(false);
	cCalculator.Init(&cSymbols);

	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("12*8/5");
	cParser.Kill();

	sz.Init();
	pcExpression->Print(&sz);
	AssertString("(12 * (8 / 5))", sz.Text());
	sz.Kill();

	AssertFalse(cCalculator.HasError());
	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("19.2", &cResult);
	SafeKill(pcExpression);

	cCalculator.Kill();
	cSymbols.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorCleanExpression(void)
{
	CCalculator			cCalculator;
	CCalculatorParser	cParser;
	CNumber				cResult;
	CCalcExpression*	pcExpression;
	CChars				sz;
	CCalculatorSymbols	cSymbols;

	cSymbols.Init(false);
	cCalculator.Init(&cSymbols);

	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("((-(((((3))+(((4))))))))");
	cParser.Kill();

	sz.Init();
	pcExpression->Print(&sz);
	AssertString("(-(3 + 4))", sz.Text());
	sz.Kill();

	AssertFalse(cCalculator.HasError());
	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("-7", &cResult);
	SafeKill(pcExpression);

	cCalculator.Kill();
	cSymbols.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorComplex(void)
{
	CCalculator			cCalculator;
	CCalculatorParser	cParser;
	CNumber				cResult;
	CCalcExpression*	pcExpression;
	CChars				sz;
	CCalculatorSymbols	cSymbols;

	cSymbols.Init(false);
	cCalculator.Init(&cSymbols);

	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("5*(3+4)/3");
	cParser.Kill();

	sz.Init();
	pcExpression->Print(&sz);
	AssertString("(5 * ((3 + 4) / 3))", sz.Text());
	sz.Kill();

	AssertFalse(cCalculator.HasError());
	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("11.6666666666666665", &cResult);
	SafeKill(pcExpression);

	cCalculator.Kill();
	cSymbols.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorLogicalNot(void)
{
	CCalculator			cCalculator;
	CCalculatorParser	cParser;
	CNumber				cResult;
	CCalcExpression*	pcExpression;
	CChars				sz;
	CCalculatorSymbols	cSymbols;

	cSymbols.Init(false);
	cCalculator.Init(&cSymbols);

	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("!(5==5)");
	cParser.Kill();

	sz.Init();
	pcExpression->Print(&sz);
	AssertString("(!(5 == 5))", sz.Text());
	sz.Kill();

	AssertFalse(cCalculator.HasError());
	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("0", &cResult);
	SafeKill(pcExpression);

	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("!(5!=5)");
	cParser.Kill();

	sz.Init();
	pcExpression->Print(&sz);
	AssertString("(!(5 != 5))", sz.Text());
	sz.Kill();

	AssertFalse(cCalculator.HasError());
	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("1", &cResult);
	SafeKill(pcExpression);

	cCalculator.Kill();
	cSymbols.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorShift(void)
{
	CCalculator			cCalculator;
	CCalculatorParser	cParser;
	CNumber				cResult;
	CCalcExpression*	pcExpression;
	CChars				sz;
	CCalculatorSymbols	cSymbols;

	cSymbols.Init(false);
	cCalculator.Init(&cSymbols);

	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("2 << 3");
	cParser.Kill();

	sz.Init();
	pcExpression->Print(&sz);
	AssertString("(2 << 3)", sz.Text());
	sz.Kill();

	AssertFalse(cCalculator.HasError());
	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("16", &cResult);
	SafeKill(pcExpression);

	cParser.Init(&cCalculator);
	pcExpression = (CCalcExpression*)cParser.Parse("6.5 >> 2");
	cParser.Kill();

	sz.Init();
	pcExpression->Print(&sz);
	AssertString("(6.5 >> 2)", sz.Text());
	sz.Kill();

	AssertFalse(cCalculator.HasError());
	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("1", &cResult);
	SafeKill(pcExpression);

	cCalculator.Kill();
	cSymbols.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The text's value, given these definitions first, or how its error starts.
//
//////////////////////////////////////////////////////////////////////////
void AssertCalculation(const char* szExpected, const char* szDefinition1, const char* szDefinition2, const char* szText)
{
	CCalculator			cCalculator;
	CCalculatorParser	cParser;
	CCalculatorSymbols	cSymbols;
	CNumber				cResult;
	CChars				sz;
	CCalcObject*		pcObject;

	cSymbols.Init(false);
	cCalculator.Init(&cSymbols, true, false);
	cParser.Init(&cCalculator);
	if (szDefinition1)
	{
		cCalculator.Add(cParser.Parse(szDefinition1));
	}
	if (szDefinition2)
	{
		cCalculator.Add(cParser.Parse(szDefinition2));
	}

	pcObject = cParser.Parse(szText);
	cCalculator.Add(pcObject);
	cParser.Kill();
	cResult = cCalculator.Eval();

	sz.Init();
	if (cCalculator.HasError())
	{
		sz.Append(cCalculator.GetError());
		if (sz.StartsWith(szExpected))
		{
			sz.SetLength(StrLen(szExpected));
		}
	}
	else
	{
		cResult.Print(&sz);
	}
	AssertString(szExpected, sz.Text());
	sz.Kill();

	cCalculator.Kill();
	cSymbols.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorDefinedByItself(void)
{
	AssertCalculation("Variable [y] is defined by itself.", "y = y + 1", NULL, "y + 0");
	AssertCalculation("Variable [x] is defined by itself.", "x = y + 1", "y = x + 1", "x + 0");
	AssertCalculation("14", "x = y + 1", "y = 6", "x + x");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorNotANumber(void)
{
	CCalculator			cCalculator;
	CCalculatorParser	cParser;
	CCalculatorSymbols	cSymbols;
	CNumber				cResult;
	CCalcExpression*	pcExpression;

	cSymbols.Init(false);
	cCalculator.Init(&cSymbols, true, false);
	cParser.Init(&cCalculator);

	memset(&cResult, 0x55, sizeof(CNumber));
	cResult = cCalculator.Eval();
	AssertTrue(cResult.IsNAN());
	AssertInt(26, cResult.GetMaxWholeNumbers());
	AssertInt(16, cResult.GetMaxDecimals());

	pcExpression = (CCalcExpression*)cParser.Parse("(x)");
	cResult = cCalculator.Eval(pcExpression);
	AssertTrue(cResult.IsNAN());
	AssertInt(26, cResult.GetMaxWholeNumbers());
	AssertInt(16, cResult.GetMaxDecimals());
	SafeKill(pcExpression);

	cParser.Kill();
	cCalculator.Kill();
	cSymbols.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorNameFirst(void)
{
	AssertCalculation("7", "x = 7", NULL, "x");
	AssertCalculation("7", "x = 7", NULL, " x ");
	AssertCalculation("1", "x = 1", NULL, "x == 1");
	AssertCalculation("0", "x = 7", NULL, "x==1");
	AssertCalculation("1", "x = 7", NULL, "x != 1");
	AssertCalculation("-1", "x = -1", NULL, "x");
	AssertCalculation("1", "x = 7 == 7", NULL, "x");
	AssertCalculation("Variable [x] is not assigned.", NULL, NULL, "x");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorNumberEndingInPoint(void)
{
	AssertCalculation("5", NULL, NULL, "5.");
	AssertCalculation("5.5", NULL, NULL, "5. + .5");
	AssertCalculation("-12", NULL, NULL, "-12.");
	AssertCalculation("8", NULL, NULL, "(5.)+3.L");
	AssertCalculation("99999999999999999999999998", NULL, NULL, "99999999999999999999999999. - 1");
	AssertCalculation("Cannot evaluate expression [.]\n", NULL, NULL, ".");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorModulus(void)
{
	AssertCalculation("1", NULL, NULL, "7 % 3");
	AssertCalculation("-1", NULL, NULL, "-7 % 3");
	AssertCalculation("1", NULL, NULL, "-1 + 1 == 0");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorTooManyOperators(void)
{
	CChars	szTerms;
	CChars	szParentheses;
	CChars	szError;
	size	i;

	szError.Init("Expression has more than [");
	szError.Append(CALCULATOR_MAX_OPERATORS);
	szError.Append("] operators and parentheses.");

	szTerms.Init("1");
	for (i = 0; i < CALCULATOR_MAX_OPERATORS; i++)
	{
		szTerms.Append("+0");
	}
	AssertCalculation("1", NULL, NULL, szTerms.Text());
	szTerms.Append("+0");
	AssertCalculation(szError.Text(), NULL, NULL, szTerms.Text());
	szTerms.Kill();

	szParentheses.Init();
	szParentheses.Append('(', CALCULATOR_MAX_OPERATORS);
	szParentheses.Append("7");
	szParentheses.Append(')', CALCULATOR_MAX_OPERATORS);
	AssertCalculation("7", NULL, NULL, szParentheses.Text());
	szParentheses.Insert(0, '(');
	szParentheses.Append(')');
	AssertCalculation(szError.Text(), NULL, NULL, szParentheses.Text());
	szParentheses.Kill();

	szError.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorSetOperatorAfterParse(void)
{
	CCalculator			cCalculator;
	CCalculatorParser	cParser;
	CCalculatorSymbols	cSymbols;
	CNumber				cResult;
	CCalcExpression*	pcExpression;

	cSymbols.Init(false);
	cCalculator.Init(&cSymbols, true, false);
	cParser.Init(&cCalculator);

	pcExpression = (CCalcExpression*)cParser.Parse("1 + 2");
	SafeKill(pcExpression);

	cSymbols.SetOperator("+", CO_Add, 20);
	pcExpression = (CCalcExpression*)cParser.Parse("1 + 2");
	AssertNotNull(pcExpression);
	cResult = cCalculator.Eval(pcExpression);
	AssertNumber("3", &cResult);
	SafeKill(pcExpression);

	cParser.Kill();
	cCalculator.Kill();
	cSymbols.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An error found while it evaluates makes the answer not a number.
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorErrorWhileEvaluating(void)
{
	CCalculator			cCalculator;
	CCalculatorParser	cParser;
	CCalculatorSymbols	cSymbols;
	CNumber				cResult;

	cSymbols.Init(false);
	cCalculator.Init(&cSymbols, true, false);
	cParser.Init(&cCalculator);
	cCalculator.Add(cParser.Parse("1 == x"));
	AssertFalse(cCalculator.HasError());
	cResult = cCalculator.Eval();
	AssertTrue(cCalculator.HasError());
	AssertTrue(cResult.IsNAN());
	cParser.Kill();
	cCalculator.Kill();
	cSymbols.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An operator that is a letter isn't taken out of a name where an operand is next.
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorLetterOperator(void)
{
	CCalculator			cCalculator;
	CCalculatorParser	cParser;
	CCalculatorSymbols	cSymbols;
	CNumber				cResult;
	const char*			aszExpressions[10] = { "2 x x1", "x1x2", "x1 x x x 2 x3", "-x1 x -2", "0x2", "0x10 + 3", "3 - 0x5", "10x2", "0xx1", "0x(2 + 1)" };
	int					aiExpected[10] = { 14, 14, 210, 14, 0, 3, 3, 20, 0, 0 };
	int					i;

	//With x as multiply, 0x2 is 0 times 2 and not a hexadecimal number.
	for (i = 0; i < 10; i++)
	{
		cSymbols.Init(true);
		cSymbols.SetOperator("+", CO_Add, 4);
		cSymbols.SetOperator("-", CO_Subtract, 4);
		cSymbols.SetOperator("x", CO_Multiply, 3);
		cSymbols.SetOperator("=", CO_Assignment, 5);
		cSymbols.SetOperator("-", CO_UnarySubtract, 1);
		cCalculator.Init(&cSymbols, true, false);
		cParser.Init(&cCalculator);
		cCalculator.Add(cParser.Parse("x1 = 7"));
		cCalculator.Add(cParser.Parse("x1x2 = 14"));
		cCalculator.Add(cParser.Parse("x = 5"));
		cCalculator.Add(cParser.Parse(aszExpressions[i]));
		cResult = cCalculator.Eval();
		AssertFalse(cCalculator.HasError());
		AssertInt(aiExpected[i], cResult.IntValue());
		cParser.Kill();
		cCalculator.Kill();
		cSymbols.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Hexadecimal, the bit operators and the shifts are 64 bits, signed.
//
//////////////////////////////////////////////////////////////////////////
void TestCalculator64Bits(void)
{
	const char*			aaszExpressions[][2] = {
		{"0xFFFFFFFF", "4294967295"},
		{"0x100000001", "4294967297"},
		{"0x7FFFFFFFFFFFFFFF", "9223372036854775807"},
		{"0x8000000000000000", "-9223372036854775808"},
		{"0xFFFFFFFFFFFFFFFF", "-1"},
		{"4294967296 | 1", "4294967297"},
		{"0xF0F0F0F0F0 & 0xFFFF000000", "1034818682880"},
		{"0xF0F0F0F0F0 ^ 0xFFFFFFFFFF", "64677154575"},
		{"~0", "-1"},
		{"~0xFFFFFFFF", "-4294967296"},
		{"~4294967295.9", "-4294967296"},
		{"-1 & 0xFFFFFFFFFF", "1099511627775"},
		{"99999999999999999999 | 0", "9223372036854775807"},
		{"-99999999999999999999 | 0", "-9223372036854775808"},
		{"1 << 32", "4294967296"},
		{"1 << 62", "4611686018427387904"},
		{"1 << 63", "-9223372036854775808"},
		{"1 << 64", "0"},
		{"1 << 9999999999", "0"},
		{"0x100000000 >> 32", "1"},
		{"-5 >> 1", "-3"},
		{"-5 << 1", "-10"},
		{"5 >> 64", "0"},
		{"(-5) >> 64", "-1"},
		{"(-5) >> 9999999999", "-1"},
		{"8 << (-1)", "4"},
		{"8 >> (-1)", "16"},
		{"1 >> (-64)", "0"},
		{"(-1) << (-64)", "-1"} };
	CCalculatorSymbols	cSymbols;
	CCalculator			cCalculator;
	CCalculatorParser	cParser;
	CNumber				cResult;
	CCalcExpression*	pcExpression;
	size				i;

	cSymbols.Init(false);
	for (i = 0; i < sizeof(aaszExpressions) / sizeof(aaszExpressions[0]); i++)
	{
		cCalculator.Init(&cSymbols);
		cParser.Init(&cCalculator);
		pcExpression = (CCalcExpression*)cParser.Parse(aaszExpressions[i][0]);
		cParser.Kill();
		AssertFalse(cCalculator.HasError());
		cResult = cCalculator.Eval(pcExpression);
		AssertNumber(aaszExpressions[i][1], &cResult);
		SafeKill(pcExpression);
		cCalculator.Kill();
	}
	cSymbols.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Prefix operators in a row, each the operand of the one before.
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorPrefixOperators(void)
{
	const char*			aaszExpressions[][2] = {
		{"!!0", "0"},
		{"!!7", "1"},
		{"~~3", "3"},
		{"- - 3", "3"},
		{"-!3", "0"},
		{"!-3", "0"},
		{"- + - - 3", "-3"},
		{"2 - - 3", "5"},
		{"!!2 * - - ~0", "-1"} };
	CCalculatorSymbols	cSymbols;
	CCalculator			cCalculator;
	CCalculatorParser	cParser;
	CNumber				cResult;
	CCalcExpression*	pcExpression;
	size				i;

	cSymbols.Init(false);
	cCalculator.Init(&cSymbols);
	cParser.Init(&cCalculator);
	for (i = 0; i < sizeof(aaszExpressions) / sizeof(aaszExpressions[0]); i++)
	{
		pcExpression = (CCalcExpression*)cParser.Parse(aaszExpressions[i][0]);
		cResult = cCalculator.Eval(pcExpression);
		AssertNumber(aaszExpressions[i][1], &cResult);
		SafeKill(pcExpression);
	}
	AssertFalse(cCalculator.HasError());
	cParser.Kill();
	cCalculator.Kill();
	cSymbols.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An overflow keeps its sign, whatever digits were left in it.
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorOverflowSign(void)
{
	const char*			aszExpressions[] = {
		"-99999999999999999999999990 * 10",
		"99999999999999999999999990 * -10",
		"0 - 99999999999999999999999999 * 10",
		"99999999999999999999999990 * 10" };
	CCalculatorSymbols	cSymbols;
	CCalculator			cCalculator;
	CCalculatorParser	cParser;
	CNumber				cResult;
	CCalcExpression*	pcExpression;
	size				i;

	cSymbols.Init(false);
	cCalculator.Init(&cSymbols);
	cParser.Init(&cCalculator);
	for (i = 0; i < 4; i++)
	{
		pcExpression = (CCalcExpression*)cParser.Parse(aszExpressions[i]);
		cResult = cCalculator.Eval(pcExpression);
		AssertTrue(cResult.IsOverflow());
		AssertBool(i < 3, cResult.IsNegative());
		SafeKill(pcExpression);
	}
	cParser.Kill();
	cCalculator.Kill();
	cSymbols.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// More digits than 64 bits hold are one error, that says so.
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorLongHexadecimal(void)
{
	AssertCalculation("-1", NULL, NULL, "0xFFFFFFFFFFFFFFFF");
	AssertCalculation("Hexadecimal number has more than [16] digits.", NULL, NULL, "0x1FFFFFFFFFFFFFFFF");
	AssertCalculation("Hexadecimal number has more than [16] digits.", NULL, NULL, "1 + 0x1FFFFFFFFFFFFFFFFABC");
}


//////////////////////////////////////////////////////////////////////////
//
// Symbols with a subtract and no minus sign say what a leading one lacks.
//
//////////////////////////////////////////////////////////////////////////
void TestCalculatorNoSigns(void)
{
	CCalculator			cCalculator;
	CCalculatorParser	cParser;
	CCalculatorSymbols	cSymbols;
	CNumber				cResult;
	CChars				szError;
	int					i;

	for (i = 0; i < 2; i++)
	{
		cSymbols.Init(true);
		cSymbols.SetOperator("-", CO_Subtract, 4);
		cSymbols.SetOperator("=", CO_Assignment, 5);
		cCalculator.Init(&cSymbols, true, false);
		cParser.Init(&cCalculator);
		cCalculator.Add(cParser.Parse((i == 0) ? "7-3" : "-3"));
		cResult = cCalculator.Eval();
		if (i == 0)
		{
			AssertFalse(cCalculator.HasError());
			AssertInt(4, cResult.IntValue());
		}
		else
		{
			AssertTrue(cCalculator.HasError());
			szError.Init(cCalculator.GetError());
			AssertTrue(szError.Contains("left hand operand"));
			szError.Kill();
		}
		cParser.Kill();
		cCalculator.Kill();
		cSymbols.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCalculator(void)
{
	TypeConverterInit();
	NumberInit();
	BeginTests();

	TestCalculatorBinaryOperator();
	TestCalculatorAddition();
	TestCalculatorSingleNegative();
	TestCalculatorPositiveEquality();
	TestCalculatorNegativeEquality();
	TestCalculatorIdentifiers();
	TestCalculatorAssignment();
	TestCalculatorVariableEvaluation();
	TestCalculatorExternalParser();
	TestCalculatorMinimalParser();
	TestCalculatorComparision();
	TestCalculatorCrement();
	TestCalculatorUnaryOperator();
	TestCalculatorPrecedence();
	TestCalculatorCleanExpression();
	TestCalculatorComplex();
	TestCalculatorShift();
	TestCalculatorLogicalNot();
	TestCalculatorDefinedByItself();
	TestCalculatorNotANumber();
	TestCalculatorNameFirst();
	TestCalculatorNumberEndingInPoint();
	TestCalculatorModulus();
	TestCalculatorTooManyOperators();
	TestCalculatorSetOperatorAfterParse();
	TestCalculatorErrorWhileEvaluating();
	TestCalculatorLetterOperator();
	TestCalculator64Bits();
	TestCalculatorPrefixOperators();
	TestCalculatorOverflowSign();
	TestCalculatorLongHexadecimal();
	TestCalculatorNoSigns();

	TestStatistics();
	NumberKill();
	TypeConverterKill();
}

