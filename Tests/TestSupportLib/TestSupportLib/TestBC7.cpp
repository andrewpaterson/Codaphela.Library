#include <math.h>
#include <string.h>
#include "SupportLib/BC7.h"
#include "TestLib/Assert.h"


#define TEST_BC7_SIZE	16
#define TEST_BC7_IMAGES	8


//A block of each mode, and the texels (0xAARRGGBB) bc7enc's own decoder makes of it: random bits under each mode's
//bits, then blocks bc7enc encoded.
struct STestBC7Block
{
	uint8	auiBlock[BC7_BLOCK_BYTES];
	uint32	auiTexels[BC7_BLOCK_TEXELS];
};


static const STestBC7Block gasTestBC7Blocks[] =
{
	//Mode 0.
	{{0x61, 0x66, 0x15, 0x2A, 0xC7, 0xC2, 0x97, 0xC3, 0x2A, 0x8A, 0x19, 0xD3, 0x0F, 0x62, 0xEE, 0x9D},
	 {0xFF316A79, 0xFF3194C6, 0xFFB64864, 0xFFB95466, 0xFF313F2A, 0xFF313110, 0xFFBB5F69, 0xFFBD6B6B,
	  0xFF3186AC, 0xFF46BC49, 0xFF2FCA36, 0xFFB64864, 0xFF52B552, 0xFF3BC33F, 0xFF23D22C, 0xFF17D923}},
	//Mode 1.
	{{0xAA, 0x2F, 0xAA, 0xA5, 0x6D, 0x14, 0x22, 0xB0, 0x8E, 0x75, 0x69, 0xC1, 0x80, 0xF6, 0xD3, 0x1C},
	 {0xFFB797CE, 0xFFA756E5, 0xFF796966, 0xFF688560, 0xFFAF76DA, 0xFFBBA7C9, 0xFF688560, 0xFFAF76DA,
	  0xFFA756E5, 0xFF9C2E71, 0xFFA346EB, 0xFFBBA7C9, 0xFF943C6E, 0xFF717763, 0xFFA346EB, 0xFFBFB7C3}},
	//Mode 2.
	{{0xBC, 0x7C, 0xF4, 0x45, 0xE7, 0x2A, 0xA1, 0x00, 0x05, 0x64, 0xED, 0x52, 0x44, 0xCE, 0x2C, 0x7E},
	 {0xFFF7AD00, 0xFFF7AD00, 0xFFD4A544, 0xFFAF9C8A, 0xFF291073, 0xFFF784D6, 0xFF8C94CE, 0xFFF7AD00,
	  0xFFD30D60, 0xFFD30D60, 0xFFB35EB6, 0xFFF7AD00, 0xFFD11C76, 0xFFCE298C, 0xFF291073, 0xFFD4A544}},
	//Mode 3.
	{{0x88, 0x4D, 0xF2, 0x08, 0x36, 0x04, 0x14, 0xB5, 0x90, 0x57, 0xA4, 0x88, 0x5C, 0xEA, 0xF9, 0xC5},
	 {0xFF692BA3, 0xFFF34157, 0xFF10A248, 0xFF527B3C, 0xFFB0367C, 0xFFB0367C, 0xFFB0367C, 0xFFD82C22,
	  0xFF692BA3, 0xFFB0367C, 0xFFF34157, 0xFFD82C22, 0xFF692BA3, 0xFF692BA3, 0xFF2620C8, 0xFFF34157}},
	//Mode 4.
	{{0xD0, 0xA2, 0xA4, 0xF0, 0x58, 0xA2, 0x7A, 0xCE, 0x30, 0x4E, 0x90, 0x61, 0xC9, 0x4A, 0x39, 0xEF},
	 {0x4A10247B, 0x3717AA74, 0x1125AA66, 0x4A10247B, 0x1125AA66, 0x37175074, 0x37177E74, 0x11255066,
	  0x37172474, 0x41147E78, 0x1B22506A, 0x241E246D, 0x2E1BAA71, 0x11255066, 0x2E1B7E71, 0x08292463}},
	//Mode 5.
	{{0xE0, 0x7B, 0x0A, 0xFC, 0x4E, 0x04, 0xD5, 0x4A, 0xE3, 0x49, 0xB0, 0xDF, 0x89, 0xEE, 0xEE, 0xFE},
	 {0x89F7E1B5, 0x89F7E1C8, 0x4028EFB5, 0x4028EFC8, 0x89F7E1C8, 0x71B3E6D2, 0x586CEAC8, 0x89F7E1D2,
	  0x89F7E1C8, 0x586CEAD2, 0x71B3E6C8, 0x4028EFD2, 0x4028EFC8, 0x4028EFD2, 0x586CEAD2, 0x4028EFD2}},
	//Mode 6.
	{{0x40, 0xD8, 0x24, 0x2B, 0x19, 0x2A, 0x24, 0x2B, 0xAA, 0x48, 0x04, 0x00, 0x9D, 0xD6, 0x17, 0xF0},
	 {0x344D8361, 0x46395339, 0x3F416749, 0x31518C68, 0x31518C68, 0x2460B286, 0x2460B286, 0x2460B286,
	  0x4F2E3824, 0x423E5E42, 0x38487858, 0x4F2E3824, 0x3B456F51, 0x275CA97F, 0x2460B286, 0x56262414}},
	//Mode 7.
	{{0x80, 0xB9, 0xF1, 0x7F, 0xB7, 0x14, 0x67, 0x6F, 0x86, 0x4B, 0x8C, 0xC6, 0x06, 0x02, 0xB4, 0xC7},
	 {0xA67463C4, 0x41FB8A30, 0x41FB8A30, 0x96346DEF, 0xA67463C4, 0x96346DEF, 0x41FB8A30, 0x41FB8A30,
	  0xB7B75898, 0xB7B75898, 0x35F2916C, 0x1CDF9EE7, 0x1CDF9EE7, 0x96346DEF, 0xB7B75898, 0x35F2916C}},
	//Mode 1: a gradient along the block.
	{{0x36, 0x00, 0xC7, 0x83, 0xFF, 0x3A, 0x9D, 0xCF, 0xF3, 0x3C, 0x10, 0x8D, 0xF5, 0xEF, 0x72, 0x0A},
	 {0xFF00FD3C, 0xFF10F23C, 0xFF20E73C, 0xFF2FDB3C, 0xFF41CF3C, 0xFF51C43C, 0xFF60B83C, 0xFF70AD3C,
	  0xFF819D3C, 0xFF91923C, 0xFFA1863C, 0xFFB07B3C, 0xFFC26E3C, 0xFFD2633C, 0xFFE1573C, 0xFFF14C3C}},
	//Mode 1: red across and green down.
	{{0x02, 0x8B, 0x12, 0xCB, 0xC1, 0xBE, 0x07, 0x00, 0x00, 0x00, 0x80, 0x5F, 0x6A, 0x5B, 0xE9, 0x07},
	 {0xFF2C0400, 0xFF2C0400, 0xFFC90400, 0xFFC90400, 0xFF2B4600, 0xFF2B4600, 0xFFC84600, 0xFFC84600,
	  0xFF29AB00, 0xFF29AB00, 0xFFC6AB00, 0xFFC6AB00, 0xFF28ED00, 0xFF28ED00, 0xFFC5ED00, 0xFFC5ED00}},
	//Mode 6: an alpha ramp.
	{{0x40, 0x32, 0x59, 0x26, 0xCB, 0x64, 0x00, 0x7F, 0x10, 0x32, 0x54, 0x76, 0x98, 0xBA, 0xDC, 0xFE},
	 {0x00C86432, 0x10C86432, 0x24C86432, 0x34C86432, 0x43C86432, 0x53C86432, 0x67C86432, 0x77C86432,
	  0x87C86432, 0x97C86432, 0xABC86432, 0xBBC86432, 0xCAC86432, 0xDAC86432, 0xEEC86432, 0xFEC86432}},
};


