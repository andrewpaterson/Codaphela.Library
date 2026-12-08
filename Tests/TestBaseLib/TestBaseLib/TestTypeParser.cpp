#include "BaseLib/TypeParser.h"
#include "BaseLib/Float32Vec3.h"
#include "BaseLib/Int32Vec2.h"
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
//
//////////////////////////////////////////////////////////////////////////
void TestTypeParser(void)
{
	BeginTests();

	TestTypeParserVectorBrackets();

	TestStatistics();
}

