#ifndef __ASSERT_FUNCTIONS_H__
#define __ASSERT_FUNCTIONS_H__
/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestLib

Codaphela TestLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TestLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/FloatHelper.h"
#include "BaseLib/GeometricTypes.h"
#include "BaseLib/Validation.h"
#include "AssertStatistics.h"
#include "BaseLib/Float32Vec3.h"
#include "AssertStringHelper.h"


//The processors a test project's main leaves a test out on: its call goes inside #ifndef NO_65X (on both 65
//processors), NO_816 (the W65C816) or NO_65C64 (the 65C64) and #endif, with the reason as a comment.  Defined only when
//compiling for those processors, so native builds run every test.  The 65 suites' harness reads the guards
//(TestBaseLib65's TestProject65.cpp), and a test program built whole for the HCP65 has the calls left out by them.
//
//NO_65_THREADS leaves out a test that starts threads: on both 65 processors, but for a W65C816 program built with the
//HCP65's threads define (__HCP65_THREADS__), which runs them on the kernal (TestBaseLib on the HCP65).  The 65 suites
//run their programs on the simulator, with no kernal, so they leave them out.
#if defined(__W65C816__) || defined(__65C64__)
#define NO_65X
#ifndef __HCP65_THREADS__
#define NO_65_THREADS
#endif
#endif
#ifdef __W65C816__
#define NO_816
#endif
#ifdef __65C64__
#define NO_65C64
#endif


