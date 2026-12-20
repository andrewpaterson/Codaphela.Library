/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SupportLib

Codaphela SupportLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SupportLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SupportLib.  If not, see <http://www.gnu.org/licenses/>.

libpng is Copyright Glenn Randers-Pehrson
zlib is Copyright Jean-loup Gailly and Mark Adler

** ------------------------------------------------------------------------ **/
#include "BaseLib/FileBasic.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextParser.h"
#include "ImageReaderHelper.h"
#include "RADReader.h"


static const char* const gaszRADChannels[] = { "Red", "Green", "Blue", "Grey", "Hue", "Saturation", "Value", "Oppacity", "SpecularIntensity", "NormalX", "NormalY", "NormalZ", "SelfIllumination", "AdjustU", "AdjustV" };
static const size gaiRADChannels[] =
{
	IMAGE_DIFFUSE_RED,
	IMAGE_DIFFUSE_GREEN,
	IMAGE_DIFFUSE_BLUE,
	IMAGE_DIFFUSE_GREY,
	CHANNEL(IP_Diffuse, CT_Hue),
	CHANNEL(IP_Diffuse, CT_Saturation),
	CHANNEL(IP_Diffuse, CT_Value),
	IMAGE_OPACITY,
	IMAGE_SPECULAR,
	CHANNEL(IP_Normal, CT_X),
	CHANNEL(IP_Normal, CT_Y),
	CHANNEL(IP_Normal, CT_Z),
	CHANNEL(IP_Illumination, CT_Intensity),
	CHANNEL(IP_UVAdjust, CT_U),
	CHANNEL(IP_UVAdjust, CT_V),
};

