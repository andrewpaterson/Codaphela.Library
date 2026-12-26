#include <stdlib.h>
#include <string.h>
#include "TestLib/Assert.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/HexString.h"
#include "BaseLib/ArrayElementNotFound.h"
#include "BaseLib/Memory32.h"
#include "TestLib/AssertStatistics.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestStrCmp(void)
{
    int iResult;

    iResult = StringCompare("Hello", "Hello");
    AssertInt(0, iResult);

    iResult = StringCompare("", NULL);
    AssertInt(1, iResult);

    iResult = StringCompare(NULL, "");
    AssertInt(-1, iResult);

    iResult = StringCompare(NULL, NULL);
    AssertInt(0, iResult);

    iResult = StringCompare("", "");
    AssertInt(0, iResult);

    iResult = StringCompare("ABC", "XYZ");
    AssertInt(-1, iResult);

    iResult = StringCompare("xyz", "abc");
    AssertInt(1, iResult);

    iResult = StringCompare("abc", "abcd");
    AssertInt(-1, iResult);

    iResult = StringCompare("abcd", "abc");
    AssertInt(1, iResult);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestStrICmp(void)
{
    int iResult;

    iResult = StringInsensitiveCompare("Hello", "hello");
    AssertInt(0, iResult);

    iResult = StringInsensitiveCompare("", NULL);
    AssertInt(1, iResult);

    iResult = StringInsensitiveCompare(NULL, "");
    AssertInt(-1, iResult);

    iResult = StringInsensitiveCompare(NULL, NULL);
    AssertInt(0, iResult);

    iResult = StringInsensitiveCompare("", "");
    AssertInt(0, iResult);

    iResult = StringInsensitiveCompare("ABC", "XYZ");
    AssertInt(-1, iResult);

    iResult = StringInsensitiveCompare("xyz", "abc");
    AssertInt(1, iResult);

    iResult = StringInsensitiveCompare("abc", "abcd");
    AssertInt(-1, iResult);

    iResult = StringInsensitiveCompare("abcd", "abc");
    AssertInt(1, iResult);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestStrIStr(void)
{
	char		szFooBar[] = "FooBar";
	const char*	sz;

    sz = StrIStr(szFooBar, "bar");
    AssertString("Bar", sz);

	sz = StrIStr(szFooBar, "FOO");
	AssertString("FooBar", sz);

	//As strstr, an empty text is found at the start.
	sz = StrIStr(szFooBar, "");
	AssertPointer(szFooBar, sz);
	sz = StrIStr("", "");
	AssertNotNull(sz);
	AssertNull(StrIStr("", "FOO"));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemICmp(void)
{
    char    sz1[] = "Andrew";
    char    sz2[] = "andrew";

    AssertInt(0, MemICmp(sz1, sz2, 6));

    strcpy(sz1, "Bndrew");
    AssertInt(1, MemICmp(sz1, sz2, 6));
    Pass();

    AssertInt(-1, MemICmp(sz2, sz1, 6));
    Pass();

    strcpy(sz1, "Cndrew");
    AssertInt(1, MemICmp(sz1, sz2, 6));
    AssertInt(-1, MemICmp(sz2, sz1, 6));

    AssertInt(0, MemICmp("\xC0", "\xC0", 1));
    AssertInt(0, MemICmp("Z\xE9", "z\xE9", 2));

    //Bytes compare as unsigned, the same as memcmp.  A char difference used to overflow.
    AssertInt(-1, MemICmp("\x00", "\x40", 1));
    AssertInt(-1, MemICmp("\x40", "\xC0", 1));
    AssertInt(-1, MemICmp("\x00", "\xC0", 1));
    AssertInt(1, MemICmp("\xC0", "\x00", 1));
    AssertInt(-1, MemICmp("\x0A", "\xF6", 1));
    AssertInt(1, MemICmp("\x80", "a", 1));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemSwp(void)
{
    char    sz1[] = "Andrew";
    char    sz2[] = "Claire";

    MemSwp(sz1, sz2, 6);
    AssertString("Claire", sz1);
    AssertString("Andrew", sz2);
    Pass();

    sz1[5] = '\0';
    sz2[5] = '\0';
    MemSwp(sz1, sz2, 5);
    AssertString("Andre", sz1);
    AssertString("Clair", sz2);
    Pass();

    sz1[4] = '\0';
    sz2[4] = '\0';
    MemSwp(sz1, sz2, 4);
    AssertString("Clai", sz1);
    AssertString("Andr", sz2);
    Pass();

    sz1[3] = '\0';
    sz2[3] = '\0';
    MemSwp(sz1, sz2, 3);
    AssertString("And", sz1);
    AssertString("Cla", sz2);
    Pass();

    sz1[2] = '\0';
    sz2[2] = '\0';
    MemSwp(sz1, sz2, 2);
    AssertString("Cl", sz1);
    AssertString("An", sz2);
    Pass();

    sz1[1] = '\0';
    sz2[1] = '\0';
    MemSwp(sz1, sz2, 1);
    AssertString("A", sz1);
    AssertString("C", sz2);
    Pass();

    MemSwp(sz1, sz2, 0);
    AssertString("A", sz1);
    AssertString("C", sz2);
    Pass();
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestStrRev(void)
{
    char    szAndrew[] = "Andrew";
    char    szCat[] = "cat";
    char    szMinus[] = "1-";

    StrRev(szCat);
    AssertString("tac", szCat);

    StrRev(szAndrew);
    AssertString("werdnA", szAndrew);

    StrRev(szMinus);
    AssertString("-1", szMinus);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIToA(void)
{
    char    sz[256];

    IntToString(sz, 256, 7, 10);
    AssertString("7", sz);

    IntToString(sz, 256, 456, 10);
    AssertString("456", sz);

    IntToString(sz, 256, 12, 10);
    AssertString("12", sz);

    IntToString(sz, 256, -1, 10);
    AssertString("-1", sz);

    IntToString(sz, 256, -32456, 10);
    AssertString("-32456", sz);

	//The smallest of each width, other bases, and too long for the destination: the most significant characters that
	//fit, as StrCpySafe truncates, never past the destination's length.
	IntToString(sz, 256, (int32)MIN_INT32, 10);
	AssertString("-2147483648", sz);
	ShortToString(sz, 256, (int16)-32768, 10);
	AssertString("-32768", sz);
	LongToString(sz, 256, (int64)0x8000000000000000ULL, 10);
	AssertString("-9223372036854775808", sz);
	IntToString(sz, 256, (uint32)0xFFFFFFFF, 2);
	AssertString("11111111111111111111111111111111", sz);
	IntToString(sz, 256, (int32)-1, 16);
	AssertString("ffffffff", sz);
	IntToString(sz, 256, (uint32)12, 17);
	AssertString("", sz);

	memset(sz, 'x', 8);
	IntToString(sz, 5, (int32)-123456, 10);
	AssertString("-123", sz);
	AssertChar('x', sz[5]);
	IntToString(sz, 4, (uint32)7, 10);
	AssertString("7", sz);
	LongToString(sz, 3, (uint64)123456789012ULL, 10);
	AssertString("12", sz);
	sz[0] = 'x';
	IntToString(sz, 1, (uint32)7, 10);
	AssertString("", sz);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestToLower(void)
{
	char	szTest[] = "In The Age of C:\\ to Fractions %^&222";
	char	szExpected[] = "in the age of c:\\ to fractions %^&222";

	ToLower(szTest);
	AssertString(szExpected, szTest);
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestToUpper(void)
{
	char	szTest[] = "In The Age of C:\\ to Fractions %^&222";
	char	szExpected[] = "IN THE AGE OF C:\\ TO FRACTIONS %^&222";

	ToUpper(szTest);
	AssertString(szExpected, szTest);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemCmp(void)
{
    char    szAndrew[] = "Andrew";
    char    szANdrew[] = "ANdrew";
    char    szAndre[] = "Andre";
    int     iResult;

    iResult = MemCmp(szAndrew, 6, szANdrew, 6);
    AssertInt(1, iResult);
    iResult = MemCmp(szANdrew, 6, szAndrew, 6);
    AssertInt(-1, iResult);
    iResult = MemCmp(szAndrew, 6, szAndrew, 6);
    AssertInt(0, iResult);
    iResult = MemCmp(szAndre, 6, szAndrew, 6);
    AssertInt(-1, iResult);
    iResult = MemCmp(szAndrew, 6, szAndre, 6);
    AssertInt(1, iResult);
    iResult = MemCmp(szAndre, 6, szANdrew, 6);
    AssertInt(1, iResult);
    iResult = MemCmp(szANdrew, 6, szAndre, 6);
    AssertInt(-1, iResult);
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFlagsToString()
{
    char    sz[40];

    FlagsToString(sz, 40, (int32)0b00110010000000001111111101101010);
    AssertString("00110010 00000000 11111111 01101010", sz);

    FlagsToString(sz, 40, (int32)0b10111011110111101011100101101111);
    AssertString("10111011 11011110 10111001 01101111", sz);

    FlagsToString(sz, 40, (int16)0b1011101111011110);
    AssertString("10111011 11011110", sz);

    FlagsToString(sz, 40, (int8)0b11011110);
    AssertString("11011110", sz);

    FlagsToString(sz, 1, (int8)0b11011110);
    AssertString("", sz);

    FlagsToString(sz, 2, (int8)0b11011110);
    AssertString("1", sz);

    FlagsToString(sz, 6, (int8)0b11011110);
    AssertString("11011", sz);
    
    FlagsToString(sz, 8, (int8)0b11011110);
    AssertString("1101111", sz);

    FlagsToString(sz, 9, (int8)0b11011110);
    AssertString("11011110", sz);

    FlagsToString(sz, 10, (int8)0b11011110);
    AssertString("11011110", sz);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCharToString(void)
{
    char    sz[40];

    CharToString(sz, 40, 'A');
    AssertString("'A'", sz);

    CharToString(sz, 40, '\0');
    AssertString("'\\0'", sz);

    CharToString(sz, 40, '\n');
    AssertString("'\\n'", sz);

    CharToString(sz, 40, '\x7f');
    AssertString("'\\x7f'", sz);

    CharToString(sz, 40, '\x80');
    AssertString("'€'", sz);

    CharToString(sz, 1, '\x7f');
    AssertString("", sz);

    CharToString(sz, 2, '\x7f');
    AssertString("'", sz);

    CharToString(sz, 3, '\x7f');
    AssertString("'\\", sz);

    CharToString(sz, 4, '\x7f');
    AssertString("'\\x", sz);

    CharToString(sz, 5, '\x7f');
    AssertString("'\\x7", sz);

    CharToString(sz, 6, '\x7f');
    AssertString("'\\x7f", sz);

    CharToString(sz, 7, '\x7f');
    AssertString("'\\x7f'", sz);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCharToWideString(void)
{
    char    sz[40];

    CharToString(sz, 40, (char16)'A');
    AssertString("'\\u0041'", sz);

    CharToString(sz, 40, (char16)'\0');
    AssertString("'\\u0000'", sz);

    CharToString(sz, 7, (char16)0x7fff);
    AssertString("'\\u7ff", sz);

    CharToString(sz, 8, (char16)0x7fff);
    AssertString("'\\u7fff", sz);

    CharToString(sz, 9, (char16)0x7fff);
    AssertString("'\\u7fff'", sz);

    CharToString(sz, 10, (char16)0x7fff);
    AssertString("'\\u7fff'", sz);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestBoolToString()
{
    char    sz[40];

    BoolToString(sz, 40, true);
    AssertString("true", sz);

    BoolToString(sz, 40, false);
    AssertString("false", sz);

    BoolToString(sz, 1, false);
    AssertString("", sz);

    BoolToString(sz, 2, false);
    AssertString("f", sz);

    BoolToString(sz, 3, false);
    AssertString("fa", sz);

    BoolToString(sz, 4, false);
    AssertString("fal", sz);

    BoolToString(sz, 5, false);
    AssertString("fals", sz);

    BoolToString(sz, 6, false);
    AssertString("false", sz);

    BoolToString(sz, 7, false);
    AssertString("false", sz);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFindChar(void)
{
	char		szDotted[] = "a.b.c";
	char		szGuard[] = "x.\0";
	const char*	sz;

	sz = FindChar(szDotted, '.');
	AssertPointer(&szDotted[1], (void*)sz);

	sz = FindChar(szDotted, '.', true);
	AssertPointer(&szDotted[3], (void*)sz);

	sz = FindChar(szDotted, 'z', true);
	AssertNull((void*)sz);

	//Forwards: not found, the terminator isn't found either, and no string.
	sz = FindChar(szDotted, 'z');
	AssertNull((void*)sz);

	sz = FindChar(szDotted, '\0');
	AssertNull((void*)sz);

	sz = FindChar(NULL, '.');
	AssertNull((void*)sz);

	sz = FindChar(NULL, '.', true);
	AssertNull((void*)sz);

	//Searching backwards in an empty string must not read the '.' before it.
	sz = FindChar(&szGuard[2], '.', true);
	AssertNull((void*)sz);

	sz = FindChar(&szGuard[2], '.');
	AssertNull((void*)sz);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFindCharIndex(void)
{
	char	szDotted[] = "a.b.c";
    char	szGuard[4];
	char	szEmpty[] = "\0.";
	size	uiIndex;

    szGuard[0] = 'a';
    szGuard[1] = '\0';
    szGuard[1] = '.';
    szGuard[1] = '\0';

	uiIndex = FindCharIndex('.', szDotted, 0);
	AssertSize(1, uiIndex);

	uiIndex = FindCharIndex('.', szDotted, 2);
	AssertSize(1, uiIndex);

	uiIndex = FindCharIndex('a', szDotted, 0);
	AssertSize(0, uiIndex);

	uiIndex = FindCharIndex('z', szDotted, 0);
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, uiIndex);

	uiIndex = FindCharIndex('.', szGuard, 1);
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, uiIndex);

	uiIndex = FindCharIndex('.', szEmpty, 0);
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// Blanks are spaces and tabs, not new lines; the index forms stop at
// their bounds.
//
//////////////////////////////////////////////////////////////////////////
void TestSkipBlanks(void)
{
	const char*	sz;

	sz = " \t x";
	AssertString("x", SkipBlanks(sz));
	AssertString("x", SkipBlanks("x"));
	AssertString("", SkipBlanks(" \t"));
	AssertString("\n x", SkipBlanks(" \n x"));

	AssertSize(3, SkipBlanks(sz, 0, 4));
	AssertSize(3, SkipBlanks(sz, 1, 4));
	AssertSize(2, SkipBlanks(sz, 0, 2));
	AssertSize(3, SkipBlanks(sz, 3, 4));

	sz = "ab \t ";
	AssertSize(2, SkipBlanksBack(sz, 5, 0));
	AssertSize(3, SkipBlanksBack(sz, 5, 3));
	AssertSize(2, SkipBlanksBack(sz, 2, 0));
	AssertSize(0, SkipBlanksBack("  ", 2, 0));
}


//////////////////////////////////////////////////////////////////////////
//
// The digits at the start, 0 for none; the index form stops at its end.
//
//////////////////////////////////////////////////////////////////////////
void TestReadDecimal(void)
{
	size	uiValue;

	uiValue = 7;
	AssertString("x", ReadDecimal("1234x", &uiValue));
	AssertSize(1234, uiValue);
	AssertString("x", ReadDecimal("x", &uiValue));
	AssertSize(0, uiValue);
	AssertString("", ReadDecimal("09", &uiValue));
	AssertSize(9, uiValue);

	AssertSize(4, ReadDecimal("ab12c", 2, 5, &uiValue));
	AssertSize(12, uiValue);
	AssertSize(3, ReadDecimal("ab12c", 2, 3, &uiValue));
	AssertSize(1, uiValue);
	AssertSize(2, ReadDecimal("ab12c", 2, 2, &uiValue));
	AssertSize(0, uiValue);
}


//////////////////////////////////////////////////////////////////////////
//
// StrLen is a natural length: a C string too long for a size is MAX_SIZE
// (strlen32 is the lsize length).
//
//////////////////////////////////////////////////////////////////////////
void TestStrLen(void)
{
	char*	sz;

	AssertSize(5, StrLen("hello"));
	AssertSize(0, StrLen(""));

	sz = (char*)malloc(70001);
	memset(sz, 'a', 70000);
	sz[70000] = '\0';
#ifdef SIZE_16
	AssertSize(MAX_SIZE, StrLen(sz));
#else
	AssertSize(70000, StrLen(sz));
#endif // SIZE_16
	AssertLSize(70000, strlen32(sz));
	free(sz);
}


//////////////////////////////////////////////////////////////////////////
//
// MemICmpLarge and StrIStr past what a size counts.
//
//////////////////////////////////////////////////////////////////////////
void TestMemICmpLarge(void)
{
	char*	sz1;
	char*	sz2;
	lsize	uiLength;

	uiLength = 70000;
	sz1 = (char*)malloc(uiLength + 1);
	sz2 = (char*)malloc(uiLength + 1);
	memset(sz1, 'a', uiLength);
	memset(sz2, 'A', uiLength);
	sz1[uiLength] = '\0';
	sz2[uiLength] = '\0';

	AssertInt(0, MemICmpLarge(sz1, sz2, uiLength));
	sz2[69999] = 'B';
	AssertTrue(MemICmpLarge(sz1, sz2, uiLength) < 0);
	AssertInt(0, MemICmpLarge(sz1, sz2, 69999));
	AssertTrue(StrIStr(sz1, sz2) == NULL);
	sz2[69999] = 'A';
	AssertTrue(StrIStr(sz1, sz2) == sz1);
	sz2[4464] = 'B';
	AssertInt(0, MemICmpLarge(sz1, sz2, 4464));
	AssertTrue(MemICmpLarge(sz1, sz2, 4465) < 0);

	free(sz2);
	free(sz1);
}


//////////////////////////////////////////////////////////////////////////
//
// Which of a list of texts a text is: a list ended by a NULL and a
// counted one (whose NULLs are passed over), the text whole or by its
// length, its letters' case ignored, a text the list has the start or the
// end of, and a table of structs with a text field.
//
//////////////////////////////////////////////////////////////////////////
struct STestStringRow
{
	int			iValue;
	const char*	szName;
	char		cMark;
};


void TestFindStringInList(void)
{
	const char*		aszEnded[] = { "for", "while", "do", "format", NULL };
	const char*		aszCounted[] = { "one", NULL, "three", "four" };
	STestStringRow	asRows[] = { { 1, "alpha", 'a' }, { 2, "beta", 'b' }, { 3, "gamma", 'g' }, { 0, NULL, 0 } };
	const char*		aszNone[] = { NULL };

	AssertSize(0, FindStringInList("for", aszEnded));
	AssertSize(2, FindStringInList("do", aszEnded));
	AssertSize(3, FindStringInList("format", aszEnded));
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, FindStringInList("fo", aszEnded));
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, FindStringInList("fork", aszEnded));
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, FindStringInList("For", aszEnded));
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, FindStringInList("", aszEnded));
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, FindStringInList(NULL, aszEnded));
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, FindStringInList("for", aszNone));

	//Counted: the NULL is passed over and the texts after it are still the list's; the count is the list's end.
	AssertSize(0, FindStringInList("one", aszCounted, 4));
	AssertSize(2, FindStringInList("three", aszCounted, 4));
	AssertSize(3, FindStringInList("four", aszCounted, 4));
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, FindStringInList("four", aszCounted, 3));
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, FindStringInList("one", aszCounted, 0));

	//By length: the text needn't end where the word does.
	AssertSize(1, FindStringInList("while (x)", 5, aszEnded));
	AssertSize(0, FindStringInList("format", 3, aszEnded));
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, FindStringInList("while (x)", 6, aszEnded));
	AssertSize(2, FindStringInList("threescore", 5, aszCounted, 4));

	AssertSize(1, FindStringInListIgnoreCase("WHILE", aszEnded));
	AssertSize(3, FindStringInListIgnoreCase("Four", aszCounted, 4));
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, FindStringInListIgnoreCase("WHILES", aszEnded));

	//The first of the list the text starts with ("for", though "format" is its too), or ends with.
	AssertSize(0, FindPrefixInList("format this", aszEnded));
	AssertSize(2, FindPrefixInList("done", aszEnded));
	AssertSize(0, FindPrefixInList("for", aszEnded));
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, FindPrefixInList("fo", aszEnded));
	AssertSize(2, FindSuffixInList("redo", aszEnded));
	AssertSize(3, FindSuffixInList("reformat", aszEnded));
	AssertSize(2, FindSuffixInList("twenty three", aszCounted, 4));
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, FindSuffixInList("o", aszEnded));

	AssertSize(1, FindStringInTable("beta", &asRows[0].szName, sizeof(STestStringRow)));
	AssertSize(2, FindStringInTable("gamma", &asRows[0].szName, sizeof(STestStringRow), 3));
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, FindStringInTable("gamma", &asRows[0].szName, sizeof(STestStringRow), 2));
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, FindStringInTable("delta", &asRows[0].szName, sizeof(STestStringRow)));
	AssertSize(0, FindStringInTable("alphabet", 5, &asRows[0].szName, sizeof(STestStringRow)));
	AssertInt(2, asRows[FindStringInTable("beta", &asRows[0].szName, sizeof(STestStringRow))].iValue);
}


