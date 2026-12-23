#include "UTF8.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CUTF8::Init(CChars* sz)
{
	CUnicodeReader::Init();
	mszText = (uint8*)sz->Text();
	muiTextLength = sz->Length();
	muiPos = 0;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CUTF8::Init(const char* sz)
{
	CUnicodeReader::Init();
	mszText = (uint8*)sz;
	muiTextLength = StrLen(sz);
	muiPos = 0;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CUTF8::Init(uint8* sz, size uiLength)
{
	CUnicodeReader::Init();
	mszText = sz;
	muiTextLength = uiLength;
	muiPos = 0;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CUTF8::Kill(void)
{
	mszText = NULL;
	muiTextLength = 0;
	muiPos = 0;
	CUnicodeReader::Kill();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CUTF8::GetByteOrderMark(void)
{
	if ((muiTextLength - muiPos >= 3) && (GetUnicodeEncoding(&mszText[muiPos], 3) == UE_UTF8BOM))
	{
		muiPos += 3;
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void* CUTF8::GetCurrentData(void) const
{
	return (&mszText[muiPos]);
}


//////////////////////////////////////////////////////////////////////////
//
// The code point at the position, and how many bytes it is.  0 and no bytes at
// the end of the text; muiError and no bytes if it isn't valid there.
//
//////////////////////////////////////////////////////////////////////////
uint32 CUTF8::ReadCodePoint(size* puiLength) const
{
	uint8	c;
	size	uiLength;
	size	i;
	uint32	c32;
	uint32	uiSmallest;

	*puiLength = 0;
	if (muiPos >= muiTextLength)
	{
		return 0;
	}

	c = mszText[muiPos];
	if (c <= 0x7F)
	{
		*puiLength = 1;
		return c;
	}

	if ((c & 0xE0) == 0xC0)
	{
		uiLength = 2;
		c32 = c & 0x1F;
		uiSmallest = 0x80;
	}
	else if ((c & 0xF0) == 0xE0)
	{
		uiLength = 3;
		c32 = c & 0x0F;
		uiSmallest = 0x800;
	}
	else if ((c & 0xF8) == 0xF0)
	{
		uiLength = 4;
		c32 = c & 0x07;
		uiSmallest = 0x10000;
	}
	else
	{
		return muiError;
	}

	if (muiTextLength - muiPos < uiLength)
	{
		return muiError;
	}
	for (i = 1; i < uiLength; i++)
	{
		c = mszText[muiPos + i];
		if ((c & 0xC0) != 0x80)
		{
			return muiError;
		}
		c32 = (c32 << 6) | (c & 0x3F);
	}

	//Not written longer than it need be, and a code point (a surrogate isn't one).
	if ((c32 < uiSmallest) || (c32 > 0x10FFFF) || ((c32 >= 0xD800) && (c32 <= 0xDFFF)))
	{
		return muiError;
	}
	*puiLength = uiLength;
	return c32;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
uint16 CUTF8::GetCodePointUint16(void)
{
	uint32	c32;
	size	uiLength;

	c32 = ReadCodePoint(&uiLength);
	if (uiLength > 2)
	{
		return muiTooSmall;
	}
	muiPos += uiLength;
	return (uint16)c32;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
uint32 CUTF8::GetCodePointUint32(void)
{
	uint32	c32;
	size	uiLength;

	c32 = ReadCodePoint(&uiLength);
	muiPos += uiLength;
	return c32;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CUTF8::GetCodePointMulti(uint8* puiBuffer, size uiBufferLength)
{
	size	uiLength;
	bool	bLastZWJ;
	size	uiStartPos;
	size	uiUsedBuffer;
	size	uiBufferPos;
	size	uiCodePointLength;
	uint32	c32;
	uint32	c16;

	if (muiPos >= muiTextLength)
	{
		return 0;
	}

	bLastZWJ = true;
	uiStartPos = muiPos;
	uiUsedBuffer = 0;
	uiBufferPos = 0;
	for (;;)
	{
		uiLength = GetUTF8ElementLength();
		if ((uiLength == muiError) && bLastZWJ)
		{
			//What isn't valid after a whole character only ends it, as in PeekUTFBytes.
			muiPos = uiStartPos;
			return muiError;
		}

		if (uiLength == UNICODE_ZWJ)
		{
			if (bLastZWJ)
			{
				muiPos = uiStartPos;
				return muiError;
			}

			muiPos += 3;
			bLastZWJ = true;
			uiBufferPos = AppendCodePoint((uint16)0, 1, puiBuffer, uiBufferPos, uiBufferLength);
			uiUsedBuffer += 1;
		}
		else
		{
			if (bLastZWJ)
			{
				if (uiLength <= 2)
				{
					c16 = GetCodePointUint16();
					uiCodePointLength = GetUnicodeCodePointLength(c16);
					uiBufferPos = AppendCodePoint(c16, uiCodePointLength, puiBuffer, uiBufferPos, uiBufferLength);
					uiUsedBuffer += uiCodePointLength;
				}
				else
				{
					c32 = GetCodePointUint32();
					uiCodePointLength = GetUnicodeCodePointLength(c32);
					uiBufferPos = AppendCodePoint(c32, uiCodePointLength, puiBuffer, uiBufferPos, uiBufferLength);
					uiUsedBuffer += uiCodePointLength;
				}
			}
			else
			{
				if (uiBufferLength < uiUsedBuffer)
				{
					muiPos = uiStartPos;
					return muiError;
				}
				AppendCodePoint((uint16)0, 1, puiBuffer, uiBufferPos, uiBufferLength);  //Append a final trailing 0 if possible but don't include it in the buffer size.
				return uiUsedBuffer;
			}
			bLastZWJ = false;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CUTF8::PeekUTFBytes(void)
{
	size	uiLength;
	bool	bLastZWJ;
	size	uiStartPos;
	size	uiTotalLength;

	bLastZWJ = true;
	uiStartPos = muiPos;
	uiTotalLength = 0;
	for (;;)
	{
		uiLength = GetUTF8ElementLength();
		if (uiLength == muiError)
		{
			//What isn't valid after a whole character only ends it.
			muiPos = uiStartPos;
			return bLastZWJ ? muiError : uiTotalLength;
		}

		if (uiLength == UNICODE_ZWJ)
		{
			if (bLastZWJ)
			{
				muiPos = uiStartPos;
				return muiError;
			}
			muiPos += 3;
			uiTotalLength += 3;
			bLastZWJ = true;
		}
		else
		{
			if (bLastZWJ)
			{
				uiTotalLength += uiLength;
				muiPos += uiLength;
			}
			else
			{
				muiPos = uiStartPos;
				return uiTotalLength;
			}
			bLastZWJ = false;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CUTF8::GetUTF8ElementLength(void) const
{
	uint32	c32;
	size	uiLength;

	c32 = ReadCodePoint(&uiLength);
	if ((c32 == muiError) || (c32 == UNICODE_ZWJ))
	{
		return (size)c32;
	}
	return uiLength;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CUTF8::GetPosition(void) const { return muiPos; }

