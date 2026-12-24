/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#include "ErrorHandler.h"
#include "DataTypes.h"
#include "TypeConverter.h"


CTypeConverter gcTypeConverter;


//The least int64's size, as FLOAT_S and SCALE_SINT_TO_FLOAT need it: not negative.  MSVC reads MIN_INT64's LL as a signed
//number, which is negative.
#define LEAST_INT64		0x8000000000000000ULL


#define FLOAT_S(dest_type, source_type, min, max)	\
if (*pf >= (source_type)0)							\
	if (*pf >= (source_type)1)						\
		*psDest = (dest_type)max;					\
	else											\
		*psDest = (dest_type)(max * *pf);			\
else												\
	if (*pf <= -(source_type)1)						\
		*psDest = (dest_type)min;					\
	else											\
		*psDest = (dest_type)(min * *pf)

#define FLOAT_U(dest_type, source_type, min, max)	\
	if (*pf >= (source_type)0)						\
		if (*pf >= (source_type)1)					\
			* psDest = (dest_type)max;				\
		else										\
			* psDest = (dest_type)(max * *pf);		\
	else											\
		* psDest = (dest_type)min

#define SCALE_TRUNCATE_FLOAT_TO_SINT(source_type, dest_type, min, max) \
void ConvertScaleTruncate_##source_type##_To_##dest_type(dest_type* psDest, source_type* pf) { FLOAT_S(dest_type, source_type, min, max); }

#define SCALE_TRUNCATE_FLOAT_TO_UINT(source_type, dest_type, min, max) \
void ConvertScaleTruncate_##source_type##_To_##dest_type(dest_type* psDest, source_type* pf) { FLOAT_U(dest_type, source_type, min, max); }

#define SCALE_TRUNCATE_BIG_SINT_TO_SMALL_SINT(source_type, dest_type, dest_max, source_max) \
void ConvertScaleTruncate_##source_type##_To_##dest_type(dest_type* psDest, source_type* pi) { *psDest = (dest_type)(*pi / (source_type)(((u##source_type)source_max + 1) / ((u##source_type)dest_max + 1))); }

#define SCALE_TRUNCATE_BIG_UINT_TO_SMALL_SINT(source_type, dest_type, dest_max, source_max) \
void ConvertScaleTruncate_##source_type##_To_##dest_type(dest_type* psDest, source_type* pi) { *psDest = (dest_type)(*pi / ((((source_type)source_max + 1) / ((source_type)dest_max + 1)) * 2)); }

#define SCALE_TRUNCATE_BIG_UINT_TO_SMALL_UINT(source_type, dest_type, dest_max, source_max) \
void ConvertScaleTruncate_##source_type##_To_##dest_type(dest_type* psDest, source_type* pi) { *psDest = (dest_type)(*pi / (((source_type)source_max + 1) / ((source_type)dest_max + 1))); }

#define SCALE_TRUNCATE_BIG_SINT_TO_SMALL_UINT(source_type, dest_type, dest_max, source_max) \
void ConvertScaleTruncate_##source_type##_To_##dest_type(dest_type* psDest, source_type* pi) { *psDest = *pi >= 0 ? (dest_type)(*pi / ((((u##source_type)source_max + 1) / ((u##source_type)dest_max + 1)) / 2)) : 0; }

//Twice the value: the positive half of the signed range is the whole of the unsigned one.
#define SCALE_SINT_TO_SAME_SIZE_UINT(source_type, dest_type, source_max) \
void ConvertScaleTruncate_##source_type##_To_##dest_type(dest_type* psDest, source_type* pi) { *psDest = *pi >= 0 ? (dest_type)((dest_type)*pi * 2 + (*pi > (source_max / 2 + 1) ? 1 : 0)) : 0; }

//Made unsigned, then wider.
#define SCALE_SMALL_SINT_TO_BIG_UINT(source_type, dest_type) \
void ConvertScaleTruncate_##source_type##_To_##dest_type(dest_type* psDest, source_type* pi) \
{ \
	u##source_type	uiSource; \
	ConvertScaleTruncate_##source_type##_To_u##source_type(&uiSource, pi); \
	ConvertScaleTruncate_u##source_type##_To_##dest_type(psDest, &uiSource); \
}

//Made wider, then halved.
#define SCALE_SMALL_UINT_TO_BIG_SINT(source_type, dest_type) \
void ConvertScaleTruncate_##source_type##_To_##dest_type(dest_type* psDest, source_type* pi) \
{ \
	u##dest_type	uiDest; \
	ConvertScaleTruncate_##source_type##_To_u##dest_type(&uiDest, pi); \
	*psDest = (dest_type)(uiDest >> 1); \
}