bool PrivateAssertTristate(ETristate eExpected, ETristate eActual, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertBool(bool bExpected, bool bActual, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertChar(char cExpected, char cActual, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertInt(int32 iExpected, int32 iActual, const char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertInt(int32 iExpected, uint32 uiActual, const char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertInt(uint32 uiExpected, uint32 uiActual, const char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertIntHex(int32 iExpected, int32 iActual, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertIntHex(int32 iExpected, uint32 uiActual, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertIntHex(uint32 uiExpected, uint32 uiActual, char* szPrefix, size iLine, const char* szFile);
#ifdef __W65C816__
//An int is 16 bits on the W65C816: AssertInt and AssertIntHex of ints match these exactly (the 32 bit ones would all
//need a conversion, so none would be chosen).  An int expected of a 32 bit value, AssertInt(102, *piInt32), has its
//own too: neither the 16 bit ones nor the 32 bit ones take both as they are.
bool PrivateAssertInt(int16 iExpected, int16 iActual, const char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertInt(int16 iExpected, uint16 iActual, const char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertInt(uint16 iExpected, uint16 iActual, const char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertInt(int16 iExpected, int32 iActual, const char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertInt(int16 iExpected, uint32 iActual, const char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertIntHex(int16 iExpected, int16 iActual, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertIntHex(int16 iExpected, uint16 iActual, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertIntHex(uint16 iExpected, uint16 iActual, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertIntHex(int16 iExpected, int32 iActual, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertIntHex(int16 iExpected, uint32 iActual, char* szPrefix, size iLine, const char* szFile);
#endif // __W65C816__
bool PrivateAssertByte(int8 iExpected, int8 iActual, char* szPrefix, size iLine, char* szFile);
bool PrivateAssertByte(int8 iExpected, uint8 uiActual, char* szPrefix, size iLine, char* szFile);
bool PrivateAssertByte(uint8 uiExpected, uint8 uiActual, char* szPrefix, size iLine, char* szFile);
bool PrivateAssertByteHex(int8 iExpected, int8 iActual, char* szPrefix, size iLine, char* szFile);
bool PrivateAssertByteHex(int8 iExpected, uint8 uiActual, char* szPrefix, size iLine, char* szFile);
bool PrivateAssertByteHex(uint8 uiExpected, uint8 uiActual, char* szPrefix, size iLine, char* szFile);
bool PrivateAssertShort(int16 iExpected, int16 iActual, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertShort(int16 iExpected, uint16 uiActual, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertShort(uint16 uiExpected, uint16 uiActual, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertShortHex(int16 iExpected, int16 iActual, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertShortHex(int16 iExpected, uint16 uiActual, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertShortHex(uint16 uiExpected, uint16 uiActual, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertLongLongInt(int64 iExpected, int64 iActual, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertLongLongIntHex(int64 iExpected, int64 iActual, char* szPrefix, size iLine, const char* szFile);
bool IsFloatExpected(float32 fExpected, float32 fActual, int iDecimals);
bool IsDoubleExpected(float64 fExpected, float64 fActual, int iDecimals);
bool PrivateAssertFloat(float32 fExpected, float32 fActual, int iDecimals, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertFloat(float32 fExpected, float32 fActual, char* szPrefix, size iLine, char* szFile);
bool PrivateAssertFloat3(SFloat32Vec3 sExpected, SFloat32Vec3* psActual, int iDecimals, char* szPrefix, size iLine, char* szFile);
bool PrivateAssertDouble(float64 fExpected, float64 fActual, int iDecimals, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertLongDouble(float128 fExpected, float128 fActual, int iDecimals, char* szPrefix, size iLine, char* szFile);
bool PrivateAssertSize(size iExpected, size iActual, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertLSize(lsize iExpected, lsize iActual, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertString(const char* szExpected, const char* szActual, bool bTestCase, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertString(const char* szExpected, const uint8* szActual, bool bTestCase, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertString(const uint8* szExpected, const uint8* szActual, bool bTestCase, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertStringApproximate(const char* szExpected, const char* szActual, bool bTestCase, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertMemory(const void* pvExpected, void* pvActual, size iSize, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertZero(void* pvActual, size iSize, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertNegative(int i, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertPositive(int i, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertNumber(const char* szExpected, CNumber* pcActual, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertPointer(const void* pvExpected, const void* pvActual, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertNotPointer(const void* pvExpected, const void* pvActual, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertNotNull(const void* pvActual, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertNull(const void* pvActual, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertMD5(uint8* puiExpected, uint8* puiActual, char* szPrefix, size iLine, const char* szFile);
bool PrivateAssertStringStartsWith(const char* szExpected, const char* szActual, bool bTestCase, char* szPrefix, size iLine, const char* szFile);


#define AssertString(e, a)					Validate(PrivateAssertString(e, a, true, NULL, __LINE__, __FILE__))
#define AssertStringCase(e, a, c)			Validate(PrivateAssertString(e, a, c, NULL, __LINE__, __FILE__))
#define AssertStringApproximate(e, a)		Validate(PrivateAssertStringApproximate(e, a, true, NULL, __LINE__, __FILE__))
#define AssertStringStartsWith(e, a)		Validate(PrivateAssertStringStartsWith(e, a, true, NULL, __LINE__, __FILE__))
#define AssertTristate(e, a)				Validate(PrivateAssertTristate(e, a, NULL, __LINE__, __FILE__))
#define AssertTritrue(a)					Validate(PrivateAssertTristate(TRITRUE, a, NULL, __LINE__, __FILE__))
#define AssertTrifalse(a)					Validate(PrivateAssertTristate(TRIFALSE, a, NULL, __LINE__, __FILE__))
#define AssertTrierror(a)					Validate(PrivateAssertTristate(TRIERROR, a, NULL, __LINE__, __FILE__))
#define AssertBool(e, a)					Validate(PrivateAssertBool(e, a, NULL, __LINE__, __FILE__))
#define AssertTrue(a)						Validate(PrivateAssertBool(true, a, NULL, __LINE__, __FILE__))
#define AssertFalse(a)						Validate(PrivateAssertBool(false, a, NULL, __LINE__, __FILE__))
#define AssertChar(e, a)					Validate(PrivateAssertChar(e, a, NULL, __LINE__, __FILE__))
#define AssertByte(e, a)					Validate(PrivateAssertByte(e, a, NULL, __LINE__, __FILE__))
#define AssertByteHex(e, a)					Validate(PrivateAssertByteHex(e, a, NULL, __LINE__, __FILE__))
#define AssertShort(e, a)					Validate(PrivateAssertShort(e, a, NULL, __LINE__, __FILE__))
#define AssertShortHex(e, a)				Validate(PrivateAssertShortHex(e, a, NULL, __LINE__, __FILE__))
#define AssertInt(e, a)		    			Validate(PrivateAssertInt(e, a, NULL, __LINE__, __FILE__))
#define AssertIntHex(e, a)					Validate(PrivateAssertIntHex(e, a, NULL, __LINE__, __FILE__))
#define AssertLong(e, a)					Validate(PrivateAssertLongLongInt(e, a, NULL, __LINE__, __FILE__))
#define AssertLongLongIntHex(e, a)			Validate(PrivateAssertLongLongIntHex(e, a, NULL, __LINE__, __FILE__))
#define AssertFloat(e, a, t)				Validate(PrivateAssertFloat(e, a, t, NULL, __LINE__, __FILE__))
#define AssertFloat3(e, a, t)				Validate(PrivateAssertFloat3(e, a, t, NULL, __LINE__, __FILE__))
#define AssertDouble(e, a, t)				Validate(PrivateAssertDouble(e, a, t, NULL, __LINE__, __FILE__))
#define AssertLongDouble(e, a, t)			Validate(PrivateAssertLongDouble(e, a, t, NULL, __LINE__, __FILE__))
#define AssertSize(e, a)		    		Validate(PrivateAssertSize(e, a, NULL, __LINE__, __FILE__))
#define AssertLSize(e, a)		    		Validate(PrivateAssertLSize(e, a, NULL, __LINE__, __FILE__))
//A struct's layout (sizeof, field offsets).  Skipped in a BASELIB_SIZE16 build: a 16 bit size with a 32 bit int is
//no target's layout.
#ifdef BASELIB_SIZE16
#define AssertLayoutSize(e, a)
#else
#define AssertLayoutSize(e, a)		AssertSize(e, a)
#endif // BASELIB_SIZE16
#define AssertMemory(e, a, s)				Validate(PrivateAssertMemory(e, a, s, NULL, __LINE__, __FILE__))
#define AssertZero(a, s)					Validate(PrivateAssertZero(a, s, NULL, __LINE__, __FILE__))
#define AssertNegative(a)					Validate(PrivateAssertNegative(a, NULL, __LINE__, __FILE__))
#define AssertPositive(a)					Validate(PrivateAssertPositive(a, NULL, __LINE__, __FILE__))
#define AssertNumber(e, a)					Validate(PrivateAssertNumber(e, a, NULL, __LINE__, __FILE__))
#define AssertPointer(e, a)					Validate(PrivateAssertPointer(e, a, NULL, __LINE__, __FILE__))
#define AssertNotPointer(e, a)				Validate(PrivateAssertNotPointer(e, a, NULL, __LINE__, __FILE__))
#define AssertNotNull(a)					Validate(PrivateAssertNotNull(a, NULL, __LINE__, __FILE__))
#define AssertNull(a)						Validate(PrivateAssertNull(a, NULL, __LINE__, __FILE__))
#define AssertMD5(e, a)						Validate(PrivateAssertMD5(e, a, NULL, __LINE__, __FILE__))


#endif // __ASSERT_FUNCTIONS_H__

