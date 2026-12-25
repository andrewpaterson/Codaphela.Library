#include "BaseLib/NumberControl.h"
#include "BaseLib/TypeConverter.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestAdd(void)
{
	AssertInt(0, gcNumberControl.NumElements());

	CNumber cNumber1;
	CNumber cNumber2;
	CNumber cNumber3;

	cNumber1.Init("123.45");
	cNumber2.Init("98.76");
	cNumber3.Init(cNumber1.Add(&cNumber2));
	AssertNumber("222.21", &cNumber3);
	AssertNumber("222.21", &cNumber1);
	AssertNumber("98.76", &cNumber2);

	AssertNumber("12345.6789", cNumber1.Init("12345")->Add(cNumber2.Init("0.6789")));
	AssertNumber("1.0", cNumber1.Init("0.5")->Add(cNumber2.Init("0.5")));
	AssertNumber("100", cNumber1.Init("99")->Add(cNumber2.Init("1")));
	AssertNumber("0", cNumber1.Init("20")->Add(cNumber2.Init("-20")));
	AssertNumber("-10", cNumber1.Init("20")->Add(cNumber2.Init("-30")));
	AssertNumber("10", cNumber1.Init("30")->Add(cNumber2.Init("-20")));
	AssertNumber("-10", cNumber1.Init("-30")->Add(cNumber2.Init("20")));
	AssertNumber("10", cNumber1.Init("-20")->Add(cNumber2.Init("30")));
	AssertNumber("0.5", cNumber1.Init("2.5")->Add(cNumber2.Init("-2")));
	AssertNumber("-0.5", cNumber1.Init("-2.5")->Add(cNumber2.Init("2")));

	//Zero's first digit is the units digit; numbers below one used to compare smaller than it.
	AssertNumber("-0.025", cNumber1.Init("-0.025")->Add(cNumber2.Init("0")));
	AssertNumber("0.025", cNumber1.Init("0.025")->Add(cNumber2.Init("0")));
	AssertNumber("-0.025", cNumber1.Init("0")->Add(cNumber2.Init("-0.025")));
	AssertNumber("-0.5", cNumber1.Init("-0.5")->Add(cNumber2.Init("0")));
	AssertNumber("0", cNumber1.Init("0")->Add(cNumber2.Init("0")));
	AssertNumber("-1.5", cNumber1.Init("0.5")->Add(cNumber2.Init("-2")));

	CNumber* pcNumber1;
	CNumber* pcNumber2;

	pcNumber1 = gcNumberControl.Add(2, 6);
	pcNumber2 = gcNumberControl.Add(2, 0);

	pcNumber1->Init("48", 2, 6);
	pcNumber2->Init("80", 2, 0);

	pcNumber1->Add(pcNumber2);
	AssertBool(true, pcNumber1->IsError());
	AssertBool(true, pcNumber1->IsOverflow());

	gcNumberControl.Remove(2);

	AssertInt(0, gcNumberControl.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSubtract(void)
{
	AssertInt(0, gcNumberControl.NumElements());

	CNumber cNumber1;
	CNumber cNumber2;
	CNumber cNumber3;

	cNumber1.Init("123");
	cNumber2.Init("97");
	cNumber3.Init(cNumber1.Subtract(&cNumber2));
	AssertNumber("26", &cNumber3);
	AssertNumber("26", &cNumber1);
	AssertNumber("97", &cNumber2);
	AssertNumber("1", cNumber1.Init("100")->Subtract(cNumber2.Init("99")));
	AssertNumber("12344.3211", cNumber1.Init("12345")->Subtract(cNumber2.Init("0.6789")));
	AssertNumber("0", cNumber1.Init("0.5")->Subtract(cNumber2.Init("0.5")));
	AssertNumber("-10", cNumber1.Init("20")->Subtract(cNumber2.Init("30")));
	AssertNumber("10", cNumber1.Init("30")->Subtract(cNumber2.Init("20")));
	AssertNumber("-10", cNumber1.Init("-30")->Subtract(cNumber2.Init("-20")));
	AssertNumber("10", cNumber1.Init("-20")->Subtract(cNumber2.Init("-30")));
	AssertNumber("0.5", cNumber1.Init("2.5")->Subtract(cNumber2.Init("2")));
	AssertNumber("-0.5", cNumber1.Init("2")->Subtract(cNumber2.Init("2.5")));

	AssertNumber("0.025", cNumber1.Init("0.025")->Subtract(cNumber2.Init("0")));
	AssertNumber("-0.025", cNumber1.Init("-0.025")->Subtract(cNumber2.Init("0")));
	AssertNumber("0.025", cNumber1.Init("0")->Subtract(cNumber2.Init("-0.025")));
	AssertNumber("-0.025", cNumber1.Init("0")->Subtract(cNumber2.Init("0.025")));

	AssertInt(0, gcNumberControl.NumElements());
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGreaterThan(void)
{
	AssertInt(0, gcNumberControl.NumElements());

	CNumber cNumber1;
	CNumber cNumber2;

	AssertBool(true, cNumber1.Init("123")->GreaterThan(cNumber2.Init("122")));
	AssertBool(false, cNumber1.Init("23")->GreaterThan(cNumber2.Init("122")));
	AssertBool(true, cNumber1.Init("123")->GreaterThan(cNumber2.Init("22")));
	AssertBool(true, cNumber1.Init("123.5")->GreaterThan(cNumber2.Init("123")));
	AssertBool(false, cNumber1.Init("123")->GreaterThan(cNumber2.Init("123.5")));
	AssertBool(true, cNumber1.Init("1")->GreaterThan(cNumber2.Init("0")));
	AssertBool(false, cNumber1.Init("0")->GreaterThan(cNumber2.Init("1")));
	AssertBool(true, cNumber1.Init("1")->GreaterThan(cNumber2.Init("-1")));
	AssertBool(false, cNumber1.Init("-1")->GreaterThan(cNumber2.Init("1")));
	AssertBool(true, cNumber1.Init("456")->GreaterThan(cNumber2.Init("-7921")));
	AssertBool(false, cNumber1.Init("-7921")->GreaterThan(cNumber2.Init("456")));
	AssertBool(true, cNumber1.Init("-456")->GreaterThan(cNumber2.Init("-456.34")));

	AssertInt(0, gcNumberControl.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGreaterThanOrEquals(void)
{
	AssertInt(0, gcNumberControl.NumElements());

	CNumber cNumber1;
	CNumber cNumber2;

	AssertBool(true, cNumber1.Init("123")->GreaterThanOrEquals(cNumber2.Init("122")));
	AssertBool(true, cNumber1.Init("123")->GreaterThanOrEquals(cNumber2.Init("123")));
	AssertBool(false, cNumber1.Init("23")->GreaterThanOrEquals(cNumber2.Init("122")));
	AssertBool(true, cNumber1.Init("123")->GreaterThanOrEquals(cNumber2.Init("22")));
	AssertBool(true, cNumber1.Init("123.5")->GreaterThanOrEquals(cNumber2.Init("123")));
	AssertBool(false, cNumber1.Init("123")->GreaterThanOrEquals(cNumber2.Init("123.5")));
	AssertBool(true, cNumber1.Init("0")->GreaterThanOrEquals(cNumber2.Init("0")));
	AssertBool(true, cNumber1.Init("1")->GreaterThanOrEquals(cNumber2.Init("-1")));
	AssertBool(false, cNumber1.Init("-1")->GreaterThanOrEquals(cNumber2.Init("1")));
	AssertBool(true, cNumber1.Init("456")->GreaterThanOrEquals(cNumber2.Init("-7921")));
	AssertBool(false, cNumber1.Init("-7921")->GreaterThanOrEquals(cNumber2.Init("456")));
	AssertBool(true, cNumber1.Init("-456")->GreaterThanOrEquals(cNumber2.Init("-456.34")));
	AssertBool(true, cNumber1.Init("-99999.9999")->GreaterThanOrEquals(cNumber2.Init("-99999.9999")));

	AssertInt(0, gcNumberControl.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMultiply(void)
{
	AssertInt(0, gcNumberControl.NumElements());

	CNumber	cNumber1;
	CNumber	cNumber2;

	AssertNumber("4.6512088272417014", cNumber1.Init("2.2360679774997896")->Multiply(cNumber2.Init("2.0800838230519041")));

	AssertNumber("3", cNumber1.Init("6")->Multiply(cNumber2.Init("0.5")));
	AssertNumber("0", cNumber1.Init("0.000000001")->Multiply(cNumber2.Init("0.00000001")));
	AssertBool(true, cNumber1.IsUnderflow());

	AssertNumber("6", cNumber1.Init("2")->Multiply(cNumber2.Init("3")));
	AssertNumber("1", cNumber1.Init("1000")->Multiply(cNumber2.Init("0.001")));
	AssertNumber("891", cNumber1.Init("99")->Multiply(cNumber2.Init("9")));
	AssertNumber("891", cNumber1.Init("9")->Multiply(cNumber2.Init("99")));
	AssertNumber("99999999999999999999800000.0000000000000001", cNumber1.Init("9999999999999.99999999")->Multiply(cNumber2.Init("9999999999999.99999999")));

	cNumber1.Init("999999999999999.99999999")->Multiply(cNumber2.Init("9999999999999.99999999"));
	AssertBool(true, cNumber1.IsOverflow());
	AssertBool(false, cNumber1.IsUnderflow());

	AssertNumber("49", cNumber1.Init("7")->Multiply(cNumber2.Init("7")));
	AssertNumber("-49", cNumber1.Init("7")->Multiply(cNumber2.Init("-7")));
	AssertNumber("-49", cNumber1.Init("-7")->Multiply(cNumber2.Init("7")));
	AssertNumber("49", cNumber1.Init("-7")->Multiply(cNumber2.Init("-7")));
	AssertNumber("0.0000000000000001", cNumber1.Init("0.00000001")->Multiply(cNumber2.Init("0.00000001")));

	AssertInt(0, gcNumberControl.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDivide(void)
{
	AssertInt(0, gcNumberControl.NumElements());

	CNumber				cNumber1;
	CNumber				cNumber2;
	UNumber(26, 21)		uNumber3;
	UNumber(26, 21)		uNumber4;
	UNumber(26, 21)		uResult;

	AssertBool(true, uResult.c.Init("1.471517764685769286382", 26, 21)->Equals(uNumber3.c.Init("4", 26, 21)->Divide(uNumber4.c.Init("2.71828182845904523536", 26, 21))));
	AssertNumber("1.15672535316593280000", cNumber1.Init("11.5672535316593283")->Divide(cNumber2.Init("10")));
	AssertNumber("0.9999999999999999", cNumber1.Init("99999999999999999999")->Divide(cNumber2.Init("100000000000000000000")));
	AssertNumber("3.3333333333333333", cNumber1.Init("0.001")->Divide(cNumber2.Init("0.0003")));
	AssertNumber("0.005", cNumber1.Init("0.001")->Divide(cNumber2.Init("0.2")));
	AssertNumber("-9", cNumber1.Init("-27")->Divide(cNumber2.Init("3")));
	AssertNumber("-9", cNumber1.Init("27")->Divide(cNumber2.Init("-3")));
	AssertNumber("2", cNumber1.Init("88888888888888888888888888.8888888888888888")->Divide(cNumber2.Init("44444444444444444444444444.4444444444444444")));
	AssertNumber("2.001", cNumber1.Init("6.003")->Divide(cNumber2.Init("3")));
	AssertNumber("100000", cNumber1.Init("100")->Divide(cNumber2.Init("0.001")));
	AssertNumber("1", cNumber1.Init("1")->Divide(cNumber2.Init("1")));
	AssertNumber("1", cNumber1.Init("123.456")->Divide(cNumber2.Init("123.456")));
	AssertNumber("0.00001", cNumber1.Init("0.001")->Divide(cNumber2.Init("100")));
	AssertNumber("2", cNumber1.Init("6")->Divide(cNumber2.Init("3")));
	AssertNumber("25.5555555555555555", cNumber1.Init("230")->Divide(cNumber2.Init("9")));

	AssertNumber("1", cNumber1.Init("99999999999999999999999999.9999999999999999")->Divide(cNumber2.Init("99999999999999999999999999.9999999999999999")));
	AssertBool(false, cNumber1.IsOverflow());
	AssertBool(false, cNumber1.IsUnderflow());

	AssertNumber("3.1428571428571428", cNumber1.Init("22")->Divide(cNumber2.Init("7")));
	AssertBool(false, cNumber1.IsOverflow());
	AssertBool(true, cNumber1.IsUnderflow());

	cNumber1.Init("10000000000000000000")->Divide(cNumber2.Init("0.0000000000000001"));
	AssertBool(true, cNumber1.IsOverflow());

	cNumber1.Init("1")->Divide(cNumber2.Init("0"));
	AssertBool(true, cNumber1.IsDivisionByZero());

	AssertInt(0, gcNumberControl.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestInit(void)
{
	AssertInt(0, gcNumberControl.NumElements());

	CNumber cNumber;

	cNumber.Init(123);
	AssertInt(3, cNumber.GetFirstNonZeroDigit());
	AssertInt(1, cNumber.GetLastNonZeroDigit());
	AssertChar(1, cNumber.GetDigitUnsafe(3));
	AssertChar(2, cNumber.GetDigitUnsafe(2));
	AssertChar(3, cNumber.GetDigitUnsafe(1));

	cNumber.Init(6.5f);
	AssertNumber("6.5", &cNumber);

	cNumber.Init(0.065f);
	AssertNumber("0.064999998", &cNumber);

	cNumber.Init(768.32476f);
	AssertNumber("768.32477", &cNumber);

	cNumber.Init(768.0f);
	AssertNumber("768", &cNumber);

	cNumber.Init("99999999999999999999999999.9999999999999999");
	AssertInt(26, cNumber.GetFirstNonZeroDigit());
	AssertInt(-16, cNumber.GetLastNonZeroDigit());
	AssertBool(false, cNumber.IsNegative());
	AssertBool(false, cNumber.IsOverflow());
	AssertBool(false, cNumber.IsUnderflow());

	cNumber.Init("-99999999999999999999999999.9999999999999999");
	AssertInt(26, cNumber.GetFirstNonZeroDigit());
	AssertInt(-16, cNumber.GetLastNonZeroDigit());
	AssertBool(true, cNumber.IsNegative());

	cNumber.Init("199999999999999999999999999.9999999999999999");
	AssertInt(0, cNumber.GetFirstNonZeroDigit());
	AssertInt(0, cNumber.GetLastNonZeroDigit());
	AssertBool(false, cNumber.IsNegative());
	AssertBool(true, cNumber.IsOverflow());
	AssertBool(false, cNumber.IsUnderflow());

	cNumber.Init("99999999999999999999999999.99999999999999991");
	AssertInt(26, cNumber.GetFirstNonZeroDigit());
	AssertInt(-16, cNumber.GetLastNonZeroDigit());
	AssertBool(false, cNumber.IsNegative());
	AssertBool(false, cNumber.IsOverflow());
	AssertBool(true, cNumber.IsUnderflow());

	cNumber.Init("-001.23", 1, 2);
	AssertNumber("-1.23", &cNumber);
	AssertBool(true, cNumber.IsNegative());
	AssertBool(false, cNumber.IsOverflow());
	AssertBool(false, cNumber.IsUnderflow());

	cNumber.Init("091.23", 1, 2);
	AssertBool(false, cNumber.IsNegative());
	AssertBool(true, cNumber.IsOverflow());
	AssertBool(false, cNumber.IsUnderflow());

	cNumber.Init("-091.23", 1, 2);
	AssertBool(true, cNumber.IsNegative());
	AssertBool(true, cNumber.IsOverflow());
	AssertBool(false, cNumber.IsUnderflow());


	cNumber.Init("-001.2300", 1, 2);
	AssertNumber("-1.23", &cNumber);
	AssertBool(true, cNumber.IsNegative());
	AssertBool(false, cNumber.IsOverflow());
	AssertBool(false, cNumber.IsUnderflow());

	AssertInt(0, gcNumberControl.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestConstants(void)
{
	AssertInt(0, gcNumberControl.NumElements());

	CNumber		cTest;
	CNumber		cTwo;
	CNumber		cHalf;
	CNumber		cMinusTwo;
	CNumber		cMinusHalf;
	CNumber		cPi;
	CNumber		cE;
	CNumber		cMinusPi;
	CNumber		cMinusE;
	CNumber		cZero;

	cTwo.Two();
	AssertInt(1, cTwo.GetFirstNonZeroDigit());
	AssertInt(1, cTwo.GetLastNonZeroDigit());
	AssertChar(2, cTwo.GetDigitUnsafe(1));
	AssertChar(0, cTwo.GetDigitUnsafe(2));
	AssertChar(0, cTwo.GetDigitUnsafe(-1));
	AssertTrue(cTwo.IsPositive());

	cTest.Init("2");
	cTest.Equals(&cTwo);

	cHalf.Half();
	AssertInt(-1, cHalf.GetFirstNonZeroDigit());
	AssertInt(-1, cHalf.GetLastNonZeroDigit());
	AssertChar(5, cHalf.GetDigitUnsafe(-1));
	AssertChar(0, cHalf.GetDigitUnsafe(1));
	AssertChar(0, cHalf.GetDigitUnsafe(-2));
	AssertTrue(cHalf.IsPositive());

	cTest.Init("0.5");
	cTest.Equals(&cHalf);

	cMinusTwo.Two(false);
	AssertInt(1, cMinusTwo.GetFirstNonZeroDigit());
	AssertInt(1, cMinusTwo.GetLastNonZeroDigit());
	AssertChar(2, cMinusTwo.GetDigitUnsafe(1));
	AssertChar(0, cMinusTwo.GetDigitUnsafe(2));
	AssertChar(0, cMinusTwo.GetDigitUnsafe(-1));
	AssertTrue(cMinusTwo.IsNegative());

	cTest.Init("-2");
	cTest.Equals(&cMinusTwo);

	cMinusHalf.Half(false);
	AssertInt(-1, cMinusHalf.GetFirstNonZeroDigit());
	AssertInt(-1, cMinusHalf.GetLastNonZeroDigit());
	AssertChar(5, cMinusHalf.GetDigitUnsafe(-1));
	AssertChar(0, cMinusHalf.GetDigitUnsafe(1));
	AssertChar(0, cMinusHalf.GetDigitUnsafe(-2));
	AssertTrue(cMinusHalf.IsNegative());

	cTest.Init("-0.5");
	cTest.Equals(&cMinusHalf);

	cPi.Pi();
	AssertInt(1, cPi.GetFirstNonZeroDigit());
	AssertInt(-16, cPi.GetLastNonZeroDigit());
	AssertChar(0, cPi.GetDigitUnsafe(2));
	AssertChar(3, cPi.GetDigitUnsafe(1));
	AssertChar(1, cPi.GetDigitUnsafe(-1));
	AssertChar(4, cPi.GetDigitUnsafe(-2));
	AssertTrue(cPi.IsPositive());

	cTest.Init("3.1415926535897932");
	cTest.Equals(&cPi);

	cMinusPi.Pi(false);
	AssertInt(1, cMinusPi.GetFirstNonZeroDigit());
	AssertInt(-16, cMinusPi.GetLastNonZeroDigit());
	AssertChar(0, cMinusPi.GetDigitUnsafe(2));
	AssertChar(3, cMinusPi.GetDigitUnsafe(1));
	AssertChar(1, cMinusPi.GetDigitUnsafe(-1));
	AssertChar(4, cMinusPi.GetDigitUnsafe(-2));
	AssertTrue(cMinusPi.IsNegative());

	cTest.Init("-3.1415926535897932");
	cTest.Equals(&cMinusPi);
	
	cE.E();
	AssertInt(1, cE.GetFirstNonZeroDigit());
	AssertInt(-16, cE.GetLastNonZeroDigit());
	AssertChar(0, cE.GetDigitUnsafe(2));
	AssertChar(2, cE.GetDigitUnsafe(1));
	AssertChar(7, cE.GetDigitUnsafe(-1));
	AssertChar(1, cE.GetDigitUnsafe(-2));
	AssertTrue(cE.IsPositive());

	cTest.Init("2.7182818284590452");
	cTest.Equals(&cE);

	cMinusE.E(false);
	AssertInt(1, cMinusE.GetFirstNonZeroDigit());
	AssertInt(-16, cMinusE.GetLastNonZeroDigit());
	AssertChar(0, cMinusE.GetDigitUnsafe(2));
	AssertChar(2, cMinusE.GetDigitUnsafe(1));
	AssertChar(7, cMinusE.GetDigitUnsafe(-1));
	AssertChar(1, cMinusE.GetDigitUnsafe(-2));
	AssertTrue(cMinusE.IsNegative());

	cTest.Init("-2.7182818284590452");
	cTest.Equals(&cMinusE);

	cZero.Zero();
	AssertInt(1, cZero.GetFirstNonZeroDigit());
	AssertInt(1, cZero.GetLastNonZeroDigit());
	AssertChar(0, cZero.GetDigitUnsafe(2));
	AssertChar(0, cZero.GetDigitUnsafe(1));
	AssertChar(0, cZero.GetDigitUnsafe(-1));
	AssertTrue(cZero.IsPositiveOrZero());
	AssertFalse(cZero.IsPositive());
	AssertTrue(cZero.IsZero());
	AssertFalse(cZero.IsNegative());

	cTest.Init("0");
	cTest.Equals(&cZero);

	AssertInt(0, gcNumberControl.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNumbersErrors(void)
{
	AssertInt(0, gcNumberControl.NumElements());

	CNumber	cNumber1;
	CNumber	cNumber2;

	cNumber1.Init("1")->Divide(cNumber2.Init("0"));
	AssertBool(true, cNumber1.IsDivisionByZero());

	cNumber1.Multiply(cNumber2.Init("1"));
	AssertBool(true, cNumber1.IsDivisionByZero());
	AssertBool(false, cNumber2.IsError());

	cNumber2.Multiply(&cNumber1);
	AssertBool(true, cNumber1.IsDivisionByZero());
	AssertBool(true, cNumber2.IsError());

	AssertInt(0, gcNumberControl.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIntegerPower(void)
{
	CNumber	cNumber1;
	CNumber	cNumber2;

	AssertInt(0, gcNumberControl.NumElements());

	AssertNumber("  1         ",  cNumber1.Init(2)->Power(cNumber2.Init(0)));
	AssertNumber("  2         ",  cNumber1.Init(2)->Power(cNumber2.Init(1)));
	AssertNumber("  4         ",  cNumber1.Init(2)->Power(cNumber2.Init(2)));
	AssertNumber("  8         ",  cNumber1.Init(2)->Power(cNumber2.Init(3)));
	AssertNumber(" 16         ",  cNumber1.Init(2)->Power(cNumber2.Init(4)));
	AssertNumber(" 32         ",  cNumber1.Init(2)->Power(cNumber2.Init(5)));
	AssertNumber(" 64         ",  cNumber1.Init(2)->Power(cNumber2.Init(6)));
	AssertNumber("128         ",  cNumber1.Init(2)->Power(cNumber2.Init(7)));
	AssertNumber("256         ",  cNumber1.Init(2)->Power(cNumber2.Init(8)));
	AssertNumber("  0.5       ", cNumber1.Init(2)->Power(cNumber2.Init(-1)));
	AssertNumber("  0.25      ", cNumber1.Init(2)->Power(cNumber2.Init(-2)));
	AssertNumber("  0.125     ", cNumber1.Init(2)->Power(cNumber2.Init(-3)));
	AssertNumber("  0.0625    ", cNumber1.Init(2)->Power(cNumber2.Init(-4)));
	AssertNumber("  0.03125   ", cNumber1.Init(2)->Power(cNumber2.Init(-5)));
	AssertNumber("  0.015625  ", cNumber1.Init(2)->Power(cNumber2.Init(-6)));
	AssertNumber("  0.0078125 ", cNumber1.Init(2)->Power(cNumber2.Init(-7)));
	AssertNumber("  0.00390625", cNumber1.Init(2)->Power(cNumber2.Init(-8)));

	AssertNumber("    1                  ", cNumber1.Init(3)->Power(cNumber2.Init(0)));
	AssertNumber("    3                  ", cNumber1.Init(3)->Power(cNumber2.Init(1)));
	AssertNumber("    9                  ", cNumber1.Init(3)->Power(cNumber2.Init(2)));
	AssertNumber("   27                  ", cNumber1.Init(3)->Power(cNumber2.Init(3)));
	AssertNumber("   81                  ", cNumber1.Init(3)->Power(cNumber2.Init(4)));
	AssertNumber("  243                  ", cNumber1.Init(3)->Power(cNumber2.Init(5)));
	AssertNumber("  729                  ", cNumber1.Init(3)->Power(cNumber2.Init(6)));
	AssertNumber(" 2187                  ", cNumber1.Init(3)->Power(cNumber2.Init(7)));
	AssertNumber(" 6561                  ", cNumber1.Init(3)->Power(cNumber2.Init(8)));
	AssertNumber("    0.3333333333333333 ", cNumber1.Init(3)->Power(cNumber2.Init(-1)));
	AssertNumber("    0.1111111111111111 ", cNumber1.Init(3)->Power(cNumber2.Init(-2)));
	AssertNumber("    0.0370370370370370 ", cNumber1.Init(3)->Power(cNumber2.Init(-3)));
	AssertNumber("    0.0123456790123456 ", cNumber1.Init(3)->Power(cNumber2.Init(-4)));
	AssertNumber("    0.0041152263374485 ", cNumber1.Init(3)->Power(cNumber2.Init(-5)));
	AssertNumber("    0.0013717421124828 ", cNumber1.Init(3)->Power(cNumber2.Init(-6)));
	AssertNumber("    0.0004572473708276 ", cNumber1.Init(3)->Power(cNumber2.Init(-7)));
	AssertNumber("    0.0001524157902758 ", cNumber1.Init(3)->Power(cNumber2.Init(-8)));

	CNumber*	pcNumber1;

	AssertInt(0, gcNumberControl.NumElements());

	pcNumber1 = gcNumberControl.Add(1, 0);
	AssertNumber("1", pcNumber1->Init(2, 1, 0)->Power(cNumber2.Init(0)));
	AssertNumber("2", pcNumber1->Init(2, 1, 0)->Power(cNumber2.Init(1)));
	AssertNumber("4", pcNumber1->Init(2, 1, 0)->Power(cNumber2.Init(2)));
	AssertNumber("8", pcNumber1->Init(2, 1, 0)->Power(cNumber2.Init(3)));
	pcNumber1->Init(2, 1, 0)->Power(cNumber2.Init(4));
	AssertBool(true, pcNumber1->IsError());
	AssertBool(true, pcNumber1->IsOverflow());
	gcNumberControl.Remove();

	pcNumber1 = gcNumberControl.Add(2, 0);
	AssertNumber("16", pcNumber1->Init(2, 2, 0)->Power(cNumber2.Init(4)));
	AssertNumber("32", pcNumber1->Init(2, 2, 0)->Power(cNumber2.Init(5)));
	AssertNumber("64", pcNumber1->Init(2, 2, 0)->Power(cNumber2.Init(6)));
	pcNumber1->Init(2, 2, 0)->Power(cNumber2.Init(7));
	AssertBool(true, pcNumber1->IsError());
	AssertBool(true, pcNumber1->IsOverflow());
	gcNumberControl.Remove();

	AssertInt(0, gcNumberControl.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPower(void)
{
	AssertInt(0, gcNumberControl.NumElements());

	CNumber	cNumber1;
	CNumber	cNumber2;

	AssertNumber(" 25", cNumber1.Init(5)->Power(cNumber2.Init(2)));
	AssertNumber("729", cNumber1.Init(9)->Power(cNumber2.Init(3)));
	AssertNumber("  8",	cNumber1.Init(2)->Power(cNumber2.Init("3")));
	AssertNumber("26482031752276.0277477348278375", cNumber1.Init("456.214")->Power(cNumber2.Init("5.0478")));
	AssertNumber("             2.2360679774997897", cNumber1.Init("5")->Power(cNumber2.Init("0.5")));
	AssertNumber("             2.0800838230519040", cNumber1.Init("9")->Power(cNumber2.Init("3")->Inverse()));
	AssertNumber("          1995.4606863463604381", cNumber1.Init("23")->Power(cNumber2.Init("2.42342345412")));
	AssertNumber("          7619.4156630113937693", cNumber1.Init("17.1933")->Power(cNumber2.Init("3.14234235451299")));
	AssertNumber("             1.1858287765828850", cNumber1.Init("234")->Power(cNumber2.Init("0.03124324234")));

	AssertInt(0, gcNumberControl.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestRoot(void)
{
	CNumber	cNumber1;
	CNumber	cNumber2;

	AssertNumber("26482031752276.1186823146005397", cNumber1.Init("456.214")->Root(cNumber2.Init("0.1981061056301755")));
	AssertNumber("			  10.6919179362360960", cNumber1.Init("823478.1238912")->Root(cNumber2.Init("5.7486223")));
	AssertNumber("			  15.2451039371814556", cNumber1.Init("823478.1238912")->Root(cNumber2.Init("5.0000001")));
	AssertNumber("			  15.2451047678135269", cNumber1.Init("823478.1238912")->Root(cNumber2.Init("5")));
	AssertNumber("             2.2360679774997897", cNumber1.Init("5")->Root(cNumber2.Init("2")));
	AssertNumber("             2.0800838230519041", cNumber1.Init("9")->Root(cNumber2.Init("3")));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNaturalLogarithm(void)
{
	UNumber(26, 30)		uNumber1;

	AssertNumber(" 0.693147180559945309417232121458", uNumber1.c.Init(2, 26, 30)->NaturalLogarithm());
	AssertNumber("46.051701859880913680349829093687", uNumber1.c.Init("99999999999999999999", 26, 30)->NaturalLogarithm());
	AssertNumber("-0.693147180559945309417232121458", uNumber1.c.Init("0.5", 26, 30)->NaturalLogarithm());
	AssertNumber("59.832099999999959348204946348859", uNumber1.c.Init("96549687107865177125153989.7228030628", 26, 30)->NaturalLogarithm());
	AssertNumber("-0.761426021313239740524443075319", uNumber1.c.Init("0.467", 26, 30)->NaturalLogarithm());
	AssertNumber(" 0.607589292198298721215760207504", uNumber1.c.Init("1.836", 26, 30)->NaturalLogarithm());
	AssertNumber(" 0.210721023218417341672392615931", uNumber1.c.Init("1.2345678912379812", DEFAULT_WHOLE_NUMBERS, 30)->NaturalLogarithm());

	UNumber(26, 60)		uNumber2;

	AssertNumber(" 0.693147180559945309417232121458176568075500134360255254120680", uNumber2.c.Init(2, 26, 60)->NaturalLogarithm());
	AssertNumber("46.051701859880913680349829093687284152021979772575459520666558", uNumber2.c.Init("99999999999999999999", 26, 60)->NaturalLogarithm());
	AssertNumber("-0.693147180559945309417232121458176568075500134360255254120680", uNumber2.c.Init("0.5", 26, 60)->NaturalLogarithm());
	AssertNumber("59.832099999999959348204946348859395584510264049665522611580254", uNumber2.c.Init("96549687107865177125153989.7228030628", 26, 60)->NaturalLogarithm());
	AssertNumber("-0.761426021313239740524443075318823636652462475325747369485896", uNumber2.c.Init("0.467", 26, 60)->NaturalLogarithm());
	AssertNumber(" 0.607589292198298721215760207503964162878370488888184722642697", uNumber2.c.Init("1.836", 26, 60)->NaturalLogarithm());
	AssertNumber(" 0.210721023218417341672392615930853311767258874872887732536674", uNumber2.c.Init("1.2345678912379812", DEFAULT_WHOLE_NUMBERS, 60)->NaturalLogarithm());

	UNumber(26, 102)	uNumber3;

	AssertNumber(" 0.693147180559945309417232121458176568075500134360255254120680009493393621969694715605863326996418687542", uNumber3.c.Init(2, DEFAULT_WHOLE_NUMBERS, 102)->NaturalLogarithm());
	AssertNumber("46.051701859880913680349829093687284152021979772575459520666557686018118860213716268886610768458632633486", uNumber3.c.Init("99999999999999999999", DEFAULT_WHOLE_NUMBERS, 102)->NaturalLogarithm());
	AssertNumber("-0.693147180559945309417232121458176568075500134360255254120680009493393621969694715605863326996418687542", uNumber3.c.Init("0.5", DEFAULT_WHOLE_NUMBERS, 102)->NaturalLogarithm());
	AssertNumber("59.832099999999959348204946348859395584510264049665522611580253566029875921038191976969958986177991457508", uNumber3.c.Init("96549687107865177125153989.7228030628", DEFAULT_WHOLE_NUMBERS, 102)->NaturalLogarithm());
	AssertNumber("-0.761426021313239740524443075318823636652462475325747369485896032915659385841000090585731967273138949169", uNumber3.c.Init("0.467", DEFAULT_WHOLE_NUMBERS, 102)->NaturalLogarithm());
	AssertNumber(" 0.607589292198298721215760207503964162878370488888184722642697054878844870364090172036677171202741693940", uNumber3.c.Init("1.836", DEFAULT_WHOLE_NUMBERS, 102)->NaturalLogarithm());
	AssertNumber(" 0.210721023218417341672392615930853311767258874872887732536673787994647093653812636130792225811993635713", uNumber3.c.Init("1.2345678912379812", DEFAULT_WHOLE_NUMBERS, 102)->NaturalLogarithm());

}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIntValue(void)
{
	CNumber	cNumber;

	AssertInt((int32)1, cNumber.Init("1")->IntValue());
	AssertInt((int32)432, cNumber.Init("432")->IntValue());
	AssertInt(-2001002003, cNumber.Init("-2001002003")->IntValue());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestExponential(void)
{
	UNumber(26, 31)		uNumber2;

	AssertNumber("            26482031752276.1186823146005396637907899035100", uNumber2.c.Init("30.9074875718589175770492405427543", 26, 31)->Exponential());
	//Input has 31 decimal places to fit UNumber(26, 31).  Expected checked against a 90 digit calculation.
	//Use https://keisan.casio.com/calculator
	//2.7182818284590452353602874713526624 ^ 30.9074875718589175770492405427543
	Pass();
	              
	AssertNumber("96549687107869102043246792.8814870126009699798312397107804", uNumber2.c.Init("59.8321", 26, 31)->Exponential());
	Pass();

	AssertNumber("42012104037905142549565934.3071916176841111197329909678646", uNumber2.c.Init("59", 26, 31)->Exponential());
	AssertNumber("						  12.5535061366682314080320232000754", uNumber2.c.Init("2.53", 26, 31)->Exponential());
	AssertNumber("                        12.1824939607034734380701759511680", uNumber2.c.Init("2.5", 26, 31)->Exponential());
	AssertNumber("						  26.0849364446438480919234611552938", uNumber2.c.Init("3.261358", 26, 31)->Exponential());
	AssertNumber("						   4.4816890703380648226020554601193", uNumber2.c.Init("1.5", 26, 31)->Exponential());
	AssertNumber("						   1.6487212707001281468486507878142", uNumber2.c.Init("0.5", 26, 31)->Exponential());
	AssertNumber("						   7.3890560989306502272304274605750", uNumber2.c.Init("2", 26, 31)->Exponential());
	AssertNumber("						   2.7182818284590452353602874713527", uNumber2.c.Init("1", 26, 31)->Exponential());
	AssertNumber("						   1.0",							 uNumber2.c.Init("0", 26, 31)->Exponential());
	AssertNumber("						   0.3678794411714423215955237701615", uNumber2.c.Init("-1", 26, 31)->Exponential());
	AssertNumber("						   0.2231301601484298289332804707640", uNumber2.c.Init("-1.5", 26, 31)->Exponential());
	AssertNumber("						   0.1353352832366126918939994949725", uNumber2.c.Init("-2", 26, 31)->Exponential());
	AssertNumber("						   0.0820849986238987951695286744672", uNumber2.c.Init("-2.5", 26, 31)->Exponential());
	AssertNumber("						   0.0796590202858980257650549064864", uNumber2.c.Init("-2.53", 26, 31)->Exponential());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCopy(void)
{
	CNumber				cNumber1;
	UNumber(100, 60)	uNumber2;
	CNumber				cNumber3;
	UNumber(1, 10)		uNumber4;

	cNumber1.Init("10.56");
	uNumber2.c.Init("10.56", 100, 60);

	cNumber3.E();
	AssertNumber("2.7182818284590452", &cNumber3);
	AssertInt(1, cNumber3.GetFirstNonZeroDigit());
	AssertInt(-16, cNumber3.GetLastNonZeroDigit());
	AssertInt(26, cNumber3.GetMaxWholeNumbers());
	AssertInt(16, cNumber3.GetMaxDecimals());

	uNumber4.c.Copy(&cNumber3, 1, 10);
	AssertNumber("2.7182818284", &uNumber4.c);
}


//////////////////////////////////////////////////////////////////////////
//
// A number copied onto itself at another precision keeps its value.
//
//////////////////////////////////////////////////////////////////////////
void TestCopyOntoItself(void)
{
	UNumber(30, 30)		uNumber;
	UNumber(100, 60)	uLarge;

	uNumber.c.Init("-1234.56789", 30, 30);
	uNumber.c.Copy(&uNumber.c, 10, 3);
	AssertNumber("-1234.567", &uNumber.c);
	AssertInt(10, uNumber.c.GetMaxWholeNumbers());
	AssertInt(3, uNumber.c.GetMaxDecimals());
	uNumber.c.Copy(&uNumber.c, 10, 3);
	AssertNumber("-1234.567", &uNumber.c);

	uLarge.c.Init("12.25", 100, 60);
	uLarge.c.Copy(&uLarge.c);
	AssertNumber("12.25", &uLarge.c);
	AssertInt(26, uLarge.c.GetMaxWholeNumbers());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUnderflow(void)
{
	CNumber				cNumber1;
	UNumber(4, 4)		uNumber2;

	cNumber1.Init("0.0000000000001");
	uNumber2.c.Copy(&cNumber1, 4, 4);
	AssertTrue(uNumber2.c.IsZero());
	AssertTrue(uNumber2.c.IsUnderflow());

	cNumber1.Init("0.00012345");
	uNumber2.c.Copy(&cNumber1, 4, 4);
	AssertNumber("0.0001", &uNumber2.c);
	AssertTrue(uNumber2.c.IsUnderflow());

	cNumber1.Init("0.001");
	cNumber1.Shift(-15);
	AssertTrue(cNumber1.IsZero());
	AssertTrue(cNumber1.IsUnderflow());

	cNumber1.Init("0.001");
	cNumber1.Shift(-13);
	AssertNumber("0.0000000000000001", &cNumber1);
	AssertFalse(cNumber1.IsUnderflow());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestArithmeticGeometricMean(void)
{
	CNumber				cNumber1;
	CNumber				cNumber2;

	AssertNumber("   13.4581714817256154", cNumber1.Init(24)->ArithmeticGeometricMean(cNumber2.Init(6)));
	AssertNumber("43622.5572810216407776", cNumber1.Init("23536.0287471352662497")->ArithmeticGeometricMean(cNumber2.Init("69995.9574966967627724")));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPrivateSubtract(void)
{
	CNumber	cNumber1;
	CNumber	cNumber2;

	cNumber1.Init("10.02")->PrivateSubtract(cNumber2.Init("0.3322"));
	AssertNumber("9.6878", &cNumber1);

	cNumber1.Init("10.3322")->PrivateSubtract(cNumber2.Init("0.02"));
	AssertNumber("10.3122", &cNumber1);

	cNumber1.Init("10.02")->PrivateSubtract(cNumber2.Init("10.01"));
	AssertNumber("0.01", &cNumber1);

	cNumber1.Init("10.02")->PrivateSubtract(cNumber2.Init("10.02"));
	AssertNumber("0", &cNumber1);

	cNumber1.Init("100")->PrivateSubtract(cNumber2.Init("0.001"));
	AssertNumber("99.999", &cNumber1);

	cNumber1.Init("1")->PrivateSubtract(cNumber2.Init("0"));
	AssertNumber("1", &cNumber1);

	cNumber1.Init("12345")->PrivateSubtract(cNumber2.Init("0.6789"));
	AssertNumber("12344.3211", &cNumber1);

	//The last digit of this is a decimal and the last digit of the other is a whole number.
	cNumber1.Init("2.5")->PrivateSubtract(cNumber2.Init("2"));
	AssertNumber("0.5", &cNumber1);

	cNumber1.Init("10.5")->PrivateSubtract(cNumber2.Init("3"));
	AssertNumber("7.5", &cNumber1);

	cNumber1.Init("100.25")->PrivateSubtract(cNumber2.Init("100"));
	AssertNumber("0.25", &cNumber1);

	cNumber1.Init("432.001")->PrivateSubtract(cNumber2.Init("30"));
	AssertNumber("402.001", &cNumber1);

	CNumber		cNumber3;
	CNumber		cNumber4;

	cNumber3.Init("54.76", 2, 2)->PrivateSubtract(cNumber4.Init("5.448", 1, 3));
	AssertNumber("49.32", &cNumber3);
	AssertBool(false, cNumber3.IsOverflow());
	AssertBool(true, cNumber3.IsUnderflow());

	cNumber3.Init("540", 3, 0)->PrivateSubtract(cNumber4.Init("0.432", 0, 3));
	AssertNumber("540", &cNumber3);
	AssertBool(false, cNumber3.IsOverflow());
	AssertBool(true, cNumber3.IsUnderflow());
}


//////////////////////////////////////////////////////////////////////////
//
// n! to the sizes given: its decimals are cMaxDecimals (a quotient of it
// shows them; they were cMaxWholeNumbers), and an overflow leaves no
// number on gcNumberControl.
//
//////////////////////////////////////////////////////////////////////////
void TestPrivateIntegerFactorial(void)
{
	CNumber	cNumber;
	CNumber	cDivisor;

	AssertInt(0, gcNumberControl.NumElements());
	cNumber.PrivateIntegerFactorial(5, 10, 0);
	AssertNumber("120", &cNumber);
	cNumber.PrivateIntegerFactorial(5, 10, 2);
	cNumber.Divide(cDivisor.Init("7"));
	AssertNumber("17.14", &cNumber);
	cNumber.PrivateIntegerFactorial(0, 10, 0);
	AssertNumber("1", &cNumber);
	cNumber.PrivateIntegerFactorial(1, 10, 0);
	AssertNumber("1", &cNumber);
	cNumber.PrivateIntegerFactorial(10, 10, 0);
	AssertNumber("3628800", &cNumber);
	AssertInt(0, gcNumberControl.NumElements());
	cNumber.PrivateIntegerFactorial(10, 3, 0);
	AssertBool(true, cNumber.IsOverflow());
	AssertInt(0, gcNumberControl.NumElements());
	cNumber.PrivateIntegerFactorial(-1, 10, 0);
	AssertBool(true, cNumber.IsError());
}


//////////////////////////////////////////////////////////////////////////
//
// Sine, Cosine and Tangent to 31 decimals, truncated, against a 120 digit
// calculation; a large angle keeps its decimals.
//
//////////////////////////////////////////////////////////////////////////
void TestTrigonometricFunctions(void)
{
	UNumber(26, 31)		uNumber;

	AssertNumber("0", uNumber.c.Init("0", 26, 31)->Sine());
	AssertNumber("0.4794255386042030002732879352155", uNumber.c.Init("0.5", 26, 31)->Sine());
	AssertNumber("-0.4794255386042030002732879352155", uNumber.c.Init("-0.5", 26, 31)->Sine());
	AssertNumber("0.9092974268256816953960198659117", uNumber.c.Init("2", 26, 31)->Sine());
	AssertNumber("-0.1411200080598672221007448028081", uNumber.c.Init("-3", 26, 31)->Sine());
	AssertNumber("-0.5440211108893698134047476618513", uNumber.c.Init("10", 26, 31)->Sine());
	AssertNumber("-0.3499935021712929521176524867807", uNumber.c.Init("1000000", 26, 31)->Sine());
	AssertNumber("0.0000999999998333333334166666666", uNumber.c.Init("0.0001", 26, 31)->Sine());
	AssertNumber("0.9999999999999999999999999999999", uNumber.c.Init("1.5707963267948966192313216916397", 26, 31)->Sine());

	AssertNumber("1", uNumber.c.Init("0", 26, 31)->Cosine());
	AssertNumber("0.8775825618903727161162815826038", uNumber.c.Init("0.5", 26, 31)->Cosine());
	AssertNumber("-0.4161468365471423869975682295007", uNumber.c.Init("2", 26, 31)->Cosine());
	AssertNumber("-0.9899924966004454572715727947312", uNumber.c.Init("-3", 26, 31)->Cosine());
	AssertNumber("0.8623188722876839341019385139508", uNumber.c.Init("100", 26, 31)->Cosine());
	AssertNumber("0.9367521275331447869385325350749", uNumber.c.Init("1000000", 26, 31)->Cosine());
	AssertNumber("0", uNumber.c.Init("1.5707963267948966192313216916397", 26, 31)->Cosine());

	AssertNumber("0", uNumber.c.Init("0", 26, 31)->Tangent());
	AssertNumber("0.5463024898437905132551794657802", uNumber.c.Init("0.5", 26, 31)->Tangent());
	AssertNumber("1.5574077246549022305069748074583", uNumber.c.Init("1", 26, 31)->Tangent());
	AssertNumber("-2.1850398632615189916433061023136", uNumber.c.Init("2", 26, 31)->Tangent());
	AssertNumber("0.1425465430742778052956354105339", uNumber.c.Init("-3", 26, 31)->Tangent());
	AssertNumber("0.6483608274590866712591249330098", uNumber.c.Init("10", 26, 31)->Tangent());
	AssertNumber("-0.3736244539875990291734970885753", uNumber.c.Init("1000000", 26, 31)->Tangent());

	AssertInt(0, gcNumberControl.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
// The hyperbolic functions and DegreesToRadians and RadiansToDegrees to 31
// decimals, truncated, against a 120 digit calculation.
//
//////////////////////////////////////////////////////////////////////////
void TestHyperbolicFunctions(void)
{
	UNumber(26, 31)		uNumber;

	AssertNumber("0", uNumber.c.Init("0", 26, 31)->HyperbolicSine());
	AssertNumber("0.5210953054937473616224256264114", uNumber.c.Init("0.5", 26, 31)->HyperbolicSine());
	AssertNumber("-0.5210953054937473616224256264114", uNumber.c.Init("-0.5", 26, 31)->HyperbolicSine());
	AssertNumber("3.6268604078470187676682139828012", uNumber.c.Init("2", 26, 31)->HyperbolicSine());
	AssertNumber("-10.0178749274099018989745936194658", uNumber.c.Init("-3", 26, 31)->HyperbolicSine());
	AssertNumber("11013.2328747033933772365245548463644", uNumber.c.Init("10", 26, 31)->HyperbolicSine());
	AssertNumber("0.0001000000001666666667500000000", uNumber.c.Init("0.0001", 26, 31)->HyperbolicSine());
	AssertNumber("117692633418509992.7039499553745174001302586809814", uNumber.c.Init("40", 26, 31)->HyperbolicSine());
	AssertNumber("57100369490784214183147859.1572382815099022979778197875999", uNumber.c.Init("60", 26, 31)->HyperbolicSine());
	AssertBool(true, uNumber.c.Init("100", 26, 31)->HyperbolicSine()->IsOverflow());

	AssertNumber("1", uNumber.c.Init("0", 26, 31)->HyperbolicCosine());
	AssertNumber("1.1276259652063807852262251614026", uNumber.c.Init("0.5", 26, 31)->HyperbolicCosine());
	AssertNumber("10.0676619957777658419539360351158", uNumber.c.Init("-3", 26, 31)->HyperbolicCosine());
	AssertNumber("11013.2329201033231397213760904378799", uNumber.c.Init("10", 26, 31)->HyperbolicCosine());
	AssertNumber("2592352764293536232043.7266614667426924137346467294155", uNumber.c.Init("-50", 26, 31)->HyperbolicCosine());

	AssertNumber("0", uNumber.c.Init("0", 26, 31)->HyperbolicTangent());
	AssertNumber("0.4621171572600097585023184836436", uNumber.c.Init("0.5", 26, 31)->HyperbolicTangent());
	AssertNumber("-0.4621171572600097585023184836436", uNumber.c.Init("-0.5", 26, 31)->HyperbolicTangent());
	AssertNumber("0.7615941559557648881194582826047", uNumber.c.Init("1", 26, 31)->HyperbolicTangent());
	AssertNumber("0.9999999958776927636195928371382", uNumber.c.Init("10", 26, 31)->HyperbolicTangent());
	AssertNumber("0.0000999999996666666679999999946", uNumber.c.Init("0.0001", 26, 31)->HyperbolicTangent());
	AssertNumber("0.9999999999999999999999999999999", uNumber.c.Init("40", 26, 31)->HyperbolicTangent());
	AssertNumber("-0.9999999999999999999999999999999", uNumber.c.Init("-50", 26, 31)->HyperbolicTangent());

	AssertNumber("0", uNumber.c.Init("0", 26, 31)->DegreesToRadians());
	AssertNumber("0.0174532925199432957692369076848", uNumber.c.Init("1", 26, 31)->DegreesToRadians());
	AssertNumber("0.7853981633974483096156608458198", uNumber.c.Init("45", 26, 31)->DegreesToRadians());
	AssertNumber("-3.1415926535897932384626433832795", uNumber.c.Init("-180", 26, 31)->DegreesToRadians());
	AssertNumber("6.2831853071795864769252867665590", uNumber.c.Init("360", 26, 31)->DegreesToRadians());

	AssertNumber("0", uNumber.c.Init("0", 26, 31)->RadiansToDegrees());
	AssertNumber("57.2957795130823208767981548141051", uNumber.c.Init("1", 26, 31)->RadiansToDegrees());
	AssertNumber("-57.2957795130823208767981548141051", uNumber.c.Init("-1", 26, 31)->RadiansToDegrees());
	AssertNumber("179.9999999999999999999999999999998", uNumber.c.Init("3.1415926535897932384626433832795", 26, 31)->RadiansToDegrees());
	AssertNumber("28.6478897565411604383990774070525", uNumber.c.Init("0.5", 26, 31)->RadiansToDegrees());

	AssertInt(0, gcNumberControl.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
// ArcTangent, ArcSine and ArcCosine to 31 decimals, truncated (as
// Exponential is), against a 75 digit calculation; asin and acos outside
// -1 to 1 are not a number.
//
//////////////////////////////////////////////////////////////////////////
void TestArcFunctions(void)
{
	UNumber(26, 31)		uNumber;

	AssertNumber("0.7853981633974483096156608458198", uNumber.c.Init("1", 26, 31)->ArcTangent());
	AssertNumber("0.4636476090008061162142562314612", uNumber.c.Init("0.5", 26, 31)->ArcTangent());
	AssertNumber("-0.4636476090008061162142562314612", uNumber.c.Init("-0.5", 26, 31)->ArcTangent());
	AssertNumber("1.1071487177940905030170654601785", uNumber.c.Init("2", 26, 31)->ArcTangent());
	AssertNumber("-1.2490457723982544258299170772810", uNumber.c.Init("-3", 26, 31)->ArcTangent());
	AssertNumber("0.0996686524911620273784461198780", uNumber.c.Init("0.1", 26, 31)->ArcTangent());
	AssertNumber("1.4711276743037345918528755717617", uNumber.c.Init("10", 26, 31)->ArcTangent());
	AssertNumber("0.0000999999996666666686666666523", uNumber.c.Init("0.0001", 26, 31)->ArcTangent());
	AssertNumber("0", uNumber.c.Init("0", 26, 31)->ArcTangent());

	AssertNumber("0.5235987755982988730771072305465", uNumber.c.Init("0.5", 26, 31)->ArcSine());
	AssertNumber("-0.5235987755982988730771072305465", uNumber.c.Init("-0.5", 26, 31)->ArcSine());
	AssertNumber("1.5707963267948966192313216916397", uNumber.c.Init("1", 26, 31)->ArcSine());
	AssertNumber("-1.5707963267948966192313216916397", uNumber.c.Init("-1", 26, 31)->ArcSine());
	AssertNumber("1.1197695149986341866866770558453", uNumber.c.Init("0.9", 26, 31)->ArcSine());
	AssertNumber("0", uNumber.c.Init("0", 26, 31)->ArcSine());
	AssertBool(true, uNumber.c.Init("1.5", 26, 31)->ArcSine()->IsNAN());

	AssertNumber("1.0471975511965977461542144610931", uNumber.c.Init("0.5", 26, 31)->ArcCosine());
	AssertNumber("2.0943951023931954923084289221863", uNumber.c.Init("-0.5", 26, 31)->ArcCosine());
	AssertNumber("0", uNumber.c.Init("1", 26, 31)->ArcCosine());
	AssertNumber("3.1415926535897932384626433832795", uNumber.c.Init("-1", 26, 31)->ArcCosine());
	AssertNumber("1.5707963267948966192313216916397", uNumber.c.Init("0", 26, 31)->ArcCosine());
	AssertNumber("0.4510268117962624325446446357943", uNumber.c.Init("0.9", 26, 31)->ArcCosine());
	AssertBool(true, uNumber.c.Init("-2", 26, 31)->ArcCosine()->IsNAN());
	AssertInt(0, gcNumberControl.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNumberDoubleValue(void)
{
	CNumber	cNumber;

	AssertDouble(11.344, cNumber.Init("11.344")->DoubleValue(), 6);
	AssertDouble(-11.344, cNumber.Init("-11.344")->DoubleValue(), 6);
	AssertDouble(-0.5, cNumber.Init("-0.5")->DoubleValue(), 6);
	AssertDouble(-1.0, cNumber.Init("-1")->DoubleValue(), 6);
	AssertDouble(0.0, cNumber.Init("0")->DoubleValue(), 6);
	AssertDouble(-64.77, cNumber.Init("-64.77")->DoubleValue(), 6);
	AssertFloat(-2.5f, cNumber.Init("-2.5")->FloatValue(), 4);
	AssertFloat(-0.25f, cNumber.Init("-0.25")->FloatValue(), 4);
	AssertFloat(3.75f, cNumber.Init("3.75")->FloatValue(), 4);
}


//////////////////////////////////////////////////////////////////////////
//
// The digits are packed BCD with the whole numbers and decimals each
// rounded up to whole words: sizes that aren't multiples of four (spare
// nibbles at the top and below the smallest decimal), numbers of different
// sizes, carries and borrows through several words, shifts by each nibble
// count, and digits lost below the smallest decimal or carried past the
// biggest whole number.
//
//////////////////////////////////////////////////////////////////////////
void TestNumberPackedDigits(void)
{
	CNumber*	pcSmall;
	CNumber*	pcLarge;
	CNumber*	pcNine;
	CNumber*	pcOther;
	CNumber*	pcShifted;

	pcSmall = gcNumberControl.Add(5, 3);
	pcLarge = gcNumberControl.Add(7, 9);
	pcNine = gcNumberControl.Add(9, 9);
	pcOther = gcNumberControl.Add(9, 9);
	pcShifted = gcNumberControl.Add(9, 9);

	//A carry past the biggest whole number lands in the top word's spare nibbles.
	pcSmall->Init("99999", 5, 3);
	pcOther->Init("1", 5, 3);
	pcSmall->Add(pcOther);
	AssertBool(true, pcSmall->IsOverflow());
	pcSmall->Init("99999.999", 5, 3);
	pcLarge->Init("0.001", 7, 9);
	pcSmall->Add(pcLarge);
	AssertBool(true, pcSmall->IsOverflow());

	//A smaller number's decimals past this one's are lost, not carried.
	pcSmall->Init("12345.678", 5, 3);
	pcLarge->Init("0.0005", 7, 9);
	pcSmall->Add(pcLarge);
	AssertNumber("12345.678", pcSmall);
	AssertBool(true, pcSmall->IsUnderflow());
	pcSmall->Init("12345.678", 5, 3);
	pcLarge->Init("1234.5", 7, 9);
	pcSmall->Add(pcLarge);
	AssertNumber("13580.178", pcSmall);
	AssertBool(false, pcSmall->IsUnderflow());

	//Carries and borrows through every word.
	pcNine->Init("9999.9999", 9, 9);
	pcOther->Init("0.0001", 9, 9);
	pcNine->Add(pcOther);
	AssertNumber("10000", pcNine);
	pcNine->Init("100000000", 9, 9);
	pcOther->Init("0.000000001", 9, 9);
	pcNine->Subtract(pcOther);
	AssertNumber("99999999.999999999", pcNine);
	pcNine->Add(pcOther);
	AssertNumber("100000000", pcNine);

	//Shifts by one to five digits, down (losing the smallest decimals) and up.
	pcNine->Init("123456789.123456789", 9, 9);
	pcShifted->Init(pcNine, 9, 9);
	AssertNumber("12345678.912345678", pcShifted->Shift(-1));
	AssertBool(true, pcShifted->IsUnderflow());
	pcShifted->Init(pcNine, 9, 9);
	AssertNumber("1234567.891234567", pcShifted->Shift(-2));
	pcShifted->Init(pcNine, 9, 9);
	AssertNumber("123456.789123456", pcShifted->Shift(-3));
	pcShifted->Init(pcNine, 9, 9);
	AssertNumber("12345.678912345", pcShifted->Shift(-4));
	pcShifted->Init(pcNine, 9, 9);
	AssertNumber("1234.567891234", pcShifted->Shift(-5));
	AssertNumber("12345.6789", pcShifted->Init("1234.56789", 9, 9)->Shift(1));
	AssertNumber("123456.789", pcShifted->Init("1234.56789", 9, 9)->Shift(2));
	AssertNumber("1234567.89", pcShifted->Init("1234.56789", 9, 9)->Shift(3));
	AssertNumber("12345678.9", pcShifted->Init("1234.56789", 9, 9)->Shift(4));
	AssertNumber("123456789", pcShifted->Init("1234.56789", 9, 9)->Shift(5));
	AssertBool(false, pcShifted->IsUnderflow());
	AssertNumber("0.000000123", pcShifted->Init("1234.56789", 9, 9)->Shift(-10));
	AssertBool(true, pcShifted->IsUnderflow());

	//Products and quotients cut at the smallest decimal.
	pcSmall->Init("1.11", 5, 3);
	AssertNumber("1.232", pcSmall->Multiply(pcOther->Init("1.11", 5, 3)));
	AssertBool(true, pcSmall->IsUnderflow());
	pcSmall->Init("0.111", 5, 3);
	AssertNumber("0.001", pcSmall->Multiply(pcOther->Init("0.011", 5, 3)));
	pcSmall->Init("123.45", 5, 3);
	AssertNumber("83810.205", pcSmall->Multiply(pcOther->Init("678.9", 5, 3)));
	AssertBool(false, pcSmall->IsUnderflow());
	pcSmall->Init("1", 5, 3);
	AssertNumber("0.333", pcSmall->Divide(pcOther->Init("3", 5, 3)));
	AssertBool(true, pcSmall->IsUnderflow());
	pcSmall->Init("10", 5, 3);
	AssertNumber("2.5", pcSmall->Divide(pcOther->Init("4", 5, 3)));
	AssertBool(false, pcSmall->IsUnderflow());

	//Leading zeros past the biggest whole number, and trailing zeros past the smallest decimal, aren't lost digits.
	pcSmall->Init("0000012", 2, 0);
	AssertNumber("12", pcSmall);
	AssertBool(false, pcSmall->IsOverflow());
	pcSmall->Init("1.2000", 2, 1);
	AssertNumber("1.2", pcSmall);
	AssertBool(false, pcSmall->IsUnderflow());
	pcSmall->Init("1.25", 2, 1);
	AssertNumber("1.2", pcSmall);
	AssertBool(true, pcSmall->IsUnderflow());

	gcNumberControl.Remove(5);
	AssertInt(0, gcNumberControl.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
// Each of these ran for ever, or for as long as a power of its root took.
//
//////////////////////////////////////////////////////////////////////////
void TestRootsThatHaveNone(void)
{
	CNumber		cNumber;
	CNumber		cOther;

	AssertTrue(cNumber.Init(-4)->SquareRoot()->IsNAN());
	AssertTrue(cNumber.NotANumber()->SquareRoot()->IsNAN());
	AssertTrue(cNumber.Init(-8)->Root(cOther.Init("2.5"))->IsNAN());
	AssertTrue(cNumber.Init(2)->Root(cOther.Init(0))->IsDivisionByZero());
	AssertTrue(cNumber.Init(0)->Root(cOther.Init(-3))->IsDivisionByZero());
	AssertTrue(cNumber.Init(4)->Root(cOther.Init(4)->NotANumber())->IsNAN());
	AssertNumber("0", cNumber.Init(0)->CubeRoot());
	AssertNumber("0", cNumber.Init(0)->SquareRoot());
	AssertNumber("10000000000000", cNumber.Init("99999999999999999999999999.9999999999999999")->SquareRoot());
	AssertNumber("464158883.3612778892410076", cNumber.Init("99999999999999999999999999")->CubeRoot());
	AssertTrue(cNumber.Init(-2)->ArithmeticGeometricMean(cOther.Init(3))->IsNAN());
	AssertInt(0, gcNumberControl.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestRootsExact(void)
{
	CNumber		cNumber;
	CNumber		cOther;

	AssertNumber("3", cNumber.Init(27)->CubeRoot());
	AssertNumber("2", cNumber.Init(8)->CubeRoot());
	AssertNumber("1", cNumber.Init(1)->CubeRoot());
	AssertNumber("-3", cNumber.Init(-27)->CubeRoot());
	AssertNumber("4", cNumber.Init(2)->Root(cOther.Init("0.5")));
	AssertNumber("0.5", cNumber.Init(4)->Root(cOther.Init(-2)));
	AssertNumber("2", cNumber.Init(2)->Root(cOther.Init(1)));
	AssertNumber("0.5", cNumber.Init(2)->Root(cOther.Init(-1)));
	AssertNumber("2", cNumber.Init(1024)->Root(cOther.Init(10)));
	AssertNumber("0.00000001", cNumber.Init("0.0000000000000001")->SquareRoot());
	AssertNumber("0.0000046415888336", cNumber.Init("0.0000000000000001")->CubeRoot());
	AssertNumber("0.0166810053720006", cNumber.Init("0.0000000000000001")->Root(cOther.Init(9)));
	AssertNumber("1.0616955571987246", cNumber.Init("99999999999999999999999999")->Root(cOther.Init(1000)));
	AssertNumber("8", cNumber.Init(4)->Power(cOther.Init("1.5")));
	AssertInt(0, gcNumberControl.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPowersOfErrors(void)
{
	CNumber		cNumber;
	CNumber		cOther;

	AssertTrue(cNumber.Init(-8)->Power(cOther.Init("0.5"))->IsNAN());
	AssertTrue(cNumber.Init(2)->Power(cOther.Init(1)->NotANumber())->IsNAN());
	AssertTrue(cNumber.Init(2)->Power(cOther.Init(1)->Overflow(1))->IsOverflow());
	AssertTrue(cNumber.NotANumber()->Exponential()->IsNAN());
	AssertTrue(cNumber.Init(0)->Power(cOther.Init(-5))->IsDivisionByZero());
	AssertTrue(cNumber.Init(0)->Power(cOther.Init("-0.5"))->IsDivisionByZero());
	AssertNumber("0", cNumber.Init(0)->Power(cOther.Init("0.5")));
	AssertInt(0, gcNumberControl.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPowersPast16Bits(void)
{
	CNumber		cNumber;
	CNumber		cOther;

	AssertNumber("1.3877425492218769", cNumber.Init("1.00001")->Power(cOther.Init(32768)));
	AssertNumber("1.4918217140147494", cNumber.Init("1.00001")->Power(cOther.Init(40000)));
	AssertNumber("1.9258293829208335", cNumber.Init("1.00001")->Power(cOther.Init(65536)));
	AssertNumber("0.5192567985868703", cNumber.Init("1.00001")->Power(cOther.Init(-65536)));
	AssertNumber("1", cNumber.Init(-1)->Power(cOther.Init("10000000000")));
	AssertNumber("-1", cNumber.Init(-1)->Power(cOther.Init("10000000001")));
	AssertNumber("-1", cNumber.Init(-1)->Power(cOther.Init("-10000000001")));
	AssertNumber("0", cNumber.Init(3)->Power(cOther.Init("-10000000001")));
	AssertTrue(cNumber.Init(3)->Power(cOther.Init("10000000001"))->IsOverflow());
	AssertNumber("1099511627776", cNumber.Init("0.5")->Power(cOther.Init(-40)));
	AssertNumber("0", cNumber.Init(2)->Power(cOther.Init(-100)));
	AssertTrue(cNumber.Init("0.5")->Power(cOther.Init(-100))->IsOverflow());
	AssertInt(0, gcNumberControl.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLogarithmBases(void)
{
	CNumber		cNumber;
	CNumber		cOther;

	AssertNumber("0.3010299956639812", cNumber.Init(2)->CommonLogarithm());
	AssertNumber("3", cNumber.Init(1000)->CommonLogarithm());
	AssertNumber("3.3219280948873623", cNumber.Init(10)->BinaryLogarithm());
	AssertNumber("-3", cNumber.Init("0.125")->BinaryLogarithm());
	AssertNumber("0", cNumber.Init(1)->BinaryLogarithm());
	AssertTrue(cNumber.Init(2)->Logarithm(cOther.Init(1))->IsNAN());
	AssertTrue(cNumber.Init(1)->Logarithm(cOther.Init(1))->IsNAN());
	AssertTrue(cNumber.Init(2)->Logarithm(cOther.Init("0.5"))->IsNAN());
	AssertTrue(cNumber.Init(2)->Logarithm(cOther.Init(-2))->IsNAN());
	AssertTrue(cNumber.Init(2)->Logarithm(cOther.Init(0))->IsNAN());
	AssertTrue(cNumber.Init(0)->NaturalLogarithm()->IsNAN());
	AssertTrue(cNumber.NotANumber()->NaturalLogarithm()->IsNAN());
	AssertNumber("1.7095112913514548", cNumber.Init(2)->Logarithm(cOther.Init("1.5")));
	AssertNumber("69315.0646290071911520", cNumber.Init(2)->Logarithm(cOther.Init("1.00001")));
	AssertInt(0, gcNumberControl.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestZeroHasNoSign(void)
{
	CNumber		cNumber;
	CNumber		cOther;
	CNumber		cZero;

	cZero.Init(0);
	AssertTrue(cNumber.Init(-1)->Add(cOther.Init(1))->Equals(&cZero));
	AssertFalse(cNumber.IsNegative());
	AssertTrue(cNumber.Init(-1)->Subtract(cOther.Init(-1))->Equals(&cZero));
	AssertTrue(cNumber.Init(0)->Negate()->Equals(&cZero));
	AssertNumber("0", &cNumber);
	AssertTrue(cNumber.Init(-0.0f)->Equals(&cZero));
	AssertNumber("-2", cNumber.Init(2)->Negate());
	AssertNumber("2", cNumber.Negate());

	//Cut to the first number's decimals the two are the same.
	cNumber.Init("0.99", 26, 2)->Add(cOther.Init("-0.999"));
	AssertTrue(cNumber.IsZero());
	AssertFalse(cNumber.IsNegative());
	AssertTrue(cNumber.IsClean());
	cNumber.Init("0.99", 26, 2)->Subtract(cOther.Init("0.999"));
	AssertFalse(cNumber.IsNegative());
	AssertTrue(cNumber.Equals(&cZero));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNumberFromFloat(void)
{
	UNumber(42, 60)		uNumber;
	CNumber				cNumber;

	AssertNumber("4294967300", cNumber.Init(4294967296.0f));
	AssertNumber("2147483600", cNumber.Init(2147483648.0f));
	AssertNumber("10000000000", cNumber.Init(1e10f));
	AssertNumber("0.001", cNumber.Init(0.001f));
	AssertNumber("0.000000000001", cNumber.Init(1e-12f));
	AssertNumber("-0.0009765625", cNumber.Init(-0.0009765625f));
	AssertNumber("0", cNumber.Init(1e-30f));
	AssertTrue(cNumber.IsUnderflow());
	AssertTrue(cNumber.Init(1e30f)->IsOverflow());
	AssertNumber("340282350000000000000000000000000000000", uNumber.c.Init(3.402823466e38f, 42, 60));
	AssertNumber("0.000000000000000000000000000000000000011754944", uNumber.c.Init(1.175494351e-38f, 42, 60));
	AssertNumber("0.0000000000000000000000000000000000000000000014012985", uNumber.c.Init(1.401298464e-45f, 42, 60));
	AssertNumber("-2147483648", cNumber.Init((int32)(-2147483647 - 1)));
	AssertNumber("18446744073709551616", cNumber.BinaryOne(64, 26, 16));
	AssertNumber("0.0000000000000002", cNumber.BinaryOne(-52, 26, 16));
	AssertInt(0, gcNumberControl.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestModulus(void)
{
	CNumber		cNumber;
	CNumber		cOther;

	AssertNumber("1", cNumber.Init(7)->Modulus(cOther.Init(3)));
	AssertNumber("-1", cNumber.Init(-7)->Modulus(cOther.Init(3)));
	AssertNumber("1", cNumber.Init(7)->Modulus(cOther.Init(-3)));
	AssertNumber("0", cNumber.Init(-6)->Modulus(cOther.Init(3)));
	AssertFalse(cNumber.IsNegative());
	AssertNumber("2", cNumber.Init(2)->Modulus(cOther.Init(3)));
	AssertNumber("0.3", cNumber.Init("5.5")->Modulus(cOther.Init("0.4")));
	AssertNumber("0.0001", cNumber.Init("10000000000000000000000000")->Modulus(cOther.Init("0.0003")));
	AssertNumber("0", cNumber.Init(0)->Modulus(cOther.Init(3)));
	AssertTrue(cNumber.Init(7)->Modulus(cOther.Init(0))->IsDivisionByZero());
	AssertTrue(cNumber.Init(7)->Modulus(cOther.Init(1)->NotANumber())->IsNAN());
	AssertInt(0, gcNumberControl.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFloorAndCeiling(void)
{
	CNumber		cNumber;

	AssertNumber("1", cNumber.Init("1.5")->Floor());
	AssertNumber("2", cNumber.Init("1.5")->Ceiling());
	AssertNumber("-2", cNumber.Init("-1.5")->Floor());
	AssertNumber("-1", cNumber.Init("-1.5")->Ceiling());
	AssertNumber("-1", cNumber.Init("-0.5")->Floor());
	AssertNumber("0", cNumber.Init("-0.5")->Ceiling());
	AssertFalse(cNumber.IsNegative());
	AssertNumber("1", cNumber.Init("0.5")->Ceiling());
	AssertNumber("-3", cNumber.Init(-3)->Floor());
	AssertNumber("-3", cNumber.Init(-3)->Ceiling());
	AssertNumber("0", cNumber.Init(0)->Ceiling());
	AssertTrue(cNumber.NotANumber()->Ceiling()->IsNAN());
	AssertInt(0, gcNumberControl.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
// Numbers of another size than the default stay it: a smaller one's memory
// was written past.
//
//////////////////////////////////////////////////////////////////////////
void TestSmallNumbers(void)
{
	UNumber(4, 4)	uNumbers[2];
	UNumber(4, 4)	uOther;

	memset(uNumbers, 0x55, sizeof(uNumbers));
	AssertNumber("2", uNumbers[0].c.Init("1.5", 4, 4)->Ceiling());
	AssertNumber("0", uNumbers[0].c.LogicalNot());
	AssertNumber("1", uNumbers[0].c.LogicalNot());
	AssertNumber("1", uNumbers[0].c.LogicalOr(uOther.c.Init((int32)0, 4, 4)));
	AssertNumber("1", uNumbers[0].c.LogicalAnd(uOther.c.Init((int32)1, 4, 4)));
	AssertNumber("0.5", uNumbers[0].c.Half(4, 4));
	AssertNumber("-0.5", uNumbers[0].c.Half(4, 4, false));
	AssertInt(4, uNumbers[0].c.GetMaxWholeNumbers());
	AssertInt(0x55, uNumbers[1].a[0]);

	uNumbers[0].c.Init(123, 4, 4)->SetDigit(3, 0);
	AssertNumber("23", &uNumbers[0].c);
	uNumbers[0].c.Init(123, 4, 4)->SetDigit(1, 0);
	AssertNumber("120", &uNumbers[0].c);
	AssertInt(0, gcNumberControl.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
// An int32 stops at its limits, and a float takes any number of digits.
//
//////////////////////////////////////////////////////////////////////////
void TestNumberValuesPastTheirType(void)
{
	CNumber	cNumber;

	AssertInt(2147483647, cNumber.Init("2147483647")->IntValue());
	AssertInt(2147483647, cNumber.Init("2147483648")->IntValue());
	AssertInt(2147483647, cNumber.Init("3000000000")->IntValue());
	AssertInt((int32)-2147483647 - 1, cNumber.Init("-2147483648")->IntValue());
	AssertInt((int32)-2147483647 - 1, cNumber.Init("-30000000000000")->IntValue());
	AssertInt(-1000000000, cNumber.Init("-1000000000.9")->IntValue());
	AssertInt(0, cNumber.Init("0.9")->IntValue());

	AssertLong(9223372036854775807LL, cNumber.Init("9223372036854775807")->LongValue());
	AssertLong(9223372036854775807LL, cNumber.Init("9223372036854775808")->LongValue());
	AssertLong(9223372036854775807LL, cNumber.Init("99999999999999999999999999")->LongValue());
	AssertLong(-9223372036854775807LL - 1, cNumber.Init("-9223372036854775808")->LongValue());
	AssertLong(-9223372036854775807LL - 1, cNumber.Init("-9999999999999999999")->LongValue());
	AssertLong(-1000000000000000000LL, cNumber.Init("-1000000000000000000.9")->LongValue());
	AssertLong(0LL, cNumber.Init("0.9")->LongValue());
	AssertLong(0LL, cNumber.Init()->NotANumber()->LongValue());

	AssertNumber("9223372036854775807", cNumber.Init((int64)9223372036854775807LL));
	AssertNumber("-9223372036854775808", cNumber.Init((int64)(-9223372036854775807LL - 1)));
	AssertNumber("-4294967296", cNumber.Init((int64)-4294967296LL));
	AssertNumber("4294967295", cNumber.Init((int64)4294967295LL));
	AssertNumber("0", cNumber.Init((int64)0));
	AssertTrue(cNumber.Init((int64)12345678901LL, 10, 1)->IsOverflow());
	AssertTrue(cNumber.Init((int64)123456789012345LL, 4, 1)->IsOverflow());

	AssertDouble(1.0, cNumber.Init("100000000000000000000")->DoubleValue() / 1e20, 12);
	AssertDouble(-1.2345678901234567, cNumber.Init("-12345678901234567890123.5")->DoubleValue() / 1e22, 12);
	AssertDouble(3.14159265358979, cNumber.Init("3.1415926535897932384626433", 4, 25)->DoubleValue(), 12);
	AssertDouble(1.0, cNumber.Init("0.0000000000000000000001", 4, 25)->DoubleValue() * 1e22, 12);
	AssertFloat(1.0f, cNumber.Init("100000000000000000000")->FloatValue() / 1e20f, 5);
}


//////////////////////////////////////////////////////////////////////////
//
// Every compare with an error is false, whichever side it is on.
//
//////////////////////////////////////////////////////////////////////////
void TestNumberCompareErrors(void)
{
	CNumber	cFive;
	CNumber	acErrors[3];
	int		i;

	cFive.Init("5");
	acErrors[0].Init("1")->NotANumber();
	acErrors[1].Init("1")->Overflow(1);
	acErrors[2].Init("1")->DivisionByZero();
	for (i = 0; i < 3; i++)
	{
		AssertTrue(acErrors[i].IsError());
		AssertFalse(cFive.Equals(&acErrors[i]));
		AssertFalse(cFive.GreaterThan(&acErrors[i]));
		AssertFalse(cFive.GreaterThanOrEquals(&acErrors[i]));
		AssertFalse(cFive.LessThan(&acErrors[i]));
		AssertFalse(cFive.LessThanOrEquals(&acErrors[i]));
		AssertFalse(acErrors[i].Equals(&cFive));
		AssertFalse(acErrors[i].GreaterThan(&cFive));
		AssertFalse(acErrors[i].GreaterThanOrEquals(&cFive));
		AssertFalse(acErrors[i].LessThan(&cFive));
		AssertFalse(acErrors[i].LessThanOrEquals(&cFive));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It doesn't matter which of two numbers of different decimals is asked.
//
//////////////////////////////////////////////////////////////////////////
void TestNumberEqualsEitherWay(void)
{
	CNumber	cTwo;
	CNumber	cThree;

	cTwo.Init("1.55", 4, 2);
	cThree.Init("1.555", 4, 3);
	AssertFalse(cTwo.Equals(&cThree));
	AssertFalse(cThree.Equals(&cTwo));
	cThree.Init("1.550", 4, 3);
	AssertTrue(cTwo.Equals(&cThree));
	AssertTrue(cThree.Equals(&cTwo));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AssertOverflow(bool bNegative, CNumber* pcNumber)
{
	AssertTrue(pcNumber->IsOverflow());
	AssertBool(bNegative, pcNumber->IsNegative());
}


//////////////////////////////////////////////////////////////////////////
//
// An overflow has only its sign: a sum, a difference, a product and a quotient give it the answer's.
//
//////////////////////////////////////////////////////////////////////////
void TestOverflowSign(void)
{
	CNumber		cNumber;
	CNumber		cOther;

	AssertOverflow(false, cNumber.Init(1)->Overflow(1)->Add(cOther.Init(-5)));
	AssertOverflow(true, cNumber.Init(1)->Overflow(-1)->Add(cOther.Init(5)));
	AssertOverflow(false, cNumber.Init(-5)->Add(cOther.Init(1)->Overflow(1)));
	AssertOverflow(true, cNumber.Init(-5)->Add(cOther.Init(1)->Overflow(-1)));
	AssertTrue(cNumber.Init(1)->Overflow(1)->Add(cOther.Init(1)->Overflow(-1))->IsNAN());

	AssertOverflow(true, cNumber.Init(5)->Subtract(cOther.Init(1)->Overflow(1)));
	AssertOverflow(false, cNumber.Init(5)->Subtract(cOther.Init(1)->Overflow(-1)));
	AssertOverflow(false, cNumber.Init(-5)->Subtract(cOther.Init(1)->Overflow(-1)));
	AssertOverflow(true, cNumber.Init(1)->Overflow(-1)->Subtract(cOther.Init(-5)));
	AssertOverflow(false, cNumber.Init(1)->Overflow(1)->Subtract(cOther.Init(1)->Overflow(-1)));
	AssertTrue(cNumber.Init(1)->Overflow(1)->Subtract(cOther.Init(1)->Overflow(1))->IsNAN());

	AssertOverflow(true, cNumber.Init(-5)->Multiply(cOther.Init(1)->Overflow(1)));
	AssertOverflow(false, cNumber.Init(-5)->Multiply(cOther.Init(1)->Overflow(-1)));
	AssertOverflow(true, cNumber.Init(1)->Overflow(1)->Multiply(cOther.Init(-5)));
	AssertOverflow(true, cNumber.Init(1)->Overflow(1)->Multiply(cOther.Init(1)->Overflow(-1)));
	AssertOverflow(false, cNumber.Init(1)->Overflow(-1)->Multiply(cOther.Init(1)->Overflow(-1)));
	AssertOverflow(true, cNumber.Init(1)->Overflow(1)->Divide(cOther.Init(-5)));
	AssertTrue(cNumber.Init(1)->Overflow(1)->Divide(cOther.Init(1)->NotANumber())->IsNAN());
}


//////////////////////////////////////////////////////////////////////////
//
// A point needs a digit on one side of it.
//
//////////////////////////////////////////////////////////////////////////
void TestInitPoint(void)
{
	CNumber		cNumber;

	AssertTrue(cNumber.Init(".")->IsNAN());
	AssertTrue(cNumber.Init("-.")->IsNAN());
	AssertTrue(cNumber.Init(" . ")->IsNAN());
	AssertTrue(cNumber.Init("..5")->IsNAN());
	AssertTrue(cNumber.Init(".-5")->IsNAN());
	AssertNumber("0.5", cNumber.Init(".5"));
	AssertNumber("-0.05", cNumber.Init("-.05"));
	AssertNumber("5", cNumber.Init("5."));
	AssertNumber("0", cNumber.Init(".0"));
	AssertNumber("0", cNumber.Init("0."));
}


//////////////////////////////////////////////////////////////////////////
//
// Digits lost before an operation are lost in its answer.
//
//////////////////////////////////////////////////////////////////////////
void TestUnderflowCarried(void)
{
	CNumber		cNumber;
	CNumber		cOther;

	cOther.Init("0.12345678901234567890");
	AssertTrue(cOther.IsUnderflow());
	AssertTrue(cNumber.Init(2)->Add(&cOther)->IsUnderflow());
	AssertTrue(cNumber.Init(2)->Multiply(&cOther)->IsUnderflow());
	AssertTrue(cNumber.Init(0)->Multiply(&cOther)->IsUnderflow());
	cNumber.Init(&cOther);
	AssertTrue(cNumber.Multiply(cOther.Init(2))->IsUnderflow());
	AssertTrue(cNumber.Divide(cOther.Init(2))->IsUnderflow());
	cOther.Init("0.1250000000000000001");
	AssertTrue(cNumber.Init(2)->Divide(&cOther)->IsUnderflow());
	AssertNumber("16", &cNumber);
	AssertFalse(cNumber.Init(2)->Multiply(cOther.Init(3))->IsUnderflow());
	AssertFalse(cNumber.Init(1)->Divide(cOther.Init(4))->IsUnderflow());
	AssertFalse(cNumber.Init(2)->Multiply(cOther.Init(0))->IsUnderflow());
}


//////////////////////////////////////////////////////////////////////////
//
// One over a small number, and the square of one near the base, need digits the number may not have.
//
//////////////////////////////////////////////////////////////////////////
void TestLogarithmFewWholeNumbers(void)
{
	UNumber(3, 30)		uNumber;
	UNumber(3, 28)		uCut;
	UNumber(1, 30)		uSmall;
	CNumber				cBase;

	uNumber.c.Init("0.00001", 3, 30)->NaturalLogarithm();
	AssertNumber("-11.5129254649702284200899572734", uCut.c.Copy(&uNumber.c, 3, 28));
	uNumber.c.Init("0.00001", 3, 30)->CommonLogarithm();
	AssertNumber("-5", &uNumber.c);
	uNumber.c.Init("500", 3, 30)->Logarithm(cBase.Init(500));
	AssertNumber("1", &uNumber.c);
	uNumber.c.Init("400", 3, 30)->Logarithm(cBase.Init(20));
	AssertNumber("2", uCut.c.Copy(&uNumber.c, 3, 28));

	//The answer doesn't fit one whole number digit.
	uSmall.c.Init("0.00001", 1, 30)->NaturalLogarithm();
	AssertTrue(uSmall.c.IsOverflow());
	AssertTrue(uSmall.c.IsNegative());
	uSmall.c.Init("0.01", 1, 30)->NaturalLogarithm();
	AssertNumber("-4.6051701859880913680359829093", uCut.c.Copy(&uSmall.c, 3, 28));
	AssertInt(0, gcNumberControl.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
// A digit past either end truncates the whole number and nothing beside it.
//
//////////////////////////////////////////////////////////////////////////
void TestTruncatePastPrecision(void)
{
	CNumber		cNumber;

	AssertNumber("0", cNumber.Init("-123.456")->Truncate(26));
	AssertNumber("0", cNumber.Init("-123.456")->Truncate(45));
	AssertNumber("-123.456", cNumber.Init("-123.456")->Truncate(-20));
	AssertNumber("0", cNumber.Init("0.3333333333333333333")->TruncateHigh(-20));
	AssertTrue(cNumber.IsUnderflow());
	AssertNumber("0", cNumber.Init("0.3333333333333333333")->TruncateHigh(-32000));
	AssertNumber("-123.456", cNumber.Init("-123.456")->TruncateHigh(45));
}


//////////////////////////////////////////////////////////////////////////
//
// An error has no digits to move.
//
//////////////////////////////////////////////////////////////////////////
void TestShiftErrors(void)
{
	CNumber		cNumber;

	AssertTrue(cNumber.Init(5)->DivisionByZero()->Shift(3)->IsDivisionByZero());
	AssertTrue(cNumber.Init(5)->NotANumber()->Shift(-3)->IsNAN());
	AssertTrue(cNumber.Init(5)->Overflow(-1)->Shift(3)->IsOverflow());
}


//////////////////////////////////////////////////////////////////////////
//
// A digit left outside a number's first and last isn't clean.
//
//////////////////////////////////////////////////////////////////////////
void TestNumberIsClean(void)
{
	CNumber	cNumber;
	uint16	uiDigits;

	cNumber.Init("1200.5");
	AssertTrue(cNumber.IsClean());

	//The digits are packed four to a word, the least significant word first: far above the first digit and far below the last.
	uiDigits = cNumber.mauiDigits[NUMBER_WORDS(DEFAULT_WHOLE_NUMBERS, DEFAULT_DECIMALS) - 2];
	AssertInt(0, uiDigits);
	cNumber.mauiDigits[NUMBER_WORDS(DEFAULT_WHOLE_NUMBERS, DEFAULT_DECIMALS) - 2] = 0x0050;
	AssertFalse(cNumber.IsClean());
	cNumber.Clean();
	AssertTrue(cNumber.IsClean());
	AssertInt(0, cNumber.mauiDigits[NUMBER_WORDS(DEFAULT_WHOLE_NUMBERS, DEFAULT_DECIMALS) - 2]);

	cNumber.mauiDigits[0] = 0x0003;
	AssertFalse(cNumber.IsClean());
	cNumber.Clean();
	AssertTrue(cNumber.IsClean());
	AssertNumber("1200.5", &cNumber);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//Shows how much memory the scratch pad has.
class CTestNumberControl : public CNumberControl
{
public:
	lsize ScratchPadMemory(void)
	{
		return mcScratchPad.GetTotalMemory();
	}
};


//////////////////////////////////////////////////////////////////////////
//
// The scratch pad has its first chunk before the first sum, and still has
// it when the last working number is given back.
//
//////////////////////////////////////////////////////////////////////////
void TestNumberControlKeepsItsChunk(void)
{
	CTestNumberControl	cControl;

	cControl.Init(16 KB);
	AssertInt(0, cControl.NumElements());
	AssertLSize(16 KB, cControl.ScratchPadMemory());

	AssertNotNull(cControl.Add());
	AssertNotNull(cControl.Add());
	AssertInt(2, cControl.NumElements());
	AssertLSize(16 KB, cControl.ScratchPadMemory());

	cControl.Remove(2);
	AssertInt(0, cControl.NumElements());
	AssertLSize(16 KB, cControl.ScratchPadMemory());

	cControl.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNumber(void)
{
	BeginTests();

	TypeConverterInit();
	NumberInit();

	TestPrivateSubtract();
	TestPrivateIntegerFactorial();
	TestArcFunctions();
	TestTrigonometricFunctions();
	TestHyperbolicFunctions();
	TestNumberPackedDigits();
	TestNumberDoubleValue();
	TestInit();
	TestConstants();
	TestCopy();
	TestCopyOntoItself();
	TestUnderflow();
	TestIntValue();
	TestGreaterThan();
	TestGreaterThanOrEquals();
	TestAdd();
	TestSubtract();
	TestMultiply();
	TestDivide();
	TestNumbersErrors();
	TestIntegerPower();
	TestArithmeticGeometricMean();
	TestNaturalLogarithm();
	TestExponential();
	TestRoot();
	TestPower();
	TestRootsThatHaveNone();
	TestRootsExact();
	TestPowersOfErrors();
	TestPowersPast16Bits();
	TestLogarithmBases();
	TestZeroHasNoSign();
	TestNumberFromFloat();
	TestModulus();
	TestFloorAndCeiling();
	TestSmallNumbers();
	TestNumberValuesPastTheirType();
	TestNumberCompareErrors();
	TestNumberEqualsEitherWay();
	TestOverflowSign();
	TestInitPoint();
	TestUnderflowCarried();
	TestLogarithmFewWholeNumbers();
	TestTruncatePastPrecision();
	TestShiftErrors();
	TestNumberIsClean();
	TestNumberControlKeepsItsChunk();

	NumberKill();
	TypeConverterKill();

	TestStatistics();
}

