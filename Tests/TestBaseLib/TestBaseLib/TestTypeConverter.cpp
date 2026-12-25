#include "BaseLib/TypeConverter.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTypeConverterFloat64ScaleTruncateToInt8(void)
{
	int8	i8;
	float64	f64;

	f64 = -2;		gcTypeConverter.Do(PT_int8, &i8, PT_float64, &f64);
	AssertInt(-128, i8);

	f64 = -1.5;		gcTypeConverter.Do(PT_int8, &i8, PT_float64, &f64);
	AssertInt(-128, i8);

	f64 = -1;		gcTypeConverter.Do(PT_int8, &i8, PT_float64, &f64);
	AssertInt(-128, i8);

	f64 = -0.999;	gcTypeConverter.Do(PT_int8, &i8, PT_float64, &f64);
	AssertInt(-127, i8);

	f64 = -0.9922;	gcTypeConverter.Do(PT_int8, &i8, PT_float64, &f64);
	AssertInt(-127, i8);

	f64 = -0.9921;	gcTypeConverter.Do(PT_int8, &i8, PT_float64, &f64);
	AssertInt(-126, i8);

	f64 = -0.99;	gcTypeConverter.Do(PT_int8, &i8, PT_float64, &f64);
	AssertInt(-126, i8);

	f64 = -0.5;		gcTypeConverter.Do(PT_int8, &i8, PT_float64, &f64);
	AssertInt(-64, i8);

	f64 = -0.01;	gcTypeConverter.Do(PT_int8, &i8, PT_float64, &f64);
	AssertInt(-1, i8);

	f64 = -0.001;	gcTypeConverter.Do(PT_int8, &i8, PT_float64, &f64);
	AssertInt(0, i8);

	f64 = -0.0;		gcTypeConverter.Do(PT_int8, &i8, PT_float64, &f64);
	AssertInt(0, i8);


	f64 = 2;		gcTypeConverter.Do(PT_int8, &i8, PT_float64, &f64);
	AssertInt(127, i8);

	f64 = 1.5;		gcTypeConverter.Do(PT_int8, &i8, PT_float64, &f64);
	AssertInt(127, i8);

	f64 = -1;		gcTypeConverter.Do(PT_int8, &i8, PT_float64, &f64);
	AssertInt(-128, i8);

	f64 = 0.999;	gcTypeConverter.Do(PT_int8, &i8, PT_float64, &f64);
	AssertInt(126, i8);

	f64 = 0.9922;	gcTypeConverter.Do(PT_int8, &i8, PT_float64, &f64);
	AssertInt(126, i8);

	f64 = 0.9921;	gcTypeConverter.Do(PT_int8, &i8, PT_float64, &f64);
	AssertInt(125, i8);

	f64 = 0.9842;	gcTypeConverter.Do(PT_int8, &i8, PT_float64, &f64);
	AssertInt(124, i8);

	f64 = 0.5;		gcTypeConverter.Do(PT_int8, &i8, PT_float64, &f64);
	AssertInt(63, i8);

	f64 = 0.01;		gcTypeConverter.Do(PT_int8, &i8, PT_float64, &f64);
	AssertInt(1, i8);

	f64 = 0.001;	gcTypeConverter.Do(PT_int8, &i8, PT_float64, &f64);
	AssertInt(0, i8);

	f64 = 0.0;		gcTypeConverter.Do(PT_int8, &i8, PT_float64, &f64);
	AssertInt(0, i8);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTypeConverterFloat32ScaleTruncateToInt8(void)
{
	int8	i8;
	float32	f32;

	f32 = -2;		gcTypeConverter.Do(PT_int8, &i8, PT_float32, &f32);
	AssertInt(-128, i8);

	f32 = -1.5;		gcTypeConverter.Do(PT_int8, &i8, PT_float32, &f32);
	AssertInt(-128, i8);

	f32 = -1;		gcTypeConverter.Do(PT_int8, &i8, PT_float32, &f32);
	AssertInt(-128, i8);

	f32 = -0.999;	gcTypeConverter.Do(PT_int8, &i8, PT_float32, &f32);
	AssertInt(-127, i8);

	f32 = -0.9922;	gcTypeConverter.Do(PT_int8, &i8, PT_float32, &f32);
	AssertInt(-127, i8);

	f32 = -0.9921;	gcTypeConverter.Do(PT_int8, &i8, PT_float32, &f32);
	AssertInt(-126, i8);

	f32 = -0.99;	gcTypeConverter.Do(PT_int8, &i8, PT_float32, &f32);
	AssertInt(-126, i8);

	f32 = -0.5;		gcTypeConverter.Do(PT_int8, &i8, PT_float32, &f32);
	AssertInt(-64, i8);

	f32 = -0.75;	gcTypeConverter.Do(PT_int8, &i8, PT_float32, &f32);
	AssertInt(-96, i8);

	f32 = -0.01;	gcTypeConverter.Do(PT_int8, &i8, PT_float32, &f32);
	AssertInt(-1, i8);

	f32 = -0.001;	gcTypeConverter.Do(PT_int8, &i8, PT_float32, &f32);
	AssertInt(0, i8);

	f32 = -0.0;		gcTypeConverter.Do(PT_int8, &i8, PT_float32, &f32);
	AssertInt(0, i8);

	f32 = 0.75;		gcTypeConverter.Do(PT_int8, &i8, PT_float32, &f32);
	AssertInt(95, i8);

	f32 = 2;		gcTypeConverter.Do(PT_int8, &i8, PT_float32, &f32);
	AssertInt(127, i8);

	f32 = 1.5;		gcTypeConverter.Do(PT_int8, &i8, PT_float32, &f32);
	AssertInt(127, i8);

	f32 = -1;		gcTypeConverter.Do(PT_int8, &i8, PT_float32, &f32);
	AssertInt(-128, i8);

	f32 = 0.999;	gcTypeConverter.Do(PT_int8, &i8, PT_float32, &f32);
	AssertInt(126, i8);

	f32 = 0.9922;	gcTypeConverter.Do(PT_int8, &i8, PT_float32, &f32);
	AssertInt(126, i8);

	f32 = 0.9921;	gcTypeConverter.Do(PT_int8, &i8, PT_float32, &f32);
	AssertInt(125, i8);

	f32 = 0.9842;	gcTypeConverter.Do(PT_int8, &i8, PT_float32, &f32);
	AssertInt(124, i8);

	f32 = 0.5;		gcTypeConverter.Do(PT_int8, &i8, PT_float32, &f32);
	AssertInt(63, i8);

	f32 = 0.01;		gcTypeConverter.Do(PT_int8, &i8, PT_float32, &f32);
	AssertInt(1, i8);

	f32 = 0.001;	gcTypeConverter.Do(PT_int8, &i8, PT_float32, &f32);
	AssertInt(0, i8);

	f32 = 0.0;		gcTypeConverter.Do(PT_int8, &i8, PT_float32, &f32);
	AssertInt(0, i8);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTypeConverterUInt16ScaleTruncateToUInt8(void)
{
	uint8	ui8;
	uint16	ui16;

	ui16 = 0;		gcTypeConverter.Do(PT_uint8, &ui8, PT_uint16, &ui16);
	AssertInt(0, ui8);

	ui16 = 0xfeff;	gcTypeConverter.Do(PT_uint8, &ui8, PT_uint16, &ui16);
	AssertInt(0xfe, ui8);

	ui16 = 0xfe00;	gcTypeConverter.Do(PT_uint8, &ui8, PT_uint16, &ui16);
	AssertInt(0xfe, ui8);

	ui16 = 0x100;	gcTypeConverter.Do(PT_uint8, &ui8, PT_uint16, &ui16);
	AssertInt(0x1, ui8);

	ui16 = 0x0ff;	gcTypeConverter.Do(PT_uint8, &ui8, PT_uint16, &ui16);
	AssertInt(0x0, ui8);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTypeConverterUInt8ScaleTruncateToUInt8(void)
{
	uint8	ui8Dest;
	uint16	ui8Src;

	ui8Src = 0;		gcTypeConverter.Do(PT_uint8, &ui8Dest, PT_uint8, &ui8Src);
	AssertInt(0, ui8Dest);

	ui8Src = 0xfe;	gcTypeConverter.Do(PT_uint8, &ui8Dest, PT_uint8, &ui8Src);
	AssertInt(0xfe, ui8Dest);

	ui8Src = 0xff;	gcTypeConverter.Do(PT_uint8, &ui8Dest, PT_uint8, &ui8Src);
	AssertInt(0xff, ui8Dest);

	ui8Src = 0x1;	gcTypeConverter.Do(PT_uint8, &ui8Dest, PT_uint8, &ui8Src);
	AssertInt(0x1, ui8Dest);

	ui8Src = 0x7f;	gcTypeConverter.Do(PT_uint8, &ui8Dest, PT_uint8, &ui8Src);
	AssertInt(0x7f, ui8Dest);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTypeConverterUInt16ScaleTruncateToInt8(void)
{
	int8	i8;
	uint16	ui16;

	ui16 = 0;		gcTypeConverter.Do(PT_int8, &i8, PT_uint16, &ui16);
	AssertInt(0, i8);

	ui16 = 0xffff;	gcTypeConverter.Do(PT_int8, &i8, PT_uint16, &ui16);
	AssertInt(0x7f, i8);

	ui16 = 0xff00;	gcTypeConverter.Do(PT_int8, &i8, PT_uint16, &ui16);
	AssertInt(0x7f, i8);

	ui16 = 0xfeff;	gcTypeConverter.Do(PT_int8, &i8, PT_uint16, &ui16);
	AssertInt(0x7f, i8);

	ui16 = 0xfe00;	gcTypeConverter.Do(PT_int8, &i8, PT_uint16, &ui16);
	AssertInt(0x7f, i8);

	ui16 = 0xfdff;	gcTypeConverter.Do(PT_int8, &i8, PT_uint16, &ui16);
	AssertInt(0x7e, i8);

	ui16 = 0xfc00;	gcTypeConverter.Do(PT_int8, &i8, PT_uint16, &ui16);
	AssertInt(0x7e, i8);

	ui16 = 0x200;	gcTypeConverter.Do(PT_int8, &i8, PT_uint16, &ui16);
	AssertInt(0x1, i8);

	ui16 = 0x1ff;	gcTypeConverter.Do(PT_int8, &i8, PT_uint16, &ui16);
	AssertInt(0x0, i8);

	ui16 = 0x100;	gcTypeConverter.Do(PT_int8, &i8, PT_uint16, &ui16);
	AssertInt(0x0, i8);

	ui16 = 0x0ff;	gcTypeConverter.Do(PT_int8, &i8, PT_uint16, &ui16);
	AssertInt(0x0, i8);

	ui16 = 0x0;	gcTypeConverter.Do(PT_int8, &i8, PT_uint16, &ui16);
	AssertInt(0x0, i8);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTypeConverterInt16ScaleTruncateToUInt8(void)
{
	uint8	ui8;
	int16	i16;

	i16 = 0;		gcTypeConverter.Do(PT_uint8, &ui8, PT_int16, &i16);
	AssertInt(0, ui8);

	i16 = 0x7fff;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int16, &i16);
	AssertInt(0xff, ui8);

	i16 = 0x7f80;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int16, &i16);
	AssertInt(0xff, ui8);

	i16 = 0x7f7f;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int16, &i16);
	AssertInt(0xfe, ui8);

	i16 = 0x7f00;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int16, &i16);
	AssertInt(0xfe, ui8);

	i16 = -0x8000;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int16, &i16);
	AssertInt(0x0, ui8);

	i16 = -0x7fff;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int16, &i16);
	AssertInt(0x0, ui8);

	i16 = -0x7f00;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int16, &i16);
	AssertInt(0x0, ui8);

	i16 = -0x7eff;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int16, &i16);
	AssertInt(0x0, ui8);

	i16 = 0x200;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int16, &i16);
	AssertInt(4, ui8);

	i16 = 0x1ff;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int16, &i16);
	AssertInt(3, ui8);

	i16 = 0x101;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int16, &i16);
	AssertInt(2, ui8);

	i16 = 0x100;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int16, &i16);
	AssertInt(2, ui8);

	i16 = 0x0ff;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int16, &i16);
	AssertInt(1, ui8);

	i16 = 0x080;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int16, &i16);
	AssertInt(0x1, ui8);

	i16 = 0x07f;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int16, &i16);
	AssertInt(0x0, ui8);

	i16 = 0x0;		gcTypeConverter.Do(PT_uint8, &ui8, PT_int16, &i16);
	AssertInt(0x0, ui8);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTypeConverterInt8ScaleTruncateToUInt8(void)
{
	uint8	ui8;
	int8	i8;

	i8 = 0;		gcTypeConverter.Do(PT_uint8, &ui8, PT_int8, &i8);
	AssertInt(0, ui8);

	i8 = 0x7f;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int8, &i8);
	AssertInt(0xff, ui8);

	i8 = 0x7e;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int8, &i8);
	AssertInt(0xfd, ui8);

	i8 = 0x7d;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int8, &i8);
	AssertInt(0xfb, ui8);

	i8 = 0x40;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int8, &i8);
	AssertInt(0x80, ui8);

	i8 = 0x41;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int8, &i8);
	AssertInt(0x83, ui8);

	i8 = -0x80;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int8, &i8);
	AssertInt(0x0, ui8);

	i8 = -0x7f;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int8, &i8);
	AssertInt(0x0, ui8);

	i8 = -0x40;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int8, &i8);
	AssertInt(0x0, ui8);

	i8 = -0x1;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int8, &i8);
	AssertInt(0x0, ui8);

	i8 = 0x2;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int8, &i8);
	AssertInt(4, ui8);

	i8 = 0x3;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int8, &i8);
	AssertInt(6, ui8);

	i8 = 0x2;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int8, &i8);
	AssertInt(4, ui8);

	i8 = 0x1;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int8, &i8);
	AssertInt(2, ui8);

	i8 = 0x0;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int8, &i8);
	AssertInt(0, ui8);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTypeConverterInt64ScaleTruncateToUInt8(void)
{
	uint8	ui8;
	int64	i64;

	i64 = 0;			gcTypeConverter.Do(PT_uint8, &ui8, PT_int64, &i64);
	AssertInt(0, ui8);

	i64 = 0x7fffffffffffffffLL;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int64, &i64);
	AssertInt(0xff, ui8);

	i64 = 0x7f80000000000000LL;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int64, &i64);
	AssertInt(0xff, ui8);

	i64 = 0x7f7fffffffffffffLL;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int64, &i64);
	AssertInt(0xfe, ui8);

	i64 = 0x7f00000000000000LL;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int64, &i64);
	AssertInt(0xfe, ui8);

	i64 = -0x800000000000000LL;gcTypeConverter.Do(PT_uint8, &ui8, PT_int64, &i64);
	AssertInt(0x0, ui8);

	i64 =-0x7fffffffffffffffLL;gcTypeConverter.Do(PT_uint8, &ui8, PT_int64, &i64);
	AssertInt(0x0, ui8);

	i64 =-0x7f00000000000000LL;gcTypeConverter.Do(PT_uint8, &ui8, PT_int64, &i64);
	AssertInt(0x0, ui8);

	i64 =-0x7effffffffffffffLL;gcTypeConverter.Do(PT_uint8, &ui8, PT_int64, &i64);
	AssertInt(0x0, ui8);

	i64 = 0x200000000000000LL;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int64, &i64);
	AssertInt(4, ui8);

	i64 = 0x1ffffffffffffffLL;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int64, &i64);
	AssertInt(3, ui8);

	i64 = 0x101000000000000LL;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int64, &i64);
	AssertInt(2, ui8);

	i64 = 0x100000000000000LL;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int64, &i64);
	AssertInt(2, ui8);

	i64 = 0x0ffffffffffffffLL;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int64, &i64);
	AssertInt(1, ui8);

	i64 = 0x080000000000000LL;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int64, &i64);
	AssertInt(0x1, ui8);

	i64 = 0x07fffffffffffffLL;	gcTypeConverter.Do(PT_uint8, &ui8, PT_int64, &i64);
	AssertInt(0x0, ui8);

	i64 = 0x000000000000000LL;		gcTypeConverter.Do(PT_uint8, &ui8, PT_int64, &i64);
	AssertInt(0x0, ui8);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTypeConverterInt16ScaleTruncateToInt8(void)
{
	int8	i8;
	int16	i16;

	i16 = 0;		gcTypeConverter.Do(PT_int8, &i8, PT_int16, &i16);
	AssertInt(0, i8);

	i16 = -0x8000;	gcTypeConverter.Do(PT_int8, &i8, PT_int16, &i16);
	AssertInt(-0x80, i8);
	AssertInt(-128, i8);

	i16 = -0x7fff;	gcTypeConverter.Do(PT_int8, &i8, PT_int16, &i16);
	AssertInt(-0x7f, i8);

	i16 = -0x7f00;	gcTypeConverter.Do(PT_int8, &i8, PT_int16, &i16);
	AssertInt(-0x7f, i8);

	i16 = -0x7eff;	gcTypeConverter.Do(PT_int8, &i8, PT_int16, &i16);
	AssertInt(-0x7e, i8);

	i16 = -0x0200;	gcTypeConverter.Do(PT_int8, &i8, PT_int16, &i16);
	AssertInt(-2, i8);

	i16 = -0x01ff;	gcTypeConverter.Do(PT_int8, &i8, PT_int16, &i16);
	AssertInt(-1, i8);

	i16 = 0x200;	gcTypeConverter.Do(PT_int8, &i8, PT_int16, &i16);
	AssertInt(2, i8);

	i16 = 0x1ff;	gcTypeConverter.Do(PT_int8, &i8, PT_int16, &i16);
	AssertInt(1, i8);

	i16 = 0x100;	gcTypeConverter.Do(PT_int8, &i8, PT_int16, &i16);
	AssertInt(1, i8);

	i16 = 0x0ff;	gcTypeConverter.Do(PT_int8, &i8, PT_int16, &i16);
	AssertInt(0, i8);

	i16 = 0x1;	gcTypeConverter.Do(PT_int8, &i8, PT_int16, &i16);
	AssertInt(0, i8);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTypeConverterInt8ScaleTruncateToInt8(void)
{
	int8	i8Dest;
	int8	i8Src;

	i8Src = 0;		gcTypeConverter.Do(PT_int8, &i8Dest, PT_int8, &i8Src);
	AssertInt(0, i8Dest);

	i8Src = -0x80;	gcTypeConverter.Do(PT_int8, &i8Dest, PT_int8, &i8Src);
	AssertInt(-0x80, i8Dest);
	AssertInt(-128, i8Dest);

	i8Src = -0x7f;	gcTypeConverter.Do(PT_int8, &i8Dest, PT_int8, &i8Src);
	AssertInt(-0x7f, i8Dest);

	i8Src = -0x7e;	gcTypeConverter.Do(PT_int8, &i8Dest, PT_int8, &i8Src);
	AssertInt(-0x7e, i8Dest);

	i8Src = -0x02;	gcTypeConverter.Do(PT_int8, &i8Dest, PT_int8, &i8Src);
	AssertInt(-2, i8Dest);

	i8Src = -0x01;	gcTypeConverter.Do(PT_int8, &i8Dest, PT_int8, &i8Src);
	AssertInt(-1, i8Dest);

	i8Src = 0x2;	gcTypeConverter.Do(PT_int8, &i8Dest, PT_int8, &i8Src);
	AssertInt(2, i8Dest);

	i8Src = 0x1;	gcTypeConverter.Do(PT_int8, &i8Dest, PT_int8, &i8Src);
	AssertInt(1, i8Dest);

	i8Src = 0x0;	gcTypeConverter.Do(PT_int8, &i8Dest, PT_int8, &i8Src);
	AssertInt(0, i8Dest);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTypeConverterUInt8ScaleTruncateToInt8(void)
{
	int8	i8;
	uint8	ui8;

	ui8 = 0xff;	gcTypeConverter.Do(PT_int8, &i8, PT_uint8, &ui8);
	AssertInt(0x7f, i8);

	ui8 = 0xfe;	gcTypeConverter.Do(PT_int8, &i8, PT_uint8, &ui8);
	AssertInt(0x7f, i8);

	ui8 = 0xfd;	gcTypeConverter.Do(PT_int8, &i8, PT_uint8, &ui8);
	AssertInt(0x7e, i8);

	ui8 = 0x4;	gcTypeConverter.Do(PT_int8, &i8, PT_uint8, &ui8);
	AssertInt(2, i8);

	ui8 = 0x3;	gcTypeConverter.Do(PT_int8, &i8, PT_uint8, &ui8);
	AssertInt(1, i8);

	ui8 = 0x2;	gcTypeConverter.Do(PT_int8, &i8, PT_uint8, &ui8);
	AssertInt(1, i8);

	ui8 = 0x1;	gcTypeConverter.Do(PT_int8, &i8, PT_uint8, &ui8);
	AssertInt(0, i8);

	ui8 = 0x0;	gcTypeConverter.Do(PT_int8, &i8, PT_uint8, &ui8);
	AssertInt(0, i8);
}


//////////////////////////////////////////////////////////////////////////
//
// The conversions to a crumb, and floats' to a nickle and to six bits:
// each was defined, and hidden by a "not defined" function of its name.
//
//////////////////////////////////////////////////////////////////////////
static void TestTypeConverterToBits(EPrimitiveType eDest, EPrimitiveType eSource, void* pvSource, int iExpected)
{
	uint8	uiDest;

	uiDest = 0xaa;
	gcTypeConverter.Do(eDest, &uiDest, eSource, pvSource);
	AssertInt(iExpected, uiDest);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTypeConverterScaleTruncateToBits(void)
{
	uint8	uiSrc;
	int8	i8Src;
	int16	i16Src;
	int32	i32Src;
	int64	i64Src;
	uint64	ui64Src;
	float32	fSrc;
	float64	dSrc;

	uiSrc = 0;		TestTypeConverterToBits(PT_crumb, PT_bit, &uiSrc, 0);
	uiSrc = 1;		TestTypeConverterToBits(PT_crumb, PT_bit, &uiSrc, 3);
	uiSrc = 0x0;	TestTypeConverterToBits(PT_crumb, PT_nybble, &uiSrc, 0);
	uiSrc = 0x7;	TestTypeConverterToBits(PT_crumb, PT_nybble, &uiSrc, 1);
	uiSrc = 0xf;	TestTypeConverterToBits(PT_crumb, PT_nybble, &uiSrc, 3);
	uiSrc = 0x0f;	TestTypeConverterToBits(PT_crumb, PT_nickle, &uiSrc, 1);
	uiSrc = 0x1f;	TestTypeConverterToBits(PT_crumb, PT_nickle, &uiSrc, 3);
	uiSrc = 0x1f;	TestTypeConverterToBits(PT_crumb, PT_sixbits, &uiSrc, 1);
	uiSrc = 0x3f;	TestTypeConverterToBits(PT_crumb, PT_sixbits, &uiSrc, 3);

	i8Src = -1;		TestTypeConverterToBits(PT_crumb, PT_int8, &i8Src, 0);
	i8Src = 0;		TestTypeConverterToBits(PT_crumb, PT_int8, &i8Src, 0);
	i8Src = 0x7f;	TestTypeConverterToBits(PT_crumb, PT_int8, &i8Src, 3);
	i16Src = -1;	TestTypeConverterToBits(PT_crumb, PT_int16, &i16Src, 0);
	i16Src = 0x4000;	TestTypeConverterToBits(PT_crumb, PT_int16, &i16Src, 1);
	i16Src = 0x7fff;	TestTypeConverterToBits(PT_crumb, PT_int16, &i16Src, 3);
	i32Src = -1;	TestTypeConverterToBits(PT_crumb, PT_int32, &i32Src, 0);
	i32Src = 0x7fffffff;	TestTypeConverterToBits(PT_crumb, PT_int32, &i32Src, 3);
	i64Src = -1;	TestTypeConverterToBits(PT_crumb, PT_int64, &i64Src, 0);
	i64Src = 0x7fffffffffffffffLL;	TestTypeConverterToBits(PT_crumb, PT_int64, &i64Src, 3);
	ui64Src = 0;	TestTypeConverterToBits(PT_crumb, PT_uint64, &ui64Src, 0);
	ui64Src = 0xffffffffffffffffULL;	TestTypeConverterToBits(PT_crumb, PT_uint64, &ui64Src, 3);

	fSrc = 0.0f;	TestTypeConverterToBits(PT_nickle, PT_float32, &fSrc, 0);
	fSrc = 1.0f;	TestTypeConverterToBits(PT_nickle, PT_float32, &fSrc, 0x1f);
	fSrc = 0.5f;	TestTypeConverterToBits(PT_sixbits, PT_float32, &fSrc, 0x1f);
	fSrc = 1.0f;	TestTypeConverterToBits(PT_sixbits, PT_float32, &fSrc, 0x3f);
	dSrc = 0.0;		TestTypeConverterToBits(PT_nickle, PT_float64, &dSrc, 0);
	dSrc = 1.0;		TestTypeConverterToBits(PT_nickle, PT_float64, &dSrc, 0x1f);
	dSrc = 0.5;		TestTypeConverterToBits(PT_sixbits, PT_float64, &dSrc, 0x1f);
	dSrc = 1.0;		TestTypeConverterToBits(PT_sixbits, PT_float64, &dSrc, 0x3f);
}


//////////////////////////////////////////////////////////////////////////
//
// A 64 bit integer is scaled by all of 64 bits, as an unsigned number: the
// constant read as a signed -1 (MSVC's 0xffffffffffffffffLL) gave negative
// numbers, too big by 2^64.
//
//////////////////////////////////////////////////////////////////////////
void TestTypeConverterScaleTruncate64(void)
{
	int64	iInt;
	uint64	uiInt;
	float32	fFloat;
	float64	dDouble;

	iInt = 0x7000000000000000LL;	gcTypeConverter.Do(PT_float64, &dDouble, PT_int64, &iInt);
	AssertTrue(dDouble == 0.875);
	iInt = -0x7000000000000000LL;	gcTypeConverter.Do(PT_float64, &dDouble, PT_int64, &iInt);
	AssertTrue(dDouble == -0.875);
	uiInt = 0x8000000000000000ULL;	gcTypeConverter.Do(PT_float64, &dDouble, PT_uint64, &uiInt);
	AssertTrue(dDouble == 0.5);
	iInt = 0x7000000000000000LL;	gcTypeConverter.Do(PT_float32, &fFloat, PT_int64, &iInt);
	AssertTrue(fFloat == 0.875f);
	uiInt = 0x8000000000000000ULL;	gcTypeConverter.Do(PT_float32, &fFloat, PT_uint64, &uiInt);
	AssertTrue(fFloat == 0.5f);

	dDouble = 0.25;		gcTypeConverter.Do(PT_int64, &iInt, PT_float64, &dDouble);
	AssertTrue(iInt == 0x2000000000000000LL);
	dDouble = 0.5;		gcTypeConverter.Do(PT_uint64, &uiInt, PT_float64, &dDouble);
	AssertTrue(uiInt == 0x8000000000000000ULL);
	fFloat = 0.25f;		gcTypeConverter.Do(PT_int64, &iInt, PT_float32, &fFloat);
	AssertTrue(iInt == 0x2000000000000000LL);
	fFloat = 0.5f;		gcTypeConverter.Do(PT_uint64, &uiInt, PT_float32, &fFloat);
	AssertTrue(uiInt == 0x8000000000000000ULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int64 TestTypeConverterInteger(EPrimitiveType eDest, EPrimitiveType eSource, void* pvSource)
{
	int8	i8;
	int16	i16;
	int32	i32;
	int64	i64;
	uint8	ui8;
	uint16	ui16;
	uint32	ui32;
	uint64	ui64;

	switch (eDest)
	{
	case PT_int8:	gcTypeConverter.Do(eDest, &i8, eSource, pvSource);		return i8;
	case PT_int16:	gcTypeConverter.Do(eDest, &i16, eSource, pvSource);		return i16;
	case PT_int32:	gcTypeConverter.Do(eDest, &i32, eSource, pvSource);		return i32;
	case PT_int64:	gcTypeConverter.Do(eDest, &i64, eSource, pvSource);		return i64;
	case PT_uint8:	gcTypeConverter.Do(eDest, &ui8, eSource, pvSource);		return ui8;
	case PT_uint16:	gcTypeConverter.Do(eDest, &ui16, eSource, pvSource);	return ui16;
	case PT_uint32:	gcTypeConverter.Do(eDest, &ui32, eSource, pvSource);	return ui32;
	case PT_uint64:	gcTypeConverter.Do(eDest, &ui64, eSource, pvSource);	return (int64)ui64;
	default:		return 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The integer types, smallest first, and the least and most each holds (a
// uint64's most as the int64 of the same bits).
//
//////////////////////////////////////////////////////////////////////////
static const EPrimitiveType gaeTestConverterSigned[4] = { PT_int8, PT_int16, PT_int32, PT_int64 };
static const EPrimitiveType gaeTestConverterUnsigned[4] = { PT_uint8, PT_uint16, PT_uint32, PT_uint64 };
static const int64 gaiTestConverterMin[4] = { -0x80LL, -0x8000LL, -0x80000000LL, -0x7fffffffffffffffLL - 1 };
static const int64 gaiTestConverterMax[4] = { 0x7fLL, 0x7fffLL, 0x7fffffffLL, 0x7fffffffffffffffLL };
static const int64 gaiTestConverterUnsignedMax[4] = { 0xffLL, 0xffffLL, 0xffffffffLL, -1LL };


//////////////////////////////////////////////////////////////////////////
//
// Every pair of integer types: the ends of one's range become the ends of
// the other's.  An unsigned one made signed fills the positive half, and a
// negative one made unsigned is 0.
//
//////////////////////////////////////////////////////////////////////////
void TestTypeConverterIntegerRanges(void)
{
	size	uiSource;
	size	uiDest;
	int64	iMin;
	int64	iMax;
	int64	iUnsignedMax;
	int64	iZero;
	int8	i8Min;
	int16	i16Min;
	int32	i32Min;
	int8	i8Max;
	int16	i16Max;
	int32	i32Max;
	uint8	ui8Max;
	uint16	ui16Max;
	uint32	ui32Max;
	void*	apvMin[4] = { &i8Min, &i16Min, &i32Min, &iMin };
	void*	apvMax[4] = { &i8Max, &i16Max, &i32Max, &iMax };
	void*	apvUnsignedMax[4] = { &ui8Max, &ui16Max, &ui32Max, &iUnsignedMax };

	iZero = 0;
	iMin = gaiTestConverterMin[3];
	i32Min = (int32)gaiTestConverterMin[2];
	i16Min = (int16)gaiTestConverterMin[1];
	i8Min = (int8)gaiTestConverterMin[0];
	iMax = gaiTestConverterMax[3];
	i32Max = (int32)gaiTestConverterMax[2];
	i16Max = (int16)gaiTestConverterMax[1];
	i8Max = (int8)gaiTestConverterMax[0];
	iUnsignedMax = -1;
	ui32Max = MAX_UINT32;
	ui16Max = MAX_UINT16;
	ui8Max = MAX_UINT8;

	for (uiSource = 0; uiSource < 4; uiSource++)
	{
		for (uiDest = 0; uiDest < 4; uiDest++)
		{
			AssertLongLongIntHex(gaiTestConverterMin[uiDest], TestTypeConverterInteger(gaeTestConverterSigned[uiDest], gaeTestConverterSigned[uiSource], apvMin[uiSource]));
			AssertLongLongIntHex(gaiTestConverterMax[uiDest], TestTypeConverterInteger(gaeTestConverterSigned[uiDest], gaeTestConverterSigned[uiSource], apvMax[uiSource]));
			AssertLongLongIntHex(0, TestTypeConverterInteger(gaeTestConverterSigned[uiDest], gaeTestConverterSigned[uiSource], &iZero));

			AssertLongLongIntHex(0, TestTypeConverterInteger(gaeTestConverterUnsigned[uiDest], gaeTestConverterSigned[uiSource], apvMin[uiSource]));
			AssertLongLongIntHex(gaiTestConverterUnsignedMax[uiDest], TestTypeConverterInteger(gaeTestConverterUnsigned[uiDest], gaeTestConverterSigned[uiSource], apvMax[uiSource]));
			AssertLongLongIntHex(0, TestTypeConverterInteger(gaeTestConverterUnsigned[uiDest], gaeTestConverterSigned[uiSource], &iZero));

			AssertLongLongIntHex(gaiTestConverterMax[uiDest], TestTypeConverterInteger(gaeTestConverterSigned[uiDest], gaeTestConverterUnsigned[uiSource], apvUnsignedMax[uiSource]));
			AssertLongLongIntHex(0, TestTypeConverterInteger(gaeTestConverterSigned[uiDest], gaeTestConverterUnsigned[uiSource], &iZero));

			AssertLongLongIntHex(gaiTestConverterUnsignedMax[uiDest], TestTypeConverterInteger(gaeTestConverterUnsigned[uiDest], gaeTestConverterUnsigned[uiSource], apvUnsignedMax[uiSource]));
			AssertLongLongIntHex(0, TestTypeConverterInteger(gaeTestConverterUnsigned[uiDest], gaeTestConverterUnsigned[uiSource], &iZero));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Values between the ends.
//
//////////////////////////////////////////////////////////////////////////
void TestTypeConverterIntegerValues(void)
{
	int8	i8;
	int16	i16;
	int32	i32;
	int64	i64;
	uint8	ui8;
	uint16	ui16;
	uint32	ui32;
	uint64	ui64;

	//Made wider: a negative number is scaled as a positive one is.
	i8 = -1;		AssertLongLongIntHex(-0x100, TestTypeConverterInteger(PT_int16, PT_int8, &i8));
	i8 = -0x40;		AssertLongLongIntHex(-0x4000, TestTypeConverterInteger(PT_int16, PT_int8, &i8));
	i8 = 0x40;		AssertLongLongIntHex(0x4040, TestTypeConverterInteger(PT_int16, PT_int8, &i8));
	i8 = 1;			AssertLongLongIntHex(0x101, TestTypeConverterInteger(PT_int16, PT_int8, &i8));
	i16 = -1;		AssertLongLongIntHex(-0x10000LL, TestTypeConverterInteger(PT_int32, PT_int16, &i16));
	i16 = 0x4000;	AssertLongLongIntHex(0x40004000LL, TestTypeConverterInteger(PT_int32, PT_int16, &i16));
	i32 = -1;		AssertLongLongIntHex(-0x100000000LL, TestTypeConverterInteger(PT_int64, PT_int32, &i32));
	i32 = 0x40000000;	AssertLongLongIntHex(0x4000000040000000LL, TestTypeConverterInteger(PT_int64, PT_int32, &i32));

	//An unsigned one made signed is halved.
	ui8 = 0x80;		AssertLongLongIntHex(0x4040, TestTypeConverterInteger(PT_int16, PT_uint8, &ui8));
	ui8 = 0x80;		AssertLongLongIntHex(0x40404040LL, TestTypeConverterInteger(PT_int32, PT_uint8, &ui8));
	ui16 = 0x8000;	AssertLongLongIntHex(0x40004000LL, TestTypeConverterInteger(PT_int32, PT_uint16, &ui16));
	ui32 = 0x80000000;	AssertLongLongIntHex(0x40000000LL, TestTypeConverterInteger(PT_int32, PT_uint32, &ui32));
	ui32 = 0x80000000;	AssertLongLongIntHex(0x4000000040000000LL, TestTypeConverterInteger(PT_int64, PT_uint32, &ui32));
	ui64 = 0x8000000000000000ULL;	AssertLongLongIntHex(0x4000000000000000LL, TestTypeConverterInteger(PT_int64, PT_uint64, &ui64));

	//A signed one made unsigned is doubled.
	i16 = 0x4000;	AssertLongLongIntHex(0x80008000LL, TestTypeConverterInteger(PT_uint32, PT_int16, &i16));
	i32 = 0x40000000;	AssertLongLongIntHex(0x80000000LL, TestTypeConverterInteger(PT_uint32, PT_int32, &i32));
	i64 = 0x4000000000000000LL;	AssertTrue((uint64)TestTypeConverterInteger(PT_uint64, PT_int64, &i64) == 0x8000000000000000ULL);

	//Made narrower it keeps its top bits.
	i64 = -0x4000000000000000LL;	AssertLongLongIntHex(-0x40000000LL, TestTypeConverterInteger(PT_int32, PT_int64, &i64));
	ui64 = 0xffffffff00000000ULL;	AssertLongLongIntHex(0xffffffffLL, TestTypeConverterInteger(PT_uint32, PT_uint64, &ui64));
	i32 = 0x12345678;	AssertLongLongIntHex(0x1234, TestTypeConverterInteger(PT_int16, PT_int32, &i32));
	ui32 = 0x12345678;	AssertLongLongIntHex(0x1234, TestTypeConverterInteger(PT_uint16, PT_uint32, &ui32));
	ui32 = 0x12345678;	AssertLongLongIntHex(0x091a, TestTypeConverterInteger(PT_int16, PT_uint32, &ui32));
}


//////////////////////////////////////////////////////////////////////////
//
// -1 to 1 is the whole of a signed integer's range and 0 to 1 of an
// unsigned one's, both ways, and a float past them is the nearest end.
//
//////////////////////////////////////////////////////////////////////////
void TestTypeConverterFloatRanges(void)
{
	size	uiType;
	size	uiPast;
	float32	fSource;
	float64	dSource;
	float32	fFloat;
	float64	dDouble;
	int8	i8;
	int16	i16;
	int32	i32;
	int64	i64;
	int64	iBack;
	int8	aiSmall[4];

	for (uiType = 0; uiType < 4; uiType++)
	{
		for (uiPast = 1; uiPast <= 3; uiPast++)
		{
			fSource = (float32)uiPast;
			dSource = (float64)uiPast;
			AssertLongLongIntHex(gaiTestConverterMax[uiType], TestTypeConverterInteger(gaeTestConverterSigned[uiType], PT_float32, &fSource));
			AssertLongLongIntHex(gaiTestConverterMax[uiType], TestTypeConverterInteger(gaeTestConverterSigned[uiType], PT_float64, &dSource));
			AssertLongLongIntHex(gaiTestConverterUnsignedMax[uiType], TestTypeConverterInteger(gaeTestConverterUnsigned[uiType], PT_float32, &fSource));
			AssertLongLongIntHex(gaiTestConverterUnsignedMax[uiType], TestTypeConverterInteger(gaeTestConverterUnsigned[uiType], PT_float64, &dSource));

			fSource = -fSource;
			dSource = -dSource;
			AssertLongLongIntHex(gaiTestConverterMin[uiType], TestTypeConverterInteger(gaeTestConverterSigned[uiType], PT_float32, &fSource));
			AssertLongLongIntHex(gaiTestConverterMin[uiType], TestTypeConverterInteger(gaeTestConverterSigned[uiType], PT_float64, &dSource));
			AssertLongLongIntHex(0, TestTypeConverterInteger(gaeTestConverterUnsigned[uiType], PT_float32, &fSource));
			AssertLongLongIntHex(0, TestTypeConverterInteger(gaeTestConverterUnsigned[uiType], PT_float64, &dSource));
		}
	}

	dSource = 0.5;		AssertLongLongIntHex(0x3fffffff, TestTypeConverterInteger(PT_int32, PT_float64, &dSource));
	dSource = -0.5;		AssertLongLongIntHex(-0x40000000LL, TestTypeConverterInteger(PT_int32, PT_float64, &dSource));
	dSource = 0.5;		AssertLongLongIntHex(0x7fffffff, TestTypeConverterInteger(PT_uint32, PT_float64, &dSource));
	fSource = -0.25f;	AssertLongLongIntHex(-0x20000000LL, TestTypeConverterInteger(PT_int32, PT_float32, &fSource));

	i8 = 0x7f;		gcTypeConverter.Do(PT_float32, &fFloat, PT_int8, &i8);
	AssertTrue(fFloat == 1.0f);
	i8 = -0x80;		gcTypeConverter.Do(PT_float32, &fFloat, PT_int8, &i8);
	AssertTrue(fFloat == -1.0f);
	i8 = -0x40;		gcTypeConverter.Do(PT_float64, &dDouble, PT_int8, &i8);
	AssertTrue(dDouble == -0.5);
	i16 = 0x7fff;	gcTypeConverter.Do(PT_float32, &fFloat, PT_int16, &i16);
	AssertTrue(fFloat == 1.0f);
	i16 = -0x8000;	gcTypeConverter.Do(PT_float64, &dDouble, PT_int16, &i16);
	AssertTrue(dDouble == -1.0);
	i16 = 0;		gcTypeConverter.Do(PT_float64, &dDouble, PT_int16, &i16);
	AssertTrue(dDouble == 0.0);
	i32 = 0x7fffffff;	gcTypeConverter.Do(PT_float32, &fFloat, PT_int32, &i32);
	AssertTrue(fFloat == 1.0f);
	i32 = 0x7fffffff;	gcTypeConverter.Do(PT_float64, &dDouble, PT_int32, &i32);
	AssertTrue(dDouble == 1.0);
	i32 = -0x40000000;	gcTypeConverter.Do(PT_float64, &dDouble, PT_int32, &i32);
	AssertTrue(dDouble == -0.5);
	i64 = 0x7fffffffffffffffLL;	gcTypeConverter.Do(PT_float32, &fFloat, PT_int64, &i64);
	AssertTrue(fFloat == 1.0f);

	//A signed number made a float and back is itself, near enough.
	i16 = 0x5a5a;	gcTypeConverter.Do(PT_float64, &dDouble, PT_int16, &i16);
	iBack = TestTypeConverterInteger(PT_int16, PT_float64, &dDouble);
	AssertTrue((iBack >= 0x5a59) && (iBack <= 0x5a5a));

	//Past the ends of the types smaller than a byte.
	fSource = 2.0f;
	dSource = -0.5;
	memset(aiSmall, 0x55, sizeof(aiSmall));
	gcTypeConverter.Do(PT_sixbits, &aiSmall[0], PT_float32, &fSource);
	AssertInt(0x3f, aiSmall[0]);
	gcTypeConverter.Do(PT_tribble, &aiSmall[1], PT_float32, &fSource);
	AssertInt(0x7, aiSmall[1]);
	gcTypeConverter.Do(PT_bit, &aiSmall[2], PT_float32, &fSource);
	AssertInt(0x1, aiSmall[2]);
	gcTypeConverter.Do(PT_nybble, &aiSmall[3], PT_float64, &dSource);
	AssertInt(0x0, aiSmall[3]);
}


//////////////////////////////////////////////////////////////////////////
//
// A crumb's two bits fill a tribble's three.
//
//////////////////////////////////////////////////////////////////////////
void TestTypeConverterCrumbToTribble(void)
{
	uint8	uiSource;

	uiSource = 0;	TestTypeConverterToBits(PT_tribble, PT_crumb, &uiSource, 0);
	uiSource = 1;	TestTypeConverterToBits(PT_tribble, PT_crumb, &uiSource, 2);
	uiSource = 2;	TestTypeConverterToBits(PT_tribble, PT_crumb, &uiSource, 4);
	uiSource = 3;	TestTypeConverterToBits(PT_tribble, PT_crumb, &uiSource, 7);
}


//////////////////////////////////////////////////////////////////////////
//
// Both ways between int8 and char8.
//
//////////////////////////////////////////////////////////////////////////
void TestTypeConverterInt8ToChar8(void)
{
	int8	i8;
	char8	c8;

	c8 = 0;
	i8 = -100;		gcTypeConverter.Do(PT_char8, &c8, PT_int8, &i8);
	AssertInt(-100, (int8)c8);
	i8 = 0;			gcTypeConverter.Do(PT_int8, &i8, PT_char8, &c8);
	AssertInt(-100, i8);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTypeConverter(void)
{
	BeginTests();
	TypeConverterInit();

	TestTypeConverterUInt16ScaleTruncateToUInt8();
	TestTypeConverterUInt8ScaleTruncateToUInt8();

	TestTypeConverterUInt16ScaleTruncateToInt8();
	TestTypeConverterUInt8ScaleTruncateToInt8();

	TestTypeConverterInt16ScaleTruncateToInt8();
	TestTypeConverterInt8ScaleTruncateToInt8();

	TestTypeConverterInt64ScaleTruncateToUInt8();
	TestTypeConverterInt16ScaleTruncateToUInt8();
	TestTypeConverterInt8ScaleTruncateToUInt8();

	TestTypeConverterFloat32ScaleTruncateToInt8();
	TestTypeConverterFloat64ScaleTruncateToInt8();

	TestTypeConverterScaleTruncateToBits();
	TestTypeConverterScaleTruncate64();
	TestTypeConverterIntegerRanges();
	TestTypeConverterIntegerValues();
	TestTypeConverterFloatRanges();
	TestTypeConverterCrumbToTribble();
	TestTypeConverterInt8ToChar8();

	TypeConverterKill();
	TestStatistics();
}