static const char* const gaszRADTypes[] = { "Char", "UByte", "Short", "UShort", "Int", "UInt", "Float", "Bit", "Crumb", "Nybble", "Nickle" };
static const EPrimitiveType gaeRADTypes[] = { PT_int8, PT_uint8, PT_int16, PT_uint16, PT_int32, PT_uint32, PT_float32, PT_bit, PT_crumb, PT_nybble, PT_nickle };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool AddChannelsFromText(CTextParser* pcTextParser, Ptr<CImage> pImport)
{
	size				uiType;
	size				uiChannel;
	ETristate			tResult;

	if (!pcTextParser->GetExactCharacter('{'))
	{
		return false;
	}

	while (pcTextParser->GetExactCharacter('}') != TRITRUE)
	{
		//Get the type...
		tResult = pcTextParser->GetLongestIdentifier(gaszRADTypes, sizeof(gaszRADTypes) / sizeof(gaszRADTypes[0]), &uiType);
		if ((tResult == TRIERROR) || (tResult == TRIFALSE))
		{
			return false;
		}

		//Get the channel;
		tResult = pcTextParser->GetLongestIdentifier(gaszRADChannels, sizeof(gaszRADChannels) / sizeof(gaszRADChannels[0]), &uiChannel);
		if ((tResult == TRIERROR) || (tResult == TRIFALSE))
		{
			return false;
		}

		pImport->AddChannel(gaiRADChannels[uiChannel], gaeRADTypes[uiType]);

		//Optionally get a semicolon.
		pcTextParser->GetExactCharacter(';');
	}

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SetFromText(CTextParser* pcTextParser, Ptr<CImage> pImport, CChars* pszRawFileName)
{
	int64		iWidth;
	int64		iHeight;
	const char*	szFileNameStart;
	const char*	szFileNameEnd;
	CFileUtil	cFileUtil;
	CChars		sz;

	ReturnOnErrorAndFalse(pcTextParser->GetExactCharacter('{'));

	ReturnOnErrorAndFalse(pcTextParser->GetHFExactIdentifierAndInteger("Width", &iWidth));
	pcTextParser->GetExactCharacter(';');

	ReturnOnErrorAndFalse(pcTextParser->GetHFExactIdentifierAndInteger("Height", &iHeight));
	pcTextParser->GetExactCharacter(';');

	pImport->SetSize((int)iWidth, (int)iHeight);
	ReturnOnErrorAndFalse(pcTextParser->GetExactIdentifier("Channels"));

	ReturnOnFalse(AddChannelsFromText(pcTextParser, pImport));
	pcTextParser->GetExactCharacter(';');

	ReturnOnErrorAndFalse(pcTextParser->GetExactIdentifier("FileName"));
	ReturnOnErrorAndFalse(pcTextParser->GetExactCharacter('"'));
	szFileNameStart = pcTextParser->mszParserPos;
	ReturnOnErrorAndFalse(pcTextParser->FindExactCharacterSequence("\""));
	szFileNameEnd = pcTextParser->mszParserPos;
	pcTextParser->StepRight();
	pcTextParser->GetExactCharacter(';');
	sz.Init();
	sz.AppendSubString(szFileNameStart, szFileNameEnd);
	cFileUtil.AppendToPath(pszRawFileName, sz.Text());
	sz.Kill();
	cFileUtil.FixSeparators(pszRawFileName);
	cFileUtil.CollapsePath(pszRawFileName);

	ReturnOnErrorAndFalse(pcTextParser->GetExactCharacter('}'));
	pcTextParser->GetExactCharacter(';');
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection UnusedParameter: the image readers keep one signature, as ReadImage calls them.
Ptr<CImage> LoadRAD(ELifetime eLifetime, const char *szFilename, bool bAddDebug, const char* szObjectName)
{
	CTextParser		cTextParser;
	CTextFile		cTextFile;
	CChars			szRawFilename;
	CChars			szRadFilename;
	lsize			iImageSize;
	CFileBasic		sFile;
	CFileUtil		cFileUtil;

	szRadFilename.Init(szFilename);
	cFileUtil.FullPath(&szRadFilename);

	cTextFile.Init();
	if (!cTextFile.Read(szFilename))
	{
		cTextFile.Kill();
		return NULL;
	}
	cTextFile.PassifyNewlines();
	cTextParser.Init(cTextFile.Text(), cTextFile.Length());

	//Start parsing now.
	if (!cTextParser.GetExactIdentifier("RawImage"))
	{
		cTextFile.Kill();
		cTextParser.Kill();
		return NULL;
	}

	Ptr<CImage> pImage = ImageMalloc(eLifetime, szObjectName);
	pImage->BeginChange();

	//Create an image from the text descriptor.
	szRawFilename.Init(szRadFilename);
	cFileUtil.RemoveLastFromPath(&szRawFilename);
	szRadFilename.Kill();

	if (!SetFromText(&cTextParser, pImage, &szRawFilename))
	{
		pImage->Kill();
		szRawFilename.Kill();
		cTextFile.Kill();
		cTextParser.Kill();
		return NULL;
	}

	pImage->EndChange();

	if (szRawFilename.Empty())
	{
		pImage->Kill();
		szRawFilename.Kill();
		cTextFile.Kill();
		cTextParser.Kill();
		return NULL;
	}

	//Finished parsing the rad file
	cTextFile.Kill();
	cTextParser.Kill();

	//Get the expected size of the source data.
	iImageSize = pImage->GetByteSize();

	sFile.Init(DiskFile(szRawFilename.Text()));
	szRawFilename.Kill();
	if (!sFile.Open(EFM_Read))
	{
		pImage->Kill();
		sFile.Kill();
		return NULL;
	}

	if ((lsize)sFile.Size() != iImageSize)
	{
		pImage->Kill();
		sFile.Close();
		sFile.Kill();
		return NULL;
	}

	if (pImage->GetChannels()->GetByteSize() != iImageSize)
	{
		pImage->Kill();
		sFile.Close();
		sFile.Kill();
		return NULL;
	}

	sFile.Read(pImage->GetChannels()->GetData(), iImageSize, 1);

	//Close the file
	sFile.Close();
	sFile.Kill();

	return pImage;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool LoadRAW(char *szFilename, Ptr<CImage> pImage)
{
	CFileBasic	sFile;
	lsize		iImageSize;
	filePos		iResult;

	sFile.Init(DiskFile(szFilename));
	if (!sFile.Open(EFM_Read))
	{
		sFile.Kill();
		return false;
	}

	iImageSize = pImage->GetByteSize();

	if ((lsize)sFile.Size() != iImageSize)
	{
		sFile.Close();
		sFile.Kill();
		return false;
	}

	if (pImage->GetChannels()->GetByteSize() != iImageSize)
	{
		sFile.Close();
		sFile.Kill();
		return false;
	}

	iResult = sFile.Read(pImage->GetChannels()->GetData(), iImageSize, 1);

	//Close the file
	sFile.Close();
	sFile.Kill();
	return iResult == 1;
}

