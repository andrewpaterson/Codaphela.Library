#include "BaseLib/JSONDocument.h"
#include "BaseLib/JSONWriter.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// Every kind of value, named in an object and not in an array, with commas
// between them, and the text before left as it was.
//
//////////////////////////////////////////////////////////////////////////
void TestJSONWriterValues(void)
{
	CJSONWriter		cWriter;
	CJSONDocument	cDocument;
	CChars			sz;
	size			uiList;

	sz.Init("Before[");
	cWriter.Init(&sz);
	cWriter.StartObject();
	cWriter.WriteString("name", "Maths.cpp");
	cWriter.WriteInt("lines", -12);
	cWriter.WriteBool("open", true);
	cWriter.WriteBool("saved", false);
	cWriter.WriteNull("owner");
	cWriter.StartArray("list");
	cWriter.WriteInt(NULL, 1);
	cWriter.WriteString(NULL, "[");
	cWriter.StartArray();
	cWriter.EndArray();
	cWriter.StartObject();
	cWriter.EndObject();
	cWriter.EndArray();
	cWriter.StartObject("empty");
	cWriter.EndObject();
	cWriter.WriteWritten("cost", "-0.075e-2");
	cWriter.EndObject();
	cWriter.Kill();
	AssertString("Before[{\"name\":\"Maths.cpp\",\"lines\":-12,\"open\":true,\"saved\":false,\"owner\":null,\"list\":[1,\"[\",[],{}],\"empty\":{},\"cost\":-0.075e-2}", sz.Text());

	//Read back.
	cDocument.Init();
	AssertTrue(cDocument.Parse(sz.Text(7)));
	AssertString("Maths.cpp", cDocument.GetString(cDocument.GetRoot(), "name"));
	AssertString("-12", cDocument.GetString(cDocument.GetRoot(), "lines"));
	AssertTrue(cDocument.GetBool(cDocument.GetRoot(), "open", false));
	uiList = cDocument.GetMember(cDocument.GetRoot(), "list");
	AssertSize(4, cDocument.NumChildren(uiList));
	AssertString("[", cDocument.GetText(cDocument.GetElement(uiList, 1)));
	cDocument.Kill();
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What is written is one line of JSON whatever the text has, and reads
// back as the text.
//
//////////////////////////////////////////////////////////////////////////
void TestJSONWriterEscapes(void)
{
	CJSONWriter		cWriter;
	CJSONDocument	cDocument;
	CChars			sz;

	sz.Init();
	cWriter.Init(&sz);
	cWriter.WriteString(NULL, "say \"hi\"\n\tC:\\Code\r\x01/x\x7F");
	cWriter.Kill();
	AssertString("\"say \\\"hi\\\"\\n\\tC:\\\\Code\\u000d\\u0001/x\x7F\"", sz.Text());
	cDocument.Init();
	AssertTrue(cDocument.Parse(sz.Text()));
	AssertString("say \"hi\"\n\tC:\\Code\r\x01/x\x7F", cDocument.GetText(cDocument.GetRoot()));
	cDocument.Kill();
	sz.Kill();

	//UTF-8 is passed as it is: two, three and four bytes.
	sz.Init();
	cWriter.Init(&sz);
	cWriter.WriteString(NULL, "\xC3\xA9\xE2\x80\x9C\xF0\x9F\x98\x80!");
	cWriter.Kill();
	AssertString("\"\xC3\xA9\xE2\x80\x9C\xF0\x9F\x98\x80!\"", sz.Text());
	sz.Kill();

	//What isn't UTF-8 is replaced a byte at a time: Latin-1's e acute, a character cut short at the end, one written too
	//long, and a surrogate.
	sz.Init();
	cWriter.Init(&sz);
	cWriter.WriteString(NULL, "caf\xE9 \xC0\xAF\xED\xA0\x80\xE2\x80");
	cWriter.Kill();
	AssertString("\"caf\xEF\xBF\xBD \xEF\xBF\xBD\xEF\xBF\xBD\xEF\xBF\xBD\xEF\xBF\xBD\xEF\xBF\xBD\xEF\xBF\xBD\xEF\xBF\xBD\"", sz.Text());
	sz.Kill();

	//Only the length given.
	sz.Init();
	cWriter.Init(&sz);
	cWriter.WriteString("a\"b", "one two", 3);
	cWriter.Kill();
	AssertString("\"a\\\"b\":\"one\"", sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestJSONWriter(void)
{
	BeginTests();

	TestJSONWriterValues();
	TestJSONWriterEscapes();

	TestStatistics();
}

