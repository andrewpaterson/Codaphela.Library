#include "TestLib/Assert.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/Logger.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/XMLFile.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestXMLFileRead(void)
{
	CXMLFile	cXMLFile;
	CChars		szDoc;
	size		iLine;
	char		szExpected[] = "<InputDevices>\n\
  This is text &lt; and doom stuff\n\
  <RootInSecond>\n\
    Hello\n\
  </RootInSecond>\n\
  Sweet &gt; other stuff\n\
  <ThirdsRoot>\n\
    World\n\
  </ThirdsRoot>\n\
  <Impact>Genesis Evangelion</Impact>\n\
</InputDevices>\n";
	CMarkupTag* pcTag;
	CMarkupTag* pcSecondTag;
	CMarkupTag* pcThirdTag;
	CChars		szText;

	cXMLFile.Init();
	cXMLFile.Read("FirstExpected.xml", ".");

	szDoc.Init();
	iLine = cXMLFile.mcMarkup.mpcDoc->Print(&szDoc);
	AssertSize(11, iLine);
	AssertString(szExpected, szDoc.Text());
	szDoc.Kill();

	pcTag = cXMLFile.mcMarkup.mpcDoc->GetRootTag();
	pcSecondTag = pcTag->GetTag("RootInSecond");
	AssertNotNull(pcSecondTag);
	szText.Init();
	pcSecondTag->GetText(&szText);
	szText.StripWhitespace(true);
	AssertString("Hello", szText.Text());
	szText.Kill();

	pcTag = cXMLFile.mcMarkup.mpcDoc->GetRootTag();
	pcThirdTag = pcTag->GetTag("ThirdsRoot");
	AssertNotNull(pcThirdTag);
	szText.Init();
	pcThirdTag->GetText(&szText);
	szText.StripWhitespace(true);
	AssertString("World", szText.Text());
	szText.Kill();

	cXMLFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestXMLFileReadExternalReference(void)
{
	CXMLFile	cXMLFile;
	CChars		szDoc;
	size		iLine;
	char		szExpected[] = "<InputDevices>\n\
  This is text &gt; and doom stuff\n\
  <RootInSecond>\n\
    Hello\n\
  </RootInSecond>\n\
  Sweet &lt; other stuff\n\
  <ThirdsRoot>\n\
    World\n\
  </ThirdsRoot>\n\
  <Impact>Genesis Evangelion</Impact>\n\
</InputDevices>\n";
	CMarkupTag*	pcTag;
	CMarkupTag*	pcSecondTag;
	CMarkupTag*	pcThirdTag;
	CChars		szText;

	cXMLFile.Init();
	cXMLFile.Read("First.xml", ".");

	szDoc.Init();
	iLine = cXMLFile.mcMarkup.mpcDoc->Print(&szDoc);
	AssertSize(11, iLine);
	AssertString(szExpected, szDoc.Text());
	szDoc.Kill();

	pcTag = cXMLFile.mcMarkup.mpcDoc->GetRootTag();
	pcSecondTag = pcTag->GetTag("RootInSecond");
	AssertNotNull(pcSecondTag);
	szText.Init();
	pcSecondTag->GetText(&szText);
	szText.StripWhitespace(true);
	AssertString("Hello", szText.Text());
	szText.Kill();

	pcTag = cXMLFile.mcMarkup.mpcDoc->GetRootTag();
	pcThirdTag = pcTag->GetTag("ThirdsRoot");
	AssertNotNull(pcThirdTag);
	szText.Init();
	pcThirdTag->GetText(&szText);
	szText.StripWhitespace(true);
	AssertString("World", szText.Text());
	szText.Kill();

	cXMLFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestXMLFileRepeatedExternalTags(void)
{
	CXMLFile		cXMLFile;
	CChars			szDoc;
	size			iLine;
	char			szExpected[] = "<Root>\n\
  <ExtTag>\n\
    <SubTag>Look at me!  I&apos;m going to be an elite pilot.</SubTag>\n\
    <SubTag>Also *very* messed up.</SubTag>\n\
  </ExtTag>\n\
  <ExtTag>\n\
    <SubTag>Look at me!  I&apos;m going to be an elite pilot.</SubTag>\n\
    <SubTag>Also *very* messed up.</SubTag>\n\
  </ExtTag>\n\
  <ExtTag>\n\
    <SubTag>Look at me!  I&apos;m going to be an elite pilot.</SubTag>\n\
    <SubTag>Also *very* messed up.</SubTag>\n\
  </ExtTag>\n\
  <ExtTag>\n\
    <SubTag>Look at me!  I&apos;m going to be an elite pilot.</SubTag>\n\
    <SubTag>Also *very* messed up.</SubTag>\n\
  </ExtTag>\n\
</Root>\n";
	CMarkupTag*		pcRoot;
	size			iCount;
	CMarkupTag*		pcExtTag;
	CMarkupTag*		pcSubTag1;
	CMarkupTag*		pcSubTag2;
	CMarkupTag*		pcSubTag3;
	CChars			szText;
	STagIterator	sIter;

	cXMLFile.Init();
	cXMLFile.Read("File.xml", ".");

	szDoc.Init();
	iLine = cXMLFile.mcMarkup.mpcDoc->Print(&szDoc);
	AssertSize(18, iLine);
	AssertString(szExpected, szDoc.Text());
	szDoc.Kill();

	pcRoot = cXMLFile.mcMarkup.mpcDoc->GetRootTag();

	iCount = 0;
	pcExtTag = pcRoot->GetTag("ExtTag", &sIter);
	while (pcExtTag)
	{
		iCount++;

		if (iCount > 4)
		{
			//This is to take care of the case where GetNextTag always get's the first tag.
			break;
		}

		pcSubTag1 = pcExtTag->GetTag("SubTag", (size)0);
		pcSubTag2 = pcExtTag->GetTag("SubTag", 1);
		pcSubTag3 = pcExtTag->GetTag("SubTag", 2);

		szText.Init();
		pcSubTag1->GetText(&szText);
		AssertString("Look at me!  I'm going to be an elite pilot.", szText.Text());
		szText.Kill();		
		
		szText.Init();
		pcSubTag2->GetText(&szText);
		AssertString("Also *very* messed up.", szText.Text());
		szText.Kill();

		AssertNull(pcSubTag3);

		pcExtTag = pcRoot->GetNextTag(&sIter);
	}

	AssertSize(4, iCount);
	cXMLFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void WriteXMLInclude(const char* szFilename, const char* szIncluded, const char* szEntity = "part")
{
	CTextFile	cText;

	if (szIncluded)
	{
		cText.Init("<!DOCTYPE A [\n<!ENTITY ");
		cText.mcText.Append(szEntity);
		cText.mcText.Append(" SYSTEM \"");
		cText.mcText.Append(szIncluded);
		cText.mcText.Append("\">\n]>\n<A>&");
		cText.mcText.Append(szEntity);
		cText.mcText.Append(";</A>\n");
	}
	else
	{
		cText.Init("<Part><Name>Inside</Name></Part>\n");
	}
	AssertTrue(cText.Write(szFilename));
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an XML file that includes szIncluded, whose root tag is a szTag, is read.
//
//////////////////////////////////////////////////////////////////////////
bool ReadXMLInclude(const char* szIncluded, bool bAnyFolder, const char* szTag = "Part")
{
	CXMLFile	cXMLFile;
	SLogConfig	sLogConfig;
	bool		bResult;

	WriteXMLInclude("Output/XMLFile/In/Main.xml", szIncluded);
	sLogConfig = gcLogger.SetSilent();
	cXMLFile.Init();
	bResult = cXMLFile.Read("Main.xml", "Output/XMLFile/In", bAnyFolder);
	if (bResult)
	{
		AssertNotNull(cXMLFile.mcMarkup.GetRootTag()->GetTag(szTag));
	}
	cXMLFile.Kill();
	gcLogger.SetConfig(&sLogConfig);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The files an XML file includes: from its own folder and below unless the
// program allows any, and never one that is being read.
//
//////////////////////////////////////////////////////////////////////////
void TestXMLFileIncludes(void)
{
	CFileUtil	cFileUtil;
	CChars		szAbsolute;

	cFileUtil.RemoveDir("Output/XMLFile");
	AssertTrue(cFileUtil.TouchDir("Output/XMLFile/In/Sub"));
	WriteXMLInclude("Output/XMLFile/Outside.xml", NULL);
	WriteXMLInclude("Output/XMLFile/In/Inside.xml", NULL);
	WriteXMLInclude("Output/XMLFile/In/Sub/Below.xml", NULL);

	AssertTrue(ReadXMLInclude("Inside.xml", false));
	AssertTrue(ReadXMLInclude("file:Sub/Below.xml", false));
	AssertTrue(ReadXMLInclude("Sub/../Inside.xml", false));
	AssertFalse(ReadXMLInclude("../Outside.xml", false));
	AssertFalse(ReadXMLInclude("Sub/../../Outside.xml", false));
	AssertFalse(ReadXMLInclude("../In/Inside.xml", false));
	AssertTrue(ReadXMLInclude("../Outside.xml", true));

	szAbsolute.Init("Output/XMLFile/Outside.xml");
	cFileUtil.FullPath(&szAbsolute);
	AssertFalse(ReadXMLInclude(szAbsolute.Text(), false));
	AssertTrue(ReadXMLInclude(szAbsolute.Text(), true));
	szAbsolute.Kill();

	//A file that includes itself, by another way to its name too, and two that include each other.
	AssertFalse(ReadXMLInclude("Main.xml", false));
	AssertFalse(ReadXMLInclude("Main.xml", true));
	AssertFalse(ReadXMLInclude("Sub/../Main.xml", false));
	WriteXMLInclude("Output/XMLFile/In/Other.xml", "Main.xml");
	AssertFalse(ReadXMLInclude("Other.xml", false));

	//A name in an included file is from that file's folder, and may lead no higher than the first's.
	WriteXMLInclude("Output/XMLFile/In/Sub/Deep.xml", "Below.xml", "deep");
	AssertTrue(ReadXMLInclude("Sub/Deep.xml", false, "A"));
	WriteXMLInclude("Output/XMLFile/In/Sub/Deep.xml", "../Inside.xml", "deep");
	AssertTrue(ReadXMLInclude("Sub/Deep.xml", false, "A"));
	WriteXMLInclude("Output/XMLFile/In/Sub/Deep.xml", "Inside.xml", "deep");
	AssertFalse(ReadXMLInclude("Sub/Deep.xml", false, "A"));
	WriteXMLInclude("Output/XMLFile/In/Sub/Deep.xml", "../../Outside.xml", "deep");
	AssertFalse(ReadXMLInclude("Sub/Deep.xml", false, "A"));
	AssertTrue(ReadXMLInclude("Sub/Deep.xml", true, "A"));
	WriteXMLInclude("Output/XMLFile/In/Sub/Deep.xml", "../Main.xml", "deep");
	AssertFalse(ReadXMLInclude("Sub/Deep.xml", false, "A"));

	cFileUtil.RemoveDir("Output/XMLFile");
}


//////////////////////////////////////////////////////////////////////////
//
// A reference inside an included file is joined, to its own file's entity or another's, whichever is killed first.  One
// that leads back to the file it is in is refused.
//
//////////////////////////////////////////////////////////////////////////
void TestXMLFileReferencesInIncluded(void)
{
	CXMLFile		cXMLFile;
	CFileUtil		cFileUtil;
	CTextFile		cText;
	CMarkupTag*		pcTag;
	CChars			sz;
	SLogConfig		sLogConfig;

	cFileUtil.RemoveDir("Output/XMLIncluded");
	AssertTrue(cFileUtil.TouchDir("Output/XMLIncluded"));
	cText.Init("<!DOCTYPE A [\n<!ENTITY who \"World\">\n<!ENTITY inner SYSTEM \"Inner.xml\">\n<!ENTITY outer SYSTEM \"Outer.xml\">\n]>\n<A>&outer;&inner;</A>\n");
	AssertTrue(cText.Write("Output/XMLIncluded/Main.xml"));
	cText.Kill();
	cText.Init("<!DOCTYPE Outer [\n<!ENTITY own \"Own\">\n]>\n<Outer><Name>&own;</Name><Hello>&who;</Hello>&inner;</Outer>\n");
	AssertTrue(cText.Write("Output/XMLIncluded/Outer.xml"));
	cText.Kill();
	cText.Init("<Inner><Name>&who;</Name></Inner>\n");
	AssertTrue(cText.Write("Output/XMLIncluded/Inner.xml"));
	cText.Kill();

	cXMLFile.Init();
	AssertTrue(cXMLFile.Read("Main.xml", "Output/XMLIncluded"));
	pcTag = cXMLFile.mcMarkup.GetRootTag()->GetTag("Outer");
	AssertNotNull(pcTag);
	sz.Init();
	pcTag->GetTag("Name")->GetText(&sz);
	AssertString("Own", sz.Text());
	sz.Kill();
	sz.Init();
	pcTag->GetTag("Hello")->GetText(&sz);
	AssertString("World", sz.Text());
	sz.Kill();
	sz.Init();
	pcTag->GetTag("Inner")->GetTag("Name")->GetText(&sz);
	AssertString("World", sz.Text());
	sz.Kill();
	cXMLFile.Kill();

	cText.Init("<Inner>&outer;</Inner>\n");
	AssertTrue(cText.Write("Output/XMLIncluded/Inner.xml"));
	cText.Kill();
	sLogConfig = gcLogger.SetSilent();
	cXMLFile.Init();
	AssertFalse(cXMLFile.Read("Main.xml", "Output/XMLIncluded"));
	cXMLFile.Kill();
	cText.Init("<Inner>&nobody;</Inner>\n");
	AssertTrue(cText.Write("Output/XMLIncluded/Inner.xml"));
	cText.Kill();
	cXMLFile.Init();
	AssertFalse(cXMLFile.Read("Main.xml", "Output/XMLIncluded"));
	cXMLFile.Kill();
	gcLogger.SetConfig(&sLogConfig);
	cFileUtil.RemoveDir("Output/XMLIncluded");
}


//////////////////////////////////////////////////////////////////////////
//
// Two files that declare the same entity name each have their own, and a file may use a name only the other declares.
//
//////////////////////////////////////////////////////////////////////////
void TestXMLFileSameEntityName(void)
{
	CXMLFile	cXMLFile;
	CTextFile	cText;
	CFileUtil	cFileUtil;
	CChars		sz;

	cFileUtil.RemoveDir("Output/XMLFile");
	AssertTrue(cFileUtil.TouchDir("Output/XMLFile"));
	cText.Init("<!DOCTYPE A [\n<!ENTITY who \"outer\">\n<!ENTITY both \"shared\">\n<!ENTITY part SYSTEM \"Part.xml\">\n]>\n<A><Name>&who;</Name>&part;</A>\n");
	AssertTrue(cText.Write("Output/XMLFile/Main.xml"));
	cText.Kill();
	cText.Init("<!DOCTYPE Part [\n<!ENTITY who \"inner\">\n]>\n<Part><Name>&who;</Name><Other>&both;</Other></Part>\n");
	AssertTrue(cText.Write("Output/XMLFile/Part.xml"));
	cText.Kill();

	cXMLFile.Init();
	AssertTrue(cXMLFile.Read("Main.xml", "Output/XMLFile"));
	sz.Init();
	cXMLFile.mcMarkup.GetRootTag()->GetTag("Name")->GetText(&sz);
	AssertString("outer", sz.Text());
	sz.Kill();
	sz.Init();
	cXMLFile.mcMarkup.GetRootTag()->GetTag("Part")->GetTag("Name")->GetText(&sz);
	AssertString("inner", sz.Text());
	sz.Kill();
	sz.Init();
	cXMLFile.mcMarkup.GetRootTag()->GetTag("Part")->GetTag("Other")->GetText(&sz);
	AssertString("shared", sz.Text());
	sz.Kill();
	cXMLFile.Kill();
	cFileUtil.RemoveDir("Output/XMLFile");
}


//////////////////////////////////////////////////////////////////////////
//
// The root by a file's path: NULL for no file, with nothing logged, and for a root of another name.
//
//////////////////////////////////////////////////////////////////////////
void TestXMLFileReadIfThere(void)
{
	CXMLFile	cXMLFile;
	CTextFile	cTextFile;
	CFileUtil	cFileUtil;
	CMarkupTag*	pcRoot;

	AssertTrue(cFileUtil.TouchDir("Output/XMLFile"));
	cTextFile.Init("<Settings><Colour>Red</Colour></Settings>");
	AssertTrue(cTextFile.Write("Output/XMLFile/Settings.xml"));
	cTextFile.Kill();

	cXMLFile.Init();
	AssertNull(cXMLFile.ReadIfThere("Output/XMLFile/NoSuchSettings.xml", "Settings"));
	pcRoot = cXMLFile.ReadIfThere("Output/XMLFile/Settings.xml", "Settings");
	AssertNotNull(pcRoot);
	AssertNotNull(pcRoot->GetTag("Colour"));
	cXMLFile.Kill();

	cXMLFile.Init();
	AssertNull(cXMLFile.ReadIfThere("Output/XMLFile/Settings.xml", "Keymap"));
	cXMLFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestXMLFile(void)
{
	BeginTests();
	DataMemoryInit();

	TestXMLFileRead();
	TestXMLFileReadExternalReference();
	TestXMLFileRepeatedExternalTags();
	TestXMLFileIncludes();
	TestXMLFileReadIfThere();

	DataMemoryKill();
	TestXMLFileReferencesInIncluded();
	TestXMLFileSameEntityName();

	TestStatistics();
}