//////////////////////////////////////////////////////////////////////////
//
// A word found only where no name's character is just before or after
// it, and at the start only when one doesn't follow it.
//
//////////////////////////////////////////////////////////////////////////
void TestWholeWord(void)
{
	AssertTrue(ContainsWholeWord("virtual void", "virtual"));
	AssertTrue(ContainsWholeWord("int f(void) const", "const"));
	AssertTrue(ContainsWholeWord("(CJobs*)", "CJobs"));
	AssertTrue(ContainsWholeWord("constant const", "const"));
	AssertFalse(ContainsWholeWord("virtualScale", "virtual"));
	AssertFalse(ContainsWholeWord("constant _const const2", "const"));
	AssertFalse(ContainsWholeWord("abc", ""));
	AssertFalse(ContainsWholeWord("", "abc"));

	AssertTrue(StartsWithWholeWord("operator+", "operator"));
	AssertTrue(StartsWithWholeWord("operator int", "operator"));
	AssertTrue(StartsWithWholeWord("static", "static"));
	AssertFalse(StartsWithWholeWord("operatorTwice", "operator"));
	AssertFalse(StartsWithWholeWord(" static", "static"));
	AssertFalse(StartsWithWholeWord("static", ""));

	AssertTrue(StringStartsWith("+++ b/A.cpp", "+++ b/"));
	AssertTrue(StringStartsWith("operatorTwice", "operator"));
	AssertTrue(StringStartsWith("abc", ""));
	AssertFalse(StringStartsWith("+++ /dev/null", "+++ b/"));
	AssertFalse(StringStartsWith("ab", "abc"));
}