//A positive value fills the positive half as an unsigned one does; a negative one is multiplied, as the negative half
//is a power of two.
#define SCALE_SMALL_SINT_TO_BIG_SINT(source_type, dest_type, dest_max, source_max) \
void ConvertScaleTruncate_##source_type##_To_##dest_type(dest_type* psDest, source_type* pi) \
{ \
	u##dest_type	uiDest; \
	if (*pi < 0) \
	{ \
		*psDest = (dest_type)(*pi * (dest_type)(((u##dest_type)dest_max + 1) / ((u##dest_type)source_max + 1))); \
		return; \
	} \
	ConvertScaleTruncate_##source_type##_To_u##dest_type(&uiDest, pi); \
	*psDest = (dest_type)(uiDest >> 1); \
}

//The reverse of FLOAT_S: the most is 1 and the least -1.
#define SCALE_SINT_TO_FLOAT(source_type, dest_type, min, max) \
void ConvertScaleTruncate_##source_type##_To_##dest_type(dest_type* pfDest, source_type* pi) { *pfDest = *pi >= 0 ? (dest_type)*pi / (dest_type)max : (dest_type)*pi / (dest_type)min; }

//A float to one of the types smaller than a byte, whose most is max.
#define SCALE_TRUNCATE_FLOAT_TO_BITS(source_type, dest_name, max) \
void ConvertScaleTruncate_##source_type##_To_##dest_name(uint8* psDest, source_type* pf) { FLOAT_U(uint8, source_type, 0, max); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//
// To 'int8' Conversions.
SCALE_TRUNCATE_FLOAT_TO_SINT(float64, int8, MIN_INT8, MAX_INT8)
SCALE_TRUNCATE_FLOAT_TO_SINT(float32, int8, MIN_INT8, MAX_INT8)
SCALE_TRUNCATE_BIG_SINT_TO_SMALL_SINT(int64, int8, MAX_INT8, MAX_INT64)
SCALE_TRUNCATE_BIG_SINT_TO_SMALL_SINT(int32, int8, MAX_INT8, MAX_INT32)
SCALE_TRUNCATE_BIG_SINT_TO_SMALL_SINT(int16, int8, MAX_INT8, MAX_INT16)
SCALE_TRUNCATE_BIG_SINT_TO_SMALL_SINT(int8, int8, MAX_INT8, MAX_INT8)
SCALE_TRUNCATE_BIG_UINT_TO_SMALL_SINT(uint64, int8, MAX_INT8, MAX_INT64)
SCALE_TRUNCATE_BIG_UINT_TO_SMALL_SINT(uint32, int8, MAX_INT8, MAX_INT32)
SCALE_TRUNCATE_BIG_UINT_TO_SMALL_SINT(uint16, int8, MAX_INT8, MAX_INT16)
SCALE_TRUNCATE_BIG_UINT_TO_SMALL_SINT(uint8, int8, MAX_INT8, MAX_INT8)
SCALE_TRUNCATE_FLOAT_TO_UINT(float64, uint8, MIN_UINT8, MAX_UINT8)
SCALE_TRUNCATE_FLOAT_TO_UINT(float32, uint8, MIN_UINT8, MAX_UINT8)
SCALE_TRUNCATE_BIG_SINT_TO_SMALL_UINT(int64, uint8, MAX_INT8, MAX_INT64)
SCALE_TRUNCATE_BIG_SINT_TO_SMALL_UINT(int32, uint8, MAX_INT8, MAX_INT32)
SCALE_TRUNCATE_BIG_SINT_TO_SMALL_UINT(int16, uint8, MAX_INT8, MAX_INT16)
SCALE_SINT_TO_SAME_SIZE_UINT(int8, uint8, MAX_INT8)
SCALE_TRUNCATE_BIG_UINT_TO_SMALL_UINT(uint64, uint8, MAX_INT8, MAX_INT64)
SCALE_TRUNCATE_BIG_UINT_TO_SMALL_UINT(uint32, uint8, MAX_INT8, MAX_INT32)
SCALE_TRUNCATE_BIG_UINT_TO_SMALL_UINT(uint16, uint8, MAX_INT8, MAX_INT16)
SCALE_TRUNCATE_BIG_UINT_TO_SMALL_UINT(uint8, uint8, MAX_INT8, MAX_INT8)


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//
// To 'int16' Conversions.
SCALE_TRUNCATE_FLOAT_TO_SINT(float64, int16, MIN_INT16, MAX_INT16)
SCALE_TRUNCATE_FLOAT_TO_SINT(float32, int16, MIN_INT16, MAX_INT16)
SCALE_TRUNCATE_BIG_SINT_TO_SMALL_SINT(int64, int16, MAX_INT16, MAX_INT64)
SCALE_TRUNCATE_BIG_SINT_TO_SMALL_SINT(int32, int16, MAX_INT16, MAX_INT32)
SCALE_TRUNCATE_BIG_SINT_TO_SMALL_SINT(int16, int16, MAX_INT16, MAX_INT16)
SCALE_TRUNCATE_BIG_UINT_TO_SMALL_SINT(uint64, int16, MAX_INT16, MAX_INT64)
SCALE_TRUNCATE_BIG_UINT_TO_SMALL_SINT(uint32, int16, MAX_INT16, MAX_INT32)
SCALE_TRUNCATE_BIG_UINT_TO_SMALL_SINT(uint16, int16, MAX_INT16, MAX_INT16)
SCALE_TRUNCATE_FLOAT_TO_UINT(float64, uint16, MIN_UINT16, MAX_UINT16)
SCALE_TRUNCATE_FLOAT_TO_UINT(float32, uint16, MIN_UINT16, MAX_UINT16)
SCALE_TRUNCATE_BIG_SINT_TO_SMALL_UINT(int64, uint16, MAX_INT16, MAX_INT64)
SCALE_TRUNCATE_BIG_SINT_TO_SMALL_UINT(int32, uint16, MAX_INT16, MAX_INT32)
SCALE_SINT_TO_SAME_SIZE_UINT(int16, uint16, MAX_INT16)
SCALE_TRUNCATE_BIG_UINT_TO_SMALL_UINT(uint64, uint16, MAX_INT16, MAX_INT64)
SCALE_TRUNCATE_BIG_UINT_TO_SMALL_UINT(uint32, uint16, MAX_INT16, MAX_INT32)
void ConvertScaleTruncate_uint16_To_uint16(uint16* puiDest,	uint16* pi) { *puiDest = *pi; }
void ConvertScaleTruncate_uint8_To_uint16(uint16* puiDest,	uint8* pi) { *puiDest = ((uint16)*pi << 8) | *pi; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//
// To 'int32' Conversions.
SCALE_TRUNCATE_FLOAT_TO_SINT(float64, int32, MIN_INT32, MAX_INT32)
SCALE_TRUNCATE_FLOAT_TO_SINT(float32, int32, MIN_INT32, MAX_INT32)
SCALE_TRUNCATE_BIG_SINT_TO_SMALL_SINT(int64, int32, MAX_INT32, MAX_INT64)
void ConvertScaleTruncate_int32_To_int32		(int32* piDest,		int32* pi)		{ *piDest = *pi; }
SCALE_TRUNCATE_BIG_UINT_TO_SMALL_SINT(uint64, int32, MAX_INT32, MAX_INT64)
SCALE_TRUNCATE_BIG_UINT_TO_SMALL_SINT(uint32, int32, MAX_INT32, MAX_INT32)
SCALE_TRUNCATE_FLOAT_TO_UINT(float64, uint32, MIN_UINT32, MAX_UINT32)
SCALE_TRUNCATE_FLOAT_TO_UINT(float32, uint32, MIN_UINT32, MAX_UINT32)
SCALE_TRUNCATE_BIG_SINT_TO_SMALL_UINT(int64, uint32, MAX_INT32, MAX_INT64)
SCALE_SINT_TO_SAME_SIZE_UINT(int32, uint32, MAX_INT32)
SCALE_TRUNCATE_BIG_UINT_TO_SMALL_UINT(uint64, uint32, MAX_INT32, MAX_INT64)
void ConvertScaleTruncate_uint32_To_uint32		(uint32* puiDest,	uint32* pi)		{ *puiDest = *pi; }
void ConvertScaleTruncate_uint16_To_uint32	(uint32* puiDest,	uint16* pi)		{ *puiDest = ((uint32)*pi << 16) | *pi; }
void ConvertScaleTruncate_uint8_To_uint32	(uint32* puiDest,	uint8* pi)		{ *puiDest = ((uint32)*pi << 24) | ((int32)*pi << 16) | ((int32)*pi << 8) | *pi; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//
// To 'long' Conversions.
SCALE_TRUNCATE_FLOAT_TO_SINT(float64, int64, LEAST_INT64, MAX_INT64)
SCALE_TRUNCATE_FLOAT_TO_SINT(float32, int64, LEAST_INT64, MAX_INT64)
void ConvertScaleTruncate_int64_To_int64	(int64* piDest,  	int64* pi)		{ *piDest = *pi; }
SCALE_TRUNCATE_BIG_UINT_TO_SMALL_SINT(uint64, int64, MAX_INT64, MAX_INT64)
SCALE_TRUNCATE_FLOAT_TO_UINT(float64, uint64, MIN_UINT64, MAX_UINT64)
SCALE_TRUNCATE_FLOAT_TO_UINT(float32, uint64, MIN_UINT64, MAX_UINT64)
SCALE_SINT_TO_SAME_SIZE_UINT(int64, uint64, MAX_INT64)
void ConvertScaleTruncate_uint64_To_uint64	(uint64* puiDest, 	uint64* pi)		{ *puiDest = *pi; }
void ConvertScaleTruncate_uint32_To_uint64	(uint64* puiDest,	uint32* pi)		{ *puiDest = ((uint64)*pi << 32) | *pi; }
void ConvertScaleTruncate_uint16_To_uint64	(uint64* puiDest,	uint16* pi)		{ *puiDest = ((uint64)*pi << 48) | ((uint64)*pi << 32) | ((uint64)*pi << 16) | *pi; }
void ConvertScaleTruncate_uint8_To_uint64	(uint64* puiDest,	uint8* pi)		{ *puiDest = ((uint64)*pi << 56) | ((uint64)*pi << 48) | ((uint64)*pi << 40) | ((uint64)*pi << 32) | ((uint64)*pi << 24) | ((uint64)*pi << 16) | ((uint64)*pi << 8) | *pi; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//
// Signed integers made wider, and unsigned ones made wider and signed.
SCALE_SMALL_SINT_TO_BIG_UINT(int8, uint16)
SCALE_SMALL_UINT_TO_BIG_SINT(uint8, int16)
SCALE_SMALL_SINT_TO_BIG_SINT(int8, int16, MAX_INT16, MAX_INT8)
SCALE_SMALL_SINT_TO_BIG_UINT(int8, uint32)
SCALE_SMALL_SINT_TO_BIG_UINT(int16, uint32)
SCALE_SMALL_UINT_TO_BIG_SINT(uint8, int32)
SCALE_SMALL_UINT_TO_BIG_SINT(uint16, int32)
SCALE_SMALL_SINT_TO_BIG_SINT(int8, int32, MAX_INT32, MAX_INT8)
SCALE_SMALL_SINT_TO_BIG_SINT(int16, int32, MAX_INT32, MAX_INT16)
SCALE_SMALL_SINT_TO_BIG_UINT(int8, uint64)
SCALE_SMALL_SINT_TO_BIG_UINT(int16, uint64)
SCALE_SMALL_SINT_TO_BIG_UINT(int32, uint64)
SCALE_SMALL_UINT_TO_BIG_SINT(uint8, int64)
SCALE_SMALL_UINT_TO_BIG_SINT(uint16, int64)
SCALE_SMALL_UINT_TO_BIG_SINT(uint32, int64)
SCALE_SMALL_SINT_TO_BIG_SINT(int8, int64, MAX_INT64, MAX_INT8)
SCALE_SMALL_SINT_TO_BIG_SINT(int16, int64, MAX_INT64, MAX_INT16)
SCALE_SMALL_SINT_TO_BIG_SINT(int32, int64, MAX_INT64, MAX_INT32)


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//
// To 'float32' Conversions.
void ConvertScaleTruncate_float64_To_float32(float32* pfDest,	float64* pf) 	{ *pfDest = (float32)*pf; }
void ConvertScaleTruncate_float32_To_float32(float32* pfDest,	float32* pf) 	{ *pfDest = *pf; }
SCALE_SINT_TO_FLOAT(int64, float32, LEAST_INT64, MAX_INT64)
SCALE_SINT_TO_FLOAT(int32, float32, MIN_INT32, MAX_INT32)
SCALE_SINT_TO_FLOAT(int16, float32, MIN_INT16, MAX_INT16)
SCALE_SINT_TO_FLOAT(int8, float32, MIN_INT8, MAX_INT8)
void ConvertScaleTruncate_uint64_To_float32	(float32* pfDest,	uint64* pi)		{ *pfDest = (float32)*pi / 0xffffffffffffffffULL; }
void ConvertScaleTruncate_uint32_To_float32	(float32* pfDest,	uint32* pi)		{ *pfDest = (float32)*pi / 0xffffffff; }
void ConvertScaleTruncate_uint16_To_float32	(float32* pfDest,	uint16* pi) 	{ *pfDest = (float32)*pi / 0xffff; }
void ConvertScaleTruncate_uint8_To_float32	(float32* pfDest,	uint8* pi)		{ *pfDest = (float32)*pi / 0xff; }
void ConvertScaleTruncate_float64_To_float64(float64* pfDest,	float64* pf) 	{ *pfDest = *pf; }
void ConvertScaleTruncate_float32_To_float64(float64* pfDest,	float32* pf) 	{ *pfDest = *pf; }
SCALE_SINT_TO_FLOAT(int64, float64, LEAST_INT64, MAX_INT64)
SCALE_SINT_TO_FLOAT(int32, float64, MIN_INT32, MAX_INT32)
SCALE_SINT_TO_FLOAT(int16, float64, MIN_INT16, MAX_INT16)
SCALE_SINT_TO_FLOAT(int8, float64, MIN_INT8, MAX_INT8)
void ConvertScaleTruncate_uint64_To_float64	(float64* pfDest,	uint64* pi)		{ *pfDest = (float64)*pi / 0xffffffffffffffffULL; }
void ConvertScaleTruncate_uint32_To_float64	(float64* pfDest,	uint32* pi)		{ *pfDest = (float64)*pi / 0xffffffff; }
void ConvertScaleTruncate_uint16_To_float64	(float64* pfDest,	uint16* pi)		{ *pfDest = (float64)*pi / 0xffff; }
void ConvertScaleTruncate_uint8_To_float64	(float64* pfDest,	uint8* pi)		{ *pfDest = (float64)*pi / 0xff; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//
// To 'Sixbits' Conversions.
void ConvertScaleTruncate_uint8_To_Sixbits	(uint8* puiDest,  uint8* pi)		{ *puiDest = *pi / (0xff / 0x3f); }
void ConvertScaleTruncate_uint16_To_Sixbits (uint8* puiDest,  uint16* pi)	{ *puiDest = *pi / (0xffff / 0x3f); }
void ConvertScaleTruncate_uint32_To_Sixbits	(uint8* puiDest,  uint32* pi)	{ *puiDest = *pi / (0xffffffff / 0x3f); }
SCALE_TRUNCATE_FLOAT_TO_BITS(float64, Sixbits, 0x3f)
SCALE_TRUNCATE_FLOAT_TO_BITS(float32, Sixbits, 0x3f)


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//
// To 'Nickle' Conversions.
void ConvertScaleTruncate_uint8_To_Nickle	(uint8* puiDest,  uint8* pi)		{ *puiDest = *pi / (0xff / 0x1f); }
void ConvertScaleTruncate_uint16_To_Nickle	(uint8* puiDest,  uint16* pi)	{ *puiDest = *pi / (0xffff / 0x1f); }
void ConvertScaleTruncate_uint32_To_Nickle	(uint8* puiDest,  uint32* pi)	{ *puiDest = *pi / (0xffffffff / 0x1f); }
SCALE_TRUNCATE_FLOAT_TO_BITS(float64, Nickle, 0x1f)
SCALE_TRUNCATE_FLOAT_TO_BITS(float32, Nickle, 0x1f)


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//
// To 'Nybble' Conversions.
void ConvertScaleTruncate_uint8_To_Nybble	(uint8* puiDest,  uint8* pi)		{ *puiDest = *pi / (0xff / 0xf); }
void ConvertScaleTruncate_uint16_To_Nybble	(uint8* puiDest,  uint16* pi)	{ *puiDest = *pi / (0xffff / 0xf); }
void ConvertScaleTruncate_uint32_To_Nybble	(uint8* puiDest,  uint32* pi)	{ *puiDest = *pi / (0xffffffff / 0xf); }
SCALE_TRUNCATE_FLOAT_TO_BITS(float64, Nybble, 0xf)
SCALE_TRUNCATE_FLOAT_TO_BITS(float32, Nybble, 0xf)


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//
// To 'Tribble' Conversions.
void ConvertScaleTruncate_int64_To_Tribble	(uint8* puiDest, int64* pi)		{ *puiDest = *pi >= 0 ? (uint8)(*pi / (0x7fffffffffffffffLL / 0x7LL)) : 0LL; }
void ConvertScaleTruncate_int32_To_Tribble	(uint8* puiDest, int32* pi)		{ *puiDest = *pi >= 0 ? (*pi / (0x7fffffff / 0x7)) : 0; }
void ConvertScaleTruncate_int16_To_Tribble	(uint8* puiDest, int16* pi)		{ *puiDest = *pi >= 0 ? (*pi / (0x7fff / 0x7)) : 0; }
void ConvertScaleTruncate_int8_To_Tribble	(uint8* puiDest, int8* pi)		{ *puiDest = *pi >= 0 ? (*pi / (0x7f / 0x7)) : 0; }
SCALE_TRUNCATE_FLOAT_TO_BITS(float32, Tribble, 0x7)
SCALE_TRUNCATE_FLOAT_TO_BITS(float64, Tribble, 0x7)
void ConvertScaleTruncate_uint64_To_Tribble	(uint8* puiDest, uint64* pi)		{ *puiDest = (uint8)(*pi / (0xffffffffffffffffULL / 0x7ULL)); }
void ConvertScaleTruncate_uint32_To_Tribble	(uint8* puiDest, uint32* pi)		{ *puiDest = *pi / (0xffffffff / 0x7); }
void ConvertScaleTruncate_uint16_To_Tribble	(uint8* puiDest, uint16* pi)		{ *puiDest = *pi / (0xffff / 0x7); }
void ConvertScaleTruncate_uint8_To_Tribble	(uint8* puiDest, uint8* pi)		{ *puiDest = *pi / (0xff / 0x7); }
void ConvertScaleTruncate_Bit_To_Tribble	(uint8* puiDest, uint8* pi)		{ *puiDest = *pi == 0 ? 0 : 0x7; }
void ConvertScaleTruncate_Crumb_To_Tribble	(uint8* puiDest, uint8* pi)		{ *puiDest = (uint8)(((*pi & 0x3) << 1) + ((*pi & 0x3) > 2 ? 1 : 0)); }
void ConvertScaleTruncate_Tribble_To_Tribble(uint8* puiDest, uint8* pi)		{ *puiDest = (*pi & 0x7); }
void ConvertScaleTruncate_Nybble_To_Tribble	(uint8* puiDest, uint8* pi)		{ *puiDest = (*pi & 0xf) >> 1; }
void ConvertScaleTruncate_Nickle_To_Tribble	(uint8* puiDest, uint8* pi)		{ *puiDest = (*pi & 0x1f) >> 2; }
void ConvertScaleTruncate_Sixbits_To_Tribble(uint8* puiDest, uint8* pi)		{ *puiDest = (*pi & 0x3f) >> 3; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//
// To 'Crumb' Conversions.
void ConvertScaleTruncate_int64_To_Crumb	(uint8* puiDest, int64* pi)		{ *puiDest = *pi >= 0 ? (uint8)(*pi / (0x7fffffffffffffffLL / 0x3LL)) : 0LL; }
void ConvertScaleTruncate_int32_To_Crumb	(uint8* puiDest, int32* pi)		{ *puiDest = *pi >= 0 ? (*pi / (0x7fffffff / 0x3)) : 0; }
void ConvertScaleTruncate_int16_To_Crumb	(uint8* puiDest, int16* pi)		{ *puiDest = *pi >= 0 ? (*pi / (0x7fff / 0x3)) : 0; }
void ConvertScaleTruncate_int8_To_Crumb		(uint8* puiDest, int8* pi)		{ *puiDest = *pi >= 0 ? (*pi / (0x7f / 0x3)) : 0; }
SCALE_TRUNCATE_FLOAT_TO_BITS(float32, Crumb, 0x3)
SCALE_TRUNCATE_FLOAT_TO_BITS(float64, Crumb, 0x3)
void ConvertScaleTruncate_uint64_To_Crumb	(uint8* puiDest, uint64* pi)		{ *puiDest = (uint8)(*pi / (0xffffffffffffffffULL / 0x3ULL)); }
void ConvertScaleTruncate_uint32_To_Crumb	(uint8* puiDest, uint32* pi)		{ *puiDest = *pi / (0xffffffff / 0x3); }
void ConvertScaleTruncate_uint16_To_Crumb	(uint8* puiDest, uint16* pi)		{ *puiDest = *pi / (0xffff / 0x3); }
void ConvertScaleTruncate_uint8_To_Crumb	(uint8* puiDest, uint8* pi)		{ *puiDest = *pi / (0xff / 0x3); }
void ConvertScaleTruncate_Bit_To_Crumb		(uint8* puiDest, uint8* pi)		{ *puiDest = *pi == 0 ? 0 : 0x3; }
void ConvertScaleTruncate_Crumb_To_Crumb	(uint8* puiDest, uint8* pi)		{ *puiDest = (*pi & 0x3); }
void ConvertScaleTruncate_Tribble_To_Crumb	(uint8* puiDest, uint8* pi)		{ *puiDest = (*pi & 0x7) >> 1; }
void ConvertScaleTruncate_Nybble_To_Crumb	(uint8* puiDest, uint8* pi)		{ *puiDest = (*pi & 0xf) >> 2; }
void ConvertScaleTruncate_Nickle_To_Crumb	(uint8* puiDest, uint8* pi)		{ *puiDest = (*pi & 0x1f) >> 3; }
void ConvertScaleTruncate_Sixbits_To_Crumb	(uint8* puiDest, uint8* pi)		{ *puiDest = (*pi & 0x3f) >> 4; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//
// To 'Bit' Conversions.
void ConvertScaleTruncate_uint8_To_Bit	(uint8* puiDest,  uint8* pi)		{ *puiDest = *pi / (0xff); }
void ConvertScaleTruncate_uint16_To_Bit	(uint8* puiDest,  uint16* pi)	{ *puiDest = *pi / (0xffff); }
void ConvertScaleTruncate_uint32_To_Bit	(uint8* puiDest,  uint32* pi)	{ *puiDest = *pi / (0xffffffff); }
SCALE_TRUNCATE_FLOAT_TO_BITS(float64, Bit, 0x1)
SCALE_TRUNCATE_FLOAT_TO_BITS(float32, Bit, 0x1)


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//
//Other.  Clean up later
void ConvertScaleTruncate_Sixbits_To_uint16		(uint16* puiDest, uint8* pi)	{ uint16 t = (*pi & 0x3f); *puiDest =  (t << 10) + (t << 4) + (t >> 2); }
void ConvertScaleTruncate_Nickle_To_uint16		(uint16* puiDest, uint8* pi)	{ uint16 t = (*pi & 0x1f); *puiDest = (t << 11) + (t << 6) + (t << 1) + (t >> 4); }
void ConvertScaleTruncate_Nybble_To_uint16		(uint16* puiDest, uint8* pi)	{ uint16 t = (*pi & 0x0f); *puiDest = (t << 12) + (t << 8) + (t << 4) + t; }
void ConvertScaleTruncate_Crumb_To_uint16		(uint16* puiDest, uint8* pi)	{ *puiDest = (uint16)*pi * (0xffff / 3); }
void ConvertScaleTruncate_Bit_To_uint16			(uint16* puiDest, uint8* pi)	{ *puiDest = (uint16)*pi * 0xffff; }

void ConvertScaleTruncate_Sixbits_To_uint8		(uint8* puiDest,  uint8* pi)	{ *puiDest = (uint8)((float32)*pi * (255.0f / 63.0f)); }
void ConvertScaleTruncate_Nickle_To_uint8		(uint8* puiDest,  uint8* pi)	{ *puiDest = (uint8)((float32)*pi * (255.0f / 31.0f)); }
void ConvertScaleTruncate_Nybble_To_uint8		(uint8* puiDest,  uint8* pi)	{ *puiDest = (uint8)((float32)*pi * (255.0f / 15.0f)); }
void ConvertScaleTruncate_Crumb_To_uint8		(uint8* puiDest,  uint8* pi)	{ *puiDest = (uint8)*pi * (0xff / 3); }
void ConvertScaleTruncate_Bit_To_uint8			(uint8* puiDest,  uint8* pi)	{ *puiDest = (uint8)*pi * 0xff; }

void ConvertScaleTruncate_Sixbits_To_uint32		(uint32* puiDest, uint8* pi)	{ *puiDest = (uint32)((float32)*pi * (4294967295.0f / 63.0f)); }
void ConvertScaleTruncate_Nickle_To_uint32		(uint32* puiDest, uint8* pi)	{ *puiDest = (uint32)((float32)*pi * (4294967295.0f / 31.0f)); }
void ConvertScaleTruncate_Nybble_To_uint32		(uint32* puiDest, uint8* pi)	{ *puiDest = (uint32)((float32)*pi * (4294967295.0f / 15.0f)); }
void ConvertScaleTruncate_Crumb_To_uint32		(uint32* puiDest, uint8* pi)	{ *puiDest = (uint32)*pi * (0xffffffff / 3); }
void ConvertScaleTruncate_Bit_To_uint32			(uint32* puiDest, uint8* pi)	{ *puiDest = (uint32)*pi * 0xffffffff; }

void ConvertScaleTruncate_Sixbits_To_float32	(float32* pfDest, uint8* pi)	{ *pfDest = (float32)*pi * (1.0f / 63.0f); }
void ConvertScaleTruncate_Nickle_To_float32		(float32* pfDest, uint8* pi)	{ *pfDest = (float32)*pi * (1.0f / 31.0f); }
void ConvertScaleTruncate_Nybble_To_float32		(float32* pfDest, uint8* pi)	{ *pfDest = (float32)*pi * (1.0f / 15.0f); }
void ConvertScaleTruncate_Crumb_To_float32		(float32* pfDest, uint8* pi)	{ *pfDest = (float32)*pi * (1.0f / 3.0f); }
void ConvertScaleTruncate_Bit_To_float32		(float32* pfDest, uint8* pi)	{ *pfDest = (float32)*pi * (1.0f / 1.0f); }

void ConvertScaleTruncate_int32_To_Bit(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_int32_To_Nybble(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_int32_To_Nickle(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_int32_To_Sixbits(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_int16_To_Bit(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_int16_To_Nybble(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_int16_To_Nickle(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_int16_To_Sixbits(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_int8_To_Bit(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_int8_To_Nybble(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_int8_To_Nickle(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_int8_To_Sixbits(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Bit_To_int32(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Bit_To_int16(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Bit_To_int8(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Bit_To_Bit(void* pvDest, void* pvSource) { *(uint8*)pvDest = (*(uint8*)pvSource) & 0x01; }
void ConvertScaleTruncate_Bit_To_Nybble(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Bit_To_Nickle(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Bit_To_Sixbits(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Crumb_To_int32(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Crumb_To_int16(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Crumb_To_int8(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Crumb_To_Bit(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Crumb_To_Crumb(void* pvDest, void* pvSource) { *(uint8*)pvDest = (*(uint8*)pvSource) & 0x03; }
void ConvertScaleTruncate_Crumb_To_Nybble(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Crumb_To_Nickle(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Crumb_To_Sixbits(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Nybble_To_int32(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Nybble_To_int16(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Nybble_To_int8(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Nybble_To_Bit(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Nybble_To_Nybble(void* pvDest, void* pvSource) { *(uint8*)pvDest = (*(uint8*)pvSource) & 0x0f; }
void ConvertScaleTruncate_Nybble_To_Nickle(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Nybble_To_Sixbits(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Nickle_To_int32(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Nickle_To_int16(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Nickle_To_int8(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Nickle_To_Bit(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Nickle_To_Nybble(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Nickle_To_Nickle(void* pvDest, void* pvSource) { *(uint8*)pvDest = (*(uint8*)pvSource) & 0x1f; }
void ConvertScaleTruncate_Nickle_To_Sixbits(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Sixbits_To_int32(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Sixbits_To_int16(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Sixbits_To_int8(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Sixbits_To_Bit(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Sixbits_To_Nybble(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Sixbits_To_Nickle(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Sixbits_To_Sixbits(void* pvDest, void* pvSource) { *(uint8*)pvDest = (*(uint8*)pvSource) & 0x3f; }
void ConvertScaleTruncate_int64_To_Bit(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_int64_To_Nybble(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_int64_To_Nickle(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_int64_To_Sixbits(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_uint64_To_Bit(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_uint64_To_Nybble(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_uint64_To_Nickle(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_uint64_To_Sixbits(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Bit_To_int64(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Bit_To_float64(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Bit_To_uint64(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Crumb_To_int64(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Tribble_To_int64(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Crumb_To_float64(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Crumb_To_uint64(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Nybble_To_int64(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Nybble_To_float64(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Nybble_To_uint64(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Nickle_To_int64(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Nickle_To_float64(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Nickle_To_uint64(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Sixbits_To_int64(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Sixbits_To_float64(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Sixbits_To_uint64(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Tribble_To_int32(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Tribble_To_int16(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Tribble_To_int8(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Tribble_To_float32(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Tribble_To_float64(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Tribble_To_uint64(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Tribble_To_uint32(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Tribble_To_uint16(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Tribble_To_uint8(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Tribble_To_Bit(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Tribble_To_Nybble(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Tribble_To_Nickle(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }
void ConvertScaleTruncate_Tribble_To_Sixbits(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types"); }

void ConversionInvalid(void* pvDest, void* pvSource) { gcUserError.Set("Conversion not defined for types (invalid)."); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTypeConverter::Init(void)
{
	uint32		iDest;
	uint32		iSource;

	for (iDest = 0; iDest < PRIMTIVE_CONVERTER_END; iDest++)
	{
		for (iSource = 0; iSource < PRIMTIVE_CONVERTER_END; iSource++)
		{
			mapvScaleTuncateConversion[iDest][iSource] = ConversionInvalid;
		}
	}

#include "TypeConverter_Mapping.inl"
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTypeConverter::Kill(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTypeConverter::Do(EPrimitiveType eDest, void* pvDest, EPrimitiveType eSource, void* pvSource)
{
	if ((eSource < PRIMTIVE_CONVERTER_END) && (eDest < PRIMTIVE_CONVERTER_END))
	{
		mapvScaleTuncateConversion[eDest][eSource](pvDest, pvSource);
		return;
	}
	gcUserError.Set("Conversion not defined for types (out of bounds).");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TypeConverterInit(void)
{
	gcTypeConverter.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TypeConverterKill(void)
{
	gcTypeConverter.Kill();
}

