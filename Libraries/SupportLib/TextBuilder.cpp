#include "TextBuilder.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
//noinspection MemberNotInitialised: mpcCommon points at the one in use, NULL until it is made.
void CTextBuilder::Init(CUnicodeReader* pcUTF, CText* pcText, CFont* pcFont)
{
	mpcUTF = pcUTF;
	mpcText = pcText;
	mpcFont = pcFont;
	mpcCommon = NULL;
	mpcRun = NULL;
	miBaselineShift = 0;
	muiDecorations = 0;
	msDecorationColour = 0;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CTextBuilder::Kill(void)
{
	if (mpcCommon)
	{
		PushCurrent();
	}
	mpcUTF = NULL;
	mpcText = NULL;
	mpcCommon = NULL;
	mpcRun = NULL;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CTextBuilder::Push(uint32 uiCodePoint32)
{
	size	uiUTF16Length;
	uint32	uiUTF16Char;
	bool	bResult;

	uiUTF16Char = mpcUTF->GetUTF16ElementUint32(uiCodePoint32);
	uiUTF16Length = mpcUTF->GetUTF16Length(uiCodePoint32);

	if (mpcUTF->IsError((uint32)uiUTF16Length))
	{
		return false;
	}

	if (mpcCommon)
	{
		if (uiUTF16Length == 1)
		{
			if (mpcCommon->IsUTF16Short())
			{
				((CTextBuilderUTF16Short*)mpcCommon)->Push((uint16)uiUTF16Char);
				return true;
			}
		}
		else if (uiUTF16Length == 2)
		{
			if (mpcCommon->IsUTF16Long())
			{
				((CTextBuilderUTF16Long*)mpcCommon)->Push(uiUTF16Char);
				return true;
			}
		}
		else
		{
			return false;
		}

		bResult = PushCurrent();
		if (!bResult)
		{
			return false;
		}
	}

	if (uiUTF16Length == 1)
	{
		mcShort.Init();
		mpcCommon = &mcShort;
		((CTextBuilderUTF16Short*)mpcCommon)->Push((uint16)uiUTF16Char);
		return true;
	}
	else if (uiUTF16Length == 2)
	{
		mcLong.Init();
		mpcCommon = &mcLong;
		((CTextBuilderUTF16Long*)mpcCommon)->Push(uiUTF16Char);
		return true;
	}
	else
	{
		return false;
	}
}

//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CTextBuilder::PushCurrent(void)
{
	CTextBuilderUTF16Short*		pauiShort;
	CTextBuilderUTF16Long*		pauiLong;
	CTextElement*				pcElement;

	if (mpcCommon->IsUTF16Short())
	{
		pauiShort = (CTextBuilderUTF16Short*)mpcCommon;
		pcElement = (CTextElement*)mpcText->AllocateUTF16Short(pauiShort->NumElements(), pauiShort->GetChars());
		pauiShort->Kill();
	}
	else if (mpcCommon->IsUTF16Long())
	{
		pauiLong = (CTextBuilderUTF16Long*)mpcCommon;
		pcElement = (CTextElement*)mpcText->AllocateUTF16Long(pauiLong->NumElements(), pauiLong->GetChars());
		pauiLong->Kill();
	}
	else
	{
		return false;
	}
	mpcCommon = NULL;

	if (!EnsureRun() || !pcElement)
	{
		return false;
	}
	mpcRun->Add(pcElement);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Pushes a character joined from uiNumCodePoints code points, its zero width
// joiners among them.
//
//////////////////////////////////////////////////////////////////////////
bool CTextBuilder::Push(uint32* puiCodePoints, size uiNumCodePoints)
{
	uint32				uiUTF16Element32;
	size				uiUTF16Length;
	CArrayUint16		auiUTF16;
	bool				bResult;
	CTextUTF16Multi*	pcUTFMulti;
	size				i;

	if (mpcCommon)
	{
		bResult = PushCurrent();
		if (!bResult)
		{
			return false;
		}
	}

	auiUTF16.Init();
	for (i = 0; i < uiNumCodePoints; i++)
	{
		uiUTF16Element32 = mpcUTF->GetUTF16ElementUint32(puiCodePoints[i]);
		uiUTF16Length = mpcUTF->GetUTF16Length(puiCodePoints[i]);
		if (mpcUTF->IsError(uiUTF16Element32) || mpcUTF->IsError((uint32)uiUTF16Length))
		{
			auiUTF16.Kill();
			return false;
		}
		auiUTF16.InsertBlockAfterEnd((uint16*)&uiUTF16Element32, uiUTF16Length);
	}

	pcUTFMulti = mpcText->AllocateUTF16Multi(auiUTF16.ByteSize(), auiUTF16.GetData());
	auiUTF16.Kill();

	bResult = EnsureRun();
	if ((!bResult) || !pcUTFMulti)
	{
		return false;
	}
	mpcRun->Add((CTextElement*)pcUTFMulti);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CTextBuilder::PushNewLine(void)
{
	CTextNewLine*	pcNewLine;
	bool			bResult;

	if (mpcCommon)
	{
		bResult = PushCurrent();
		if (!bResult)
		{
			return false;
		}
	}

	pcNewLine = mpcText->AllocateNewLine();
	bResult = EnsureRun();
	if ((!bResult) || !pcNewLine)
	{
		return false;
	}

	mpcRun->Add((CTextElement*)pcNewLine);
	mpcRun->End();
	mpcRun = NULL;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Text pushed after this is in pcFont with its baseline iBaselineShift
// pixels up, decorated with uiDecorations (TD_ flags) in
// sDecorationColour.  A change to any of them ends the current run; the
// next text starts a new run.
//
//////////////////////////////////////////////////////////////////////////
bool CTextBuilder::SetFont(CFont* pcFont, int16 iBaselineShift, uint8 uiDecorations, ARGB32 sDecorationColour)
{
	bool	bResult;

	if ((pcFont == mpcFont) && (iBaselineShift == miBaselineShift) && (uiDecorations == muiDecorations) && (sDecorationColour == msDecorationColour))
	{
		return true;
	}

	if (mpcCommon)
	{
		bResult = PushCurrent();
		if (!bResult)
		{
			return false;
		}
	}
	if (mpcRun)
	{
		mpcRun->End();
		mpcRun = NULL;
	}
	mpcFont = pcFont;
	miBaselineShift = iBaselineShift;
	muiDecorations = uiDecorations;
	msDecorationColour = sDecorationColour;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CTextBuilder::Done(void)
{
	bool bResult;

	if (mpcCommon)
	{
		bResult = PushCurrent();
		if (!bResult)
		{
			return false;
		}

		if (mpcRun)
		{
			mpcRun->End();
			mpcRun = NULL;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CTextBuilder::EnsureRun(void)
{
	if (mpcRun == NULL)
	{
		mpcRun = mpcText->AllocateRun(mpcFont);
		if (mpcRun)
		{
			mpcRun->SetBaselineShift(miBaselineShift);
			mpcRun->SetDecorations(muiDecorations, msDecorationColour);
			mpcRun->Start();
			return true;
		}
		return false;
	}
	return true;
}

