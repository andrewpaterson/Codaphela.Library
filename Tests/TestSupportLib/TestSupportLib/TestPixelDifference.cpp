#include <string.h>
#include "SupportLib/PixelDifference.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPixelDifferenceFind(void)
{
	uint8		auiFirst[4 * 3 * 2];  //4 pixels of 2 bytes a row.
	uint8		auiSecond[10 * 3];  //The same, with 2 bytes after each row.
	CInt32Rect	cDiffers;

	memset(auiFirst, 7, sizeof(auiFirst));
	memset(auiSecond, 7, sizeof(auiSecond));
	auiSecond[8] = 1;  //After the first row's pixels.
	AssertLong(0, FindPixelDifference(auiFirst, 8, auiSecond, 10, 2, 4, 3, &cDiffers));

	//Both of a pixel's bytes are one pixel.
	auiSecond[10 + 2] = 1;
	auiSecond[10 + 3] = 1;
	auiSecond[20 + 7] = 1;
	AssertLong(2, FindPixelDifference(auiFirst, 8, auiSecond, 10, 2, 4, 3, &cDiffers));
	AssertInt(1, cDiffers.GetLeft());
	AssertInt(1, cDiffers.GetTop());
	AssertInt(4, cDiffers.GetRight());
	AssertInt(3, cDiffers.GetBottom());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPixelDifferenceAppend(void)
{
	CChars		sz;
	CInt32Rect	cDiffers;

	cDiffers.Init(3, 4, 8, 9);
	sz.Init("They differ in ");
	AppendPixelDifference(&sz, 12, &cDiffers);
	AssertString("They differ in 12 pixels from [3, 4] to [8, 9]", sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPixelDifference(void)
{
	BeginTests();

	TestPixelDifferenceFind();
	TestPixelDifferenceAppend();

	TestStatistics();
}

