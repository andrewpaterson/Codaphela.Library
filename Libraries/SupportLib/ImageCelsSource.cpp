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
#include "BaseLib/FileUtil.h"
#include "StandardLib/Objects.h"
#include "ImageSourceDiskFile.h"
#include "ImageSourceMemory.h"
#include "ImageCombiner.h"
#include "ImageCelsSource.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageSourceWithCelSources::Init(Ptr<CImageSource> pImageSource, CImageCelSource* pcCelsSource)
{
	PreInit();

	mpImageSource = pImageSource;
	mpcCelsSource = pcCelsSource;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageSourceWithCelSources::Class(void)
{
	M_Pointer(mpImageSource);
	U_Pointer(mpcCelsSource);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageSourceWithCelSources::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageSourceWithCelSources::Save(CObjectWriter* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageSourceWithCelSources::Load(CObjectReader* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageSource> CImageSourceWithCelSources::GetImageSource(void) const { return mpImageSource; }
CImageCelSource* CImageSourceWithCelSources::GetCelsSource(void) const { return mpcCelsSource; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCelsSource::Init(bool bPackOnLoad)
{
	PreInit();

	mbPackOnLoad = bPackOnLoad;

	macCelSources.Init();
	maImageSources.Init();
	mcModifiers.Init();

	maImageCels.Init();
	maszCelFileNames.Init();
	maFillMasks.Init();
	maImages.Init();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCelsSource::Free(void)
{
	maszCelFileNames.Kill();
	macCelSources.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCelsSource::Class(void)
{
	U_Bool(mbPackOnLoad);
	M_Embedded(maImageSources);
	M_Embedded(mcModifiers);
	U_Unknown(CArrayUnknown, macCelSources);
	M_Embedded(maImageCels);
	U_Unknown(CArrayChars, maszCelFileNames);
	M_Embedded(maFillMasks);
	M_Embedded(maImages);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageCelsSource::Save(CObjectWriter* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageCelsSource::Load(CObjectReader* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCelsSource::AddSource(Ptr<CImageSource> pImageSource, CImageCelSource* pcCelSource)
{
	Ptr<CImageSourceWithCelSources>	pSource;

	pSource = OLMalloc<CImageSourceWithCelSources>(Lifetime(), pImageSource, pcCelSource);
	maImageSources.Add(pSource);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCelsSource::AddDiskFileSource(char* szFilename, char* szImageName, CImageCelSource* pcCelSource)
{
	Ptr<CImageSourceDiskFile>	pDiskFile;
	size					iLen;
	CChars					szNewName;
	CFileUtil				cFileUtil;

	if (!szFilename)
	{
		return;
	}
	iLen = strlen(szFilename);
	if (iLen == 0)
	{
		return;
	}

	if (szImageName)
	{
		pDiskFile = OLMalloc<CImageSourceDiskFile>(Lifetime(), szFilename, szImageName);
	}
	else
	{
		szNewName.Init(szFilename);
		cFileUtil.RemovePath(&szNewName);
		pDiskFile = OLMalloc<CImageSourceDiskFile>(Lifetime(), szFilename, szNewName.Text());
		szNewName.Kill();
	}
	AddSource(pDiskFile, pcCelSource);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCelsSource::AddDiskFileSources(char* szPathName, char* szFileNameContains, char* szImageName, CImageCelSource* pcCelSource)
{
	CFileUtil				cFileUtil;
	CArrayChars				cFileNames;
	size					i;
	CChars*					pszName;
	Ptr<CImageSourceDiskFile>	pDiskFile;
	CChars					szNiceName;
	size					iIndex;
	size					iLen;
	size					uiNumElements;

	if (!szFileNameContains)
	{
		return;
	}
	iLen = strlen(szFileNameContains);
	if (iLen == 0)
	{
		return;
	}

	cFileNames.Init();
	cFileUtil.FindFilesWithNameContaining(szPathName, szFileNameContains, &cFileNames, false);

	uiNumElements = cFileNames.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pszName = cFileNames.Get(i);

		if (szImageName)
		{
			szNiceName.Init(*pszName);
			cFileUtil.RemovePath(&szNiceName);
			cFileUtil.RemoveExtension(&szNiceName);
			iIndex = szNiceName.Find(0, szFileNameContains);
			iIndex += iLen;
			szNiceName.RemoveFromStart(iIndex);
			szNiceName.Insert(0, szImageName);

			pDiskFile = OLMalloc<CImageSourceDiskFile>(Lifetime(), pszName->Text(), szNiceName.Text());
			szNiceName.Kill();
		}
		else
		{
			pDiskFile = OLMalloc<CImageSourceDiskFile>(Lifetime(), pszName->Text());
		}
		AddSource(pDiskFile, pcCelSource);
	}

	cFileNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCelsSource::AddMemorySource(Ptr<CImage> pImage, CImageCelSource* pcCelSource)
{
	Ptr<CImageSourceMemory>	pMemory;

	pMemory = OLMalloc<CImageSourceMemory>(Lifetime(), pImage);
	AddSource(pMemory, pcCelSource);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCelsSource::AddModifier(Ptr<CImageModifier> pModifier)
{
	mcModifiers.AddModifier(pModifier);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageCelsSource::Load(void)
{
	size							i;
	Ptr<CImageSourceWithCelSources>	pSource;
	bool							bResult;
	Ptr<CImage>						pMask;
	Ptr<CImageSource>				pImageSource;
	CImageCelSource*				pcCelsSource;
	int								iFirstCelIndex;
	Ptr<CImage>						pCombined;
	size							j;
	char*							szFileName;
	size							uiNumCels;

	for (i = 0; i < maImageSources.NumElements(); i++)
	{
		pSource = maImageSources.Get(i);
		if (pSource.IsNotNull())
		{
			pMask = NULL;
			pImageSource = pSource->GetImageSource();
			pcCelsSource = pSource->GetCelsSource();

			bResult = pImageSource->LoadImage();
			if (!bResult)
			{
				return false;
			}

			mcModifiers.SetImage(&pImageSource->GetImage());  //Not sure if this is a hack or not.
			mcModifiers.ApplyAll();

			if (pcCelsSource->NeedsMask())
			{
				pMask = OLMalloc<CImage>(Lifetime());
				maFillMasks.Add(pMask);
			}
			iFirstCelIndex = (int)maImageCels.NumElements();
			pcCelsSource->Divide(Lifetime(), (CImage*)pImageSource->GetImage().Object(), &maImageCels, (CImage*)pMask.Object());

			if (mbPackOnLoad)
			{
				pCombined = Combine(Lifetime(), iFirstCelIndex);
				pImageSource->GetImage()->Kill();
				pImageSource->SetImage(pCombined);
				if (pMask.IsNotNull())
				{
					maFillMasks.Remove(pMask);
				}
			}

			szFileName = pImageSource->GetFileName();
			uiNumCels = maImageCels.NumElements();
			for (j = iFirstCelIndex; j < uiNumCels; j++)
			{
				maszCelFileNames.Add(szFileName ? szFileName : "");
			}
		}
	}

	mcModifiers.SetImage(NULL);

	PopulateImageArray();

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CImageCelsSource::Combine(ELifetime eLifetime, size iFirstCelIndex)
{
	CImageCombiner	cImageCombiner;
	Ptr<CImage>		pDest;
	size			i;
	Ptr<CImageCel>	pCel;
	size			uiNumElements;

	pDest = OLMalloc<CImage>(eLifetime);
	cImageCombiner.Init(ICL_Best, ICS_Arbitrary);

	uiNumElements = maImageCels.NumElements();
	for (i = iFirstCelIndex; i < uiNumElements; i++)
	{
		pCel = maImageCels.Get(i);
		cImageCombiner.AddCel(pCel);
	}
	pDest = cImageCombiner.Combine(eLifetime);
	if (pDest.IsNotNull())
	{
		maImageCels.RemoveEnd(iFirstCelIndex);
		maImageCels.AddAll(&cImageCombiner.mcDestCels);
		cImageCombiner.Kill();
		return pDest;
	}
	else
	{
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCelsSource::PopulateImageArray(void)
{
	size							i;
	Ptr<CImageSourceWithCelSources>	pSource;
	Ptr<CImage>						pImage;
	size							uiNumElements;

	uiNumElements = maImageSources.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pSource = maImageSources.Get(i);
		pImage = pSource->GetImageSource()->GetImage();
		maImages.Add(pImage);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CArrayImageCel> CImageCelsSource::GetImageCels(void)
{
	return &maImageCels;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CArrayChars* CImageCelsSource::GetCelFileNames(void)
{
	return &maszCelFileNames;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CArrayImage> CImageCelsSource::GetImages(void)
{
	return Ptr<CImage>(&maImages);
}

