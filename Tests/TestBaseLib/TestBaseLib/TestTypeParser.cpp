#include "BaseLib/TypeParser.h"
#include "BaseLib/GuidClass.h"
#include "BaseLib/TextParser.h"
#include "BaseLib/Float32Vec2.h"
#include "BaseLib/Float32Vec3.h"
#include "BaseLib/Float32Vec4.h"
#include "BaseLib/Int32Vec2.h"
#include "BaseLib/Int32Vec3.h"
#include "BaseLib/Int32Vec4.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// Parse gives a vector's parser the brackets and separator it was given:
// "(1.5;2;-3)" with '(', ';' and ')'.  It passed none of them on, so only
// the defaults ("1,2,3") parsed.  PT_M2int32's are int32s, an int being
// 16 bits on the W65C816.
//
//////////////////////////////////////////////////////////////////////////
void TestTypeParserVectorBrackets(void)
{
	CTypeParser		cParser;
	SFloat32Vec3	sFloat3;
	SInt32Vec2		sInt2;

	cParser.Init("(1.5;2;-3)");
	AssertTritrue(cParser.Parse(PT_M3float32, &sFloat3, sizeof(SFloat32Vec3), '(', ';', ')'));
	AssertFloat(1.5f, sFloat3.x, 3);
	AssertFloat(2.0f, sFloat3.y, 3);
	AssertFloat(-3.0f, sFloat3.z, 3);
	cParser.Kill();

	cParser.Init("[4:5]");
	AssertTritrue(cParser.Parse(PT_M2int32, &sInt2, sizeof(SInt32Vec2), '[', ':', ']'));
	AssertInt(4, sInt2.x);
	AssertInt(5, sInt2.y);
	cParser.Kill();

	cParser.Init("6,7");
	AssertTritrue(cParser.Parse(PT_M2int32, &sInt2, sizeof(SInt32Vec2)));
	AssertInt(6, sInt2.x);
	AssertInt(7, sInt2.y);
	cParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A vector with a part missing puts the position back, keeps none on the text
// parser's stack but Init's, and leaves the caller's vector alone.
//
//////////////////////////////////////////////////////////////////////////
void TestTypeParserVectorFailures(void)
{
	CTextParser		cTextParser;
	CTypeParser		cParser;
	SFloat32Vec2	sFloat2;
	SFloat32Vec3	sFloat3;
	SFloat32Vec4	sFloat4;
	SInt32Vec2		sInt2;
	SInt32Vec3		sInt3;
	SInt32Vec4		sInt4;

	cTextParser.Init(" (1, 2; 3");
	cParser.Init(&cTextParser);
	sFloat2.Init(7, 8);
	AssertTristate(TRIFALSE, cParser.ParseFloat2(&sFloat2, '[', ',', ']'));
	AssertTristate(TRIFALSE, cParser.ParseFloat2(&sFloat2, '(', ';', ')'));
	AssertTristate(TRIFALSE, cParser.ParseFloat2(&sFloat2, '(', ',', ')'));
	AssertTristate(TRIFALSE, cParser.ParseFloat3(&sFloat3, '(', ',', ')'));
	AssertTristate(TRIFALSE, cParser.ParseFloat4(&sFloat4, '(', ',', ')'));
	AssertTristate(TRIFALSE, cParser.ParseInt2(&sInt2, '(', ',', ')'));
	AssertTristate(TRIFALSE, cParser.ParseInt3(&sInt3, '(', ',', ')'));
	AssertTristate(TRIFALSE, cParser.ParseInt4(&sInt4, '(', ',', ')'));
	AssertLSize(0, cTextParser.Column());
	AssertSize(1, cTextParser.masPositions.NumElements());
	AssertFloat(7.0f, sFloat2.x, 3);
	AssertFloat(8.0f, sFloat2.y, 3);
	AssertTritrue(cParser.ParseInt2(&sInt2, '(', ',', ';'));
	AssertInt(1, sInt2.x);
	AssertInt(2, sInt2.y);
	cParser.Kill();
	cTextParser.Kill();

	//The text ends in the vector.
	cTextParser.Init("1,2");
	cParser.Init(&cTextParser);
	AssertTrierror(cParser.ParseFloat3(&sFloat3));
	AssertTrierror(cParser.ParseInt3(&sInt3));
	AssertLSize(0, cTextParser.Column());
	AssertSize(1, cTextParser.masPositions.NumElements());
	cParser.Kill();
	cTextParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The words mean what they say, as the digits do.
//
//////////////////////////////////////////////////////////////////////////
void TestTypeParserBool(void)
{
	CTypeParser		cParser;
	bool			b;

	cParser.Init("true False 1 0 TRUE");
	b = false;
	AssertTritrue(cParser.ParseBool(&b));
	AssertTrue(b);
	AssertTritrue(cParser.ParseBool(&b));
	AssertFalse(b);
	AssertTritrue(cParser.ParseBool(&b));
	AssertTrue(b);
	AssertTritrue(cParser.ParseBool(&b));
	AssertFalse(b);
	AssertTritrue(cParser.ParseBool(&b));
	AssertTrue(b);
	cParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What Append writes, Init reads.
//
//////////////////////////////////////////////////////////////////////////
void TestGuidClassAppend(void)
{
	CGuidClass		cGuid;
	CGuidClass		cRead;
	CChars			sz;

	AssertTritrue(cGuid.Init("3F2504E0-4F89-11D3-9A0C-0305E82C3301"));
	sz.Init();
	cGuid.Append(&sz);
	AssertString("{3f2504e0-4f89-11d3-9a0c-0305e82c3301}", sz.Text());
	AssertTritrue(cRead.Init(sz.Text()));
	AssertInt(0, memcmp(&cGuid, &cRead, sizeof(CGuidClass)));
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTypeParser(void)
{
	BeginTests();

	TestTypeParserVectorBrackets();
	TestTypeParserVectorFailures();
	TestTypeParserBool();
	TestGuidClassAppend();

	TestStatistics();
}