//////////////////////////////////////////////////////////////////////////
//
// A hexadecimal digit's value in either case, and white space as \s has
// it.
//
//////////////////////////////////////////////////////////////////////////
void TestHexDigitAndSpace(void)
{
	AssertSize(0, GetCharHex('0'));
	AssertSize(9, GetCharHex('9'));
	AssertSize(10, GetCharHex('a'));
	AssertSize(15, GetCharHex('f'));
	AssertSize(10, GetCharHex('A'));
	AssertSize(15, GetCharHex('F'));
	AssertSize(MAX_SIZE, GetCharHex('g'));
	AssertSize(MAX_SIZE, GetCharHex('G'));
	AssertSize(MAX_SIZE, GetCharHex(' '));

	AssertTrue(IsAsciiSpace(' '));
	AssertTrue(IsAsciiSpace('\t'));
	AssertTrue(IsAsciiSpace('\n'));
	AssertTrue(IsAsciiSpace('\r'));
	AssertTrue(IsAsciiSpace('\f'));
	AssertTrue(IsAsciiSpace('\v'));
	AssertFalse(IsAsciiSpace('a'));
	AssertFalse(IsAsciiSpace('\0'));
	AssertFalse(IsAsciiSpace((char)0xA0));
}


//////////////////////////////////////////////////////////////////////////
//
// What goes before each item of "a, b and c", and of lists of one and
// two.
//
//////////////////////////////////////////////////////////////////////////
void TestListSeparator(void)
{
	AssertString("", GetListSeparator(0, 1));
	AssertString("", GetListSeparator(0, 2));
	AssertString(" and ", GetListSeparator(1, 2));
	AssertString("", GetListSeparator(0, 3));
	AssertString(", ", GetListSeparator(1, 3));
	AssertString(" and ", GetListSeparator(2, 3));
	AssertString(", ", GetListSeparator(2, 4));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNumberOfDigits(void)
{
	size	uiPower;
	size	uiNumDigits;

	AssertSize(1, NumberOfDigits(0));
	uiPower = 1;
	uiNumDigits = 1;
	for (;;)
	{
		AssertSize(uiNumDigits, NumberOfDigits(uiPower));
		if (uiPower > MAX_SIZE / 10)
		{
			break;
		}
		uiPower *= 10;
		AssertSize(uiNumDigits, NumberOfDigits(uiPower - 1));
		uiNumDigits++;
	}
	AssertSize(uiNumDigits, NumberOfDigits(MAX_SIZE));
}


//////////////////////////////////////////////////////////////////////////
//
// Every scratch text is made longer first, so that what is short must be ended.
//
//////////////////////////////////////////////////////////////////////////
void TestHexToString(void)
{
	size	i;

	for (i = 0; i < 64; i++)
	{
		AssertString("beef", HexShortToString((uint16)0xBEEF));
	}
	for (i = 0; i < 16; i++)
	{
		AssertString("0a", HexByteToString((uint8)0x0A));
		AssertString("00", HexByteToString((uint8)0));
		AssertString("ff", HexByteToString((int8)-1));
		AssertString("7f", HexByteToString((int8)0x7F));
		AssertString("0012", HexShortToString((uint16)0x12));
		AssertString("fffe", HexShortToString((int16)-2));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A string within a text at its start, its end, past it, and in an empty text.
//
//////////////////////////////////////////////////////////////////////////
void TestStringHasAt(void)
{
	AssertTrue(StringHasAt("Hello", (size)5, (size)0, "Hello"));
	AssertTrue(StringHasAt("Hello", (size)5, (size)3, "lo"));
	AssertFalse(StringHasAt("Hello", (size)5, (size)3, "lo!"));
	AssertFalse(StringHasAt("Hello", (size)5, (size)3, "LO"));
	AssertTrue(StringHasAt("Hello", (size)5, (size)4, ""));
	AssertFalse(StringHasAt("Hello", (size)5, (size)5, ""));
	AssertFalse(StringHasAt("Hello", (size)5, (size)6, ""));
	AssertTrue(StringHasAt("", (size)0, (size)0, ""));
	AssertFalse(StringHasAt("", (size)0, (size)1, ""));
	AssertFalse(StringHasAt("", (size)0, (size)0, "H"));

	AssertTrue(StringHasAtIgnoreCase("Hello", (size)5, (size)3, "LO"));
	AssertFalse(StringHasAtIgnoreCase("Hello", (size)5, (size)3, "LO!"));
	AssertFalse(StringHasAtIgnoreCase("Hello", (size)5, (size)2, "LO"));
	AssertTrue(StringHasAtIgnoreCase("Hello", (size)5, (size)5, ""));
	AssertTrue(StringHasAtIgnoreCase("", (size)0, (size)1, ""));
	AssertFalse(StringHasAtIgnoreCase("", (size)0, (size)0, "H"));
}


//////////////////////////////////////////////////////////////////////////
//
// Whichever of the two texts is given first.
//
//////////////////////////////////////////////////////////////////////////
void AssertCommonEnds(const char* sz1, const char* sz2, size uiPrefix, size uiSuffix)
{
	size	uiFoundPrefix;
	size	uiFoundSuffix;

	FindCommonEnds(sz1, StrLen(sz1), sz2, StrLen(sz2), &uiFoundPrefix, &uiFoundSuffix);
	AssertSize(uiPrefix, uiFoundPrefix);
	AssertSize(uiSuffix, uiFoundSuffix);
	FindCommonEnds(sz2, StrLen(sz2), sz1, StrLen(sz1), &uiFoundPrefix, &uiFoundSuffix);
	AssertSize(uiPrefix, uiFoundPrefix);
	AssertSize(uiSuffix, uiFoundSuffix);
}


//////////////////////////////////////////////////////////////////////////
//
// The bytes two texts start with aren't counted again in those they end with.
//
//////////////////////////////////////////////////////////////////////////
void TestFindCommonEnds(void)
{
	AssertCommonEnds("", "", 0, 0);
	AssertCommonEnds("", "abc", 0, 0);
	AssertCommonEnds("abc", "abc", 3, 0);
	AssertCommonEnds("abc", "xyz", 0, 0);
	AssertCommonEnds("a line here", "a longer line here", 3, 8);
	AssertCommonEnds("aa", "aaa", 2, 0);
	AssertCommonEnds("aba", "abba", 2, 1);
	AssertCommonEnds("xabc", "abc", 0, 3);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertLineColumn(size uiLine, size uiColumn, const char* szText, size uiAt)
{
	size	uiFoundLine;
	size	uiFoundColumn;

	FindLineColumn(szText, uiAt, &uiFoundLine, &uiFoundColumn);
	AssertSize(uiLine, uiFoundLine);
	AssertSize(uiColumn, uiFoundColumn);
}


//////////////////////////////////////////////////////////////////////////
//
// A line's \n is its last byte, and a place past the end is the end.
//
//////////////////////////////////////////////////////////////////////////
void TestFindLineColumn(void)
{
	AssertLineColumn(0, 0, "", 0);
	AssertLineColumn(0, 0, "", 5);
	AssertLineColumn(0, 2, "one\ntwo", 2);
	AssertLineColumn(0, 3, "one\ntwo", 3);
	AssertLineColumn(1, 0, "one\ntwo", 4);
	AssertLineColumn(1, 3, "one\ntwo", 7);
	AssertLineColumn(1, 3, "one\ntwo", 99);
	AssertLineColumn(2, 0, "\n\n", 2);
	AssertLineColumn(1, 1, "a\r\n\tb", 4);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestStringHelper(void)
{
	BeginTests();

    TestStrCmp();
	TestStrICmp();
	TestStrIStr();
	TestFindStringInList();
	TestWholeWord();
	TestHexDigitAndSpace();
	TestListSeparator();
	TestStrRev();
	TestMemICmp();
	TestIToA();
	TestToLower();
	TestToUpper();
    TestMemSwp();
    TestStrLen();
    TestMemCmp();
    TestFlagsToString();
    TestCharToString();
    TestCharToWideString();
    TestBoolToString();
    TestFindChar();
    TestFindCharIndex();
	TestSkipBlanks();
	TestReadDecimal();
	TestMemICmpLarge();
	TestNumberOfDigits();
	TestHexToString();
	TestStringHasAt();
	TestFindCommonEnds();
	TestFindLineColumn();

	TestStatistics();
}

