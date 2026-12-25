#include "BaseLib/Chars.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/ArrayInt.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCharsSubStringEquals(void)
{
	CChars	sz;

	sz.Init("Happy");
	AssertTrue(sz.SubStringEquals(0, "Hap"));
	AssertTrue(sz.SubStringEquals(0, "Happy"));
	AssertTrue(sz.SubStringEquals(1, "app"));
	AssertTrue(sz.SubStringEquals(0, "H"));
	AssertTrue(sz.SubStringEquals(1, "a"));
	AssertTrue(sz.SubStringEquals(2, "p"));
	AssertTrue(sz.SubStringEquals(3, "p"));
	AssertTrue(sz.SubStringEquals(4, "y"));
	AssertTrue(sz.SubStringEquals(0, ""));

	AssertFalse(sz.SubStringEquals(1, "Hap"));
	AssertFalse(sz.SubStringEquals(0, "app"));
	AssertFalse(sz.SubStringEquals(6, ""));
	AssertFalse(sz.SubStringEquals(7, ""));
	AssertFalse(sz.SubStringEquals(5, "y"));

	//Longer than what's left of the text.
	AssertFalse(sz.SubStringEquals(0, "Happy days"));
	AssertFalse(sz.SubStringEquals(3, "pyx"));
	AssertFalse(sz.StartsWith("Happy days"));
	AssertTrue(sz.StartsWith("Happ"));
	AssertTrue(sz.SubStringEqualsIgnoreCase(0, "hAPPY"));
	AssertTrue(sz.SubStringEqualsIgnoreCase(2, "PPy"));
	AssertFalse(sz.SubStringEqualsIgnoreCase(0, "happy days"));
	AssertFalse(sz.SubStringEqualsIgnoreCase(4, "YY"));
	AssertFalse(sz.SubStringEqualsIgnoreCase(7, "y"));
	AssertFalse(sz.StartsWithIgnoreCase("HAPPY DAYS"));
	sz.Kill();

	sz.Init();
	AssertFalse(sz.SubStringEquals(0, "Hap"));
	AssertFalse(sz.SubStringEquals(1, "Hap"));

	AssertTrue(sz.SubStringEquals(0, ""));
	AssertFalse(sz.SubStringEquals(1, ""));
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCharsReplace(void)
{
	CChars sz;

	sz.Init("1");
	sz.Overwrite(0, "22");
	AssertString("2", sz.Text());
	sz.Kill();

	sz.Init("Hello\nWorld\nMy Name is Henry\n");
	sz.Replace("\n", "[ ]");
	AssertString("Hello[ ]World[ ]My Name is Henry[ ]", sz.Text());
	sz.Replace("[ ]", "X");
	AssertString("HelloXWorldXMy Name is HenryX", sz.Text());
	sz.Replace("X", "*");
	AssertString("Hello*World*My Name is Henry*", sz.Text());
	sz.Replace("*", NULL);
	AssertString("HelloWorldMy Name is Henry", sz.Text());
	sz.Kill();

	sz.Init("XXZybot");
	sz.Replace("XX", "^");
	AssertString("^Zybot", sz.Text());
	sz.Replace("t", NULL);
	AssertString("^Zybo", sz.Text());
	sz.Replace("^", NULL);
	AssertString("Zybo", sz.Text());
	sz.Kill();

	sz.Init("XXZybot");
	sz.Replace("XX", "^^^^");
	AssertString("^^^^Zybot", sz.Text());
	sz.Replace("^^^^Zybot", "In the Age of Chaos");
	AssertString("In the Age of Chaos", sz.Text());
	sz.Replace("In the Age of Chaos", "Short");
	AssertString("Short", sz.Text());
	sz.Kill();

	sz.Init("SXSXSX56");
	sz.Replace("SX", "x");
	AssertString("xxx56", sz.Text());
	sz.Kill();

	sz.Init("   56");
	sz.Replace(" ", "");
	AssertString("56", sz.Text());
	sz.Kill();

	sz.Init("XXXXXXHelloXXXXXXXXXWorldXXXXXX");
	sz.Replace("XXX", "-");
	AssertString("--Hello---World--", sz.Text());
	sz.Kill();

	sz.Init("XXXXXXHelloXXXXXXXXXWorldXXXXXX");
	sz.Replace("XXX", "-+*+-");
	AssertString("-+*+--+*+-Hello-+*+--+*+--+*+-World-+*+--+*+-", sz.Text());
	sz.Kill();

	sz.Init("XXXXXXHelloXXXXXXXXXWorldXXXXXX");
	sz.Replace("XXX", "");
	AssertString("HelloWorld", sz.Text());
	sz.Kill();

	sz.Init("XXXXXXHelloXXXXXXXXXWorldXXXXXX");
	sz.Replace("XXX", NULL);
	AssertString("HelloWorld", sz.Text());
	sz.Kill();

	sz.Init("Q2");
	sz.Replace("Q2", "Queue");
	AssertString("Queue", sz.Text());
	sz.Kill();

	sz.Init("Q2");
	sz.Replace("Q2", "q");
	AssertString("q", sz.Text());
	sz.Kill();

	sz.Init("Q2Q2");
	sz.Replace("Q2", "");
	AssertString("", sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCharsReplaceIntensive(void)
{
	CChars	sz;
	CChars	szExpected;

	CChars	szOriginal;
	CChars	szReplacement;
	size	uiCount;
	size	uiCountCount;
	size	uiLength;
	
	szOriginal.Init();
	szOriginal.Append('B', 35);

	for (uiLength = 0; uiLength < 7; uiLength++)
	{
		for (uiCountCount = 0; uiCountCount < 20; uiCountCount++)
		{
			szExpected.Init();
			sz.Init();

			szReplacement.Init();
			szReplacement.Append('A', uiLength * 5);

			if (uiCountCount % 2 == 0)
			{
				for (uiCount = 0; uiCount < uiCountCount / 2; uiCount++)
				{
					szExpected.Append(szReplacement);
					szExpected.Append("xx");
					sz.Append(szOriginal);
					sz.Append("xx");
				}
				if (szExpected.Length() > 2)
				{
					szExpected.RemoveFromEnd(2);
					sz.RemoveFromEnd(2);
				}
			}
			else
			{
				for (uiCount = 0; uiCount < uiCountCount / 2; uiCount++)
				{
					szExpected.Append(szReplacement);
					szExpected.Append("xx");
					sz.Append(szOriginal);
					sz.Append("xx");
				}
			}

			sz.Replace(szOriginal.Text(), szReplacement.Text());
			szReplacement.Kill();

			AssertString(szExpected.Text(), sz.Text());
			sz.Kill();
			szExpected.Kill();
		}
	}
	szOriginal.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCharsInsert(void)
{
	CChars sz;

	sz.Init("Hell World");
	sz.Insert(4, "1234");
	AssertString("Hell1234 World", sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCharsSplit(void)
{
	CChars			sz;
	CArrayChars		cStrings;
	CChars*			psz;
	CChars			sz2;

	cStrings.Init();
	sz.Init("A.B");
	sz.Split(&cStrings, '.');
	sz.Kill();
	AssertSize(2, cStrings.NumElements());
	AssertString("A", cStrings.Get(0)->Text());
	AssertString("B", cStrings.Get(1)->Text());
	cStrings.Kill();
	
	sz.Init("\
Turburust BaseLib is free software: you can redistribute it and/or modify\n\
it under the terms of the GNU Lesser General Public License as published by\n\
the Free Software Foundation, either version 3 of the License, or\n\
(at your option) any later version.");
	sz2.Init(sz);

	cStrings.Init();
	sz.SplitLines(&cStrings);
	sz.Kill();

	AssertSize(4, cStrings.NumElements());
	AssertString("Turburust BaseLib is free software: you can redistribute it and/or modify", cStrings.Get(0)->Text());
	AssertString("it under the terms of the GNU Lesser General Public License as published by", cStrings.Get(1)->Text());
	AssertString("the Free Software Foundation, either version 3 of the License, or", cStrings.Get(2)->Text());
	AssertString("(at your option) any later version.", cStrings.Get(3)->Text());
	cStrings.Kill();

	//noinspection KillPaths: Fake readies the killed array for the Split, as an Init would.
	cStrings.Fake();
	sz2.SplitLines(&cStrings);

	AssertSize(4, cStrings.NumElements());
	psz = cStrings.Get(0);
	AssertPointer(sz2.Text(), psz->Text());
	AssertSize(73, psz->Length());
	AssertBool(true, psz->Equals("Turburust BaseLib is free software: you can redistribute it and/or modify", 73));
	psz = cStrings.Get(1);
	AssertSize(75, psz->Length());
	AssertBool(true, psz->Equals("it under the terms of the GNU Lesser General Public License as published by", 75));
	psz = cStrings.Get(2);
	AssertSize(65, psz->Length());
	AssertBool(true, psz->Equals("the Free Software Foundation, either version 3 of the License, or", 65));
	psz = cStrings.Get(3);
	AssertSize(35, psz->Length());
	AssertBool(true, psz->Equals("(at your option) any later version.", 35));

	sz2.Kill();
	cStrings.Kill();

	sz.Init("\\Names\\Of\\Doom\\");
	cStrings.Init();
	sz.Split(&cStrings, '\\');
	sz.Kill();

	AssertSize(5, cStrings.NumElements());
	AssertString("", cStrings.Get(0)->Text());
	AssertString("Names", cStrings.Get(1)->Text());
	AssertString("Of", cStrings.Get(2)->Text());
	AssertString("Doom", cStrings.Get(3)->Text());
	AssertString("", cStrings.Get(4)->Text());
	cStrings.Kill();

	sz.Init("\\Names\\Of\\Doom\\");
	//noinspection KillPaths: Fake readies the killed array for the Split, as an Init would.
	cStrings.Fake();
	sz.Split(&cStrings, '\\');

	AssertSize(5, cStrings.NumElements());

	psz = cStrings.Get(0);
	AssertSize(0, psz->Length());
	psz = cStrings.Get(1);
	AssertSize(5, psz->Length());
	psz = cStrings.Get(2);
	AssertSize(2, psz->Length());
	psz = cStrings.Get(3);
	AssertSize(4, psz->Length());
	psz = cStrings.Get(4);
	AssertSize(0, psz->Length());

	cStrings.Kill();
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCharsMakeCPlusPlus(void)
{
	CChars sz;

	sz.Init("Hello World");
	sz.MakeCPlusPlus();
	AssertString("\"Hello World\"", sz.Text());
	sz.Kill();

	sz.Init("Hello World");
	sz.AppendNewLine();
	sz.Append("Goodbye");
	sz.MakeCPlusPlus();
	AssertString("\"Hello World\\n\"\n\"Goodbye\"", sz.Text());
	sz.Kill();

	sz.Init("Hello World");
	sz.AppendNewLine();
	sz.Append("Goodbye");
	sz.AppendNewLine();
	sz.MakeCPlusPlus();
	AssertString("\"Hello World\\n\"\n\"Goodbye\\n\"", sz.Text());
	sz.Kill();

	sz.Init("");
	sz.MakeCPlusPlus();
	AssertString("\"\"", sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCharsCopyEmptyString(void)
{
	CChars sz1;
	CChars sz2;

	sz1.Init();
	AssertTrue(sz1.Empty());
	AssertPointer(gszEmptyString, sz1.Text());
	
	sz2.Init();
	sz1.Append(sz2);
	AssertPointer(gszEmptyString, sz1.Text());
	AssertString("", sz1.Text());

	sz1.Append("Hello");
	AssertString("Hello", sz1.Text());
	
	sz2.Append(sz1);
	AssertString("Hello", sz2.Text());

	sz1.Kill();
	sz2.Kill();

	sz2.Init();
	sz1.Init("");
	AssertPointer(gszEmptyString, sz1.Text());
	sz1.Kill();

	sz1.Init(' ', 0);
	AssertPointer(gszEmptyString, sz1.Text());
	sz1.Kill();

	sz1.Init(sz2);
	AssertPointer(gszEmptyString, sz1.Text());
	sz1.Kill();

	sz1.Init(&sz2);
	AssertPointer(gszEmptyString, sz1.Text());
	sz1.Kill();

	sz1.Init((char*)NULL);
	AssertPointer(gszEmptyString, sz1.Text());
	sz1.Kill();

	sz1.Init("Star", 4);
	AssertPointer(gszEmptyString, sz1.Text());
	sz1.Kill();

	sz1.Init("Star");
	AssertString("Star", sz1.Text());
	sz1.Kill();

	sz2.Kill();
	sz2.Init("Star");

	sz1.Init(sz2, 1, 3);
	AssertString("ta", sz1.Text());
	sz1.Kill();

	sz1.Init(sz2, 4, 4);
	AssertPointer(gszEmptyString, sz1.Text());
	sz1.Kill();

	sz1.Init("Star", 1, 3);
	AssertString("ta", sz1.Text());
	sz1.Kill();

	sz1.Init(' ', 2);
	AssertString("  ", sz1.Text());
	sz1.Kill();

	sz1.InitList((char*)NULL);
	AssertPointer(gszEmptyString, sz1.Text());
	sz1.Kill();

	sz1.InitList("Nova", NULL);
	AssertString("Nova", sz1.Text());
	sz1.Kill();

	sz1.InitList((CChars*)NULL);
	AssertPointer(gszEmptyString, sz1.Text());
	sz1.Kill();

	sz1.InitList(&sz2, NULL);
	AssertString("Star", sz1.Text());
	sz1.Kill();
	sz2.Kill();

	sz1.InitLength(0);
	AssertPointer(gszEmptyString, sz1.Text());
	sz1.Kill();

	sz1.InitLength(1);
	sz1.SetChar(0, 'A');
	AssertString("A", sz1.Text());
	sz1.Kill();

	sz1.InitData2("X", 0);
	AssertPointer(gszEmptyString, sz1.Text());
	sz1.Kill();

	sz1.InitData2(NULL, 1);
	AssertPointer(gszEmptyString, sz1.Text());
	sz1.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCharsInsertOutOfBounds(void)
{
	CChars sz1;
	CChars sz2;

	sz1.Init("It's Life");
	sz1.Insert(4, " My");
	AssertString("It's My Life", sz1.Text());

	sz1.Insert(12, '.');
	AssertString("It's My Life.", sz1.Text());

	sz2.Init("!!");

	sz1.Insert(14, &sz2);
	AssertString("It's My Life.", sz1.Text());

	sz1.Kill();
	sz2.Kill();

	sz1.Init();
	sz1.Insert(1, 'C');
	AssertPointer(gszEmptyString, sz1.Text());

	sz1.Insert(0, 'C');
	AssertString("C", sz1.Text());

	sz1.Insert(2, 'a');
	AssertString("C", sz1.Text());

	sz1.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCharsLeftAlign(void)
{
	CChars sz1;

	sz1.Init();
	sz1.LeftAlign("ABC", ' ', 6);
	AssertString("ABC   ", sz1.Text());
	sz1.Kill();

	sz1.Init();
	sz1.LeftAlign("ABC", ' ', 2);
	AssertString("AB", sz1.Text());
	sz1.Kill();

	sz1.Init();
	sz1.LeftAlign("ABC", ' ', 0);
	AssertPointer(gszEmptyString, sz1.Text());
	sz1.Kill();

	sz1.Init();
	sz1.LeftAlign("", ' ', 0);
	AssertPointer(gszEmptyString, sz1.Text());
	sz1.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An array's texts joined: with one separator, and with another before
// the last ("a, b and c"); none, one and two texts.
//
//////////////////////////////////////////////////////////////////////////
void TestCharsJoin(void)
{
	CArrayChars		asz;
	CChars			sz;

	asz.Init();
	sz.Init("[");
	asz.Join(&sz, ", ", " and ");
	AssertString("[", sz.Text());

	asz.Add("a");
	asz.Join(&sz, ", ", " and ");
	AssertString("[a", sz.Text());

	asz.Add("b");
	sz.Set("");
	asz.Join(&sz, ", ", " and ");
	AssertString("a and b", sz.Text());

	asz.Add("c");
	asz.Add("d");
	sz.Set("");
	asz.Join(&sz, ", ", " and ");
	AssertString("a, b, c and d", sz.Text());

	sz.Set("");
	asz.Join(&sz, "::");
	AssertString("a::b::c::d", sz.Text());

	sz.Kill();
	asz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A text found in an array whatever its case, the first from a start;
// and what Contains and GetIndex, which mind the case, say instead.
//
//////////////////////////////////////////////////////////////////////////
void TestCharsFindIgnoreCase(void)
{
	CArrayChars		asz;

	asz.Init();
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, asz.GetIndexIgnoreCase("a"));
	AssertFalse(asz.ContainsIgnoreCase("a"));

	asz.Add("Main.cpp");
	asz.Add("Util.H");
	asz.Add("util.h");
	AssertSize(1, asz.GetIndexIgnoreCase("UTIL.h"));
	AssertSize(2, asz.GetIndexIgnoreCase("UTIL.h", 2));
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, asz.GetIndexIgnoreCase("main.cpp", 1));
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, asz.GetIndexIgnoreCase("Util.H", 3));
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, asz.GetIndexIgnoreCase("Util"));
	AssertTrue(asz.ContainsIgnoreCase("MAIN.CPP"));
	AssertFalse(asz.Contains("MAIN.CPP"));
	AssertFalse(asz.ContainsIgnoreCase("Main.cp"));
	AssertSize(2, asz.GetIndex("util.h"));

	asz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCharsAppendHex(void)
{
	CChars	sz;

	sz.Init();
	sz.AppendHex(0);
	AssertString("0", sz.Text());
	sz.Clear();
	sz.AppendHex(0x1AB);
	AssertString("1AB", sz.Text());
	sz.Clear();
	sz.AppendHexLower(0x1AB);
	AssertString("1ab", sz.Text());
	sz.Clear();
	sz.Append('$')->AppendHex(0x1AB, 6)->Append(',');
	AssertString("$0001AB,", sz.Text());
	sz.Clear();
	sz.AppendHexLower(0xC0DE, 2);
	AssertString("c0de", sz.Text());
	sz.Clear();
	sz.AppendHex(0, 4);
	AssertString("0000", sz.Text());
	sz.Clear();
	sz.AppendHex(7, 0);
	AssertString("7", sz.Text());
	sz.Clear();
	sz.AppendHex(0xFEDCBA9876543210ULL);
	AssertString("FEDCBA9876543210", sz.Text());
	sz.Clear();
	sz.AppendHexLower(0xFEDCBA9876543210ULL, 16);
	AssertString("fedcba9876543210", sz.Text());
	sz.Clear();
	sz.AppendHex(0x9F, 20);
	AssertString("0000000000000000009F", sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCharsRightAlign(void)
{
	CChars sz1;

	sz1.Init();
	sz1.RightAlign("ABC", ' ', 6);
	AssertString("   ABC", sz1.Text());
	sz1.Kill();

	sz1.Init();
	sz1.RightAlign("ABC", ' ', 2);
	AssertString("AB", sz1.Text());
	sz1.Kill();

	sz1.Init();
	sz1.RightAlign("ABC", ' ', 0);
	AssertPointer(gszEmptyString, sz1.Text());
	sz1.Kill();

	sz1.Init();
	sz1.RightAlign("", ' ', 0);
	AssertPointer(gszEmptyString, sz1.Text());
	sz1.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCharsRemoveOutOfBounds(void)
{
	CChars sz1;

	sz1.Init();
	sz1.Remove(1, 2);
	AssertPointer(gszEmptyString, sz1.Text());
	sz1.Kill();

	sz1.Init("Mack");
	sz1.Remove(0, 3);
	AssertString("k", sz1.Text());
	sz1.Kill();

	sz1.Init("Mack");
	sz1.Remove(0, 4);
	AssertPointer(gszEmptyString, sz1.Text());
	sz1.Kill();

	sz1.Init("Mack");
	sz1.Remove(0, 2);
	AssertString("ck", sz1.Text());
	sz1.Kill();

	sz1.Init("Mack");
	sz1.Remove(2, 5);
	AssertString("Ma", sz1.Text());
	sz1.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCharsRemoveEnd(void)
{
	CChars sz1;

	sz1.Init();
	sz1.RemoveFromEnd(2);
	AssertPointer(gszEmptyString, sz1.Text());
	sz1.Kill();

	sz1.Init("Mack");
	sz1.RemoveFromEnd(1);
	AssertString("Mac", sz1.Text());

	sz1.RemoveFromEnd(3);
	AssertPointer(gszEmptyString, sz1.Text());
	sz1.Kill();

	sz1.Init();
	sz1.RemoveEnd(2);
	AssertPointer(gszEmptyString, sz1.Text());
	sz1.Kill();

	sz1.Init("Mack");
	sz1.RemoveEnd(3);
	AssertString("Mac", sz1.Text());

	sz1.RemoveEnd(0);
	AssertPointer(gszEmptyString, sz1.Text());
	sz1.Kill();

	sz1.Init("Mack");
	sz1.RemoveEnd(0);
	AssertPointer(gszEmptyString, sz1.Text());
	sz1.Kill();

	sz1.Init("Mack");
	sz1.RemoveFromEnd(5);
	AssertPointer(gszEmptyString, sz1.Text());
	sz1.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCharsRemoveCharacter(void)
{
	CChars sz1;

	sz1.Init();
	sz1.RemoveCharacter(0);
	AssertPointer(gszEmptyString, sz1.Text());
	sz1.RemoveCharacter(1);
	AssertPointer(gszEmptyString, sz1.Text());
	sz1.Kill();


	sz1.Init("Goblins");
	sz1.RemoveCharacter(0);
	AssertString("oblins", sz1.Text());
	sz1.RemoveCharacter(1);
	AssertString("olins", sz1.Text());
	sz1.RemoveCharacter(5);
	AssertString("olins", sz1.Text());
	sz1.RemoveCharacter(4);
	AssertString("olin", sz1.Text());
	sz1.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCharsFindOutOfBounds(void)
{
	CChars	sz1;
	size	iPos;

	sz1.Init("ABCDE");
	iPos = sz1.Find('C');
	AssertSize(2, iPos);

	iPos = sz1.Find(3, 'C');
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, iPos);

	iPos = sz1.Find(5, 'C');
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, iPos);

	iPos = sz1.Find(6, 'C');
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, iPos);
	sz1.Kill();

	sz1.Init();
	iPos = sz1.Find('C');
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, iPos);
	sz1.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCharsFindFromEndOutOfBounds(void)
{
	CChars	sz1;
	size	iPos;

	sz1.Init("ABCDE");
	iPos = sz1.FindFromEnd('C');
	AssertSize(2, iPos);

	iPos = sz1.FindFromEnd(1, 'C');
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, iPos);

	iPos = sz1.FindFromEnd(0, 'C');
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, iPos);

	iPos = sz1.FindFromEnd(6, 'C');
	AssertSize(2, iPos);
	sz1.Kill();

	sz1.Init();
	iPos = sz1.FindFromEnd('C');
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, iPos);
	sz1.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCharsSetLength(void)
{
	CChars	sz1;

	sz1.Init();
	sz1.SetLength(0);
	AssertPointer(gszEmptyString, sz1.Text());

	sz1.SetLength(1);
	sz1.SetChar(0, 'A');
	AssertString("A", sz1.Text());

	sz1.SetLength(0);
	AssertPointer(gszEmptyString, sz1.Text());
	sz1.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCharsStripWhitespace(void)
{
	CChars	sz1;

	sz1.Init();
	sz1.StripWhitespace();
	AssertPointer(gszEmptyString, sz1.Text());

	sz1.Append("  Bork\t");
	sz1.StripWhitespace();
	AssertString("Bork", sz1.Text());

	sz1.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCharsReadAndWrite(void)
{
	CChars			sz;
	CMemoryFile*	pcMemoryFile;
	CFileBasic		cFile;
	CChars			szInput;

	MemoryInit();

	pcMemoryFile = MemoryFile();
	cFile.Init(pcMemoryFile);
	cFile.Open(EFM_ReadWrite_Create);

	sz.Init("Controller");
	sz.WriteString(&cFile);
	sz.Kill();

	cFile.Close();
	
	cFile.Open(EFM_Read);
	szInput.ReadString(&cFile);
	cFile.Close();
	cFile.Kill();

	AssertString("Controller", szInput.Text());

	szInput.Kill();


	pcMemoryFile = MemoryFile();
	cFile.Init(pcMemoryFile);
	cFile.Open(EFM_ReadWrite_Create);

	sz.Init();
	AssertPointer(gszEmptyString, sz.Text());
	sz.WriteString(&cFile);
	sz.Kill();

	cFile.Close();

	cFile.Open(EFM_Read);
	szInput.ReadString(&cFile);
	cFile.Close();
	cFile.Kill();

	AssertString("", szInput.Text());
	AssertPointer(gszEmptyString, sz.Text());

	szInput.Kill();

	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
// CLargeChars is CChars counted with lsize; it appends natural strings.
//
//////////////////////////////////////////////////////////////////////////
void TestCharsLarge(void)
{
	CLargeChars		szLarge;
	CChars			szNatural;

	szLarge.Init("Hello");
	szNatural.Init(" World");
	szLarge.Append(&szNatural);
	szLarge.Append(szNatural);
	AssertString("Hello World World", szLarge.Text());
	AssertSize(17, szLarge.Length());
	AssertSize(6, szLarge.Find("World"));

	szLarge.Append('.', 70000);
	AssertLSize(70017, szLarge.Length());
	AssertChar('.', szLarge.GetChar(70016));
	AssertTrue(szLarge.EndsWith("..."));

	szLarge.Reverse();
	AssertLSize(70017, szLarge.Length());
	AssertTrue(szLarge.EndsWith("dlroW dlroW olleH"));
	AssertChar('.', szLarge.GetChar(0));
	AssertChar('\0', szLarge.Text()[70017]);

	szNatural.Clear();
	szNatural.Append("abc");
	szNatural.Reverse();
	AssertString("cba", szNatural.Text());
	szNatural.Clear();
	szNatural.Reverse();
	AssertString("", szNatural.Text());

	szNatural.Kill();
	szLarge.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An array of strings written and read back, an empty string and an
// empty array among them; a file cut short reads as false.
//
//////////////////////////////////////////////////////////////////////////
void TestCharsArrayReadAndWrite(void)
{
	CArrayChars		asz;
	CArrayChars		aszEmpty;
	CArrayChars		aszInput;
	CMemoryFile*	pcMemoryFile;
	CFileBasic		cFile;

	MemoryInit();

	asz.Init();
	asz.Add("CBase");
	asz.Add("");
	asz.Add("CBaseOfBase");
	aszEmpty.Init();

	pcMemoryFile = MemoryFile();
	cFile.Init(pcMemoryFile);
	cFile.Open(EFM_ReadWrite_Create);
	AssertTrue(asz.Write(&cFile));
	AssertTrue(aszEmpty.Write(&cFile));
	cFile.Close();

	cFile.Open(EFM_Read);
	aszInput.Init();
	AssertTrue(aszInput.Read(&cFile));
	AssertSize(3, aszInput.NumElements());
	AssertTrue(asz.Equals(&aszInput));
	aszInput.Kill();
	aszInput.Init();
	AssertTrue(aszInput.Read(&cFile));
	AssertSize(0, aszInput.NumElements());
	aszInput.Kill();

	//Nothing left to read.
	aszInput.Init();
	AssertFalse(aszInput.Read(&cFile));
	AssertSize(0, aszInput.NumElements());
	aszInput.Kill();
	cFile.Close();
	cFile.Kill();

	aszEmpty.Kill();
	asz.Kill();

	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
// What fits of the text and its zero, and nothing after the buffer.
//
//////////////////////////////////////////////////////////////////////////
void TestCharsCopyIntoBuffer(void)
{
	CChars	sz;
	char	szBuffer[12];
	size	i;

	sz.Init("abcdefgh");
	for (i = 1; i <= 10; i++)
	{
		memset(szBuffer, '#', 12);
		AssertPointer(szBuffer, sz.CopyIntoBuffer(szBuffer, i));
		AssertSize((i <= 8) ? i - 1 : 8, strlen(szBuffer));
		AssertInt(0, strncmp("abcdefgh", szBuffer, strlen(szBuffer)));
		AssertChar('#', szBuffer[i]);
	}
	memset(szBuffer, '#', 12);
	sz.CopyIntoBuffer(szBuffer, 0);
	AssertChar('#', szBuffer[0]);
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A carriage return on its own ends a line, as a line feed does and as the two do.
//
//////////////////////////////////////////////////////////////////////////
void TestCharsPassifyNewlines(void)
{
	CChars			sz;
	const char*		aszText[] = { "a\r\nb\r\n", "a\nb\n", "a\nb\n", "a\nb\n", "a\rb\rc", "a\nb\nc", "a\r", "a\n", "\r\rb\r\nc\nd\re", "\n\nb\nc\nd\ne", "a\r\r\nb", "a\nb", "", "" };
	size			i;

	for (i = 0; i < sizeof(aszText) / sizeof(const char*); i += 2)
	{
		sz.Init(aszText[i]);
		sz.PassifyNewlines();
		AssertString(aszText[i + 1], sz.Text());
		AssertSize(strlen(aszText[i + 1]), sz.Length());
		sz.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCharsAppendDataLineFeed(void)
{
	CChars	sz;

	sz.Init();
	sz.AppendData("a\nb\r\n", 5, 80);
	AssertString("a\\n, b 0x0d, 0x0a", sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What a string literal can't hold as it is, is escaped.
//
//////////////////////////////////////////////////////////////////////////
void TestCharsMakeCPlusPlusEscapes(void)
{
	CChars	sz;

	sz.Init("a \"b\" \\n\t\r\n\x01" "2\x7F");
	sz.MakeCPlusPlus();
	AssertString("\"a \\\"b\\\" \\\\n\\t\\r\\n\"\n\"\\0012\\177\"", sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The strings of a faked list point into the text that was split.
//
//////////////////////////////////////////////////////////////////////////
void TestCharsSplitFaked(void)
{
	CArrayChars		asz;
	const char*		szText = "one,,a part long enough to have been allocated,end";

	asz.Fake();
	AssertTrue(asz.Split(szText, ','));
	AssertSize(4, asz.NumElements());
	AssertPointer(szText, asz.Get((size)0)->Text());
	AssertSize(3, asz.Get((size)0)->Length());
	AssertSize(0, asz.Get((size)1)->Length());
	AssertPointer(&szText[5], asz.Get((size)2)->Text());
	AssertSize(41, asz.Get((size)2)->Length());
	AssertTrue(asz.Get((size)3)->Equals("end"));
	AssertFalse(asz.Split("", ','));
	AssertFalse(asz.Split(NULL, ','));
	AssertSize(4, asz.NumElements());
	asz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A copy of a part of a text ends where the part does.
//
//////////////////////////////////////////////////////////////////////////
void TestCharsCopyFakePart(void)
{
	CChars	szPart;
	CChars	sz;
	CChars	szSecond;

	szPart.Fake("World", 0, 3);
	sz.Init(&szPart);
	AssertString("Wor", sz.Text());
	AssertSize(3, sz.Length());
	szSecond.Init(szPart);
	AssertString("Wor", szSecond.Text());
	szSecond.Kill();
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A faked list has no order InsertIntoSorted could keep: like AddIfUnique it
// adds nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestCharsInsertIntoSortedFaked(void)
{
	CArrayChars		aszFaked;
	CChars			szB;
	char			szText[] = "bb,aa";

	aszFaked.Fake();
	aszFaked.Add("cc");
	szB.Init("bb");
	AssertNull(aszFaked.InsertIntoSorted(&szB));
	AssertNull(aszFaked.InsertIntoSorted(szText, &szText[1]));
	AssertSize(1, aszFaked.NumElements());
	AssertString("bb,aa", szText);
	szB.Kill();
	aszFaked.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCharsInsertCount(void)
{
	CChars	sz;

	sz.Init();
	sz.Insert(0, 'a', 3);
	AssertString("aaa", sz.Text());
	sz.Insert(1, 'b', 2);
	AssertString("abbaa", sz.Text());
	sz.Insert(5, 'c', 1);
	AssertString("abbaac", sz.Text());
	sz.Insert(7, 'd', 1);
	sz.Insert(0, 'd', 0);
	AssertString("abbaac", sz.Text());
	AssertSize(6, sz.Length());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A text with more characters than the string can count leaves it as it was.
//
//////////////////////////////////////////////////////////////////////////
//noinspection TestWithoutAssert: only the W65C816's size is small enough for a text to pass.
void TestCharsAppendTooLong(void)
{
#ifdef __W65C816__
	CChars	sz;
	char*	szLong;

	szLong = (char*)malloc((lsize)70001);
	memset(szLong, 'x', 32000);
	memset(&szLong[32000], 'x', 32000);
	memset(&szLong[64000], 'x', 6000);
	szLong[70000] = '\0';
	sz.Init("abc");
	sz.Append(szLong);
	AssertString("abc", sz.Text());
	sz.Kill();
	free(szLong);
#endif // __W65C816__
}


//////////////////////////////////////////////////////////////////////////
//
// A borrowed text is never written over, not by one as long as it either.
//
//////////////////////////////////////////////////////////////////////////
void TestCharsSetBorrowed(void)
{
	CChars	sz;
	char	szBuffer[] = "Hello";

	sz.Fake(szBuffer);
	sz.Set("World");
	AssertString("Hello", szBuffer);
	AssertString("Hello", sz.Text());
	sz.Set("Worlds");
	AssertString("Hello", sz.Text());
	sz.Set("Hi");
	AssertString("Hello", sz.Text());
	AssertSize(5, sz.Length());
	AssertString("Hello", szBuffer);
	sz.Set("");
	AssertSize(0, sz.Length());
	AssertString("Hello", szBuffer);
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Set from part of a text has that part and an end of its own, as Init has.
//
//////////////////////////////////////////////////////////////////////////
void TestCharsSetFakePart(void)
{
	CChars	szPart;
	CChars	sz;

	szPart.Fake("Hello world", 0, 3);
	sz.Init("Something");
	sz.Set(szPart);
	AssertString("Hel", sz.Text());
	AssertSize(3, sz.Length());
	sz.Set("Something");
	sz.Set(&szPart);
	AssertString("Hel", sz.Text());
	sz.Kill();
	szPart.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An empty text is a column of padding, whichever form it is given in.
//
//////////////////////////////////////////////////////////////////////////
void TestCharsAlignEmpty(void)
{
	CChars	sz;
	CChars	szEmpty;

	szEmpty.Init();
	sz.Init("[");
	sz.LeftAlign("", '.', 4);
	sz.Append('|');
	sz.LeftAlign(szEmpty, '.', 4);
	sz.Append('|');
	sz.RightAlign("", '.', 4);
	sz.Append('|');
	sz.RightAlign(szEmpty, '.', 4);
	sz.Append(']');
	AssertString("[....|....|....|....]", sz.Text());
	sz.Kill();
	szEmpty.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// All 32 digits of a number with its top bit set.
//
//////////////////////////////////////////////////////////////////////////
void TestCharsAppendBase2(void)
{
	CChars	sz;

	sz.Init();
	sz.Append((uint32)0x80000001, 2);
	AssertString("10000000000000000000000000000001", sz.Text());
	sz.Clear();
	sz.Append((int32)-2, 2);
	AssertString("11111111111111111111111111111110", sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A text inserted at the end is added; past it, it is not.
//
//////////////////////////////////////////////////////////////////////////
void TestCharsInsertTextPastEnd(void)
{
	CChars	sz;
	CChars	szInsert;

	szInsert.Init("xy");
	sz.Init("Hello");
	sz.Insert(6, "xy");
	sz.Insert(6, &szInsert);
	sz.Insert(7, "xy");
	AssertSize(5, sz.Length());
	AssertString("Hello", sz.Text());
	sz.Insert(5, "xy");
	sz.Insert(7, &szInsert);
	AssertString("Helloxyxy", sz.Text());
	sz.Kill();

	sz.Init();
	sz.Insert(1, "xy");
	AssertString("", sz.Text());
	sz.Insert(0, "xy");
	AssertString("xy", sz.Text());
	sz.Kill();
	szInsert.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A borrowed string, whole or part of a text, is written so that it can be read back.
//
//////////////////////////////////////////////////////////////////////////
void TestCharsWriteBorrowed(void)
{
	CChars		sz;
	CChars		szIn;
	CFileBasic	cFile;

	MemoryInit();
	cFile.Init(MemoryFile());
	cFile.Open(EFM_ReadWrite_Create);
	sz.Fake("Hello world");
	AssertTrue(sz.WriteString(&cFile));
	sz.Kill();
	sz.Fake("Hello world", 6, 8);
	AssertTrue(sz.WriteString(&cFile));
	sz.Kill();

	cFile.Seek(0);
	AssertTrue(szIn.ReadString(&cFile));
	AssertString("Hello world", szIn.Text());
	szIn.Kill();
	AssertTrue(szIn.ReadString(&cFile));
	AssertString("wo", szIn.Text());
	szIn.Kill();
	cFile.Close();
	cFile.Kill();
	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each character is paired with the first equal one not taken, whatever its value.
//
//////////////////////////////////////////////////////////////////////////
void TestCharsDifference(void)
{
	CChars		szNew;
	CChars		szOld;
	CArrayInt	aiNewToOld;
	CArrayInt	aiOldToNew;

	aiNewToOld.Init();
	aiOldToNew.Init();
	szOld.Init("ab\1a");
	szNew.Init("a\1\1ax");
	szNew.Difference(&aiNewToOld, &aiOldToNew, szOld);
	AssertSize(5, aiNewToOld.NumElements());
	AssertInt(0, aiNewToOld.GetValue(0));
	AssertInt(2, aiNewToOld.GetValue(1));
	AssertInt(-1, aiNewToOld.GetValue(2));
	AssertInt(3, aiNewToOld.GetValue(3));
	AssertInt(-1, aiNewToOld.GetValue(4));
	AssertSize(4, aiOldToNew.NumElements());
	AssertInt(0, aiOldToNew.GetValue(0));
	AssertInt(-1, aiOldToNew.GetValue(1));
	AssertInt(1, aiOldToNew.GetValue(2));
	AssertInt(3, aiOldToNew.GetValue(3));
	szNew.Kill();
	szOld.Kill();
	aiOldToNew.Kill();
	aiNewToOld.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Ignoring case doesn't change the answer for a text with no letters.
//
//////////////////////////////////////////////////////////////////////////
void TestCharsEmptyWithin(void)
{
	CChars	sz;

	sz.Init("Hello");
	AssertTrue(sz.Contains(""));
	AssertTrue(sz.ContainsIgnoreCase(""));
	AssertTrue(sz.EndsWith(""));
	AssertTrue(sz.EndsWithIgnoreCase(""));
	AssertTrue(sz.StartsWith(""));
	AssertTrue(sz.StartsWithIgnoreCase(""));
	AssertFalse(sz.EndsWith((const char*)NULL));
	AssertFalse(sz.ContainsIgnoreCase("x"));
	sz.Clear();
	AssertTrue(sz.ContainsIgnoreCase(""));
	AssertTrue(sz.EndsWith(""));
	AssertFalse(sz.ContainsIgnoreCase("x"));
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many characters a CChars made from a text of uiLength holds: none if
// they are more than a size counts.
//
//////////////////////////////////////////////////////////////////////////
size CharsThatFit(lsize uiLength)
{
	return (uiLength < MAX_SIZE) ? (size)uiLength : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A text with more characters than the string can count is taken as empty.
//
//////////////////////////////////////////////////////////////////////////
void TestCharsSetTooLong(void)
{
	CChars	sz;
	char*	szLong;

	szLong = (char*)malloc32(70001);
	memset32(szLong, 'x', 70000);
	szLong[70000] = '\0';

	sz.Init("abc");
	sz.Set(szLong);
	AssertSize(CharsThatFit(70000), sz.Length());
	AssertChar(0, sz.Text()[sz.Length()]);
	sz.Kill();

	sz.Init(szLong);
	AssertSize(CharsThatFit(70000), sz.Length());
	AssertChar(0, sz.Text()[sz.Length()]);
	sz.Kill();
	free(szLong);
}


//////////////////////////////////////////////////////////////////////////
//
// A replacement that would make the text longer than the string can count
// changes nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestCharsReplaceTooLong(void)
{
	CChars	sz;
	bool	bFits;

	bFits = CharsThatFit(100000) != 0;
	sz.Init('a', 20000);
	AssertSize(bFits ? 20000 : 0, sz.Replace("a", "aaaaa"));
	AssertSize(bFits ? 100000 : 20000, sz.Length());
	AssertChar('a', sz.Text()[19999]);
	AssertChar(0, sz.Text()[sz.Length()]);
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A large string's part longer than a CChars holds is empty, and all of a
// large string is copied into a buffer.
//
//////////////////////////////////////////////////////////////////////////
void TestCharsLargeSplitAndCopy(void)
{
	CLargeChars	szLarge;
	CArrayChars	aszParts;
	char*		szBuffer;

	szLarge.Init('x', 70000);
	szLarge.Append(",end");

	aszParts.Init();
	szLarge.Split(&aszParts, ',');
	AssertSize(2, aszParts.NumElements());
	AssertSize(CharsThatFit(70000), aszParts.Get(0)->Length());
	AssertString("end", aszParts.Get(1)->Text());
	aszParts.Kill();

	szBuffer = (char*)malloc32(70005);
	memset32(szBuffer, '-', 70005);
	szLarge.CopyIntoBuffer(szBuffer, ARRAY_LARGE_ELEMENT_NOT_FOUND);
	AssertString(",end", &szBuffer[70000]);
	free(szBuffer);
	szLarge.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestChars(void)
{
	BeginTests();

	TestCharsSubStringEquals();
	TestCharsReplace();
	TestCharsInsert();
	TestCharsSplit();
	TestCharsMakeCPlusPlus();
	TestCharsCopyEmptyString();
	TestCharsInsertOutOfBounds();
	TestCharsLeftAlign();
	TestCharsRightAlign();
	TestCharsJoin();
	TestCharsFindIgnoreCase();
	TestCharsAppendHex();
	TestCharsRemoveOutOfBounds();
	TestCharsRemoveEnd();
	TestCharsRemoveCharacter();
	TestCharsFindOutOfBounds();
	TestCharsFindFromEndOutOfBounds();
	TestCharsSetLength();
	TestCharsStripWhitespace();
	TestCharsReadAndWrite();
	TestCharsArrayReadAndWrite();
	TestCharsReplaceIntensive();
	TestCharsLarge();
	TestCharsCopyIntoBuffer();
	TestCharsPassifyNewlines();
	TestCharsAppendDataLineFeed();
	TestCharsMakeCPlusPlusEscapes();
	TestCharsSplitFaked();
	TestCharsInsertIntoSortedFaked();
	
	TestCharsCopyFakePart();
	TestCharsInsertCount();
	TestCharsAppendTooLong();
	TestCharsSetBorrowed();
	TestCharsSetFakePart();
	TestCharsAlignEmpty();
	TestCharsAppendBase2();
	TestCharsInsertTextPastEnd();
	TestCharsWriteBorrowed();
	TestCharsDifference();
	TestCharsEmptyWithin();
	TestCharsSetTooLong();
	TestCharsReplaceTooLong();
	TestCharsLargeSplitAndCopy();

	TestStatistics();
}

