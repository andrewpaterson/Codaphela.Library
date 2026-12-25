#include "StringHelper.h"
#include "UnicodeReader.h"
#include "UnicodeWriter.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUnicodeWriter::Init(CUnicodeReader* pcReader, EUnicodeEncoding eOutputEncoding, CArrayBlock* pauiDest)
{
	mpcReader = pcReader;
	meOutputEncoding = eOutputEncoding;
	mpauiDest = pauiDest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUnicodeWriter::Kill(void)
{
	mpcReader = NULL;
	meOutputEncoding = UE_Unknown;
	mpauiDest = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CUnicodeWriter::ReadBOM(void)
{
	return mpcReader->GetByteOrderMark();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CUnicodeWriter::WriteBOM(void)
{
	switch (meOutputEncoding)
	{
	case UE_UTF8:
		return true;
	case UE_UTF8BOM:
		return ((CArrayUint8*)mpauiDest)->InsertBlockAfterEnd((uint8*)mpcReader->GetBOMBytes(meOutputEncoding), mpcReader->GetBOMLength(meOutputEncoding)) != NULL;
	case UE_UTF16LE:
	case UE_UTF16BE:
		return ((CArrayUint16*)mpauiDest)->InsertBlockAfterEnd((uint16*)mpcReader->GetBOMBytes(meOutputEncoding), mpcReader->GetBOMLength(meOutputEncoding) / sizeof(uint16)) != NULL;
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// -1 when the whole text is written, 1 when uiMaxToWrite units have been and
// there may be more, 0 if the text isn't valid.
//
//////////////////////////////////////////////////////////////////////////
int CUnicodeWriter::WriteCharacters(size uiMaxToWrite)
{
	size	uiNumWritten;
	size	uiNumUnits;
	size	uiCharacterLength;

	uiNumWritten = 0;
	for (;;)
	{
		if (uiNumWritten >= uiMaxToWrite)
		{
			return 1;
		}

		uiCharacterLength = mpcReader->PeekUTFBytes();
		if (uiCharacterLength == 0)
		{
			return -1;
		}
		//Invalid text: the reader hasn't moved past it.
		if (mpcReader->IsError((uint32)uiCharacterLength))
		{
			return 0;
		}

		uiNumUnits = WriteCharacter(uiCharacterLength);
		if (uiNumUnits == 0)
		{
			return 0;
		}
		uiNumWritten += uiNumUnits;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The reader's next character, uiCharacterLength bytes of its text: a code point,
// or several and the joiners between them.  Returns how many bytes or UTF-16
// units were written, 0 for an encoding that isn't written.
//
//////////////////////////////////////////////////////////////////////////
size CUnicodeWriter::WriteCharacter(size uiCharacterLength)
{
	uint8*	puiEnd;
	uint32	uiCodePoint;
	size	uiNumWritten;
	size	uiNumUnits;

	uiNumWritten = 0;
	puiEnd = (uint8*)mpcReader->GetCurrentData() + uiCharacterLength;
	do
	{
		uiCodePoint = mpcReader->GetCodePointUint32();
		if ((meOutputEncoding == UE_Latin1) && ((uint8*)mpcReader->GetCurrentData() < puiEnd))
		{
			//Latin-1 has no joined characters.
			uiCodePoint = '?';
			while ((uint8*)mpcReader->GetCurrentData() < puiEnd)
			{
				mpcReader->GetCodePointUint32();
			}
		}

		uiNumUnits = WriteCodePoint(uiCodePoint);
		if (uiNumUnits == 0)
		{
			return 0;
		}
		uiNumWritten += uiNumUnits;
	} while ((uint8*)mpcReader->GetCurrentData() < puiEnd);
	return uiNumWritten;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CUnicodeWriter::WriteCodePoint(uint32 uiCodePoint)
{
	uint32	uiElement;
	uint16*	puiElement;
	uint8	uiLatin1;
	size	uiLength;

	switch (meOutputEncoding)
	{
	case UE_UTF8:
	case UE_UTF8BOM:
		uiElement = mpcReader->GetUTF8ElementUint32(uiCodePoint);
		uiLength = mpcReader->GetUTF8Length(uiCodePoint);
		return ((CArrayUint8*)mpauiDest)->InsertBlockAfterEnd((uint8*)&uiElement, uiLength) ? uiLength : 0;

	case UE_UTF16LE:
	case UE_UTF16BE:
		uiElement = mpcReader->GetUTF16ElementUint32(uiCodePoint);
		uiLength = mpcReader->GetUTF16Length(uiCodePoint);
		if (meOutputEncoding == UE_UTF16BE)
		{
			uiElement = ((uiElement & 0x00FF00FF) << 8) | ((uiElement >> 8) & 0x00FF00FF);
		}
		puiElement = (uint16*)&uiElement;
		return ((CArrayUint16*)mpauiDest)->InsertBlockAfterEnd(puiElement, uiLength) ? uiLength : 0;

	case UE_Latin1:
		uiLatin1 = (uiCodePoint <= 0xFF) ? (uint8)uiCodePoint : (uint8)'?';
		return ((CArrayUint8*)mpauiDest)->InsertBlockAfterEnd(&uiLatin1, 1) ? 1 : 0;

	default:
		return 0;
	}
}