static uint32 guiTestBC7Seed;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint32 TestBC7Random(void)
{
	guiTestBC7Seed = guiTestBC7Seed * 1664525 + 1013904223;
	return guiTestBC7Seed >> 8;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint32 TestBC7Texel(int32 a, int32 r, int32 g, int32 b)
{
	return ((uint32)a << 24) | ((uint32)r << 16) | ((uint32)g << 8) | (uint32)b;
}


//////////////////////////////////////////////////////////////////////////
//
// A block's 16 texels from 0xAARRGGBBs to red, green, blue and alpha
// bytes.
//
//////////////////////////////////////////////////////////////////////////
static void TestBC7ToRGBA(uint8* puiRGBA, uint32* puiTexels)
{
	int32	i;

	for (i = 0; i < BC7_BLOCK_TEXELS; i++)
	{
		puiRGBA[i * 4 + 0] = (uint8)(puiTexels[i] >> 16);
		puiRGBA[i * 4 + 1] = (uint8)(puiTexels[i] >> 8);
		puiRGBA[i * 4 + 2] = (uint8)puiTexels[i];
		puiRGBA[i * 4 + 3] = (uint8)(puiTexels[i] >> 24);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each mode's block decodes to the texels bc7enc's decoder makes of it.
// A first byte of 0 is the reserved mode: false, and every byte 0.
//
//////////////////////////////////////////////////////////////////////////
void TestBC7DecodeKnownBlocks(void)
{
	size	i;
	uint8	auiExpected[BC7_BLOCK_TEXELS * 4];
	uint8	auiRGBA[BC7_BLOCK_TEXELS * 4];
	uint8	auiBlock[BC7_BLOCK_BYTES];
	uint8	auiZero[BC7_BLOCK_TEXELS * 4];

	for (i = 0; i < sizeof(gasTestBC7Blocks) / sizeof(STestBC7Block); i++)
	{
		TestBC7ToRGBA(auiExpected, (uint32*)gasTestBC7Blocks[i].auiTexels);
		AssertTrue(BC7Decode(auiRGBA, (uint8*)gasTestBC7Blocks[i].auiBlock));
		AssertMemory(auiExpected, auiRGBA, BC7_BLOCK_TEXELS * 4);
	}

	memset(auiBlock, 0, BC7_BLOCK_BYTES);
	auiBlock[5] = 0x55;
	memset(auiRGBA, 0x77, BC7_BLOCK_TEXELS * 4);
	memset(auiZero, 0, BC7_BLOCK_TEXELS * 4);
	AssertFalse(BC7Decode(auiRGBA, auiBlock));
	AssertMemory(auiZero, auiRGBA, BC7_BLOCK_TEXELS * 4);
}


//////////////////////////////////////////////////////////////////////////
//
// iImage of the images encoded: a checker, noise, a flat colour, a
// gradient, normals, an alpha gradient, an alpha cut-out and a grey ramp.
//
//////////////////////////////////////////////////////////////////////////
static void TestBC7Image(uint32* puiTexels, int32 iImage)
{
	int32	x;
	int32	y;
	int32	i;
	int32	iGrey;
	float32	fX;
	float32	fY;
	float32	fZ;

	guiTestBC7Seed = 12345;
	for (y = 0; y < TEST_BC7_SIZE; y++)
	{
		for (x = 0; x < TEST_BC7_SIZE; x++)
		{
			i = y * TEST_BC7_SIZE + x;
			switch (iImage)
			{
			case 0:
				puiTexels[i] = ((x / 4 + y / 4) & 1) ? 0xFFFFFFFF : 0xFF000000;
				break;
			case 1:
				puiTexels[i] = TestBC7Texel(255, TestBC7Random() & 255, TestBC7Random() & 255, TestBC7Random() & 255);
				break;
			case 2:
				puiTexels[i] = TestBC7Texel(255, 87, 143, 201);
				break;
			case 3:
				puiTexels[i] = TestBC7Texel(255, x * 16, y * 16, 255 - (x + y) * 8);
				break;
			case 4:
				fX = 0.6f * cosf(x * 0.62f) * sinf(y * 0.34f);
				fY = 0.6f * sinf(x * 0.26f + y * 0.58f);
				fZ = sqrtf(1.0f - fX * fX - fY * fY);
				puiTexels[i] = TestBC7Texel(255, (int32)((fX + 1.0f) * 127.5f + 0.5f), (int32)((fY + 1.0f) * 127.5f + 0.5f), (int32)((fZ + 1.0f) * 127.5f + 0.5f));
				break;
			case 5:
				puiTexels[i] = TestBC7Texel(x * 16, 255 - y * 16, 128, y * 16);
				break;
			case 6:
				puiTexels[i] = TestBC7Texel((((x - 8) * (x - 8) + (y - 8) * (y - 8)) < 25) ? 255 : 0, 10 + x * 12, 200 - y * 8, 77);
				break;
			case 7:
				iGrey = x * 8 + y * 2;
				puiTexels[i] = TestBC7Texel(255, iGrey, iGrey, iGrey);
				break;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The most any channel of any texel is out by, and the root mean square
// of every channel's error, times 1000.
//
//////////////////////////////////////////////////////////////////////////
static void TestBC7Error(uint32* puiExpected, uint32* puiActual, int32 iTexels, int32* piMax, int32* piRMS1000)
{
	int32	i;
	int32	iChannel;
	int32	iDifference;
	float32	fSum;

	*piMax = 0;
	fSum = 0;
	for (i = 0; i < iTexels; i++)
	{
		for (iChannel = 0; iChannel < 4; iChannel++)
		{
			iDifference = (int32)((puiExpected[i] >> (iChannel * 8)) & 0xFF) - (int32)((puiActual[i] >> (iChannel * 8)) & 0xFF);
			if (iDifference < 0)
			{
				iDifference = -iDifference;
			}
			if (iDifference > *piMax)
			{
				*piMax = iDifference;
			}
			fSum += (float32)(iDifference * iDifference);
		}
	}
	*piRMS1000 = (int32)(sqrtf(fSum / (iTexels * 4)) * 1000.0f);
}


//////////////////////////////////////////////////////////////////////////
//
// Each image encoded and decoded, perceptually and linearly, with no
// more effort and with more, stays within its error.  The bounds are
// what the encoder does with some room, as Debug's and Release's floats
// may choose a block's endpoints a little differently.  An opaque image's
// blocks are modes 1 and 6, and decode with alpha 255 exactly
// (bOpaqueAlpha).  Noise is mostly a check that nothing breaks.
//
//////////////////////////////////////////////////////////////////////////
void TestBC7EncodeDecode(void)
{
	CBC7Encoder		cEncoder;
	SBC7Settings	sSettings;
	uint32			auiTexels[TEST_BC7_SIZE * TEST_BC7_SIZE];
	uint32			auiDecoded[TEST_BC7_SIZE * TEST_BC7_SIZE];
	uint8			auiBlocks[(TEST_BC7_SIZE / 4) * (TEST_BC7_SIZE / 4) * BC7_BLOCK_BYTES];
	int32			iImage;
	int32			iSettings;
	int32			iMax;
	int32			iRMS1000;
	int32			iBlock;
	uint8			uiFirstByte;
	bool			bOpaque;

	//The most out by, and the root mean square error times 1000, for each image.
	//The grey ramp's colour is a step out in about half its texels (2 at most) where bc7enc's was exact: its alpha (254
	//everywhere, an RMS of 0.5) is exact instead (bOpaqueAlpha).
	static const int32	aiMaxBounds[TEST_BC7_IMAGES] = { 1, 200, 1, 14, 42, 2, 26, 2 };
	static const int32	aiRMSBounds[TEST_BC7_IMAGES] = { 500, 50000, 500, 5500, 7500, 1000, 5000, 700 };

	cEncoder.Init();

	for (iSettings = 0; iSettings < 3; iSettings++)
	{
		sSettings.Init(iSettings != 0, (iSettings == 2) ? 2 : 0);
		for (iImage = 0; iImage < TEST_BC7_IMAGES; iImage++)
		{
			TestBC7Image(auiTexels, iImage);
			cEncoder.EncodeTexels(auiBlocks, auiTexels, TEST_BC7_SIZE, TEST_BC7_SIZE, &sSettings);
			BC7DecodeTexels(auiDecoded, auiBlocks, TEST_BC7_SIZE, TEST_BC7_SIZE);
			TestBC7Error(auiTexels, auiDecoded, TEST_BC7_SIZE * TEST_BC7_SIZE, &iMax, &iRMS1000);
			AssertTrue(iMax <= aiMaxBounds[iImage]);
			AssertTrue(iRMS1000 <= aiRMSBounds[iImage]);

			bOpaque = (iImage != 5) && (iImage != 6);
			if (bOpaque)
			{
				for (iBlock = 0; iBlock < TEST_BC7_SIZE * TEST_BC7_SIZE; iBlock++)
				{
					AssertInt(0xFF, (int32)(auiDecoded[iBlock] >> 24));
				}
				for (iBlock = 0; iBlock < (TEST_BC7_SIZE / 4) * (TEST_BC7_SIZE / 4); iBlock++)
				{
					uiFirstByte = auiBlocks[iBlock * BC7_BLOCK_BYTES];
					AssertTrue(((uiFirstByte & 0x3) == 0x2) || ((uiFirstByte & 0x7F) == 0x40));
				}
			}
		}
	}

	cEncoder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Red, green and blue exactly; alpha exactly, or within one for a block
// with alpha.
//
//////////////////////////////////////////////////////////////////////////
static void TestBC7AssertFlat(uint8* puiExpected, uint8* puiActual, bool bExactAlpha)
{
	int32	i;
	int32	iAlpha;

	for (i = 0; i < BC7_BLOCK_TEXELS; i++)
	{
		AssertInt(puiExpected[i * 4 + 0], puiActual[i * 4 + 0]);
		AssertInt(puiExpected[i * 4 + 1], puiActual[i * 4 + 1]);
		AssertInt(puiExpected[i * 4 + 2], puiActual[i * 4 + 2]);
		iAlpha = (int32)puiExpected[i * 4 + 3] - (int32)puiActual[i * 4 + 3];
		AssertTrue(bExactAlpha ? (iAlpha == 0) : ((iAlpha >= -1) && (iAlpha <= 1)));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A block's Encode says whether it had alpha.  A flat opaque colour is
// exact; with alpha, its alpha may be one out.
//
//////////////////////////////////////////////////////////////////////////
void TestBC7EncodeBlock(void)
{
	CBC7Encoder		cEncoder;
	SBC7Settings	sSettings;
	uint32			auiTexels[BC7_BLOCK_TEXELS];
	uint8			auiRGBA[BC7_BLOCK_TEXELS * 4];
	uint8			auiDecoded[BC7_BLOCK_TEXELS * 4];
	uint8			auiBlock[BC7_BLOCK_BYTES];
	int32			i;

	cEncoder.Init();
	sSettings.Init(true);

	for (i = 0; i < BC7_BLOCK_TEXELS; i++)
	{
		auiTexels[i] = TestBC7Texel(255, 40, 180, 220);
	}
	TestBC7ToRGBA(auiRGBA, auiTexels);
	AssertFalse(cEncoder.Encode(auiBlock, auiRGBA, &sSettings));
	AssertTrue(BC7Decode(auiDecoded, auiBlock));
	TestBC7AssertFlat(auiRGBA, auiDecoded, true);

	auiTexels[7] = TestBC7Texel(254, 40, 180, 220);
	TestBC7ToRGBA(auiRGBA, auiTexels);
	AssertTrue(cEncoder.Encode(auiBlock, auiRGBA, &sSettings));
	AssertTrue(BC7Decode(auiDecoded, auiBlock));
	TestBC7AssertFlat(auiRGBA, auiDecoded, false);

	cEncoder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An image whose sides aren't multiples of 4: its last blocks repeat its
// last column and row, and decoding writes only its own texels.  Blocks
// go across then down.
//
//////////////////////////////////////////////////////////////////////////
void TestBC7Texels(void)
{
	CBC7Encoder		cEncoder;
	SBC7Settings	sSettings;
	uint32			auiTexels[10 * 6];
	uint32			auiDecoded[10 * 6 + 1];
	uint8			auiBlocks[3 * 2 * BC7_BLOCK_BYTES];
	uint8			auiRGBA[BC7_BLOCK_TEXELS * 4];
	uint8			auiBlock[BC7_BLOCK_BYTES];
	int32			x;
	int32			y;
	int32			i;

	AssertLSize((lsize)3 * 2 * BC7_BLOCK_BYTES, BC7BlocksBytes(10, 6));
	AssertLSize((lsize)BC7_BLOCK_BYTES, BC7BlocksBytes(4, 4));
	AssertLSize((lsize)64 * 64 * BC7_BLOCK_BYTES, BC7BlocksBytes(256, 256));

	cEncoder.Init();
	sSettings.Init(false);

	//Flat columns of four colours: every block exact.
	for (y = 0; y < 6; y++)
	{
		for (x = 0; x < 10; x++)
		{
			auiTexels[y * 10 + x] = (x < 4) ? 0xFF102030 : ((x < 8) ? 0xFF405060 : ((y < 4) ? 0xFF708090 : 0xFFA0B0C0));
		}
	}
	cEncoder.EncodeTexels(auiBlocks, auiTexels, 10, 6, &sSettings);

	auiDecoded[10 * 6] = 0x12345678;
	BC7DecodeTexels(auiDecoded, auiBlocks, 10, 6);
	for (i = 0; i < 10 * 6; i++)
	{
		AssertIntHex(auiTexels[i] & 0xFFFFFF, auiDecoded[i] & 0xFFFFFF);
		AssertInt(0xFF, (int32)(auiDecoded[i] >> 24));
	}
	AssertIntHex(0x12345678, auiDecoded[10 * 6]);

	//The third block across in the second row is columns 8 and 9 of rows 4 and 5, repeated: one colour.
	for (y = 0; y < 4; y++)
	{
		for (x = 0; x < 4; x++)
		{
			i = (y * 4 + x) * 4;
			auiRGBA[i + 0] = 0xA0;
			auiRGBA[i + 1] = 0xB0;
			auiRGBA[i + 2] = 0xC0;
			auiRGBA[i + 3] = 0xFF;
		}
	}
	cEncoder.Encode(auiBlock, auiRGBA, &sSettings);
	AssertMemory(auiBlock, &auiBlocks[5 * BC7_BLOCK_BYTES], BC7_BLOCK_BYTES);

	cEncoder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Random opaque blocks: bc7enc's (bOpaqueAlpha off) decode some with alpha
// 254, as its mode 6 p bits are chosen for colour alone (2,607 texels of
// 32,000); with bOpaqueAlpha every one decodes with alpha 255, and the
// colour is about as good (a sum of squared errors of 4,878,785 against
// 4,879,966 here).
//
//////////////////////////////////////////////////////////////////////////
void TestBC7OpaqueAlpha(void)
{
	CBC7Encoder		cEncoder;
	SBC7Settings	sSettings;
	uint32			auiTexels[BC7_BLOCK_TEXELS];
	uint8			auiRGBA[BC7_BLOCK_TEXELS * 4];
	uint8			auiDecoded[BC7_BLOCK_TEXELS * 4];
	uint8			auiBlock[BC7_BLOCK_BYTES];
	int32			aiNot255[2];
	int64			aiSquares[2];
	int32			iBlock;
	int32			iPass;
	int32			i;
	int32			c;
	int32			iDifference;
	uint32			uiBase;

	cEncoder.Init();
	for (iPass = 0; iPass < 2; iPass++)
	{
		sSettings.Init(true);
		sSettings.bOpaqueAlpha = iPass == 1;
		guiTestBC7Seed = 1234;
		aiNot255[iPass] = 0;
		aiSquares[iPass] = 0;
		for (iBlock = 0; iBlock < 2000; iBlock++)
		{
			//A colour and small changes round it, as most of a texture's blocks are.
			uiBase = TestBC7Random();
			for (i = 0; i < BC7_BLOCK_TEXELS; i++)
			{
				auiTexels[i] = TestBC7Texel(255, (int32)((uiBase >> 16) & 0xFF) + (int32)(TestBC7Random() % 24) - 12, (int32)((uiBase >> 8) & 0xFF) + (int32)(TestBC7Random() % 24) - 12, (int32)(uiBase & 0xFF) + (int32)(TestBC7Random() % 24) - 12);
			}
			TestBC7ToRGBA(auiRGBA, auiTexels);
			AssertFalse(cEncoder.Encode(auiBlock, auiRGBA, &sSettings));
			AssertTrue(BC7Decode(auiDecoded, auiBlock));
			for (i = 0; i < BC7_BLOCK_TEXELS; i++)
			{
				aiNot255[iPass] += (auiDecoded[i * 4 + 3] != 255) ? 1 : 0;
				for (c = 0; c < 3; c++)
				{
					iDifference = (int32)auiRGBA[i * 4 + c] - (int32)auiDecoded[i * 4 + c];
					aiSquares[iPass] += iDifference * iDifference;
				}
			}
		}
	}
	cEncoder.Kill();

	AssertTrue(aiNot255[0] > 0);
	AssertInt(0, aiNot255[1]);
	AssertTrue(aiSquares[1] * 100 <= aiSquares[0] * 105);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestBC7(void)
{
	BeginTests();

	TestBC7DecodeKnownBlocks();
	TestBC7EncodeBlock();
	TestBC7EncodeDecode();
	TestBC7Texels();
	TestBC7OpaqueAlpha();

	TestStatistics();
}

