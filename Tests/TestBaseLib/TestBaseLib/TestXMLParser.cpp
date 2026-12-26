#include "BaseLib/Logger.h"
#include "BaseLib/DataTypes.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/XMLParser.h"
#include "BaseLib/MarkupTextParser.h"
#include "TestLib/Assert.h"
#include "TestLib/FailingAllocator.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestXMLParserReadSingleTag(void)
{
	CChars			sz;
	ETristate		tResult;
	CMarkup			cMarkup;
	uint			uiType;
	char*			szName;
	CXMLParser		cXMLParser;
	CMarkupTag*		pcTag;
	CMarkupTag*		pcChildTag;
	char*			szAttribute;
	bool			bExists;
	size			uiNumAttributes;
	STagIterator	sIter;
	char			szXML[] = "<?xml version=\"1.0\" encoding='UTF-8'?><Imagine src=\"Sourcey\"/>";

	cMarkup.Init();
	cXMLParser.Init(szXML, "", &cMarkup, NULL);
	tResult = cXMLParser.Parse();
	cXMLParser.Kill();

	AssertTritrue(tResult);

	pcTag = cMarkup.GetRootTag();
	pcChildTag = pcTag->GetTag(&sIter);
	AssertNull(pcChildTag);

	AssertBool(true, pcTag->Is("Imagine"));
	uiNumAttributes = pcTag->GetNumAttributes();
	AssertSize(1, uiNumAttributes);
	szAttribute = (char*)pcTag->GetAttribute(0, &uiType, &szName);
	AssertInt(PT_char8Pointer, uiType);
	AssertString("Sourcey", szAttribute);

	bExists = pcTag->GetAttribute("src", (void**)&szAttribute, &uiType);
	AssertTrue(bExists);
	AssertInt(PT_char8Pointer, uiType);
	AssertString("Sourcey", szAttribute);

	sz.Init();
	pcTag->Print(&sz);
	AssertString("<Imagine src=\"Sourcey\"/>\n", sz.Text());
	sz.Kill();

	cMarkup.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestXMLParserRead(void)
{
	ETristate		tResult;
	CMarkup			cMarkup;
	uint			uiType;
	CXMLParser		cXMLParser;
	CMarkupTag*		pcTag;
	CMarkupTag*		pcChildTag;
	bool			bExists;
	char*			szAttribute;
	CChars			szText;
	char			szXML[] = "\
<?xml version=\"1.0\" encoding='UTF-8'?>\n\
<painting>\n\
<img src=\"madonna.jpg\" alt='Foligno Madonna, by Raphael'/>\n\
<caption>This is Raphael's \"Foligno\" Madonna, painted in <date>1511</date>-<date>1512</date>.</caption>\n\
</painting>";
	STagIterator	sIter;

	cMarkup.Init();
	cXMLParser.Init(szXML, "", &cMarkup, NULL);
	tResult = cXMLParser.Parse();
	cXMLParser.Kill();

	AssertTritrue(tResult);

	pcTag = cMarkup.GetRootTag();
	AssertBool(true, pcTag->Is("painting"));
	pcChildTag = pcTag->GetTag("img");
	bExists = pcChildTag->GetAttribute("alt", (void**)&szAttribute, &uiType);
	AssertTrue(bExists);
	AssertInt(PT_char8Pointer, uiType);
	AssertString("Foligno Madonna, by Raphael", szAttribute);
	bExists = pcChildTag->GetAttribute("src", (void**)&szAttribute, &uiType);
	AssertTrue(bExists);
	AssertInt(PT_char8Pointer, uiType);
	AssertString("madonna.jpg", szAttribute);
	bExists = pcChildTag->GetAttribute("foo", (void**)&szAttribute, &uiType);
	AssertFalse(bExists);

	pcTag = pcTag->GetTag("caption");
	AssertBool(true, pcTag->Is("caption"));

	szText.Init();	
	pcTag->GetText(&szText);
	AssertString("This is Raphael's \"Foligno\" Madonna, painted in ", szText.Text());  
	szText.Kill();

	pcChildTag = pcTag->GetTag("date", &sIter);
	szText.Init();	
	pcChildTag->GetText(&szText);
	AssertString("1511", szText.Text());
	szText.Kill();

	pcChildTag = pcTag->GetNextTag(&sIter);
	szText.Init();
	pcChildTag->GetText(&szText);
	AssertString("1512", szText.Text());
	szText.Kill();

	cMarkup.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestXMLParserComments(void)
{
	CMarkup			cMarkup;
	CXMLParser		cXMLParser;
	CChars			szDoc;
	CChars			szText;
	bool			bContiguous;
	STagIterator	sIter;
	char			szXML[] = "\
						  <!-- Firsts! -->\n\
						  <Channel Name=\"Flags\">\n\
						  <!--<Equals>0</Equals>-->\n\
						  <Other><!--0--></Other>\n\
						  <Other>Even<!--More-->Fun</Other>\n\
						  </Channel><! Coo-eey -->";
	char		szExpectedXML[] = "\
<Channel Name=\"Flags\">\n\
  <Other/>\n\
  <Other>EvenFun</Other>\n\
</Channel>\n";

	cMarkup.Init();
	cXMLParser.Init(szXML, "", &cMarkup, NULL);
	cXMLParser.Parse();
	cXMLParser.Kill();

	szText.Init();
	cMarkup.GetRootTag()->GetTag("Other", &sIter);
	bContiguous = cMarkup.GetRootTag()->GetNextTag(&sIter)->GetText(&szText);
	AssertString("EvenFun", szText.Text());
	szText.Kill();
	AssertBool(true, bContiguous);

	szDoc.Init();
	cMarkup.mpcDoc->Print(&szDoc);
	AssertString(szExpectedXML, szDoc.Text());

	szDoc.Kill();
	cMarkup.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestXMLParserTextToString(void)
{
	CMarkup		cMarkup;
	CXMLParser	cXMLParser;
	CChars		szDoc;
	char		szXML[] = "\
				   <Root>\n\
				   <Tag1>Leave service control...\n\
Install<!-- Oh Hai! --> Service\n\
Install Service\n\
GEST Service CreateService error = 1073\n\
				   </Tag1>\n\
				   <Tag2>Hello<Tag3>!!!</Tag3>World\n\
				   </Tag2>\n\
				   <Tag3/>\n\
				   </Root>";
	char		szExpectedXML[] = "\
<Root>\n\
  <Tag1>\n\
    Leave service control...\n\
    Install Service\n\
    Install Service\n\
    GEST Service CreateService error = 1073\n\
  </Tag1>\n\
  <Tag2>\n\
    Hello\n\
    <Tag3>!!!</Tag3>\n\
    World\n\
  </Tag2>\n\
  <Tag3/>\n\
</Root>\n";

	//There is a bug where if the is a comment, whitespace and another comment the whitespace is lost.
	//eg: "<!-- --> <!-- -->" becomes "".
	//I doubt it will ever be a problem.

	cMarkup.Init();
	cXMLParser.Init(szXML, "", &cMarkup, NULL);
	cXMLParser.Parse();
	cXMLParser.Kill();

	szDoc.Init();
	cMarkup.mpcDoc->Print(&szDoc);
	AssertString(szExpectedXML, szDoc.Text());

	szDoc.Kill();
	cMarkup.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestXMLParserNamedReferences(void)
{
	CMarkupReference*	pcRef;
	CMarkupNamedRef*	pcNamedRef;
	CMarkup				cMarkup;
	CXMLParser			cXMLParser;
	CMarkupDoc*			pcDoc;
	CChars				szDoc;
	char				szXML[] = "\
								  <Root>\n\
									&RootNameRef\n\
									<Tag>\n\
										&TagNameRef\n\
									</Tag>\n\
									<Tag>\n\
										Frikkie in the Snow\n\
										&TagNameRef\n\
										On Fully Automatic\n\
									</Tag>\n\
								  </Root>\n";
	char				szExpectedXML[] = "\
<Root>\n\
  &RootNameRef;\n\
  <Tag>\n\
    &TagNameRef;\n\
  </Tag>\n\
  <Tag>\n\
    Frikkie in the Snow\n\
    &TagNameRef;\n\
    On Fully Automatic\n\
  </Tag>\n\
</Root>\n";

	cMarkup.Init();
	cXMLParser.Init(szXML, "", &cMarkup, NULL);
	cXMLParser.Parse();

	pcDoc = cXMLParser.mpcDoc;
	AssertSize(3, pcDoc->macRefs.NumElements());

	pcRef = *pcDoc->macRefs.Get(0);
	AssertBool(true, pcRef->IsNamedRef());
	pcNamedRef = (CMarkupNamedRef*)pcRef;
	AssertString("RootNameRef", pcNamedRef->mszName.Text());

	pcRef = *pcDoc->macRefs.Get(1);
	AssertBool(true, pcRef->IsNamedRef());
	pcNamedRef = (CMarkupNamedRef*)pcRef;
	AssertString("TagNameRef", pcNamedRef->mszName.Text());

	pcRef = *pcDoc->macRefs.Get(2);
	AssertBool(true, pcRef->IsNamedRef());
	pcNamedRef = (CMarkupNamedRef*)pcRef;
	AssertString("TagNameRef", pcNamedRef->mszName.Text());

	szDoc.Init();
	pcDoc->Print(&szDoc);
	AssertString(szExpectedXML, szDoc.Text());
	szDoc.Kill();

	cXMLParser.Kill();
	cMarkup.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A walk by name that found nothing has nothing after it (GetNextTag took the
// name from the tag found last, which was NULL).
//
//////////////////////////////////////////////////////////////////////////
void TestXMLParserNextTagOfNone(void)
{
	CXMLParser		cXMLParser;
	CMarkup			cMarkup;
	CMarkupTag*		pcRoot;
	STagIterator	sIter;

	cMarkup.Init();
	cXMLParser.Init("<Root><A/><B/><A/></Root>", "InMemory", &cMarkup, &gcLogger);
	AssertTritrue(cXMLParser.Parse());
	cXMLParser.Kill();

	pcRoot = cMarkup.mpcDoc->GetRootTag();
	AssertNull(pcRoot->GetTag("C", &sIter));
	AssertNull(pcRoot->GetNextTag(&sIter));
	AssertNull(pcRoot->GetTag("A")->GetTag(&sIter));
	AssertNull(pcRoot->GetTag("A")->GetNextTag(&sIter));

	AssertNotNull(pcRoot->GetTag("A", &sIter));
	AssertNotNull(pcRoot->GetNextTag(&sIter));
	AssertNull(pcRoot->GetNextTag(&sIter));
	AssertNull(pcRoot->GetNextTag(&sIter));
	cMarkup.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Joining a document's references again leaves them as they are (it read the
// named references the first time had freed).
//
//////////////////////////////////////////////////////////////////////////
void TestXMLParserFixReferencesTwice(void)
{
	CXMLParser			cXMLParser;
	CMarkup				cMarkup;
	CMarkupSubText*		pcSubText;
	CChars				szText;
	CMemoryFile			cMemory;
	SLogConfig			sLogConfig;
	char				szZero[1] = { 0 };

	cMarkup.Init();
	cXMLParser.Init("<Root>One &who; &who; two</Root>", "InMemory", &cMarkup, &gcLogger);
	AssertTritrue(cXMLParser.Parse());
	cXMLParser.Kill();

	//A name that isn't declared is an error, and leaves the reference to be joined later.
	AssertSize(2, cMarkup.mpcDoc->macRefs.NumElements());
	cMemory.Init();
	cMemory.Open(EFM_ReadWrite_Create);
	sLogConfig = gcLogger.SetSilent();
	gcLogger.AddOutput(&cMemory);
	AssertFalse(cMarkup.mpcDoc->FixReferences());
	gcLogger.RemoveOutput(&cMemory);
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(cMemory.Open(EFM_ReadWrite));  //The logger closed it.
	AssertTrue(cMemory.Seek(0, EFSO_END));
	cMemory.Write(szZero, 1, 1);
	AssertNotNull(StrIStr((char*)cMemory.GetBufferPointer(), "[who]"));
	cMemory.Kill();
	AssertSize(2, cMarkup.mpcDoc->macRefs.NumElements());

	pcSubText = cMarkup.AllocateSubText();
	pcSubText->Init("who", "World");
	cMarkup.mpcDoc->AddSubstitute(pcSubText);
	AssertTrue(cMarkup.mpcDoc->FixReferences());
	AssertSize(0, cMarkup.mpcDoc->macRefs.NumElements());
	AssertTrue(cMarkup.mpcDoc->FixReferences());

	szText.Init();
	cMarkup.mpcDoc->GetRootTag()->GetText(&szText);
	AssertNotNull(StrIStr(szText.Text(), "World"));
	szText.Kill();
	cMarkup.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestXMLParserErrors(void)
{
	CXMLParser		cXMLParser;
	CMarkup			cMarkup;
	CLogger			cLogger;
	CMemoryFile		cMemory;
	SLogConfig		sLogConfig;
	char			szZero[1] = { 0 };
	char			szXML[] = "\
<Root>\n\
  <Tag name=\"\" other\"\">\n\
  </Tag>\n\
  <Tag name\"\">\n\
  </Tag>\n\
</Root>\n";

	cMemory.Init();
	cMemory.Open(EFM_ReadWrite_Create);
	cLogger.Init(&cMemory, NULL);
	sLogConfig = cLogger.SetSilent();
	cMarkup.Init();
	cXMLParser.Init(szXML, "InMemory", &cMarkup, &cLogger);
	cXMLParser.Parse();
	AssertTrue(cMemory.Open(EFM_ReadWrite));  //The logger closed it.
	AssertTrue(cMemory.Seek(0, EFSO_END));
	cMemory.Write(szZero, 1, 1);

	AssertStringStartsWith("WARNING: Expected [=].", (char*)cMemory.GetBufferPointer());

	cLogger.SetConfig(&sLogConfig);
	cXMLParser.Kill();
	cMarkup.Kill();
	cLogger.Kill();
	cMemory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The entities of a DOCTYPE: an external one with no name for its file
// is an error, and an internal one with no text isn't.
//
//////////////////////////////////////////////////////////////////////////
static void AssertXMLParserEntity(ETristate tExpected, size uiExpectedEntities, const char* szEntity)
{
	CXMLParser		cXMLParser;
	CMarkup			cMarkup;
	CLogger			cLogger;
	CMemoryFile		cMemory;
	CChars			szXML;

	cMemory.Init();
	cMemory.Open(EFM_ReadWrite_Create);
	cLogger.Init(&cMemory, NULL);
	cLogger.SetSilent();
	cMarkup.Init();
	szXML.Init("<!DOCTYPE Root [\n");
	szXML.Append(szEntity);
	szXML.Append("\n]>\n<Root></Root>\n");

	cXMLParser.Init(szXML.Text(), "InMemory", &cMarkup, &cLogger);
	AssertTristate(tExpected, cXMLParser.Parse());
	AssertSize(uiExpectedEntities, cXMLParser.macEntities.NumElements());

	cXMLParser.Kill();
	szXML.Kill();
	cMarkup.Kill();
	cLogger.Kill();
	cMemory.Kill();
}


void TestXMLParserEntities(void)
{
	AssertXMLParserEntity(TRITRUE, 1, "<!ENTITY name \"text\">");
	AssertXMLParserEntity(TRITRUE, 1, "<!ENTITY name SYSTEM \"file:Other.xml\">");
	AssertXMLParserEntity(TRIERROR, 0, "<!ENTITY name SYSTEM \"\">");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestXMLParserLogisimFile(void)
{
	CXMLParser		cXMLParser;
	ETristate		tResult;
	CMarkup			cMarkup;
	CLogger			cLogger;
	CMemoryFile		cMemory;
	SLogConfig		sLogConfig;
	char			szZero[1] = { 0 };
	char			szXML[] = "<lib desc=\"jar#..\\logi65816\\out\\artifacts\\logi65816.jar#net.logisim.Components\" name=\"12\"/>";

	cMemory.Init();
	cLogger.Init(&cMemory, NULL);
	sLogConfig = cLogger.SetSilent();
	cMarkup.Init();
	cXMLParser.Init(szXML, "InMemory", &cMarkup, &cLogger);
	tResult = cXMLParser.Parse();
	AssertTrue(cMemory.Open(EFM_ReadWrite));  //The logger closed it.
	AssertTrue(cMemory.Seek(0, EFSO_END));
	cMemory.Write(szZero, 1, 1);

	AssertTristate(TRITRUE, tResult);

	cLogger.SetConfig(&sLogConfig);
	cXMLParser.Kill();
	cMarkup.Kill();
	cLogger.Kill();
	cMemory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whitespace before the end of a tag, as Visual Studio writes its
// projects: <ClCompile Include="Main.cpp" />.
//
//////////////////////////////////////////////////////////////////////////
ETristate ParseXMLParserText(char* szXML)
{
	ETristate		tResult;
	CMarkup			cMarkup;
	CXMLParser		cXMLParser;

	cMarkup.Init();
	cXMLParser.Init(szXML, "", &cMarkup, NULL);
	tResult = cXMLParser.Parse();
	cXMLParser.Kill();
	cMarkup.Kill();
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestXMLParserSpaceBeforeTagEnd(void)
{
	ETristate		tResult;
	CMarkup			cMarkup;
	CXMLParser		cXMLParser;
	CMarkupTag*		pcTag;
	CMarkupTag*		pcChildTag;
	char			szXML[] = "<ItemGroup >\n  <ClCompile Include=\"Main.cpp\" />\n  <ClInclude Include=\"Main.h\"\t/>\n  <None />\n  <Text a=\"1\" >Notes</Text>\n</ItemGroup>";

	cMarkup.Init();
	cXMLParser.Init(szXML, "", &cMarkup, NULL);
	tResult = cXMLParser.Parse();
	cXMLParser.Kill();
	AssertTritrue(tResult);

	pcTag = cMarkup.GetRootTag();
	AssertTrue(pcTag->Is("ItemGroup"));
	pcChildTag = pcTag->GetTag("ClCompile");
	AssertString("Main.cpp", pcChildTag->GetStringAttribute("Include"));
	pcChildTag = pcTag->GetTag("ClInclude");
	AssertString("Main.h", pcChildTag->GetStringAttribute("Include"));
	AssertNotNull(pcTag->GetTag("None"));
	AssertNotNull(pcTag->GetTag("Text"));
	cMarkup.Kill();

	//The / and > of an empty tag can't be apart.
	AssertTristate(TRIERROR, ParseXMLParserText("<A / >"));
	AssertTritrue(ParseXMLParserText("<A/>"));
	AssertTritrue(ParseXMLParserText("<A />"));
}


//////////////////////////////////////////////////////////////////////////
//
// The prolog's encoding can be left out (the document is UTF-8); one that
// isn't known is an error.
//
//////////////////////////////////////////////////////////////////////////
void TestXMLParserEncoding(void)
{
	AssertTritrue(ParseXMLParserText("<?xml version=\"1.0\"?>\n<A/>"));
	AssertTritrue(ParseXMLParserText("<?xml version=\"1.0\" encoding=\"utf-8\"?>\n<A/>"));
	AssertTritrue(ParseXMLParserText("<?xml version=\"1.0\" standalone=\"yes\"?>\n<A/>"));
	AssertTristate(TRIERROR, ParseXMLParserText("<?xml version=\"1.0\" encoding=\"EBCDIC\"?>\n<A/>"));
	AssertTristate(TRIERROR, ParseXMLParserText("<?xml version=\"1.0\" standalone=\"maybe\"?>\n<A/>"));
}


//////////////////////////////////////////////////////////////////////////
//
// White space between an attribute's = and its quote isn't part of the value.
//
//////////////////////////////////////////////////////////////////////////
void TestXMLParserSpaceBeforeValue(void)
{
	CMarkup			cMarkup;
	CXMLParser		cXMLParser;
	CMarkupTag*		pcTag;

	cMarkup.Init();
	cXMLParser.Init("<A b= \n \"v &amp; w\" c='x' d=\t'y'/>", "", &cMarkup, NULL);
	AssertTritrue(cXMLParser.Parse());
	cXMLParser.Kill();
	pcTag = cMarkup.GetRootTag();
	AssertString("v & w", pcTag->GetStringAttribute("b"));
	AssertString("x", pcTag->GetStringAttribute("c"));
	AssertString("y", pcTag->GetStringAttribute("d"));
	cMarkup.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The parser, to look at its saved positions.
//
//////////////////////////////////////////////////////////////////////////
class CTestXMLParser : public CXMLParser
{
public:
	size NumSavedPositions(void) { return mcParser.masPositions.NumElements(); }
};


//////////////////////////////////////////////////////////////////////////
//
// No saved position is left on the text parser's stack by an entity (Init saves
// the one there), and a tag after a comment has the column its < ends at.
//
//////////////////////////////////////////////////////////////////////////
void TestXMLParserPositions(void)
{
	CMarkup			cMarkup;
	CTestXMLParser	cXMLParser;
	CMarkupTag*		pcTag;

	cMarkup.Init();
	cXMLParser.Init("<A>a &amp; b &lt; c<!-- One --><!-- Two --><B/></A>", "", &cMarkup, NULL);
	AssertTritrue(cXMLParser.Parse());
	AssertSize(1, cXMLParser.NumSavedPositions());
	cXMLParser.Kill();
	pcTag = cMarkup.GetRootTag()->GetTag("B");
	AssertNotNull(pcTag);
	AssertLSize(0, pcTag->GetLine());
	AssertLSize(44, pcTag->GetColumn());
	cMarkup.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The letters 0xf8 to 0xff are letters of a name, as those below them are.
//
//////////////////////////////////////////////////////////////////////////
void TestXMLParserLatin1Names(void)
{
	CMarkup		cMarkup;
	CXMLParser	cXMLParser;

	cMarkup.Init();
	cXMLParser.Init("<\xe9\xfc\xff \xf9=\"1\"/>", "", &cMarkup, NULL);
	AssertTritrue(cXMLParser.Parse());
	AssertTrue(cMarkup.mpcDoc->Is("\xe9\xfc\xff"));
	cXMLParser.Kill();
	cMarkup.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A document that has a root tag takes no second one: the parse fails and the tree stays.
//
//////////////////////////////////////////////////////////////////////////
void TestXMLParserSecondParse(void)
{
	CMarkup		cMarkup;
	CXMLParser	cXMLParser;
	SLogConfig	sLogConfig;

	cMarkup.Init();
	cXMLParser.Init("<A/>", "InMemory", &cMarkup, &gcLogger);
	AssertTritrue(cXMLParser.Parse());
	cXMLParser.Kill();

	sLogConfig = gcLogger.SetSilent();
	cXMLParser.Init("<B/>", "InMemory", &cMarkup, &gcLogger);
	AssertTrierror(cXMLParser.Parse());
	cXMLParser.Kill();
	gcLogger.SetConfig(&sLogConfig);

	AssertTrue(cMarkup.mpcDoc->Is("A"));
	AssertNull(cMarkup.mpcDoc->AppendTag(NULL, "C", 0, 0));
	cMarkup.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A > in text is text.
//
//////////////////////////////////////////////////////////////////////////
void TestXMLParserGreaterInText(void)
{
	CMarkup		cMarkup;
	CXMLParser	cXMLParser;
	CChars		szText;

	cMarkup.Init();
	cXMLParser.Init("<a>1 > 0><b/></a>", "", &cMarkup, NULL);
	AssertTritrue(cXMLParser.Parse());
	cXMLParser.Kill();
	szText.Init();
	cMarkup.GetRootTag()->GetText(&szText);
	AssertString("1 > 0>", szText.Text());
	szText.Kill();
	cMarkup.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A name that starts with one of the five entities' is another entity's.
//
//////////////////////////////////////////////////////////////////////////
void TestXMLParserEntityNames(void)
{
	CMarkup			cMarkup;
	CXMLParser		cXMLParser;
	CMarkupSubText*	pcSubText;
	CChars			szText;

	cMarkup.Init();
	cXMLParser.Init("<a>&lt;&gt;&amp;&quot;&apos;&ltd;&gt.&amp</a>", "", &cMarkup, NULL);
	AssertTritrue(cXMLParser.Parse());
	cXMLParser.Kill();
	AssertSize(2, cMarkup.mpcDoc->macRefs.NumElements());
	pcSubText = cMarkup.AllocateSubText();
	pcSubText->Init("ltd", "Limited");
	cMarkup.mpcDoc->AddSubstitute(pcSubText);
	pcSubText = cMarkup.AllocateSubText();
	pcSubText->Init("gt.", "Dotted");
	cMarkup.mpcDoc->AddSubstitute(pcSubText);
	AssertTrue(cMarkup.mpcDoc->FixReferences());
	szText.Init();
	cMarkup.GetRootTag()->GetText(&szText);
	AssertString("<>&\"'LimitedDotted&", szText.Text());
	szText.Kill();
	cMarkup.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A tag's text is a boolean if it is true or false and nothing more.
//
//////////////////////////////////////////////////////////////////////////
void TestXMLParserReadBool(void)
{
	CMarkup			cMarkup;
	CMarkupTag*		pcRoot;
	char			aszTexts[][16] = {"true", " False\n", "trueish", "falsehood", "true false", "yes"};
	int				iExpected[] = {1, 0, -1, -1, -1, -1};
	bool			b;
	size			i;

	for (i = 0; i < sizeof(aszTexts) / sizeof(aszTexts[0]); i++)
	{
		cMarkup.Init();
		pcRoot = cMarkup.mpcDoc->SetRootTag("A");
		pcRoot->AppendText(aszTexts[i]);
		b = (iExpected[i] == 0);
		AssertBool(iExpected[i] != -1, CMarkupTextParser::ReadBool(pcRoot, &b, false));
		if (iExpected[i] != -1)
		{
			AssertBool(iExpected[i] == 1, b);
		}
		cMarkup.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A code that doesn't fit a byte is kept as written, however many digits it has.
//
//////////////////////////////////////////////////////////////////////////
void TestXMLParserLargeCharacterReference(void)
{
	CMarkup		cMarkup;
	CXMLParser	cXMLParser;

	cMarkup.Init();
	cXMLParser.Init("<A b='&#4294967361;&#x100000041;&#0000000000065;&#255;&#256;'/>", "", &cMarkup, NULL);
	AssertTritrue(cXMLParser.Parse());
	AssertString("&#4294967361;&#x100000041;A\xff&#256;", cMarkup.GetRootTag()->GetStringAttribute("b"));
	cXMLParser.Kill();
	cMarkup.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Printing a document leaves the line and column its tags were read from, prints\na reference as it was written, and there is no attribute past the last.
//
//////////////////////////////////////////////////////////////////////////
void TestXMLParserPrintKeepsPlaces(void)
{
	char		szXML[] = "<Root a=\"1\">\n\n\n    <Tag>&Name;</Tag>\n</Root>\n";
	CMarkup		cMarkup;
	CXMLParser	cParser;
	CMarkupTag*	pcTag;
	CChars		sz;
	lsize		uiLine;
	lsize		uiColumn;
	uint		uiType;
	char*		szName;

	cMarkup.Init();
	cParser.Init(szXML, "", &cMarkup, NULL);
	AssertTritrue(cParser.Parse());
	cParser.Kill();
	pcTag = cMarkup.GetRootTag()->GetTag("Tag");
	AssertNotNull(pcTag);
	uiLine = pcTag->miLine;
	uiColumn = pcTag->miColumn;
	AssertLSize(3, uiLine);

	sz.Init();
	cMarkup.mpcDoc->Print(&sz);
	AssertTrue(sz.Contains("&Name;"));
	sz.Kill();
	AssertLSize(uiLine, pcTag->miLine);
	AssertLSize(uiColumn, pcTag->miColumn);
	AssertNull(cMarkup.GetRootTag()->GetAttribute((size)1, &uiType, &szName));
	cMarkup.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A walk of a tag's children goes on past a reference to a document with no root tag.
//
//////////////////////////////////////////////////////////////////////////
void TestXMLParserReferenceToNoRoot(void)
{
	CXMLParser		cXMLParser;
	CMarkup			cMarkup;
	CMarkupSubDoc*	pcSubDoc;
	CMarkupDoc*		pcDoc;
	CMarkupTag*		pcRoot;
	CMarkupTag*		pcTag;
	STagIterator	sIter;

	cMarkup.Init();
	cXMLParser.Init("<Root><First/>&none;<Last/></Root>", "InMemory", &cMarkup, &gcLogger);
	AssertTritrue(cXMLParser.Parse());
	cXMLParser.Kill();

	pcDoc = cMarkup.AllocateDoc();
	pcDoc->Init(&cMarkup);
	pcSubDoc = cMarkup.AllocateSubDoc();
	pcSubDoc->Init("none", pcDoc);
	cMarkup.mpcDoc->AddSubstitute(pcSubDoc);
	AssertTrue(cMarkup.mpcDoc->FixReferences());

	pcRoot = cMarkup.GetRootTag();
	pcTag = pcRoot->GetTag(&sIter);
	AssertString("First", pcTag->GetName());
	pcTag = pcRoot->GetNextTag(&sIter);
	AssertNotNull(pcTag);
	if (pcTag)
	{
		AssertString("Last", pcTag->GetName());
		AssertNull(pcRoot->GetNextTag(&sIter));
	}
	AssertNotNull(pcRoot->GetTag("Last"));
	cMarkup.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A name there is no memory for isn't read into the string that has no room
// for it, and is an error.
//
//////////////////////////////////////////////////////////////////////////
void TestXMLParserNameNoMemory(void)
{
	CTestFailingAllocator	cAlloc;
	CMarkup					cMarkup;
	CXMLParser				cXMLParser;
	CChars					szName;
	SLogConfig				sLogConfig;

	cAlloc.Init();
	cMarkup.Init();
	cXMLParser.Init("ANameThatIsLongerThanTheRoomAStringHasBeforeItIsGivenAnyMore=", "InMemory", &cMarkup, &gcLogger);

	szName.Init(&cAlloc);
	szName.Append("a:");
	cAlloc.mbFail = true;
	sLogConfig = gcLogger.SetSilent();
	AssertTrierror(cXMLParser.ParseIdentifier(&szName));
	gcLogger.SetConfig(&sLogConfig);
	AssertString("a:", szName.Text());

	//The name is still there to read.
	cAlloc.FailNever();
	AssertTritrue(cXMLParser.ParseIdentifier(&szName));
	AssertString("a:ANameThatIsLongerThanTheRoomAStringHasBeforeItIsGivenAnyMore", szName.Text());
	szName.Kill();

	cXMLParser.Kill();
	cMarkup.Kill();
	AssertInt(0, cAlloc.miAllocations);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestXMLParser(void)
{
	BeginTests();
	DataMemoryInit();

	TestXMLParserReadSingleTag();
	TestXMLParserRead();
	TestXMLParserTextToString();
	TestXMLParserComments();
	TestXMLParserNamedReferences();
	TestXMLParserNextTagOfNone();
	TestXMLParserFixReferencesTwice();
	TestXMLParserReferenceToNoRoot();
	TestXMLParserErrors();
	TestXMLParserEntities();
	TestXMLParserLogisimFile();
	TestXMLParserSpaceBeforeTagEnd();
	TestXMLParserEncoding();
	TestXMLParserSpaceBeforeValue();
	TestXMLParserPositions();
	TestXMLParserLatin1Names();
	TestXMLParserSecondParse();
	TestXMLParserGreaterInText();
	TestXMLParserEntityNames();
	TestXMLParserReadBool();
	TestXMLParserLargeCharacterReference();
	TestXMLParserPrintKeepsPlaces();
	TestXMLParserNameNoMemory();

	DataMemoryKill();
	TestStatistics();
}

