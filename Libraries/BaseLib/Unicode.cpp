#include "Logger.h"
#include <string.h>
#include "Unicode.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CUnicode::Init(void)
{
	muiError = UNICODE_ERROR;
	muiTooSmall = UNICODE_TOO_SMALL;
	muiZWJ = UNICODE_ZWJ;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CUnicode::Kill(void)
{
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CUnicode::GetUnicodeCodePointLength(uint16 uiChar)
{
	if (uiChar < 0xff)
	{
		return 1;
	}
	return 2;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CUnicode::GetUnicodeCodePointLength(uint32 uiChar)
{
	if (uiChar < 0xff)
	{
		return 1;
	}
	if (uiChar < 0xffff)
	{
		return 2;
	}
	if (uiChar < 0xffffff)
	{
		return 3;
	}
	return 4;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CUnicode::AppendCodePoint(uint32 uiCodePoint, size uiCodePointLength, uint8* puiBuffer, size uiBufferPos, size uiBufferLength)
{
	if (uiCodePointLength + uiBufferPos > uiBufferLength)
	{
		return muiError;
	}

	if (uiCodePointLength == 1)
	{
		memcpy(&puiBuffer[uiBufferPos], &uiCodePoint, 1);
	}
	else if (uiCodePointLength == 2)
	{
		memcpy(&puiBuffer[uiBufferPos], &uiCodePoint, 2);
	}
	else if (uiCodePointLength == 3)
	{
		memcpy(&puiBuffer[uiBufferPos], &uiCodePoint, 3);
	}
	else if (uiCodePointLength == 4)
	{
		memcpy(&puiBuffer[uiBufferPos], &uiCodePoint, 4);
	}
	else
	{
		return muiError;
	}

	return uiCodePointLength + uiBufferPos;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CUnicode::AppendCodePoint(uint16 uiCodePoint, size uiCodePointLength, uint8* puiBuffer, size uiBufferPos, size uiBufferLength)
{
	if (uiCodePointLength + uiBufferPos > uiBufferLength)
	{
		return muiError;
	}

	if (uiCodePointLength == 1)
	{
		memcpy(&puiBuffer[uiBufferPos], &uiCodePoint, 1);
	}
	else if (uiCodePointLength == 2)
	{
		memcpy(&puiBuffer[uiBufferPos], &uiCodePoint, 2);
	}
	else
	{
		return muiError;
	}

	return uiCodePointLength + uiBufferPos;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CUnicode::GetUTF8Length(uint32 uiCodePoint)
{
	if ((uiCodePoint > 0x10FFFF) || (uiCodePoint >= 0xD800 && uiCodePoint <= 0xDFFF))
	{
		return muiError;
	}

	if (uiCodePoint <= 0x7F)
	{
		return 1;
	}
	else if (uiCodePoint <= 0x7FF)
	{
		return 2;
	}
	else if (uiCodePoint <= 0xFFFF)
	{
		return  3;
	}
	else
	{
		return 4;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
uint16 CUnicode::GetUTF8ElementUint16(uint32 uiCodePoint)
{
	uint16	uiHigh;
	uint16	uiLow;

	if ((uiCodePoint > 0x10FFFF) || (uiCodePoint >= 0xD800 && uiCodePoint <= 0xDFFF))
	{
		return muiError;
	}

	if (uiCodePoint <= 0x7F)
	{
		return uiCodePoint;
	}
	else if (uiCodePoint <= 0x7FF)
	{
		uiLow = 0xC0 | (uiCodePoint >> 6);
		uiHigh = 0x80 | (uiCodePoint & 0x3F);
		return  (uint32)uiHigh << 8 | uiLow;
	}
	else
	{
		return muiTooSmall;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
uint32 CUnicode::GetUTF8ElementUint32(uint32 uiCodePoint)
{
	uint16	uiHigh;
	uint16	ui3;
	uint16	ui2;
	uint16	uiLow;

	if ((uiCodePoint > 0x10FFFF) || (uiCodePoint >= 0xD800 && uiCodePoint <= 0xDFFF))
	{
		return muiError;
	}

	if (uiCodePoint <= 0x7F)
	{
		return uiCodePoint;
	}
	else if (uiCodePoint <= 0x7FF)
	{
		uiLow = 0xC0 | (uiCodePoint >> 6);
		ui2 = 0x80 | (uiCodePoint & 0x3F);
		return  (uint32)ui2 << 8 | uiLow;
	}
	else if (uiCodePoint <= 0xFFFF)
	{
		uiLow = 0xE0 | (uiCodePoint >> 12);
		ui2 = 0x80 | ((uiCodePoint >> 6) & 0x3F);
		ui3 = 0x80 | (uiCodePoint & 0x3F);
		return  (uint32)ui3 << 16 | (uint32)ui2 << 8 | uiLow;
	}
	else
	{
		uiLow = 0xF0 | (uiCodePoint >> 18);
		ui2 = 0x80 | ((uiCodePoint >> 12) & 0x3F);
		ui3 = 0x80 | ((uiCodePoint >> 6) & 0x3F);
		uiHigh = 0x80 | (uiCodePoint & 0x3F);
		return (uint32)uiHigh << 24 | (uint32)ui3 << 16 | (uint32)ui2 << 8 | uiLow;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CUnicode::GetUTF16Length(uint32 uiCodePoint)
{
	if (uiCodePoint > 0x10FFFF)
	{
		return muiError;
	}

	if (uiCodePoint <= 0xFFFF)
	{
		if (uiCodePoint >= 0xD800 && uiCodePoint <= 0xDFFF)
		{
			return muiError;
		}
		return 1;  //one uint16
	}
	else
	{
		return 2;  //two uint16s
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
uint16 CUnicode::GetUTF16ElementUint16(uint32 uiCodePoint)
{
	if (uiCodePoint > 0x10FFFF)
	{
		return muiError;
	}

	if (uiCodePoint <= 0xFFFF)
	{
		if (uiCodePoint >= 0xD800 && uiCodePoint <= 0xDFFF)
		{
			return muiError;
		}
		return uiCodePoint;
	}
	else
	{
		return muiTooSmall;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
uint32 CUnicode::GetUTF16ElementUint32(uint32 uiCodePoint)
{
	uint16	uiHighSurrogate;
	uint16	uiLowSurrogate;

	if (uiCodePoint > 0x10FFFF)
	{
		return muiError;
	}

	if (uiCodePoint <= 0xFFFF)
	{
		if (uiCodePoint >= 0xD800 && uiCodePoint <= 0xDFFF)
		{
			return muiError;
		}
		return uiCodePoint;
	}
	else
	{
		uiCodePoint -= 0x10000;
		uiHighSurrogate = 0xD800 + (uiCodePoint >> 10);
		uiLowSurrogate = 0xDC00 + (uiCodePoint & 0x3FF);

		return ((uint32)uiLowSurrogate << 16) + uiHighSurrogate;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CUnicode::GetError(void) const { return muiError; }
uint16 CUnicode::GetZWJCodePoint(void) const { return muiZWJ; }


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
EUnicodeEncoding GetUnicodeEncoding(void* pvData, size uiDataLength)
{
	uint8*	puiData;

	puiData = (uint8*)pvData;
	if ((uiDataLength >= 3) && (puiData[0] == 0xEF) && (puiData[1] == 0xBB) && (puiData[2] == 0xBF))
	{
		return UE_UTF8BOM;
	}
	if ((uiDataLength >= 2) && (puiData[0] == 0xFF) && (puiData[1] == 0xFE))
	{
		return UE_UTF16LE;
	}
	if ((uiDataLength >= 2) && (puiData[0] == 0xFE) && (puiData[1] == 0xFF))
	{
		return UE_UTF16BE;
	}
	return UE_UTF8;
}

