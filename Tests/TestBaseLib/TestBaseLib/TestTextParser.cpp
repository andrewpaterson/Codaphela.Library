#include "BaseLib/Logger.h"
#include "BaseLib/TextParser.h"
#include "BaseLib/TextPosition.h"
#include "TestLib/Assert.h"



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserGetIdentifier(void)
{
	char		c;
	ETristate	tResult;
	char		szTemp[1024];
	CTextParser cTextParser;
	char		szText[] = "\
identifier\n\
id1 id2\n\
\"string\"\n\
\"1\" \"2\"\n\
c\n\
";

	cTextParser.Init(szText);
	tResult = cTextParser.GetIdentifier(szTemp, sizeof(szTemp));
	AssertTristate(TRITRUE, tResult);
	AssertString("identifier", szTemp);

	tResult = cTextParser.GetExactIdentifier("id1");
	AssertTristate(TRITRUE, tResult);
	tResult = cTextParser.GetExactIdentifier("id2");
	AssertTristate(TRITRUE, tResult);

	tResult = cTextParser.GetString(szTemp, sizeof(szTemp));
	AssertString("string", szTemp);
	AssertTristate(TRITRUE, tResult);

	tResult = cTextParser.GetString(szTemp, sizeof(szTemp));
	AssertString("1", szTemp);
	AssertTristate(TRITRUE, tResult);
	tResult = cTextParser.GetString(szTemp, sizeof(szTemp));
	AssertString("2", szTemp);
	AssertTristate(TRITRUE, tResult);

	cTextParser.SkipWhitespace();
	tResult = cTextParser.GetCharacter(&c);
	AssertChar('c', c);
	AssertTristate(TRITRUE, tResult);
	cTextParser.Kill();

	cTextParser.Init("One Line");
	tResult = cTextParser.GetIdentifier(szTemp, sizeof(szTemp));
	AssertTristate(TRITRUE, tResult);
	AssertString("One", szTemp);
	tResult = cTextParser.GetIdentifier(szTemp, sizeof(szTemp));
	AssertTristate(TRITRUE, tResult);
	AssertString("Line", szTemp);
	AssertBool(true, cTextParser.mbOutsideText);

	cTextParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserGetIntegerLiteral(void)
{

	ETristate	tResult;
	CTextParser cTextParser;
	uint64		ulliValue;
	uint16		iBase;
	uint16		iSuffix;
	uint16		iNumDigits;

	cTextParser.Init("100\n");
	tResult = cTextParser.GetIntegerLiteral(&ulliValue, INTEGER_PREFIX_ALL, &iBase, INTEGER_SUFFIX_CPP, &iSuffix, NUMBER_SEPARATOR_APOSTROPHE, &iNumDigits, true);
	cTextParser.Kill();
	AssertTritrue(tResult);
	AssertLong(100LL, ulliValue);
	AssertInt(10, iBase);
	AssertInt(INTEGER_SUFFIX_NONE, iSuffix);
	AssertInt(3, iNumDigits);

	cTextParser.Init("100");
	tResult = cTextParser.GetIntegerLiteral(&ulliValue, INTEGER_PREFIX_ALL, &iBase, INTEGER_SUFFIX_CPP, &iSuffix, NUMBER_SEPARATOR_APOSTROPHE, &iNumDigits, true);
	cTextParser.Kill();
	AssertTritrue(tResult);
	AssertLong(100LL, ulliValue);
	AssertInt(10, iBase);
	AssertInt(INTEGER_SUFFIX_NONE, iSuffix);
	AssertInt(3, iNumDigits);

	cTextParser.Init("100ULL");
	tResult = cTextParser.GetIntegerLiteral(&ulliValue, INTEGER_PREFIX_ALL, &iBase, INTEGER_SUFFIX_CPP, &iSuffix, NUMBER_SEPARATOR_APOSTROPHE, &iNumDigits, true);
	cTextParser.Kill();
	AssertTritrue(tResult);
	AssertLong(100LL, ulliValue);
	AssertInt(10, iBase);
	AssertInt(INTEGER_SUFFIX_ULL, iSuffix);
	AssertInt(3, iNumDigits);

	cTextParser.Init("0x100ULL");
	tResult = cTextParser.GetIntegerLiteral(&ulliValue, INTEGER_PREFIX_ALL, &iBase, INTEGER_SUFFIX_CPP, &iSuffix, NUMBER_SEPARATOR_APOSTROPHE, &iNumDigits, true);
	cTextParser.Kill();
	AssertTritrue(tResult);
	AssertLong(256LL, ulliValue);
	AssertInt(16, iBase);
	AssertInt(INTEGER_SUFFIX_ULL, iSuffix);
	AssertInt(3, iNumDigits);

	cTextParser.Init("0x100LL");
	tResult = cTextParser.GetIntegerLiteral(&ulliValue, INTEGER_PREFIX_ALL, &iBase, INTEGER_SUFFIX_CPP, &iSuffix, NUMBER_SEPARATOR_APOSTROPHE, &iNumDigits, true);
	cTextParser.Kill();
	AssertTritrue(tResult);
	AssertLong(256LL, ulliValue);
	AssertInt(16, iBase);
	AssertInt(INTEGER_SUFFIX_LL, iSuffix);
	AssertInt(3, iNumDigits);

	cTextParser.Init("100L");
	tResult = cTextParser.GetIntegerLiteral(&ulliValue, INTEGER_PREFIX_ALL, &iBase, INTEGER_SUFFIX_CPP, &iSuffix, NUMBER_SEPARATOR_APOSTROPHE, &iNumDigits, true);
	cTextParser.Kill();
	AssertTritrue(tResult);
	AssertLong(100L, ulliValue);
	AssertInt(10, iBase);
	AssertInt(INTEGER_SUFFIX_L, iSuffix);
	AssertInt(3, iNumDigits);

	cTextParser.Init("0100");
	tResult = cTextParser.GetIntegerLiteral(&ulliValue, INTEGER_PREFIX_ALL, &iBase, INTEGER_SUFFIX_CPP, &iSuffix, NUMBER_SEPARATOR_APOSTROPHE, &iNumDigits, true);
	cTextParser.Kill();
	AssertTritrue(tResult);
	AssertLong(64L, ulliValue);
	AssertInt(8, iBase);
	AssertInt(INTEGER_SUFFIX_NONE, iSuffix);
	AssertInt(3, iNumDigits);

	cTextParser.Init("0100ul");
	tResult = cTextParser.GetIntegerLiteral(&ulliValue, INTEGER_PREFIX_ALL, &iBase, INTEGER_SUFFIX_CPP, &iSuffix, NUMBER_SEPARATOR_APOSTROPHE, &iNumDigits, true);
	cTextParser.Kill();
	AssertTritrue(tResult);
	AssertLong(64L, ulliValue);
	AssertInt(8, iBase);
	AssertInt(INTEGER_SUFFIX_UL, iSuffix);
	AssertInt(3, iNumDigits);

	cTextParser.Init("0b100");
	tResult = cTextParser.GetIntegerLiteral(&ulliValue, INTEGER_PREFIX_ALL, &iBase, INTEGER_SUFFIX_CPP, &iSuffix, NUMBER_SEPARATOR_APOSTROPHE, &iNumDigits, true);
	cTextParser.Kill();
	AssertTritrue(tResult);
	AssertLong(4LL, ulliValue);
	AssertInt(2, iBase);
	AssertInt(INTEGER_SUFFIX_NONE, iSuffix);
	AssertInt(3, iNumDigits);

	cTextParser.Init("0B100L\n");
	tResult = cTextParser.GetIntegerLiteral(&ulliValue, INTEGER_PREFIX_ALL, &iBase, INTEGER_SUFFIX_CPP, &iSuffix, NUMBER_SEPARATOR_APOSTROPHE, &iNumDigits, true);
	cTextParser.Kill();
	AssertTritrue(tResult);
	AssertLong(4LL, ulliValue);
	AssertInt(2, iBase);
	AssertInt(INTEGER_SUFFIX_L, iSuffix);
	AssertInt(3, iNumDigits);

	cTextParser.Init("0B1001'1011'0011'0100'0111'0000'1111'1010L\n");
	tResult = cTextParser.GetIntegerLiteral(&ulliValue, INTEGER_PREFIX_ALL, &iBase, INTEGER_SUFFIX_CPP, &iSuffix, NUMBER_SEPARATOR_APOSTROPHE, &iNumDigits, true);
	cTextParser.Kill();
	AssertTritrue(tResult);
	AssertLongLongIntHex(0x9b34'70faL, ulliValue);
	AssertInt(2, iBase);
	AssertInt(INTEGER_SUFFIX_L, iSuffix);
	AssertInt(32, iNumDigits);

	cTextParser.Init("0B1001'1011'0011'0100'0111'0000'1111'1010'1001'1011'0011'0100'0111'0000'1111'1010LL\n");
	tResult = cTextParser.GetIntegerLiteral(&ulliValue, INTEGER_PREFIX_ALL, &iBase, INTEGER_SUFFIX_CPP, &iSuffix, NUMBER_SEPARATOR_APOSTROPHE, &iNumDigits, true);
	cTextParser.Kill();
	AssertTritrue(tResult);
	AssertLongLongIntHex(0x9b34'70fa'9b34'70faL, ulliValue);
	AssertInt(2, iBase);
	AssertInt(INTEGER_SUFFIX_LL, iSuffix);
	AssertInt(64, iNumDigits);

	cTextParser.Init("0B1001'1011'0011'0100'0111'0000'1111'1010'1001'1011'0011'0100'0111'0000'1111'1010'LL\n");
	tResult = cTextParser.GetIntegerLiteral(&ulliValue, INTEGER_PREFIX_ALL, &iBase, INTEGER_SUFFIX_CPP, &iSuffix, NUMBER_SEPARATOR_APOSTROPHE, &iNumDigits, true);
	cTextParser.Kill();
	AssertTrifalse(tResult);

	cTextParser.Init("0B'1001'1011'0011'0100'0111'0000'1111'1010'1001'1011'0011'0100'0111'0000'1111'1010LL\n");
	tResult = cTextParser.GetIntegerLiteral(&ulliValue, INTEGER_PREFIX_ALL, &iBase, INTEGER_SUFFIX_CPP, &iSuffix, NUMBER_SEPARATOR_APOSTROPHE, &iNumDigits, true);
	cTextParser.Kill();
	AssertTritrue(tResult);

	cTextParser.Init("0xFFFF'FFFF'ffff'ffffUll");
	tResult = cTextParser.GetIntegerLiteral(&ulliValue, INTEGER_PREFIX_ALL, &iBase, INTEGER_SUFFIX_CPP, &iSuffix, NUMBER_SEPARATOR_APOSTROPHE, &iNumDigits, true);
	cTextParser.Kill();
	AssertTritrue(tResult);
	AssertLong(0XFFFF'FFFF'ffff'ffffUll, ulliValue);
	AssertInt(16, iBase);
	AssertInt(INTEGER_SUFFIX_ULL, iSuffix);
	AssertInt(16, iNumDigits);

	cTextParser.Init("A");
	tResult = cTextParser.GetIntegerLiteral(&ulliValue, INTEGER_PREFIX_ALL, &iBase, INTEGER_SUFFIX_CPP, &iSuffix, NUMBER_SEPARATOR_APOSTROPHE, &iNumDigits, true);
	cTextParser.Kill();
	AssertTrifalse(tResult);

	cTextParser.Init(" ! \n");
	tResult = cTextParser.GetIntegerLiteral(&ulliValue, INTEGER_PREFIX_ALL, &iBase, INTEGER_SUFFIX_CPP, &iSuffix, NUMBER_SEPARATOR_APOSTROPHE, &iNumDigits, true);
	cTextParser.Kill();
	AssertTrifalse(tResult);
	
	cTextParser.Init("0xAH");  //This isn't right.
	tResult = cTextParser.GetIntegerLiteral(&ulliValue, INTEGER_PREFIX_ALL, &iBase, INTEGER_SUFFIX_CPP, &iSuffix, NUMBER_SEPARATOR_APOSTROPHE, &iNumDigits, true);
	cTextParser.Kill();
	AssertTritrue(tResult);
	AssertLong(10, ulliValue);
	AssertInt(16, iBase);
	AssertInt(INTEGER_SUFFIX_NONE, iSuffix);
	AssertInt(1, iNumDigits);

	cTextParser.Init("0xA");
	tResult = cTextParser.GetIntegerLiteral(&ulliValue, INTEGER_PREFIX_ALL, NULL, INTEGER_SUFFIX_CPP, NULL, NUMBER_SEPARATOR_APOSTROPHE, NULL, true);
	cTextParser.Kill();
	AssertTritrue(tResult);
	AssertLong(10, ulliValue);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserGetFloatLiteral(void)
{
	ETristate	tResult;
	CTextParser cTextParser;
	float128		ldValue;
	uint16		iBase;
	uint16		iSuffix;
	uint16		iNumWholeDigits;
	uint16		iNumDecimalDigits;
	uint16		iNumExponentDigits;
	uint16		iExponent;

	cTextParser.Init("100.\n");
	tResult = cTextParser.GetFloatLiteral(&ldValue, FLOAT_PREFIX_ALL, &iBase, FLOAT_SUFFIX_CPP, &iSuffix, FLOAT_EXPONENT_ALL, &iExponent, NUMBER_SEPARATOR_UNDERSCORE, &iNumWholeDigits , &iNumDecimalDigits, &iNumExponentDigits, true);
	cTextParser.Kill();
	AssertTritrue(tResult);
	AssertDouble(100, ldValue, 0);
	AssertInt(10, iBase);
	AssertInt(FLOAT_SUFFIX_NONE, iSuffix);
	AssertInt(3, iNumWholeDigits);
	AssertInt(0, iNumDecimalDigits);
	AssertInt(0, iNumExponentDigits);

	cTextParser.Init("100.f\n");
	tResult = cTextParser.GetFloatLiteral(&ldValue, FLOAT_PREFIX_ALL, &iBase, FLOAT_SUFFIX_CPP, &iSuffix, FLOAT_EXPONENT_ALL, &iExponent, NUMBER_SEPARATOR_UNDERSCORE, &iNumWholeDigits, &iNumDecimalDigits, &iNumExponentDigits, true);
	cTextParser.Kill();
	AssertTritrue(tResult);
	AssertDouble(100, ldValue, 0);
	AssertInt(10, iBase);
	AssertInt(FLOAT_SUFFIX_F, iSuffix);
	AssertInt(3, iNumWholeDigits);
	AssertInt(0, iNumDecimalDigits);
	AssertInt(0, iNumExponentDigits);

	cTextParser.Init("0x100.f\n");
	tResult = cTextParser.GetFloatLiteral(&ldValue, FLOAT_PREFIX_ALL, &iBase, FLOAT_SUFFIX_CPP, &iSuffix, FLOAT_EXPONENT_ALL, &iExponent, NUMBER_SEPARATOR_UNDERSCORE, &iNumWholeDigits, &iNumDecimalDigits, &iNumExponentDigits, true);
	cTextParser.Kill();
	AssertTrierror(tResult);

	cTextParser.Init("0x100.ap0f\n");
	tResult = cTextParser.GetFloatLiteral(&ldValue, FLOAT_PREFIX_ALL, &iBase, FLOAT_SUFFIX_CPP, &iSuffix, FLOAT_EXPONENT_ALL, &iExponent, NUMBER_SEPARATOR_UNDERSCORE, &iNumWholeDigits, &iNumDecimalDigits, &iNumExponentDigits, true);
	cTextParser.Kill();
	AssertTritrue(tResult);
	AssertDouble(0x100.ap0f, ldValue, 0);
	AssertInt(16, iBase);
	AssertInt(FLOAT_SUFFIX_F, iSuffix);
	AssertInt(3, iNumWholeDigits);
	AssertInt(1, iNumDecimalDigits);
	AssertInt(1, iNumExponentDigits);

	//An exponent, and a negative one: its sign is the number's power of ten.
	cTextParser.Init("1.5e3\n");
	tResult = cTextParser.GetFloatLiteral(&ldValue, FLOAT_PREFIX_ALL, &iBase, FLOAT_SUFFIX_CPP, &iSuffix, FLOAT_EXPONENT_ALL, &iExponent, NUMBER_SEPARATOR_UNDERSCORE, &iNumWholeDigits, &iNumDecimalDigits, &iNumExponentDigits, true);
	cTextParser.Kill();
	AssertTritrue(tResult);
	AssertDouble(1500, ldValue, 9);
	AssertInt(1, iNumWholeDigits);
	AssertInt(1, iNumDecimalDigits);
	AssertInt(1, iNumExponentDigits);

	cTextParser.Init("1.5e-3\n");
	tResult = cTextParser.GetFloatLiteral(&ldValue, FLOAT_PREFIX_ALL, &iBase, FLOAT_SUFFIX_CPP, &iSuffix, FLOAT_EXPONENT_ALL, &iExponent, NUMBER_SEPARATOR_UNDERSCORE, &iNumWholeDigits, &iNumDecimalDigits, &iNumExponentDigits, true);
	cTextParser.Kill();
	AssertTritrue(tResult);
	AssertDouble(0.0015, ldValue, 9);
	AssertInt(10, iBase);
	AssertInt(1, iNumExponentDigits);

	//An exponent's letter with no digits after it is an error, in either base.
	cTextParser.Init("1.5ex\n");
	tResult = cTextParser.GetFloatLiteral(&ldValue, FLOAT_PREFIX_ALL, &iBase, FLOAT_SUFFIX_CPP, &iSuffix, FLOAT_EXPONENT_ALL, &iExponent, NUMBER_SEPARATOR_UNDERSCORE, &iNumWholeDigits, &iNumDecimalDigits, &iNumExponentDigits, true);
	cTextParser.Kill();
	AssertTrierror(tResult);

	cTextParser.Init("0x1.8pz\n");
	tResult = cTextParser.GetFloatLiteral(&ldValue, FLOAT_PREFIX_ALL, &iBase, FLOAT_SUFFIX_CPP, &iSuffix, FLOAT_EXPONENT_ALL, &iExponent, NUMBER_SEPARATOR_UNDERSCORE, &iNumWholeDigits, &iNumDecimalDigits, &iNumExponentDigits, true);
	cTextParser.Kill();
	AssertTrierror(tResult);

	//The text may end on the point in base 10.  Base 16 needs its exponent there, as it does with the text going on.
	cTextParser.Init("12.");
	tResult = cTextParser.GetFloatLiteral(&ldValue, FLOAT_PREFIX_ALL, &iBase, FLOAT_SUFFIX_CPP, &iSuffix, FLOAT_EXPONENT_ALL, &iExponent, NUMBER_SEPARATOR_UNDERSCORE, &iNumWholeDigits, &iNumDecimalDigits, &iNumExponentDigits, true);
	cTextParser.Kill();
	AssertTritrue(tResult);
	AssertDouble(12.0, ldValue, 9);
	AssertInt(10, iBase);
	AssertInt(2, iNumWholeDigits);
	AssertInt(0, iNumDecimalDigits);
	AssertInt(0, iNumExponentDigits);

	cTextParser.Init("0x1.");
	tResult = cTextParser.GetFloatLiteral(&ldValue, FLOAT_PREFIX_ALL, &iBase, FLOAT_SUFFIX_CPP, &iSuffix, FLOAT_EXPONENT_ALL, &iExponent, NUMBER_SEPARATOR_UNDERSCORE, &iNumWholeDigits, &iNumDecimalDigits, &iNumExponentDigits, true);
	cTextParser.Kill();
	AssertTrierror(tResult);

	cTextParser.Init("0x1.8");
	tResult = cTextParser.GetFloatLiteral(&ldValue, FLOAT_PREFIX_ALL, &iBase, FLOAT_SUFFIX_CPP, &iSuffix, FLOAT_EXPONENT_ALL, &iExponent, NUMBER_SEPARATOR_UNDERSCORE, &iNumWholeDigits, &iNumDecimalDigits, &iNumExponentDigits, true);
	cTextParser.Kill();
	AssertTrierror(tResult);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate TextParserGetFloatWithExponent(char* szText, float64* pf)
{
	CTextParser cTextParser;
	ETristate	tResult;

	cTextParser.Init(szText);
	tResult = cTextParser.GetFloatWithExponent(pf);
	cTextParser.Kill();
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserGetFloatWithExponent(void)
{
	float64		f;
	float32		f32;
	CTextParser cTextParser;

	//No exponent is the same as GetFloat.
	AssertTritrue(TextParserGetFloatWithExponent("1.5", &f));
	AssertDouble(1.5, f, 10);
	AssertTritrue(TextParserGetFloatWithExponent("-42", &f));
	AssertDouble(-42.0, f, 10);
	AssertTritrue(TextParserGetFloatWithExponent("  .5", &f));
	AssertDouble(0.5, f, 10);

	AssertTritrue(TextParserGetFloatWithExponent("1e5", &f));
	AssertDouble(100000.0, f, 10);
	AssertTritrue(TextParserGetFloatWithExponent("1.5e-3", &f));
	AssertDouble(0.0015, f, 10);
	AssertTritrue(TextParserGetFloatWithExponent("-9.4382988e-05", &f));
	AssertDouble(-0.000094382988, f, 10);
	AssertTrue(f < 0.0);
	AssertTritrue(TextParserGetFloatWithExponent("2.5E+2", &f));
	AssertDouble(250.0, f, 10);
	AssertTritrue(TextParserGetFloatWithExponent("-2.5E2", &f));
	AssertDouble(-250.0, f, 10);
	AssertTritrue(TextParserGetFloatWithExponent("3e0", &f));
	AssertDouble(3.0, f, 10);

	AssertTrifalse(TextParserGetFloatWithExponent("abc", &f));
	AssertTrierror(TextParserGetFloatWithExponent("", &f));
	AssertTrierror(TextParserGetFloatWithExponent("1.x", &f));
	AssertTrierror(TextParserGetFloatWithExponent("1.5e", &f));
	AssertTrierror(TextParserGetFloatWithExponent("1.5e-", &f));
	AssertTrierror(TextParserGetFloatWithExponent("1.5east", &f));

	cTextParser.Init("1.5e-3,2 e3");
	AssertTritrue(cTextParser.GetFloatWithExponent(&f32));
	AssertFloat(0.0015f, f32, 6);
	AssertTritrue(cTextParser.GetExactCharacter(','));

	//Whitespace ends the number.
	AssertTritrue(cTextParser.GetFloatWithExponent(&f));
	AssertDouble(2.0, f, 10);
	AssertTritrue(cTextParser.GetExactCharacter('e'));
	cTextParser.Kill();

	//A malformed exponent leaves the parser at the start of the number.
	cTextParser.Init("7e!");
	AssertTrierror(cTextParser.GetFloatWithExponent(&f));
	AssertTritrue(cTextParser.GetFloat(&f));
	AssertDouble(7.0, f, 10);

	//GetFloat itself still stops at an exponent.
	AssertTritrue(cTextParser.GetExactCharacter('e'));
	cTextParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate TextParserGetFloat(char* szText, float64* pf)
{
	CTextParser cTextParser;
	ETristate	tResult;

	cTextParser.Init(szText);
	tResult = cTextParser.GetFloat(pf);
	cTextParser.Kill();
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserGetFloat(void)
{
	float64		f;
	float32		f32;
	CTextParser cTextParser;
	ETristate	tResult;

	AssertTritrue(TextParserGetFloat("1.5", &f));
	AssertDouble(1.5, f, 10);
	AssertTritrue(TextParserGetFloat("-1.5", &f));
	AssertDouble(-1.5, f, 10);
	AssertTritrue(TextParserGetFloat("0.635", &f));
	AssertDouble(0.635, f, 10);
	AssertTritrue(TextParserGetFloat("-0.635", &f));
	AssertDouble(-0.635, f, 10);
	AssertTritrue(TextParserGetFloat("+0.25", &f));
	AssertDouble(0.25, f, 10);
	AssertTritrue(TextParserGetFloat("42", &f));
	AssertDouble(42.0, f, 10);
	AssertTritrue(TextParserGetFloat("-42", &f));
	AssertDouble(-42.0, f, 10);
	AssertTritrue(TextParserGetFloat("  101.6", &f));
	AssertDouble(101.6, f, 10);
	AssertTritrue(TextParserGetFloat(".5", &f));
	AssertDouble(0.5, f, 10);

	//Negative numbers with a zero whole part: the whole part parses as -0.0.
	AssertTritrue(TextParserGetFloat("-0.5", &f));
	AssertDouble(-0.5, f, 10);
	AssertTritrue(TextParserGetFloat("-0.001", &f));
	AssertDouble(-0.001, f, 10);
	AssertTritrue(TextParserGetFloat("-0.999", &f));
	AssertDouble(-0.999, f, 10);
	AssertTritrue(TextParserGetFloat("-0.000001", &f));
	AssertDouble(-0.000001, f, 10);
	AssertTrue(f < 0.0);
	AssertTritrue(TextParserGetFloat("-00.25", &f));
	AssertDouble(-0.25, f, 10);
	AssertTritrue(TextParserGetFloat("  -0.75", &f));
	AssertDouble(-0.75, f, 10);
	AssertTritrue(TextParserGetFloat("-0.0", &f));
	AssertDouble(0.0, f, 10);
	AssertTritrue(TextParserGetFloat("-0", &f));
	AssertDouble(0.0, f, 10);
	AssertTritrue(TextParserGetFloat("+0.75", &f));
	AssertDouble(0.75, f, 10);
	AssertTritrue(TextParserGetFloat("-1.0", &f));
	AssertDouble(-1.0, f, 10);
	AssertTritrue(TextParserGetFloat("-10.05", &f));
	AssertDouble(-10.05, f, 10);

	AssertTrifalse(TextParserGetFloat("abc", &f));
	AssertTrierror(TextParserGetFloat("1.x", &f));
	AssertTrierror(TextParserGetFloat("", &f));
	AssertTrierror(TextParserGetFloat("1.-5", &f));
	AssertTrierror(TextParserGetFloat("-0.-5", &f));

	cTextParser.Init("-0.5 2.25");
	tResult = cTextParser.GetFloat(&f32);
	AssertTritrue(tResult);
	AssertFloat(-0.5f, f32, 6);
	tResult = cTextParser.GetFloat(&f32);
	AssertTritrue(tResult);
	AssertFloat(2.25f, f32, 6);
	cTextParser.Kill();

	//Signs must not carry over from one number to the next.
	cTextParser.Init("-0.25 0.25 -0.125 .5 -2.5 0.75");
	AssertTritrue(cTextParser.GetFloat(&f));
	AssertDouble(-0.25, f, 10);
	AssertTritrue(cTextParser.GetFloat(&f));
	AssertDouble(0.25, f, 10);
	AssertTritrue(cTextParser.GetFloat(&f));
	AssertDouble(-0.125, f, 10);
	AssertTritrue(cTextParser.GetFloat(&f));
	AssertDouble(0.5, f, 10);
	AssertTritrue(cTextParser.GetFloat(&f));
	AssertDouble(-2.5, f, 10);
	AssertTritrue(cTextParser.GetFloat(&f));
	AssertDouble(0.75, f, 10);
	cTextParser.Kill();

	//Parsing stops at the end of the number.
	cTextParser.Init("-0.125,-0.5)");
	AssertTritrue(cTextParser.GetFloat(&f32));
	AssertFloat(-0.125f, f32, 6);
	AssertTritrue(cTextParser.GetExactCharacter(','));
	AssertTritrue(cTextParser.GetFloat(&f32));
	AssertFloat(-0.5f, f32, 6);
	AssertTritrue(cTextParser.GetExactCharacter(')'));
	cTextParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserGetIdentifierWithWhitespace()
{
	ETristate	tResult;
	char		szTemp[1024];
	CTextParser cTextParser;
	char		szText[] = "Hello/* Not * */ World // bleugh\n  Another/*//*/";

	cTextParser.Init(szText);
	tResult = cTextParser.GetIdentifier(szTemp, sizeof(szTemp));
	AssertTristate(TRITRUE, tResult);
	AssertString("Hello", szTemp);

	tResult = cTextParser.GetIdentifier(szTemp, sizeof(szTemp));
	AssertTristate(TRITRUE, tResult);
	AssertString("World", szTemp);

	tResult = cTextParser.GetIdentifier(szTemp, sizeof(szTemp));
	AssertTristate(TRITRUE, tResult);
	AssertString("Another", szTemp);

	cTextParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An identifier or a string longer than the memory given for it is an error, with
// the parser where it was and nothing written past that memory.
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserSizes(void)
{
	CTextParser		cTextParser;
	char			szTemp[8];
	size			uiLength;

	cTextParser.Init(" Hello World \"A\\tBCD\"");
	memset(szTemp, 'x', 8);
	uiLength = 0;
	AssertTristate(TRIERROR, cTextParser.GetIdentifier(szTemp, 5, &uiLength));
	AssertSize(5, uiLength);
	AssertString("", szTemp);
	AssertMemory("xxxxxxx", &szTemp[1], 7);
	AssertTristate(TRITRUE, cTextParser.GetIdentifier(szTemp, 6, &uiLength));
	AssertString("Hello", szTemp);
	AssertMemory("xx", &szTemp[6], 2);
	AssertTristate(TRITRUE, cTextParser.GetIdentifier(NULL, 0, &uiLength));
	AssertSize(5, uiLength);

	memset(szTemp, 'x', 8);
	AssertTristate(TRIERROR, cTextParser.GetString(szTemp, 0));
	AssertMemory("xxxxxxxx", szTemp, 8);
	AssertTristate(TRIERROR, cTextParser.GetString(szTemp, 5));
	AssertMemory("xxxxxxx", &szTemp[1], 7);
	AssertTristate(TRITRUE, cTextParser.GetString(szTemp, 6, &uiLength));
	AssertString("A\tBCD", szTemp);
	AssertSize(5, uiLength);
	cTextParser.Kill();

	cTextParser.Init("Hello \"World\"");
	AssertTristate(TRIERROR, cTextParser.GetHFExactIdentifierAndString("Hello", szTemp, 5));
	AssertTristate(TRITRUE, cTextParser.GetHFExactIdentifierAndString("Hello", szTemp, 6));
	AssertString("World", szTemp);
	cTextParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserGetString()
{
	ETristate	tResult;
	char		szTemp[1024];
	CTextParser cTextParser;
	char		szText[] = "\"Hello /* Hey */\"/* */\"Wor\nld\"\n\"Hi\"";

	cTextParser.Init(szText);
	tResult = cTextParser.GetString(szTemp, sizeof(szTemp));
	AssertTristate(TRITRUE, tResult);
	AssertString("Hello /* Hey */", szTemp);

	tResult = cTextParser.GetString(szTemp, sizeof(szTemp));
	AssertTristate(TRITRUE, tResult);
	AssertString("Wor\nld", szTemp);

	tResult = cTextParser.GetString(szTemp, sizeof(szTemp));
	AssertTristate(TRITRUE, tResult);
	AssertString("Hi", szTemp);

	cTextParser.Kill();
}



//////////////////////////////////////////////////////////////////////////
//
// The byte order mark only counts at the very start, isn't in a column,
// and its absence (empty text too) is TRIFALSE, not an error.
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserSkipUTF8BOM(void)
{
	CTextParser	cTextParser;
	char		szEmpty[] = "";
	char		szSpaces[] = "  x";
	char		szBOM[] = "\xEF\xBB\xBF" "ab";
	char		szOnlyBOM[] = "\xEF\xBB\xBF";
	char		szShort[] = "\xEF\xBB";
	char		szLate[] = "a\xEF\xBB\xBF";

	cTextParser.Init(szEmpty);
	AssertTristate(TRIFALSE, cTextParser.SkipUTF8BOM());
	cTextParser.Kill();

	cTextParser.Init(szSpaces);
	AssertTristate(TRIFALSE, cTextParser.SkipUTF8BOM());
	AssertLSize(0, cTextParser.Column());
	AssertChar(' ', cTextParser.Current());
	cTextParser.Kill();

	cTextParser.Init(szBOM);
	AssertTristate(TRITRUE, cTextParser.SkipUTF8BOM());
	AssertLSize(0, cTextParser.Line());
	AssertLSize(0, cTextParser.Column());
	AssertChar('a', cTextParser.Current());
	cTextParser.StepRight();
	AssertLSize(1, cTextParser.Column());
	AssertChar('b', cTextParser.Current());
	cTextParser.Kill();

	cTextParser.Init(szOnlyBOM);
	AssertTristate(TRITRUE, cTextParser.SkipUTF8BOM());
	AssertTrue(cTextParser.IsOutside());
	cTextParser.Kill();

	cTextParser.Init(szShort);
	AssertTristate(TRIFALSE, cTextParser.SkipUTF8BOM());
	AssertLSize(0, cTextParser.Column());
	cTextParser.Kill();

	cTextParser.Init(szLate);
	cTextParser.StepRight();
	AssertTristate(TRIFALSE, cTextParser.SkipUTF8BOM());
	AssertChar('\xEF', cTextParser.Current());
	cTextParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// More saved positions than the parser keeps room for
// (TEXT_PARSER_POSITIONS_CHUNK): each pop is back where its push was.
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserPositionsDeep(void)
{
	CTextParser	cTextParser;
	char		szText[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
	size		i;
	size		uiRound;

	cTextParser.Init(szText);
	for (uiRound = 0; uiRound < 3; uiRound++)
	{
		for (i = 0; i < TEXT_PARSER_POSITIONS_CHUNK * 3; i++)
		{
			AssertChar(szText[i], cTextParser.Current());
			cTextParser.PushPosition();
			cTextParser.StepRight();
		}
		AssertLSize(TEXT_PARSER_POSITIONS_CHUNK * 3, cTextParser.Column());
		for (i = TEXT_PARSER_POSITIONS_CHUNK * 3; i > 0; i--)
		{
			cTextParser.PopPosition();
			AssertLSize(i - 1, cTextParser.Column());
			AssertChar(szText[i - 1], cTextParser.Current());
		}
	}

	//Passed, not popped: the parser stays where it is.
	for (i = 0; i < TEXT_PARSER_POSITIONS_CHUNK + 2; i++)
	{
		cTextParser.PushPosition();
		cTextParser.StepRight();
	}
	cTextParser.PassPositions(TEXT_PARSER_POSITIONS_CHUNK + 2);
	AssertLSize(TEXT_PARSER_POSITIONS_CHUNK + 2, cTextParser.Column());
	cTextParser.PushPosition();
	cTextParser.StepRight();
	cTextParser.PopPosition();
	AssertLSize(TEXT_PARSER_POSITIONS_CHUNK + 2, cTextParser.Column());
	cTextParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// With both separators allowed, either is taken.
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserSeparators(void)
{
	CTextParser	cTextParser;
	uint64		ulli;
	uint16		uiNumDigits;

	cTextParser.Init("1_000'000 5__0");
	AssertTritrue(cTextParser.GetDigits(&ulli, NULL, &uiNumDigits, true, false, 10, NUMBER_SEPARATOR_APOSTROPHE | NUMBER_SEPARATOR_UNDERSCORE));
	AssertLong(1000000, (int64)ulli);
	AssertInt(7, uiNumDigits);
	AssertTristate(TRIFALSE, cTextParser.GetDigits(&ulli, NULL, &uiNumDigits, true, false, 10, NUMBER_SEPARATOR_APOSTROPHE | NUMBER_SEPARATOR_UNDERSCORE));
	cTextParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserIntegerSign(void)
{
	CTextParser	cTextParser;
	uint32		ui;
	int16		iSign;

	cTextParser.Init("-12 34");
	iSign = 0;
	AssertTritrue(cTextParser.GetInteger(&ui, &iSign));
	AssertInt(12, ui);
	AssertShort(-1, iSign);
	AssertTritrue(cTextParser.GetInteger(&ui, &iSign));
	AssertInt(34, ui);
	AssertShort(1, iSign);
	cTextParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A whole number past 64 bits isn't read.  A float is, as its value is the
// first digits' and how many there are.
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserDigitsTooMany(void)
{
	CTextParser	cTextParser;
	uint64		ulli;
	int64		lli;
	double		d;

	cTextParser.Init("18446744073709551615");
	AssertTritrue(cTextParser.GetDigits(&ulli, NULL, NULL));
	AssertTrue(ulli == MAX_UINT64);
	cTextParser.Kill();

	cTextParser.Init("18446744073709551616");
	AssertTristate(TRIFALSE, cTextParser.GetDigits(&ulli, NULL, NULL));
	AssertTristate(TRIFALSE, cTextParser.GetInteger(&lli));
	AssertLSize(0, cTextParser.Column());
	AssertTritrue(cTextParser.GetFloat(&d));
	AssertTrue(d == 18446744073709551616.0);
	cTextParser.Kill();

	cTextParser.Init("3.14159265358979323846264338327950288 -1234567890123456789012345678.5");
	AssertTritrue(cTextParser.GetFloat(&d));
	AssertDouble(3.14159265358979, d, 13);
	AssertTritrue(cTextParser.GetFloat(&d));
	AssertDouble(-1.23456789012346, d / 1e27, 13);
	cTextParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A hexadecimal float's exponent is a power of 2, an L is an L, and digits past
// 64 bits don't change the value.
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserFloatLiteralExponent(void)
{
	CTextParser	cTextParser;
	float128	ldf;
	uint16		uiSuffix;
	const char*	aszText[7] = {"0x1.8p1", "0x1.8p-1", "0x10.0p0", "2.5L", "2.71828182845904523536028747135", "123456789012345678901234567890.25", "0x123456789abcdef01234.8p0"};
	double		adValue[7] = {3, 0.75, 16, 2.5, 2.71828182845904523536028747135, 123456789012345678901234567890.25, 85968058283706962480692.0};
	int			i;

	for (i = 0; i < 7; i++)
	{
		cTextParser.Init(aszText[i]);
		AssertTritrue(cTextParser.GetFloatLiteral(&ldf, FLOAT_PREFIX_ALL, NULL, FLOAT_SUFFIX_CPP, &uiSuffix, FLOAT_EXPONENT_ALL, NULL, NUMBER_SEPARATOR_NONE, NULL, NULL, NULL, true));
		AssertDouble(1.0, (double)ldf / adValue[i], 13);
		AssertInt((i == 3) ? FLOAT_SUFFIX_L : FLOAT_SUFFIX_NONE, uiSuffix);
		cTextParser.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Without a place for the character it is still only one.
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserEnumeratedCharacter(void)
{
	CTextParser	cTextParser;
	char		c;

	cTextParser.Init("abcd");
	AssertTritrue(cTextParser.GetEnumeratedCharacter("abc", NULL));
	AssertLSize(1, cTextParser.Column());
	AssertTritrue(cTextParser.GetEnumeratedCharacter("abc", &c));
	AssertChar('b', c);
	AssertTristate(TRIFALSE, cTextParser.GetEnumeratedCharacter("ab", NULL));
	AssertLSize(2, cTextParser.Column());
	cTextParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Stepping back onto a line's end, and finding something, leave the column where
// the position is.
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserColumns(void)
{
	CTextParser	cTextParser;

	cTextParser.Init("ab\ncde\n\nf");
	AssertTritrue(cTextParser.FindExactCharacterSequence("c"));
	AssertLSize(1, cTextParser.Line());
	AssertLSize(0, cTextParser.Column());
	cTextParser.StepLeft();
	AssertLSize(0, cTextParser.Line());
	AssertLSize(2, cTextParser.Column());
	AssertTritrue(cTextParser.FindExactIdentifier("f"));
	AssertLSize(3, cTextParser.Line());
	AssertLSize(0, cTextParser.Column());
	cTextParser.StepLeft();
	AssertLSize(0, cTextParser.Column());
	cTextParser.StepLeft();
	AssertLSize(1, cTextParser.Line());
	AssertLSize(3, cTextParser.Column());
	cTextParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserStringLiteralTooLong(void)
{
	CTextParser		cTextParser;
	char			sz[16];
	size			uiLength;
	uint16			uiWidth;

	memset(sz, '#', 16);
	cTextParser.Init("\"0123456789\"");
	AssertTritrue(cTextParser.GetStringLiteral(sz, 11, true, &uiLength, &uiWidth, false));
	AssertLSize(10, uiLength);
	AssertInt(1, uiWidth);
	AssertString("0123456789", sz);
	AssertChar('#', sz[11]);
	cTextParser.Kill();

	memset(sz, '#', 16);
	cTextParser.Init("\"0123456789\"");
	AssertTrierror(cTextParser.GetStringLiteral(sz, 10, true, &uiLength, &uiWidth, false));
	AssertChar('#', sz[10]);
	AssertLSize(0, cTextParser.Column());
	cTextParser.Kill();

	//Two bytes a character from the last: the ones before it are widened.
	memset(sz, '#', 16);
	cTextParser.Init("\"ab\\u1234\"");
	AssertTritrue(cTextParser.GetStringLiteral(sz, 8, true, &uiLength, &uiWidth, false));
	AssertLSize(3, uiLength);
	AssertInt(2, uiWidth);
	AssertInt('b', ((uint16*)sz)[1]);
	AssertInt(0x1234, ((uint16*)sz)[2]);
	AssertInt(0, ((uint16*)sz)[3]);
	AssertChar('#', sz[8]);
	cTextParser.Kill();

	memset(sz, '#', 16);
	cTextParser.Init("\"ab\\u1234\"");
	AssertTrierror(cTextParser.GetStringLiteral(sz, 7, true, &uiLength, &uiWidth, false));
	AssertChar('#', sz[7]);
	cTextParser.Kill();

	memset(sz, '#', 16);
	cTextParser.Init("\"ab\\u1234\"");
	AssertTrierror(cTextParser.GetStringLiteral(sz, 3, true, &uiLength, &uiWidth, false));
	AssertChar('#', sz[3]);
	cTextParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many digits an escape takes: four after a u, three at most after a
// backslash alone, and all of them after an x.
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserCharacterDigits(void)
{
	CTextParser		cTextParser;
	char			sz[32];
	size			uiLength;
	uint16			uiWidth;
	uint16			c;

	cTextParser.Init("\"\\u0042c\"");
	AssertTritrue(cTextParser.GetStringLiteral(sz, 32, true, &uiLength, &uiWidth, false));
	AssertSize(2, uiLength);
	AssertInt(2, uiWidth);
	AssertInt('B', ((uint16*)sz)[0]);
	AssertInt('c', ((uint16*)sz)[1]);
	AssertInt(0, ((uint16*)sz)[2]);
	cTextParser.Kill();

	cTextParser.Init("\"\\u12\"");
	AssertTrierror(cTextParser.GetStringLiteral(sz, 32, true, &uiLength, &uiWidth, false));
	cTextParser.Kill();
	cTextParser.Init("'\\u12fF'");
	AssertTritrue(cTextParser.GetCharacterLiteral(&c, true, &uiWidth, false));
	AssertInt(0x12ff, c);
	cTextParser.Kill();
	cTextParser.Init("\"\\u004");
	AssertTrierror(cTextParser.GetStringLiteral(sz, 32, true, &uiLength, &uiWidth, false));
	cTextParser.Kill();

	cTextParser.Init("\"\\1018\\0123\\7\"");
	AssertTritrue(cTextParser.GetStringLiteral(sz, 32, true, &uiLength, &uiWidth, false));
	AssertSize(5, uiLength);
	AssertInt(1, uiWidth);
	AssertString("A8\n3\a", sz);
	cTextParser.Kill();
	cTextParser.Init("'\\400'");
	AssertTrierror(cTextParser.GetCharacterLiteral(&c, true, &uiWidth, false));
	cTextParser.Kill();

	cTextParser.Init("'\\x00041'");
	AssertTritrue(cTextParser.GetCharacterLiteral(&c, true, &uiWidth, false));
	AssertInt('A', c);
	AssertInt(1, uiWidth);
	cTextParser.Kill();
	cTextParser.Init("'\\x10000'");
	AssertTrierror(cTextParser.GetCharacterLiteral(&c, true, &uiWidth, false));
	cTextParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A parser with no text: every read is an error, and asks nothing of the text.
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserNoText(void)
{
	CTextParser		cTextParser;
	SLogConfig		sLogConfig;
	int32			iValue;

	AssertTrue(cTextParser.Init((const char*)NULL));
	AssertTrierror(cTextParser.GetInteger(&iValue));
	AssertTrierror(cTextParser.GetInteger(&iValue));
	AssertTrierror(cTextParser.GetExactCharacter('1'));
	AssertTrue(cTextParser.IsOutside());
	cTextParser.Kill();

	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cTextParser.Init("1\r + 3"));
	gcLogger.SetConfig(&sLogConfig);
	AssertTrierror(cTextParser.GetInteger(&iValue));
	AssertTrierror(cTextParser.GetInteger(&iValue));
	AssertTrue(cTextParser.IsOutside());
	cTextParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The longest name wins after white space too, whatever the order of the names.
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserLongest(void)
{
	CTextParser			cTextParser;
	const char* const	aszNames[3] = { ">", ">>", ">>=" };
	size				uiIndex;

	cTextParser.Init("  >>= x");
	AssertTritrue(cTextParser.GetLongestCharacterSequence(aszNames, 3, &uiIndex));
	AssertSize(2, uiIndex);
	AssertLSize(5, cTextParser.Column());
	cTextParser.Kill();

	cTextParser.Init("  x");
	AssertTrifalse(cTextParser.GetLongestCharacterSequence(aszNames, 3, &uiIndex));
	AssertLSize(0, cTextParser.Column());
	cTextParser.Kill();

	cTextParser.Init("  ");
	AssertTrierror(cTextParser.GetLongestCharacterSequence(aszNames, 3, &uiIndex));
	AssertLSize(0, cTextParser.Column());
	cTextParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A suffix is read whether the text ends after it or not, and only one that is allowed.
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserIntegerSuffix(void)
{
	CTextParser		cTextParser;
	uint64			ulliValue;
	uint16			uiSuffix;

	cTextParser.Init("12u;");
	AssertTritrue(cTextParser.GetIntegerLiteral(&ulliValue, INTEGER_PREFIX_ALL, NULL, INTEGER_SUFFIX_CPP, &uiSuffix, NUMBER_SEPARATOR_NONE, NULL, true));
	AssertInt(INTEGER_SUFFIX_U, uiSuffix);
	AssertLSize(3, cTextParser.Column());
	cTextParser.Kill();

	cTextParser.Init("12U;");
	AssertTritrue(cTextParser.GetIntegerLiteral(&ulliValue, INTEGER_PREFIX_ALL, NULL, INTEGER_SUFFIX_U, &uiSuffix, NUMBER_SEPARATOR_NONE, NULL, true));
	AssertInt(INTEGER_SUFFIX_U, uiSuffix);
	AssertLSize(3, cTextParser.Column());
	cTextParser.Kill();

	//One l of the two, and none of the ul, when only an l is allowed.
	cTextParser.Init("12ll");
	AssertTritrue(cTextParser.GetIntegerLiteral(&ulliValue, INTEGER_PREFIX_ALL, NULL, INTEGER_SUFFIX_L, &uiSuffix, NUMBER_SEPARATOR_NONE, NULL, true));
	AssertInt(INTEGER_SUFFIX_L, uiSuffix);
	AssertLSize(3, cTextParser.Column());
	cTextParser.Kill();
	cTextParser.Init("12ul");
	AssertTritrue(cTextParser.GetIntegerLiteral(&ulliValue, INTEGER_PREFIX_ALL, NULL, INTEGER_SUFFIX_L, &uiSuffix, NUMBER_SEPARATOR_NONE, NULL, true));
	AssertInt(INTEGER_SUFFIX_NONE, uiSuffix);
	AssertLSize(2, cTextParser.Column());
	cTextParser.Kill();

	cTextParser.Init("12ul;");
	AssertTritrue(cTextParser.GetIntegerLiteral(&ulliValue, INTEGER_PREFIX_ALL, NULL, INTEGER_SUFFIX_UL, &uiSuffix, NUMBER_SEPARATOR_NONE, NULL, true));
	AssertInt(INTEGER_SUFFIX_UL, uiSuffix);
	AssertLSize(4, cTextParser.Column());
	cTextParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A read that finds no integer leaves the caller's number alone, and one the text ends on is an integer whatever is in\nmemory after it.
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserIntegerNone(void)
{
	CTextParser		cTextParser;
	int64			lliValue;
	int32			iValue;
	uint32			uiValue;
	int16			iSign;

	lliValue = 77;
	iValue = 77;
	uiValue = 77;
	cTextParser.Init(" ");
	AssertTrierror(cTextParser.GetInteger(&lliValue));
	AssertTrierror(cTextParser.GetInteger(&iValue));
	AssertTrierror(cTextParser.GetInteger(&uiValue, &iSign));
	cTextParser.Kill();
	cTextParser.Init("12.5");
	AssertTrifalse(cTextParser.GetInteger(&lliValue));
	AssertTrifalse(cTextParser.GetInteger(&iValue));
	AssertTrifalse(cTextParser.GetInteger(&uiValue, &iSign));
	cTextParser.Kill();
	AssertLong(77, lliValue);
	AssertInt(77, iValue);
	AssertInt(77, uiValue);

	cTextParser.Init("12.5", 2);
	AssertTritrue(cTextParser.GetInteger(&iValue));
	AssertInt(12, iValue);
	cTextParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A separator after an octal number's 0 leaves it octal.
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserOctalSeparator(void)
{
	CTextParser		cTextParser;
	uint64			ulliValue;
	uint16			uiBase;

	cTextParser.Init("0_17; 0_8; 0_");
	AssertTritrue(cTextParser.GetIntegerLiteral(&ulliValue, INTEGER_PREFIX_ALL, &uiBase, INTEGER_SUFFIX_CPP, NULL, NUMBER_SEPARATOR_UNDERSCORE, NULL, true));
	AssertLong(15, ulliValue);
	AssertInt(8, uiBase);
	AssertTritrue(cTextParser.GetExactCharacter(';'));
	AssertTritrue(cTextParser.GetIntegerLiteral(&ulliValue, INTEGER_PREFIX_ALL, &uiBase, INTEGER_SUFFIX_CPP, NULL, NUMBER_SEPARATOR_UNDERSCORE, NULL, true));
	AssertLong(8, ulliValue);
	AssertInt(10, uiBase);
	AssertTritrue(cTextParser.GetExactCharacter(';'));
	AssertTrifalse(cTextParser.GetIntegerLiteral(&ulliValue, INTEGER_PREFIX_ALL, &uiBase, INTEGER_SUFFIX_CPP, NULL, NUMBER_SEPARATOR_UNDERSCORE, NULL, true));
	cTextParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A text is a pointer and a length: what is in memory after it isn't read.
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserTextEnd(void)
{
	CTextParser				cTextParser;
	CTextPositionPrinter	cPrinter;
	CExternalString		cText;
	STextPosition			sPosition;
	CChars					sz;
	float128				ldf;
	const char*				szText;

	cTextParser.Init("1.5e3", 3);
	AssertTritrue(cTextParser.GetFloatLiteral(&ldf, FLOAT_PREFIX_ALL, NULL, FLOAT_SUFFIX_CPP, NULL, FLOAT_EXPONENT_ALL, NULL, NUMBER_SEPARATOR_NONE, NULL, NULL, NULL, true));
	AssertDouble(1.5, (double)ldf, 3);
	cTextParser.Kill();
	cTextParser.Init("12.5", 2);
	AssertTrifalse(cTextParser.GetFloatLiteral(&ldf, FLOAT_PREFIX_ALL, NULL, FLOAT_SUFFIX_CPP, NULL, FLOAT_EXPONENT_ALL, NULL, NUMBER_SEPARATOR_NONE, NULL, NULL, NULL, true));
	cTextParser.Kill();

	szText = "a\nbZZZ";
	cTextParser.Init(szText, 3);
	AssertTritrue(cTextParser.FindExactIdentifier("b"));
	sz.Init();
	cTextParser.PrintPosition(&sz);
	AssertString("[2]:  b\n      ^\n", sz.Text());
	sz.Kill();
	cTextParser.Kill();

	cText.Init(szText, 3);
	sPosition.Init(szText, 3, &szText[2]);
	cPrinter.Init(&cText, &sPosition);
	sz.Init();
	cPrinter.PrintPosition(&sz);
	AssertString("[2]:  b\n      ^\n", sz.Text());
	sz.Kill();
	cPrinter.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A number is its own characters: neither the digits of a comment before it nor of one inside it are part of it.
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserNumberComment(void)
{
	CTextParser		cTextParser;
	CNumber			cNumber;
	double			f;

	NumberInit();
	cTextParser.Init(" /* 5 */ 3 /* a-b */ 4.5 1. /* 2 */ 6");
	AssertTritrue(cTextParser.GetNumber(&cNumber));
	AssertNumber("3", &cNumber);
	AssertTritrue(cTextParser.GetNumber(&cNumber));
	AssertNumber("4.5", &cNumber);
	AssertTrierror(cTextParser.GetNumber(&cNumber));
	cTextParser.Kill();

	cTextParser.Init("1. 5");
	AssertTrierror(cTextParser.GetFloat(&f));
	cTextParser.Kill();
	cTextParser.Init("1.+5");
	AssertTrierror(cTextParser.GetFloat(&f));
	cTextParser.Kill();
	cTextParser.Init(" 1.5");
	AssertTrifalse(cTextParser.GetFloat(&f, false));
	AssertTritrue(cTextParser.GetFloat(&f, true));
	AssertDouble(1.5, f, 3);
	cTextParser.Kill();
	NumberKill();
}


//////////////////////////////////////////////////////////////////////////
//
// An identifier is found whole, not at the end of a longer one.
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserFindWholeIdentifier(void)
{
	CTextParser		cTextParser;

	cTextParser.Init("mywid + 3wid - wid");
	AssertTritrue(cTextParser.FindExactIdentifier("wid"));
	AssertLSize(9, cTextParser.Column());
	cTextParser.StepRight();
	AssertTritrue(cTextParser.FindExactIdentifier("wid"));
	AssertLSize(15, cTextParser.Column());
	cTextParser.Kill();
	cTextParser.Init("mywid");
	AssertTrifalse(cTextParser.FindExactIdentifier("wid"));
	AssertLSize(0, cTextParser.Column());
	cTextParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A last line with no line feed is read whole, and one with a line feed doesn't have it.
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserLastLine(void)
{
	CTextParser		cTextParser;
	CTextParser		cLine;
	CChars			sz;

	cTextParser.Init("first\nabc def");
	AssertTritrue(cTextParser.FindExactCharacterSequence(" def"));
	sz.Init();
	cTextParser.GetLineLocationMarkerString(&sz);
	AssertString("abc def\n   ^", sz.Text());
	sz.Kill();
	AssertTritrue(cTextParser.FindEndOfLine());
	AssertTrue(cTextParser.IsOutside());
	AssertLSize(7, cTextParser.Column());
	cTextParser.Kill();

	cTextParser.Init("ab\ncde");
	AssertTritrue(cTextParser.ReadLine(&cLine));
	AssertLSize(2, cLine.Length());
	cLine.Kill();
	AssertTritrue(cTextParser.ReadLine(&cLine));
	AssertLSize(3, cLine.Length());
	cLine.Kill();
	AssertTrierror(cTextParser.ReadLine(&cLine));
	cLine.Kill();
	cTextParser.Kill();

	cTextParser.Init("ab\ncd\n");
	AssertTritrue(cTextParser.ReadLine(&cLine));
	cLine.Kill();
	AssertTritrue(cTextParser.ReadLine(&cLine));
	AssertLSize(2, cLine.Length());
	cLine.Kill();
	AssertTrierror(cTextParser.ReadLine(&cLine));
	cLine.Kill();
	cTextParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A byte over 0x7F is a character under 0x100, in a string that is two bytes a character too, and an escape with no digits\nis an error.
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserCharacterHighByte(void)
{
	CTextParser		cTextParser;
	char			sz[32];
	size			uiLength;
	uint16			uiWidth;
	uint16			c;

	cTextParser.Init("'\xE9'");
	AssertTritrue(cTextParser.GetCharacterLiteral(&c, true, &uiWidth, false));
	AssertInt(0xe9, c);
	AssertInt(1, uiWidth);
	cTextParser.Kill();

	cTextParser.Init("\"\xE9\\u0100\xE9\"");
	AssertTritrue(cTextParser.GetStringLiteral(sz, 32, true, &uiLength, &uiWidth, false));
	AssertSize(3, uiLength);
	AssertInt(2, uiWidth);
	AssertInt(0xe9, ((uint16*)sz)[0]);
	AssertInt(0x100, ((uint16*)sz)[1]);
	AssertInt(0xe9, ((uint16*)sz)[2]);
	cTextParser.Kill();

	cTextParser.Init("\"\\xg\"");
	AssertTrierror(cTextParser.GetStringLiteral(sz, 32, true, &uiLength, &uiWidth, false));
	cTextParser.Kill();
	cTextParser.Init("'\\ug'");
	AssertTrierror(cTextParser.GetCharacterLiteral(&c, true, &uiWidth, false));
	cTextParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Skipping a comment leaves no saved position behind, so going back over one goes back to where the caller was.
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserCommentPositions(void)
{
	CTextParser		cTextParser;

	cTextParser.Init("a /* x */ // y\n b");
	AssertSize(1, cTextParser.masPositions.NumElements());
	cTextParser.PushPosition();
	AssertTritrue(cTextParser.GetExactIdentifier("a"));
	AssertTrifalse(cTextParser.GetExactCharacter(';'));
	cTextParser.PopPosition();
	AssertSize(1, cTextParser.masPositions.NumElements());
	AssertLSize(0, cTextParser.Line());
	AssertLSize(0, cTextParser.Column());
	AssertTritrue(cTextParser.GetExactIdentifier("a"));
	AssertTritrue(cTextParser.GetExactIdentifier("b"));
	AssertSize(1, cTextParser.masPositions.NumElements());
	cTextParser.Kill();

	cTextParser.Init("/* x");
	cTextParser.SkipWhitespace();
	AssertTrue(cTextParser.IsOutside());
	AssertSize(1, cTextParser.masPositions.NumElements());
	cTextParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Asking for a string where there is none leaves no saved position behind but Init's.
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserStringPositions(void)
{
	CTextParser		cTextParser;
	char			szTemp[8];

	cTextParser.Init("1 \"s\"");
	AssertTrifalse(cTextParser.GetString(szTemp, sizeof(szTemp)));
	AssertSize(1, cTextParser.masPositions.NumElements());
	AssertTritrue(cTextParser.GetExactCharacter('1'));
	AssertTritrue(cTextParser.GetString(szTemp, sizeof(szTemp)));
	AssertString("s", szTemp);
	AssertSize(1, cTextParser.masPositions.NumElements());
	cTextParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The / a text ends with is a character, not the start of a comment.
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserLastSlash(void)
{
	CTextParser		cTextParser;

	cTextParser.Init("b /");
	AssertTritrue(cTextParser.GetExactIdentifier("b"));
	AssertTritrue(cTextParser.GetExactCharacter('/'));
	AssertTrue(cTextParser.IsOutside());
	cTextParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The octal prefix and the exponents are read only where the caller allows them.
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserAllowed(void)
{
	CTextParser		cTextParser;
	uint64			ulliValue;
	uint16			uiBase;
	uint16			uiExponent;
	float128		ldf;

	cTextParser.Init("010");
	AssertTritrue(cTextParser.GetIntegerLiteral(&ulliValue, INTEGER_PREFIX_ALL, &uiBase, INTEGER_SUFFIX_CPP, NULL, NUMBER_SEPARATOR_NONE, NULL, false));
	AssertLong(8, ulliValue);
	AssertInt(8, uiBase);
	cTextParser.Kill();
	cTextParser.Init("010");
	AssertTritrue(cTextParser.GetIntegerLiteral(&ulliValue, NUMBER_PREFIX_HEXADECIMAL, &uiBase, INTEGER_SUFFIX_CPP, NULL, NUMBER_SEPARATOR_NONE, NULL, false));
	AssertLong(10, ulliValue);
	AssertInt(10, uiBase);
	AssertTrue(cTextParser.IsOutside());
	cTextParser.Kill();
	cTextParser.Init("0x10");
	AssertTritrue(cTextParser.GetIntegerLiteral(&ulliValue, NUMBER_PREFIX_HEXADECIMAL, &uiBase, INTEGER_SUFFIX_CPP, NULL, NUMBER_SEPARATOR_NONE, NULL, false));
	AssertLong(16, ulliValue);
	cTextParser.Kill();

	cTextParser.Init("1.5e2");
	AssertTritrue(cTextParser.GetFloatLiteral(&ldf, FLOAT_PREFIX_ALL, NULL, FLOAT_SUFFIX_CPP, NULL, FLOAT_EXPONENT_ALL, &uiExponent, NUMBER_SEPARATOR_NONE, NULL, NULL, NULL, false));
	AssertDouble(150.0, (double)ldf, 6);
	AssertInt(FLOAT_EXPONENT_DECIMAL, uiExponent);
	cTextParser.Kill();
	cTextParser.Init("1.5e2");
	AssertTritrue(cTextParser.GetFloatLiteral(&ldf, FLOAT_PREFIX_ALL, NULL, FLOAT_SUFFIX_CPP, NULL, FLOAT_EXPONENT_BINARY, &uiExponent, NUMBER_SEPARATOR_NONE, NULL, NULL, NULL, false));
	AssertDouble(1.5, (double)ldf, 6);
	AssertInt(FLOAT_EXPONENT_DEFAULT, uiExponent);
	AssertInt('e', cTextParser.Current());
	cTextParser.Kill();
	cTextParser.Init("0x1.8p1");
	AssertTritrue(cTextParser.GetFloatLiteral(&ldf, FLOAT_PREFIX_ALL, NULL, FLOAT_SUFFIX_CPP, NULL, FLOAT_EXPONENT_DECIMAL, &uiExponent, NUMBER_SEPARATOR_NONE, NULL, NULL, NULL, false));
	AssertDouble(1.5, (double)ldf, 6);
	AssertInt('p', cTextParser.Current());
	cTextParser.Kill();

	//A hexadecimal float with no p, whether the text ends at its point or goes on.
	cTextParser.Init("0x5.");
	AssertTritrue(cTextParser.GetFloatLiteral(&ldf, FLOAT_PREFIX_ALL, NULL, FLOAT_SUFFIX_CPP, NULL, FLOAT_EXPONENT_DECIMAL, &uiExponent, NUMBER_SEPARATOR_NONE, NULL, NULL, NULL, false));
	AssertDouble(5.0, (double)ldf, 6);
	AssertInt(FLOAT_EXPONENT_DEFAULT, uiExponent);
	cTextParser.Kill();
	cTextParser.Init("0x5.");
	AssertTrierror(cTextParser.GetFloatLiteral(&ldf, FLOAT_PREFIX_ALL, NULL, FLOAT_SUFFIX_CPP, NULL, FLOAT_EXPONENT_ALL, &uiExponent, NUMBER_SEPARATOR_NONE, NULL, NULL, NULL, false));
	cTextParser.Kill();
	cTextParser.Init("0x5. ");
	AssertTrierror(cTextParser.GetFloatLiteral(&ldf, FLOAT_PREFIX_ALL, NULL, FLOAT_SUFFIX_CPP, NULL, FLOAT_EXPONENT_ALL, &uiExponent, NUMBER_SEPARATOR_NONE, NULL, NULL, NULL, false));
	cTextParser.Kill();
	cTextParser.Init("5.");
	AssertTritrue(cTextParser.GetFloatLiteral(&ldf, FLOAT_PREFIX_ALL, NULL, FLOAT_SUFFIX_CPP, NULL, FLOAT_EXPONENT_ALL, &uiExponent, NUMBER_SEPARATOR_NONE, NULL, NULL, NULL, false));
	AssertDouble(5.0, (double)ldf, 6);
	AssertInt(FLOAT_EXPONENT_DEFAULT, uiExponent);
	cTextParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The lengths of a text that isn't there, a position before the start, and a string with no room for its zero.
//
//////////////////////////////////////////////////////////////////////////
void TestTextParserEdges(void)
{
	CTextParser		cTextParser;
	CChars			szPosition;
	char			sz[4];
	size			uiLength;
	uint16			uiWidth;
	uint16			c;

	cTextParser.Init();
	AssertLSize(0, cTextParser.Length());
	AssertLSize(0, cTextParser.RemainingLength());
	cTextParser.Kill();
	cTextParser.Init("");
	AssertLSize(0, cTextParser.Length());
	cTextParser.Kill();

	cTextParser.Init("abc");
	AssertLSize(3, cTextParser.Length());
	cTextParser.StepLeft();
	AssertTrue(cTextParser.IsOutside());
	AssertLSize(0, cTextParser.UsedLength());
	szPosition.Init();
	cTextParser.PrintPosition(&szPosition);
	AssertString("abc\n^\n", szPosition.Text());
	szPosition.Kill();
	cTextParser.StepRight();
	AssertFalse(cTextParser.IsOutside());
	AssertInt('a', cTextParser.Current());
	cTextParser.Kill();

	cTextParser.Init(&"\nab"[1]);
	cTextParser.StepLeft();
	cTextParser.StepRight();
	AssertLSize(0, cTextParser.Line());
	cTextParser.Restart();
	AssertTritrue(cTextParser.GetExactIdentifier("ab"));
	cTextParser.Kill();

	sz[0] = 'x';
	cTextParser.Init("\"\"");
	AssertTrierror(cTextParser.GetStringLiteral(sz, 0, true, &uiLength, &uiWidth, false));
	AssertInt('x', sz[0]);
	AssertTritrue(cTextParser.GetStringLiteral(sz, 1, true, &uiLength, &uiWidth, false));
	AssertSize(0, uiLength);
	AssertInt(0, sz[0]);
	cTextParser.Kill();

	cTextParser.Init("'\\u0041'");
	AssertTrierror(cTextParser.GetCharacterLiteral(&c, false, &uiWidth, false));
	cTextParser.Kill();
	cTextParser.Init("'\\x41'");
	AssertTritrue(cTextParser.GetCharacterLiteral(&c, false, &uiWidth, false));
	AssertInt('A', c);
	cTextParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextParser(void)
{
	BeginTests();

	TestTextParserGetIdentifier();
	TestTextParserGetIntegerLiteral();
	TestTextParserGetFloatLiteral();
	TestTextParserGetFloat();
	TestTextParserGetFloatWithExponent();
	TestTextParserGetIdentifierWithWhitespace();
	TestTextParserSizes();
	TestTextParserGetString();
	TestTextParserSkipUTF8BOM();
	TestTextParserPositionsDeep();
	TestTextParserSeparators();
	TestTextParserIntegerSign();
	TestTextParserDigitsTooMany();
	TestTextParserFloatLiteralExponent();
	TestTextParserEnumeratedCharacter();
	TestTextParserColumns();
	TestTextParserStringLiteralTooLong();
	TestTextParserCharacterDigits();
	TestTextParserNoText();
	TestTextParserLongest();
	TestTextParserIntegerSuffix();
	TestTextParserIntegerNone();
	TestTextParserOctalSeparator();
	TestTextParserTextEnd();
	TestTextParserNumberComment();
	TestTextParserFindWholeIdentifier();
	TestTextParserLastLine();
	TestTextParserCharacterHighByte();
	TestTextParserCommentPositions();
	TestTextParserStringPositions();
	TestTextParserLastSlash();
	TestTextParserAllowed();
	TestTextParserEdges();

	TestStatistics();
}

