#include "MemoryFreeListParams.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SMemoryFreeListParams* SMemoryFreeListParams::Init(size iFreeListSize, size iPrevSize, size iChunkSize, size iHeaderSize)
{
	iMaxListSize = iFreeListSize;
	iMaxElementSize = iFreeListSize - iHeaderSize;
	if (iPrevSize >= iHeaderSize + 1)
	{
		iMinElementSize = iPrevSize - iHeaderSize + 1;
	}
	else
	{
		iMinElementSize = 1;
	}

	this->iChunkSize = iChunkSize;
	return this;
}



//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool SMemoryFreeListParams::Write(CFileWriter* pcFileWriter)
{
	return pcFileWriter->WriteSize(iMaxListSize) &&
		   pcFileWriter->WriteSize(iMaxElementSize) &&
		   pcFileWriter->WriteSize(iMinElementSize) &&
		   pcFileWriter->WriteSize(iChunkSize);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool SMemoryFreeListParams::Read(CFileReader* pcFileReader)
{
	return pcFileReader->ReadSize(&iMaxListSize) &&
		   pcFileReader->ReadSize(&iMaxElementSize) &&
		   pcFileReader->ReadSize(&iMinElementSize) &&
		   pcFileReader->ReadSize(&iChunkSize);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
int CompareFreeListParam(const void* pv1, const void* pv2)
{
	size					uiElementSize;
	SMemoryFreeListParams*	psParams;

	uiElementSize = *((size*)pv1);
	psParams = (SMemoryFreeListParams*)pv2;

	if (uiElementSize < psParams->iMinElementSize)
	{
		return -1;
	}
	else if (uiElementSize > psParams->iMaxElementSize)
	{
		return 1;
	}
	else
	{
		return 0;
	}
}



//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CMemoryFreeListParams::Init(size iHeaderSize, bool bDefaultFreeListParams)
{
	miHeaderSize = iHeaderSize;
	mcSizeIndices.Init();
	mbSizeIndicesValid = false;
	if (bDefaultFreeListParams)
	{
		muiFreeListSizeLimit = MEMORY_FREE_LIST_SIZE_LIMIT;
		InitFreeListParams();
	}
	else
	{
		mcParams.Init();
		muiFreeListSizeLimit = 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CMemoryFreeListParams::Kill(void)
{
	mcSizeIndices.Kill();
	mbSizeIndicesValid = false;
	mcParams.Kill();
	miHeaderSize = 0;
	muiFreeListSizeLimit = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: a table of sizes, a line each.
void CMemoryFreeListParams::InitFreeListParams(void)
{
	SMemoryFreeListParams	sParam;
	bool					bResult;

	mcParams.Init();
	bResult = true;
	bResult &= mcParams.Add(sParam.Init(24, 0, 32 * 32, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(32, 24, 28 * 32, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(40, 32, 24 * 32, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(48, 40, 22 * 32, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(64, 48, 20 * 32, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(80, 64, 18 * 32, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(96, 80, 17 * 32, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(112, 96, 16 * 32, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(160, 112, 12 * 32, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(192, 160, 10 * 32, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(224, 192, 9 * 32, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(256, 224, 8 * 32, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(288, 256, 7 * 32, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(320, 288, 6 * 32, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(384, 320, 5 * 32, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(448, 384, 4 * 32, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(512, 448, 4 * 32, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(576, 512, 3 * 32, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(640, 576, 3 * 32, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(704, 640, 2 * 32, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(768, 704, 2 * 32, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(896, 768, 2 * 32, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(1024, 896, 2 * 32, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(1152, 1024, 32, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(1280, 1152, 32, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(1408, 1280, 32, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(1536, 1408, 32, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(1664, 1536, 32, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(1792, 1664, 16, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(1920, 1792, 16, miHeaderSize)) != NULL;
	bResult &= mcParams.Add(sParam.Init(muiFreeListSizeLimit, 1920, 16, miHeaderSize)) != NULL;
	if (!bResult)
	{
		//Without all of them some size would have none: every size is then too large for a free list.
		mcParams.ReInit();
		muiFreeListSizeLimit = 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMemoryFreeListParams::AddParamBlock(size iFreeListSize, size iPrevSize, size iChunkSize)
{
	SMemoryFreeListParams	sParam;

	iFreeListSize += miHeaderSize;
	iPrevSize += miHeaderSize;

	if (mcParams.Add(sParam.Init(iFreeListSize, iPrevSize, iChunkSize, miHeaderSize)) == NULL)
	{
		return;
	}
	if (muiFreeListSizeLimit < iFreeListSize)
	{
		muiFreeListSizeLimit = iFreeListSize;
	}
	mbSizeIndicesValid = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMemoryFreeListParams::AddParamBlock(SMemoryFreeListParams* psParam)
{
	mcParams.Add(psParam);
	mbSizeIndicesValid = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SMemoryFreeListParams* CMemoryFreeListParams::GetFreeListParams(size iIndex)
{
	return mcParams.SafeGet(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SMemoryFreeListParams* CMemoryFreeListParams::GetFreeListParamsForSize(size uiElementSize)
{
	if ((uiElementSize != 0) && (uiElementSize <= muiFreeListSizeLimit))
	{
		return GetFreeListParams(GetFreeListParamsIndexForSize(uiElementSize));
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CMemoryFreeListParams::GetFreeListParamsIndexForSize(size uiElementSize)
{
	//uiElementSize must be greater than zero and not more than the free list size limit.
	if (!mbSizeIndicesValid && !BuildSizeIndices())
	{
		//The index is only a quicker way to it.
		return (uiElementSize == 0) ? 0 : FindFreeListParamsIndex(uiElementSize);
	}
	return *mcSizeIndices.Get(uiElementSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CMemoryFreeListParams::FindFreeListParamsIndex(size uiElementSize)
{
	size	iIndex;

	mcParams.FindInSorted((SMemoryFreeListParams*)&uiElementSize, CompareFreeListParam, &iIndex);
	return iIndex;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMemoryFreeListParams::BuildSizeIndices(void)
{
	size					uiElementSize;
	uint16*					puiIndices;
	uint16*					puiIndex;
	uint16*					puiEnd;
	size					iIndex;
	size					iNumParams;
	size					uiLast;
	SMemoryFreeListParams*	psParams;

	mcSizeIndices.ReInit();
	mcSizeIndices.GrowToAtLeastNumElements(muiFreeListSizeLimit + 1, true, 0);
	if (mcSizeIndices.NumElements() <= muiFreeListSizeLimit)
	{
		return false;
	}
	puiIndices = mcSizeIndices.GetData();
	if (AreParamsOrdered())
	{
		//Each size's index is the first params whose largest element is at least as big: the same index
		//FindFreeListParamsIndex would find, filled in a range at a time instead of a binary search for every size.
		psParams = mcParams.GetData();
		iNumParams = mcParams.NumElements();
		puiIndex = &puiIndices[1];
		puiEnd = &puiIndices[muiFreeListSizeLimit + 1];
		for (iIndex = 0; iIndex < iNumParams; iIndex++)
		{
			uiLast = psParams[iIndex].iMaxElementSize;
			if (uiLast > muiFreeListSizeLimit)
			{
				uiLast = muiFreeListSizeLimit;
			}
			while (puiIndex <= &puiIndices[uiLast])
			{
				*puiIndex = (uint16)iIndex;
				puiIndex++;
			}
		}
		while (puiIndex < puiEnd)
		{
			*puiIndex = (uint16)iNumParams;
			puiIndex++;
		}
	}
	else
	{
		for (uiElementSize = 1; uiElementSize <= muiFreeListSizeLimit; uiElementSize++)
		{
			puiIndices[uiElementSize] = (uint16)FindFreeListParamsIndex(uiElementSize);
		}
	}
	mbSizeIndicesValid = true;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMemoryFreeListParams::AreParamsOrdered(void)
{
	size					i;
	size					iNumParams;
	SMemoryFreeListParams*	psParams;

	psParams = mcParams.GetData();
	iNumParams = mcParams.NumElements();
	for (i = 0; i < iNumParams; i++)
	{
		if (psParams[i].iMinElementSize > psParams[i].iMaxElementSize)
		{
			return false;
		}
		if ((i > 0) && (psParams[i].iMinElementSize <= psParams[i - 1].iMaxElementSize))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMemoryFreeListParams::SetFreeListSizeLimit(size uiFreeListSizeLimit)
{
	muiFreeListSizeLimit = uiFreeListSizeLimit;
	mbSizeIndicesValid = false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CMemoryFreeListParams::Read(CFileReader* pcFileReader)
{
	CArrayFreeListParams	cParams;
	SMemoryFreeListParams	sParams;
	size					i;
	size					iFileHeaderSize;
	size					uiFileSizeLimit;
	size					iNumParams;
	size					uiMaxElementSize;
	size					uiPrevElementSize;
	bool					bResult;

	if (!pcFileReader->ReadSize(&iFileHeaderSize) || !pcFileReader->ReadSize(&uiFileSizeLimit) || !pcFileReader->ReadSize(&iNumParams))
	{
		return false;
	}
	if ((iNumParams == 0) || (iFileHeaderSize > uiFileSizeLimit) || (uiFileSizeLimit > MEMORY_FREE_LIST_MAX_SIZE_LIMIT))
	{
		return false;
	}

	//The sizes of the elements are the file's; the lists they go in have this memory's header.
	uiMaxElementSize = uiFileSizeLimit - iFileHeaderSize;
	uiPrevElementSize = 0;
	bResult = true;
	cParams.Init();
	for (i = 0; (i < iNumParams) && bResult; i++)
	{
		bResult = sParams.Read(pcFileReader) && IsNextParams(&sParams, uiPrevElementSize, i == 0);
		if (bResult)
		{
			sParams.iMaxListSize = sParams.iMaxElementSize + miHeaderSize;
			uiPrevElementSize = sParams.iMaxElementSize;
			cParams.Add(&sParams);
		}
	}

	//Every size up to the limit must have a class.
	if (!bResult || (uiPrevElementSize < uiMaxElementSize))
	{
		cParams.Kill();
		return false;
	}

	mcParams.Kill();
	mcParams.TakeFrom(&cParams);
	SetFreeListSizeLimit(uiMaxElementSize + miHeaderSize);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a class from a file can follow one whose largest element is
// uiPrevElementSize.  The first may be empty, from 1 to 0, as a memory's
// header can fill it.
//
//////////////////////////////////////////////////////////////////////////
bool CMemoryFreeListParams::IsNextParams(SMemoryFreeListParams* psParams, size uiPrevElementSize, bool bFirst)
{
	if (psParams->iMaxElementSize > MEMORY_FREE_LIST_MAX_SIZE_LIMIT)
	{
		return false;
	}
	if (bFirst && (psParams->iMaxElementSize == 0))
	{
		return psParams->iMinElementSize == 1;
	}
	return (psParams->iMinElementSize > uiPrevElementSize) && (psParams->iMinElementSize <= psParams->iMaxElementSize);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CMemoryFreeListParams::Write(CFileWriter* pcFileWriter)
{
	SMemoryFreeListParams*	psBlockParams;
	size					i;
	size					uiNumElements;

	if (!pcFileWriter->WriteSize(miHeaderSize))
	{
		return false;
	}
	if (!pcFileWriter->WriteSize(muiFreeListSizeLimit))
	{
		return false;
	}
	if (!pcFileWriter->WriteSize(mcParams.NumElements()))
	{
		return false;
	}

	uiNumElements = mcParams.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		psBlockParams = GetFreeListParams(i);
		if (!psBlockParams->Write(pcFileWriter))
		{
			return false;
		}
	}

	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CMemoryFreeListParams::GetMaxFreeListElementSize(void) const
{
	return (muiFreeListSizeLimit > miHeaderSize) ? muiFreeListSizeLimit - miHeaderSize : 0;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CMemoryFreeListParams::GetFreeListSizeLimit(void) const { return muiFreeListSizeLimit; }
size CMemoryFreeListParams::NumParams(void) const { return mcParams.NumElements(); }

