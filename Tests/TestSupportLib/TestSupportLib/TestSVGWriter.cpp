#include "BaseLib/FileUtil.h"
#include "SupportLib/SVGWriter.h"
#include "SupportLib/VectorShapes.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertFile.h"


//////////////////////////////////////////////////////////////////////////
//
// Numbers to two places with no trailing zeros, lengths in em.
//
//////////////////////////////////////////////////////////////////////////
void TestSVGWriterNumbers(void)
{
	CChars	sz;

	sz.Init();
	CSVGWriter::AppendNumber(&sz, 12);
	sz.Append(' ');
	CSVGWriter::AppendNumber(&sz, 0.5);
	sz.Append(' ');
	CSVGWriter::AppendNumber(&sz, -3.254);
	sz.Append(' ');
	CSVGWriter::AppendNumber(&sz, -0.001);
	sz.Append(' ');
	CSVGWriter::AppendNumber(&sz, 7.071067);
	sz.Append(' ');
	CSVGWriter::AppendEm(&sz, 640, 64);
	sz.Append(' ');
	CSVGWriter::AppendEm(&sz, 100, 64);
	AssertString("12 0.5 -3.25 0 7.07 10em 1.56em", sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Only site paths are links.
//
//////////////////////////////////////////////////////////////////////////
void TestSVGWriterHrefs(void)
{
	AssertTrue(CSVGWriter::IsSafeHref("/libraries/supportlib/classes/CSpriteMap/"));
	AssertTrue(CSVGWriter::IsSafeHref("../classes/CImage/#getwidth"));
	AssertFalse(CSVGWriter::IsSafeHref("javascript:alert(1)"));
	AssertFalse(CSVGWriter::IsSafeHref("https://example.com/"));
	AssertFalse(CSVGWriter::IsSafeHref("/a b"));
	AssertFalse(CSVGWriter::IsSafeHref("/a?b=c"));
	AssertFalse(CSVGWriter::IsSafeHref("/a\"onclick=\"x"));
	AssertFalse(CSVGWriter::IsSafeHref(""));
	AssertFalse(CSVGWriter::IsSafeHref(NULL));
}


//////////////////////////////////////////////////////////////////////////
//
// A quarter arc counterclockwise (y up) is a small arc of sweep 1; three
// quarters clockwise a large arc of sweep 0; a full circle two halves.
//
//////////////////////////////////////////////////////////////////////////
void TestSVGWriterArcs(void)
{
	CVectorPath		cPath;
	CChars			sz;
	SFloat64Vec2	sCentre(0, 0);
	SFloat64Vec2	sStart(10, 0);
	SFloat64Vec2	sEnd(0, 10);

	cPath.Init();
	cPath.MoveTo(&sStart);
	cPath.ArcTo(&sEnd, &sCentre, false);
	sz.Init();
	AssertSize(2, CSVGWriter::AppendPartData(&sz, &cPath, 0));
	AssertString("M10 0 A10 10 0 0 1 0 10 Z", sz.Text());
	sz.Kill();
	cPath.Kill();

	cPath.Init();
	cPath.MoveTo(&sStart);
	cPath.ArcTo(&sEnd, &sCentre, true);
	sz.Init();
	CSVGWriter::AppendPartData(&sz, &cPath, 0);
	AssertString("M10 0 A10 10 0 1 0 0 10 Z", sz.Text());
	sz.Kill();
	cPath.Kill();

	cPath.Init();
	cPath.MoveTo(&sStart);
	cPath.ArcTo(&sStart, &sCentre, false);
	sz.Init();
	CSVGWriter::AppendPartData(&sz, &cPath, 0);
	AssertString("M10 0 A10 10 0 0 1 -10 0 A10 10 0 0 1 10 0 Z", sz.Text());
	sz.Kill();
	cPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The writer's format, against one expected file: the <svg> element and
// its title, a group, a rectangle, a rounded rectangle, a path of two
// parts drawn as two <path>s and an erasing part left out, text escaped
// with its control characters made spaces, anchors, a link, and a link
// refused.
//
//////////////////////////////////////////////////////////////////////////
void TestSVGWriterFile(void)
{
	CSVGWriter		cWriter;
	CVectorPath		cPath;
	CFileUtil		cFileUtil;
	SFloat64Vec2	sMinimum(16, 16);
	SFloat64Vec2	sMaximum(336, 144);
	SFloat64Vec2	sCentre(480, 80);

	cWriter.Init(64);
	cWriter.Begin(640, 192, "diagram", "A box & a circle");
	cWriter.BeginGroup("diagram-box");

	cPath.Init();
	AddVectorRoundedRectangle(&cPath, &sMinimum, &sMaximum, 8);
	cWriter.Path(&cPath, "diagram-box-fill");
	cPath.Kill();

	cWriter.Text(176, 96, "CSpriteMap<\"T\">\t& more", "diagram-title", SA_Middle);
	cWriter.Text(24, 136, "mpcImage", "diagram-member", SA_Start);
	cWriter.EndGroup();

	cPath.Init();
	cPath.BeginPart(true);
	cPath.AddCircle(&sCentre, 48, false);
	cPath.BeginPart(true);
	sMinimum = SFloat64Vec2(560, 32);
	sMaximum = SFloat64Vec2(624, 128);
	AddVectorRectangle(&cPath, &sMinimum, &sMaximum);
	cPath.BeginPart(false);
	AddVectorRectangle(&cPath, &sMinimum, &sMaximum);
	cWriter.Path(&cPath, "diagram-line");
	cPath.Kill();

	AssertTrue(cWriter.BeginLink("/libraries/supportlib/classes/CSpriteMap/"));
	cWriter.Text(624, 176, "end", NULL, SA_End);
	cWriter.EndLink();
	AssertFalse(cWriter.BeginLink("javascript:alert(1)"));
	cWriter.End();

	cFileUtil.MakeDir("Output" _FS_ "SVG");
	AssertTrue(cWriter.Write("Output" _FS_ "SVG" _FS_ "Writer.svg"));
	AssertFile("Input" _FS_ "SVG" _FS_ "Writer-expected.svg", "Output" _FS_ "SVG" _FS_ "Writer.svg");
	cWriter.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSVGWriter(void)
{
	BeginTests();

	TestSVGWriterNumbers();
	TestSVGWriterHrefs();
	TestSVGWriterArcs();
	TestSVGWriterFile();

	TestStatistics();
}
