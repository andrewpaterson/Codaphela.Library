#include "BaseLib/TextParser.h"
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

	TestStatistics();
}

