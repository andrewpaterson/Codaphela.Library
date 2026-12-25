/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela StandardLib

Codaphela StandardLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela StandardLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela StandardLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/PointerFunctions.h"
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Chars.h"
#include "BaseLib/Define.h"
#include "BaseLib/SystemAllocator.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/Logger.h"
#include "BaseLib/LogString.h"
#include "Channels.h"
#include "BaseLib/ErrorHandler.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ErrorTypes.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::PrivateInit(void)
{
	masChannelOffsets.Init();
	miSize = 0;
	miByteStride = 0;
	miBitStride = 0;
	mbOnlyBasicTypes = true;
	mabData.Init();
	mpuiUserData = NULL;

	mpsChangingDesc = NULL;
	mpuiDataCache = NULL;
	mpmicChannelDebugs = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::Init(void)
{
	PreInit();
	PrivateInit();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::PrivateInit(lsize iSize, void* pvUserData, EPrimitiveType eType, size iFirst, va_list vaMarker)
{
	Init();
	BeginChange();
	AddChannelsOfType(eType, iFirst, vaMarker);
	SetSize(iSize);
	SetData(pvUserData);
	EndChange();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::Init(lsize iSize, EPrimitiveType eType, size iFirst, ...)
{
	va_list		vaMarker;

	va_start(vaMarker, iFirst);
	PrivateInit(iSize, NULL, eType, iFirst, vaMarker);
	va_end(vaMarker);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::Init(lsize iSize, void* pvUserData, EPrimitiveType eType, size iFirst, ...)
{
	va_list		vaMarker;

	va_start(vaMarker, iFirst);
	PrivateInit(iSize, pvUserData, eType, iFirst, vaMarker);
	va_end(vaMarker);
}


//////////////////////////////////////////////////////////////////////////
//
// The variadic Inits' channels: iFirst, then those in vaMarker up to
// ARRAY_ELEMENT_NOT_FOUND, all of eType.
//
//////////////////////////////////////////////////////////////////////////
void CChannels::AddChannelsOfType(EPrimitiveType eType, size iFirst, va_list vaMarker)
{
	size	i;

	i = iFirst;
	while (i != ARRAY_ELEMENT_NOT_FOUND)
	{
		AddChannel(i, eType);
		i = VA_ARG_SIZE(vaMarker);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::Init(CChannels* pcSource)
{
	Init();

	CChannel*	psSource;
	size		i;
	size		uiOffsets;

	BeginChange();

	uiOffsets = pcSource->masChannelOffsets.NumElements();
	for (i = 0; i < uiOffsets; i++)
	{
		psSource = pcSource->masChannelOffsets.Get(i);
		AddChannel(psSource->iChannel, psSource->eType, psSource->bReverse);
	}

	SetSize(pcSource->miSize);
	EndChange();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::Class(void)
{
	//Save and Load write the sizes and channels (WriteSize keeps 32 and 64 bit files the same); the pointers load as NULL.
	U_Unknown(CArrayChannelOffset, masChannelOffsets);
	U_Unknown(CArrayLargeChar, mabData);
	U_Pointer(mpuiUserData);
	U_Pointer(mpsChangingDesc);
	U_Pointer(mpuiDataCache);
	U_Pointer(mpmicChannelDebugs);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::Free(void)
{
	mabData.Kill();
	masChannelOffsets.Kill();
	miSize = 0;
	miByteStride = 0;
	miBitStride = 0;
	mpuiUserData = NULL;
	mpuiDataCache = NULL;

	FreeChangingDesc();
	SafeKill(mpmicChannelDebugs);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::ReInit(void)
{
	Free();

	mabData.Init();
	masChannelOffsets.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CChannels::Load(CObjectReader* pcFile)
{
	CChannel*	pcChannel;
	size		i;
	size		uiNumChannels;

	ReturnOnFalse(((CArrayBlock*)&masChannelOffsets)->ReadAllocatorAndHeader(pcFile, CHANNEL_FILE_SIZE, sizeof(CChannel), &uiNumChannels));
	for (i = 0; i < uiNumChannels; i++)
	{
		pcChannel = masChannelOffsets.Add();
		if ((pcChannel == NULL) || !pcChannel->Load(pcFile))
		{
			masChannelOffsets.Kill();
			return false;
		}
	}
	ReturnOnFalse(pcFile->ReadSize(&miSize));
	ReturnOnFalse(pcFile->ReadSize(&miByteStride));
	ReturnOnFalse(pcFile->ReadSize(&miBitStride));
	ReturnOnFalse(pcFile->ReadBool(&mbOnlyBasicTypes));
	ReturnOnFalse(mabData.Read(pcFile));
	mpuiDataCache = (uint8*)mabData.GetData();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CChannels::Save(CObjectWriter* pcFile)
{
	size	i;

	ReturnOnFalse(masChannelOffsets.WriteAllocatorAndHeader(pcFile, CHANNEL_FILE_SIZE));
	for (i = 0; i < masChannelOffsets.NumElements(); i++)
	{
		ReturnOnFalse(masChannelOffsets.Get(i)->Save(pcFile));
	}
	ReturnOnFalse(pcFile->WriteSize(miSize));
	ReturnOnFalse(pcFile->WriteSize(miByteStride));
	ReturnOnFalse(pcFile->WriteSize(miBitStride));
	ReturnOnFalse(pcFile->WriteBool(mbOnlyBasicTypes));
	ReturnOnFalse(mabData.Write(pcFile));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::BeginChange(void)
{
	if (IsChanging())
	{
		//Replacing the change in progress would leak it and lose its changes.
		gcLogger.Error2(__METHOD__, " Channels are already changing.  Call EndChange before calling BeginChange again.", NULL);
		return;
	}

	mpsChangingDesc = (SChannelsChangingDesc*)gcSystemAllocator.Malloc(sizeof(SChannelsChangingDesc));
	if (mpsChangingDesc == NULL)
	{
		gcLogger.Error2(__METHOD__, " Could not allocate the change.", NULL);
		return;
	}
	mpsChangingDesc->Init();
	mpsChangingDesc->iSize = miSize;
	mpsChangingDesc->pvUserData = mpuiUserData;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::FreeChangingDesc(void)
{
	if (mpsChangingDesc)
	{
		mpsChangingDesc->Kill();
		gcSystemAllocator.Free(mpsChangingDesc);
		mpsChangingDesc = NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::SetSize(lsize iSize)
{
	if (ValidateChanging("setting size"))
	{
		mpsChangingDesc->iSize = iSize;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::AddChannel(SChannel* psChannel)
{
	AddChannel(psChannel->iChannel, psChannel->eType, psChannel->bReverse);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::AddChannel(size iChannel, EPrimitiveType eType, bool bReverse)
{
	if (ValidateChanging("adding channels"))
	{
		PrivateAddChannel(iChannel, eType, bReverse);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::AddChannel(size iChannel, EPrimitiveType eType, const char* szShortName, const char* szLongName, bool bReverse)
{
	AddChannel(iChannel, eType, bReverse);
	SetChannelDebugNames(iChannel, szShortName, szLongName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::SetChannelDebugNames(size iChannel, const char* szShortName, const char* szLongName)
{
	CChannelDebugDescriptor*	psDesc;

	if ((szShortName != NULL) && (szLongName != NULL))
	{
		if (mpmicChannelDebugs == NULL)
		{
			mpmicChannelDebugs = NewMalloc<CMapIntChannelDescriptor>();
			mpmicChannelDebugs->Init();
		}

		psDesc = mpmicChannelDebugs->Put((int)iChannel);
		if (psDesc)
		{
			psDesc->Init(szLongName, szShortName);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::AddChannel(size iChannel1, size iChannel2, EPrimitiveType eType, bool bReverse)
{
	AddChannel(iChannel1, eType, bReverse);
	AddChannel(iChannel2, eType, bReverse);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::AddChannel(size iChannel1, size iChannel2, size iChannel3, EPrimitiveType eType, bool bReverse)
{
	AddChannel(iChannel1, eType, bReverse);
	AddChannel(iChannel2, eType, bReverse);
	AddChannel(iChannel3, eType, bReverse);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::AddChannel(size iChannel1, size iChannel2, size iChannel3, size iChannel4, EPrimitiveType eType, bool bReverse)
{
	AddChannel(iChannel1, eType, bReverse);
	AddChannel(iChannel2, eType, bReverse);
	AddChannel(iChannel3, eType, bReverse);
	AddChannel(iChannel4, eType, bReverse);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::AddChannels(CArrayChannel* pasChannels)
{
	size		i;
	SChannel*	psChannel;
	size		uiChannels;

	if (ValidateChanging("adding channels"))
	{
		uiChannels = pasChannels->NumElements();
		for (i = 0; i < uiChannels; i++)
		{
			psChannel = pasChannels->Get(i);
			PrivateAddChannel(psChannel->iChannel, psChannel->eType, psChannel->bReverse);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::AddChannels(CChannels* pcSourceChannels)
{
	size		i;
	CChannel*	pcChannel;
	size		uiOffsets;

	if (ValidateChanging("adding channels"))
	{
		uiOffsets = pcSourceChannels->masChannelOffsets.NumElements();
		for (i = 0; i < uiOffsets; i++)
		{
			pcChannel = pcSourceChannels->masChannelOffsets.Get(i);
			PrivateAddChannel(pcChannel->iChannel, pcChannel->eType, pcChannel->bReverse);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the channels are changing (between BeginChange and EndChange),
// which szWhat needs.  If not, that is the user's error.
//
//////////////////////////////////////////////////////////////////////////
bool CChannels::ValidateChanging(const char* szWhat)
{
	if (IsChanging())
	{
		return true;
	}

	gcUserError.Set2("Call BeginChange() before ", szWhat, ".", NULL);
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::PrivateAddChannel(size iChannel, EPrimitiveType eType, bool bReverse)
{
	SChannel*	psChannel;

	psChannel = mpsChangingDesc->asAddedChannels.Add();
	psChannel->iChannel = iChannel;
	psChannel->eType = eType;
	psChannel->bReverse = bReverse;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CChannels::RemoveChannel(size iChannel)
{
	SChannel* psChannel;

	if (ValidateChanging("removing channels"))
	{
		if ((HasChannel(iChannel)) && (!IsChannelRemoved(iChannel)))
		{
			psChannel = mpsChangingDesc->asRemovedChannels.Add();
			psChannel->iChannel = iChannel;
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CChannels::IsChannelRemoved(size iChannel)
{
	if (IsChanging())
	{
		return (mpsChangingDesc->asRemovedChannels.FindWithSizeKey(iChannel, 0) != ARRAY_ELEMENT_NOT_FOUND);
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CChannels::IsChanging(void) const
{
	return (mpsChangingDesc != NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// How many channels the change removes, which it then has.
//
//////////////////////////////////////////////////////////////////////////
size CChannels::RemoveChangingChannels(void)
{
	size		i;
	size		uiRemoved;
	SChannel*	psRemovedChannel;
	CChannel*	pcChannel;

	uiRemoved = mpsChangingDesc->asRemovedChannels.NumElements();
	for (i = 0; i < uiRemoved; i++)
	{
		psRemovedChannel = mpsChangingDesc->asRemovedChannels.Get(i);
		pcChannel = GetChannel(psRemovedChannel->iChannel);
		masChannelOffsets.RemoveAt(masChannelOffsets.GetIndex(pcChannel), true);

		if (mpmicChannelDebugs)
		{
			mpmicChannelDebugs->Remove((int)psRemovedChannel->iChannel);
		}
	}
	return uiRemoved;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CChannels::EndChange(void)
{
	size					i;
	SChannel*				psAddedChannel;
	CChannel*				pcChannel;
	bool					bResult;
	size					uiRemoved;
	size					uiAdded;
	CArrayChannelOffset		cOldChannels;
	size					uiOldBitStride;
	lsize					uiOldSize;

	bResult = true;
	if (IsChanging())
	{
		if (mpuiUserData != mpsChangingDesc->pvUserData)
		{
			//Switch between using mabData and mpuiUserData.
			if (!IsUserAllocated() && (mpsChangingDesc->pvUserData != NULL))
			{
				FreeData();
			}
			else if (IsUserAllocated() && (mpsChangingDesc->pvUserData == NULL))
			{
				//Fresh data of the channels' own: the user's data stays the user's, and isn't copied.
				AllocateData();
			}
			mpuiUserData = (uint8*)mpsChangingDesc->pvUserData;
		}

		if (!IsUserAllocated())
		{
			//The data is ours.  The channels change first, then the data is laid out again from the old layout.
			cOldChannels.Init();
			cOldChannels.Copy(&masChannelOffsets);
			uiOldBitStride = miBitStride;
			uiOldSize = miSize;

			uiRemoved = RemoveChangingChannels();

			//If any channel can't be added none are.
			if (CanAddChannels())
			{
				uiAdded = mpsChangingDesc->asAddedChannels.NumElements();
				for (i = 0; i < uiAdded; i++)
				{
					psAddedChannel = mpsChangingDesc->asAddedChannels.Get(i);
					pcChannel = masChannelOffsets.Add();
					pcChannel->Init(psAddedChannel->iChannel, psAddedChannel->eType, psAddedChannel->bReverse);
				}
			}
			else
			{
				bResult = false;
			}

			Recalculate();
			miSize = mpsChangingDesc->iSize;
			if ((uiRemoved == 0) && (miBitStride == uiOldBitStride))
			{
				//Only the size changed: the elements keep their places.
				mabData.Resize(CalculateByteSize(miBitStride, miSize));
			}
			else
			{
				RelayoutData(&cOldChannels, uiOldBitStride, uiOldSize);
			}
			cOldChannels.Kill();
		}
		else  //Using user allocated memory.
		{
			//This assumes the mpuiUserData is *already* in the form being specified.
			RemoveChangingChannels();

			//User data can describe the same channel more than once (bytes an image ignores, say), so these aren't
			//checked by CanAddChannels.
			uiAdded = mpsChangingDesc->asAddedChannels.NumElements();
			for (i = 0; i < uiAdded; i++)
			{
				psAddedChannel = mpsChangingDesc->asAddedChannels.Get(i);
				pcChannel = masChannelOffsets.Add();
				if (pcChannel == NULL)
				{
					bResult = false;
					break;
				}
				pcChannel->Init(psAddedChannel->iChannel, psAddedChannel->eType, psAddedChannel->bReverse);
			}
			miSize = mpsChangingDesc->iSize;
			Recalculate();
		}

		FreeChangingDesc();
	}

	if (IsUserAllocated())
	{
		mpuiDataCache = mpuiUserData;
	}
	else
	{
		mpuiDataCache = (uint8*)mabData.GetData();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Lays the data out again for the channels as they are now.  Each channel
// that was in the old layout, as the same type, is moved, element by
// element, from its old bits to its new ones; added channels start as zero.
//
//////////////////////////////////////////////////////////////////////////
void CChannels::RelayoutData(CArrayChannelOffset* pcOldChannels, size uiOldBitStride, lsize uiOldSize)
{
	CArrayLargeChar		cOldData;
	lsize				uiNumElements;
	lsize				uiElement;
	size				i;
	size				uiChannels;
	size				uiOldChannels;
	size				j;
	CChannel*			pcNew;
	CChannel*			pcOld;
	lsize				uiByteSize;
	lsize				uiOldBitPos;
	lsize				uiNewBitPos;

	cOldData.Init();
	if ((uiOldBitStride != 0) && (uiOldSize != 0))
	{
		cOldData.Resize(mabData.NumElements());
		memcpy(cOldData.GetData(), mabData.GetData(), (size_t)mabData.NumElements());
	}

	uiByteSize = CalculateByteSize(miBitStride, miSize);
	mabData.Resize(uiByteSize);
	if (uiByteSize != 0)
	{
		memset(mabData.GetData(), 0, (size_t)uiByteSize);
	}

	uiNumElements = (cOldData.NumElements() != 0) ? ((uiOldSize < miSize) ? uiOldSize : miSize) : 0;
	uiChannels = masChannelOffsets.NumElements();
	uiOldChannels = pcOldChannels->NumElements();
	for (i = 0; i < uiChannels; i++)
	{
		pcNew = masChannelOffsets.Get(i);
		pcOld = NULL;
		for (j = 0; j < uiOldChannels; j++)
		{
			if (pcOldChannels->Get(j)->iChannel == pcNew->iChannel)
			{
				pcOld = pcOldChannels->Get(j);
				break;
			}
		}
		if ((pcOld == NULL) || (pcOld->eType != pcNew->eType) || (pcOld->miBitSize != pcNew->miBitSize))
		{
			//Added, or removed and added again as another type in this change: it starts as zero too.
			continue;
		}

		for (uiElement = 0; uiElement < uiNumElements; uiElement++)
		{
			uiOldBitPos = uiElement * uiOldBitStride + pcOld->miBitOffset;
			uiNewBitPos = uiElement * miBitStride + pcNew->miBitOffset;
			if (((uiOldBitPos % 8) == 0) && ((uiNewBitPos % 8) == 0) && ((pcNew->miBitSize % 8) == 0))
			{
				memcpy(&mabData.GetData()[uiNewBitPos / 8], &cOldData.GetData()[uiOldBitPos / 8], pcNew->miBitSize / 8);
			}
			else
			{
				CopyBits(mabData.GetData(), uiNewBitPos, cOldData.GetData(), uiOldBitPos, pcNew->miBitSize, false);
			}
		}
	}
	cOldData.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The channels a change adds to channels that own their data must not already be in the channels (after the
// change's removals) or be added twice.
//
//////////////////////////////////////////////////////////////////////////
bool CChannels::CanAddChannels(void)
{
	size		i;
	size		j;
	size		uiAdded;
	SChannel*	psAddedChannel;

	uiAdded = mpsChangingDesc->asAddedChannels.NumElements();
	for (i = 0; i < uiAdded; i++)
	{
		psAddedChannel = mpsChangingDesc->asAddedChannels.Get(i);
		if (GetChannel(psAddedChannel->iChannel))
		{
			return gcLogger.Error2(__METHOD__, " Channel [", SizeToString(psAddedChannel->iChannel), "] already exists in Channels.", NULL);
		}
		for (j = 0; j < i; j++)
		{
			if (mpsChangingDesc->asAddedChannels.Get(j)->iChannel == psAddedChannel->iChannel)
			{
				return gcLogger.Error2(__METHOD__, " Channel [", SizeToString(psAddedChannel->iChannel), "] is added twice.", NULL);
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::Recalculate(void)
{
	size		i;
	CChannel*	pcChannel;
	size		iBitSize;
	size		iByteSize;
	size		uiOffsets;

	miBitStride = 0;
	mbOnlyBasicTypes = true;
	uiOffsets = masChannelOffsets.NumElements();
	for (i = 0; i < uiOffsets; i++)
	{
		pcChannel = masChannelOffsets.Get(i);

		iByteSize = gcTypeNames.GetByteSize(pcChannel->eType);
		iBitSize = gcTypeNames.GetBitSize(pcChannel->eType);
		if (iByteSize == 0)
		{
			mbOnlyBasicTypes = false;
		}

		pcChannel->miBitSize = iBitSize;
		if (Is8BitAligned(miBitStride, iBitSize))
		{
			pcChannel->miByteSize = iByteSize;
			pcChannel->miByteOffset = miBitStride / 8;
		}
		else
		{
			pcChannel->miByteSize = CHANNEL_NON_ALIGNED_BYTES;
			pcChannel->miByteOffset = CHANNEL_NON_ALIGNED_BYTES;
		}
		pcChannel->miBitOffset = miBitStride;

		miBitStride += iBitSize;
	}
	miByteStride = CalculateByteStride(miBitStride);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CChannels::Is8BitAligned(size iBitStart, size iBitLength)
{
	if ((iBitStart % 8 == 0) && (iBitLength % 8 == 0))
	{
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CChannels::CalculateByteStride(size iBitStride)
{
	if (iBitStride % 8 == 0)
	{
		return iBitStride / 8;
	}
	return MAX_SIZE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CChannels::CalculateByteSize(size iBitStride, lsize iSize)
{
	uint64	ulliBitSize;
	uint64	ulliByteSize;

	//The size in bits overflows 32 bits at only 512MB of data so it is calculated in 64 bits.
	ulliBitSize = (uint64)iBitStride * (uint64)iSize;
	ulliByteSize = (ulliBitSize + 7) / 8;
	if (ulliByteSize > MAX_LSIZE)
	{
		gcLogger.Error2(__METHOD__, " Channels need [", LongToString(ulliByteSize), "] bytes, which is more than can be addressed.", NULL);
		return 0;
	}
	return (lsize)ulliByteSize;
}


//////////////////////////////////////////////////////////////////////////
//
// Copies the channels' data (GetByteSize bytes, as they are laid out
// now) into pvUserData.  Channels given user data (SetData) use it as
// it is, so a caller that wants the values kept copies them first.
//
//////////////////////////////////////////////////////////////////////////
bool CChannels::CopyDataInto(void* pvUserData)
{
	lsize	uiByteSize;

	if (pvUserData == NULL)
	{
		return gcLogger.Error2(__METHOD__, " Can't copy the channels' data into [NULL].", NULL);
	}

	uiByteSize = GetByteSize();
	if (uiByteSize != 0)
	{
		memcpy(pvUserData, GetData(), (size_t)uiByteSize);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::SetData(void* pvMem)
{
	if (IsChanging())
	{
		mpsChangingDesc->pvUserData = pvMem;
	}
	else if (IsUserAllocated())
	{
		mpuiUserData = (uint8*)pvMem;
		mpuiDataCache = (uint8*)pvMem;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CChannels::RenameChannel(size iOldName, size iNewName)
{
	CChannel*	pcChannel;

	pcChannel = GetChannel(iOldName);
	if (pcChannel)
	{
		pcChannel->iChannel = iNewName;
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::ByteAlign(void)
{
	size		i;
	SChannel*	psChannel;
	size		uiAdded;

	if (IsChanging())
	{
		uiAdded = mpsChangingDesc->asAddedChannels.NumElements();
		for (i = 0; i < uiAdded; i++)
		{
			psChannel = mpsChangingDesc->asAddedChannels.Get(i);
			if ((psChannel->eType >= PRIMTIVE_OPERATOR_END) && (psChannel->eType < PRIMTIVE_CONVERTER_END))
			{
				psChannel->eType = PT_uint8;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::FreeData(void)
{
	if (!IsUserAllocated())
	{
		mabData.Kill();
		mpuiDataCache = NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* CChannels::GetData(void) const
{
	//Don't try and get the data whilst the data is changing...
	if (IsChanging())
	{
		return NULL;
	}

	return (char*)mpuiDataCache;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::AllocateData(void)
{
	lsize	iSize;

	iSize = CalculateByteSize(miBitStride, miSize);
	FreeData();
	mabData.Init();
	mabData.Resize(iSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CChannels::IsUserAllocated(void) const
{
	return (mpuiUserData != NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CChannels::GetNumChannels(void) const
{
	return masChannelOffsets.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CChannel* CChannels::GetChannelAtIndex(size iIndex)
{
	return masChannelOffsets.Get(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// Copies pcChannel's value at iPos into pvDest (8 bytes) as it is
// stored, without converting it.  Channels bigger than 8 bytes are cut
// to their first 8.  A channel that isn't whole bytes at a whole byte is
// put in the low bits of pvDest, the rest zero.  A reversed channel is
// byte swapped (or bit reversed if it is bit sized).
//
//////////////////////////////////////////////////////////////////////////
void CChannels::GetNative(lsize iPos, CChannel* pcChannel, void* pvDest)
{
	size	uiByteSize;
	lsize	uiBitPos;
	size	uiNumBits;

	uiByteSize = pcChannel->miByteSize < sizeof(uint64) ? pcChannel->miByteSize : sizeof(uint64);
	if (pcChannel->Is8BitAligned() && (miByteStride != 0))
	{
		memcpy(pvDest, &mpuiDataCache[iPos * miByteStride + pcChannel->miByteOffset], uiByteSize);
	}
	else
	{
		memset(pvDest, 0, sizeof(uint64));
		uiBitPos = iPos * miBitStride + pcChannel->miBitOffset;
		uiNumBits = pcChannel->miBitSize < 64 ? pcChannel->miBitSize : 64;
		if (pcChannel->bReverse && (pcChannel->miByteSize == CHANNEL_NON_ALIGNED_BYTES))
		{
			CopyBitsReverseHiLo(pvDest, 0, mpuiDataCache, uiBitPos, uiNumBits, true);
			return;
		}
		CopyBits(pvDest, 0, mpuiDataCache, uiBitPos, uiNumBits, true);
	}

	if (pcChannel->bReverse)
	{
		ReverseBytes(pvDest, uiByteSize);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The reverse of GetNative.  The other channels are left alone.
//
//////////////////////////////////////////////////////////////////////////
void CChannels::SetNative(lsize iPos, CChannel* pcChannel, void* pvSource)
{
	uint64	ulliSwapped;
	size	uiByteSize;
	lsize	uiBitPos;
	size	uiNumBits;

	uiByteSize = pcChannel->miByteSize < sizeof(uint64) ? pcChannel->miByteSize : sizeof(uint64);
	if (pcChannel->bReverse && (pcChannel->miByteSize != CHANNEL_NON_ALIGNED_BYTES))
	{
		ulliSwapped = 0;
		memcpy(&ulliSwapped, pvSource, uiByteSize);
		ReverseBytes(&ulliSwapped, uiByteSize);
		pvSource = &ulliSwapped;
	}

	if (pcChannel->Is8BitAligned() && (miByteStride != 0))
	{
		memcpy(&mpuiDataCache[iPos * miByteStride + pcChannel->miByteOffset], pvSource, uiByteSize);
		return;
	}

	uiBitPos = iPos * miBitStride + pcChannel->miBitOffset;
	uiNumBits = pcChannel->miBitSize < 64 ? pcChannel->miBitSize : 64;
	if (pcChannel->bReverse && (pcChannel->miByteSize == CHANNEL_NON_ALIGNED_BYTES))
	{
		CopyBitsReverseHiLo(mpuiDataCache, uiBitPos, pvSource, 0, uiNumBits, false);
	}
	else
	{
		CopyBits(mpuiDataCache, uiBitPos, pvSource, 0, uiNumBits, false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CChannels::GetIndexOfChannel(CChannel* pcChannel)
{
	return masChannelOffsets.GetIndex(pcChannel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CChannels::GetIndexOfChannel(size iChannel)
{
	return masChannelOffsets.FindWithSizeKey(iChannel, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CChannel* CChannels::GetChannel(size iChannel)
{
	size	iIndex;

	iIndex = masChannelOffsets.FindWithSizeKey(iChannel, 0);
	if (iIndex == ARRAY_ELEMENT_NOT_FOUND)
	{
		return NULL;
	}
	return masChannelOffsets.Get(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CChannels::HasChannel(size iChannel)
{
	CChannel*	psChannel;

	psChannel = GetChannel(iChannel);
	return (psChannel != NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CChannels::HasChannel(size iChannel1, size iChannel2)
{
	if (HasChannel(iChannel1))
	{
		return HasChannel(iChannel2);
	}
	return false;
}




//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CChannels::HasChannel(size iChannel1, size iChannel2, size iChannel3)
{
	if (HasChannel(iChannel1))
	{
		if (HasChannel(iChannel2))
		{
			return HasChannel(iChannel3);
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: CImage and CSound have it too: a variable list of arguments can't be passed on.
bool CChannels::HasChannels(size iFirst, ...)
{
	va_list		vaMarker;
	size		eIC;
	bool		bResult;

	eIC = iFirst;
	bResult = true;

	va_start(vaMarker, iFirst);
	while (eIC != ARRAY_ELEMENT_NOT_FOUND)
	{
		bResult &= HasChannel(eIC);
		eIC = VA_ARG_SIZE(vaMarker);
	}
	va_end(vaMarker);

	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CChannels::IsSameFormat(CChannels* psOther)
{
	size		iIndex;
	CChannel*	psSourceChannel;
	CChannel*	psThisChannel;
	size		uiThisChannels;

	uiThisChannels = GetNumChannels();
	if (uiThisChannels == psOther->GetNumChannels())
	{
		for (iIndex = 0; iIndex < uiThisChannels; iIndex++)
		{
			psSourceChannel = psOther->GetChannelAtIndex(iIndex);
			psThisChannel = GetChannelAtIndex(iIndex);
			if (!(	(psSourceChannel->eType == psThisChannel->eType) &&
					(psSourceChannel->iChannel == psThisChannel->iChannel) &&
					(psSourceChannel->bReverse == psThisChannel->bReverse)))
			{
				return false;
			}
		}
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::Black(void)
{
	if (!IsChanging())
	{
		if (IsUserAllocated())
		{
			//mabData is empty when the data belongs to the user.
			memset(mpuiUserData, 0, GetByteSize());
		}
		else
		{
			mabData.Zero();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::White(void)
{
	if (!IsChanging())
	{
		if (IsUserAllocated())
		{
			//mabData is empty when the data belongs to the user.
			memset(mpuiUserData, 0xff, GetByteSize());
		}
		else
		{
			mabData.One();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::Copy(CChannels* pcSource)
{
	//Initialises these channels as a copy of pcSource.  Every field is set first: CopyIntoInitialised reads the
	//change and debug names pointers, which hold whatever was in the memory before.
	PreInit();
	PrivateInit();
	CopyIntoInitialised(pcSource);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::CopyIntoInitialised(CChannels* pcSource)
{
	//This assumes Image IS initialised.

	masChannelOffsets.Copy(&pcSource->masChannelOffsets);
	miSize = pcSource->miSize;
	miByteStride = pcSource->miByteStride;
	miBitStride = pcSource->miBitStride;
	mbOnlyBasicTypes = pcSource->mbOnlyBasicTypes;
	mabData.Copy(&pcSource->mabData);
	mpuiUserData = pcSource->mpuiUserData;

	if (IsUserAllocated())
	{
		mpuiDataCache = mpuiUserData;
	}
	else
	{
		mpuiDataCache = (uint8*)mabData.GetData();
	}

	if (pcSource->IsChanging())
	{
		BeginChange();
		mpsChangingDesc->iSize = pcSource->mpsChangingDesc->iSize;
		mpsChangingDesc->pvUserData = pcSource->mpsChangingDesc->pvUserData;
		mpsChangingDesc->asAddedChannels.Copy(&pcSource->mpsChangingDesc->asAddedChannels);
		mpsChangingDesc->asRemovedChannels.Copy(&pcSource->mpsChangingDesc->asRemovedChannels);
	}

	if (pcSource->mpmicChannelDebugs != NULL)
	{
		CopyChannelDebugs(pcSource->mpmicChannelDebugs);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::CopyChannelDebugs(CMapIntChannelDescriptor* mpmicSourceChannelDebugs)
{
	SMapIterator				sIter;
	uint*						puiChannel;
	CChannelDebugDescriptor*	pcDesc;
	bool						bHasNext;

	bHasNext = mpmicSourceChannelDebugs->StartIteration(&sIter, (void**)&puiChannel, NULL, (void**)&pcDesc, NULL);
	while (bHasNext)
	{
		SetChannelDebugNames(*puiChannel, pcDesc->mszShortName, pcDesc->mszLongName);
		bHasNext = mpmicSourceChannelDebugs->Iterate(&sIter, (void**)&puiChannel, NULL, (void**)&pcDesc, NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CChannels::IsValid(lsize iPos)
{
	if ((iPos >= miSize) || (iPos == MAX_LSIZE))
	{
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CChannels::GetSize(void) const
{
	return miSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CChannels::GetByteSize(void)
{
	if (!IsUserAllocated())
	{
		return mabData.NumElements();
	}
	else
	{
		return CalculateByteSize(miBitStride, miSize);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CArrayChannelOffset* CChannels::GetChannelOffsets(void)
{
	return &masChannelOffsets;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CChannels::GetByteStride(void) const
{
	return miByteStride;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CChannels::GetBitStride(void) const
{
	return miBitStride;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CChannels::GetChannelLongName(size iChannel)
{
	CChannelDebugDescriptor*	psDesc;

	if (mpmicChannelDebugs)
	{
		psDesc = mpmicChannelDebugs->Get((int)iChannel);
		if (psDesc)
		{
			return psDesc->mszLongName;
		}
	}

	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CChannels::GetChannelShortName(size iChannel)
{
	CChannelDebugDescriptor* psDesc;

	if (mpmicChannelDebugs)
	{
		psDesc = mpmicChannelDebugs->Get((int)iChannel);
		if (psDesc)
		{
			return psDesc->mszShortName;
		}
	}

	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::GetAllChannels(CArraySize* paiChannels)
{
	size		j;
	CChannel*	psChannel;
	size		uiOffsets;

	uiOffsets = masChannelOffsets.NumElements();
	for (j = 0; j < uiOffsets; j++)
	{
		psChannel = masChannelOffsets.Get(j);
		paiChannels->Add(psChannel->iChannel);
	}
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CChannels::NumChannels(void) const
{
	return masChannelOffsets.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::GetAllChannels(CArrayChannel* pasChannels)
{
	size		j;
	CChannel*	psChannelSource;
	SChannel*	psChannelDest;
	size		uiOffsets;

	uiOffsets = masChannelOffsets.NumElements();

	pasChannels->Resize(uiOffsets);

	for (j = 0; j < uiOffsets; j++)
	{
		psChannelSource = masChannelOffsets.Get(j);
		psChannelDest = pasChannels->Get(j);
		psChannelDest->eType = psChannelSource->eType;
		psChannelDest->iChannel = psChannelSource->iChannel;
		psChannelDest->bReverse = psChannelSource->bReverse;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EPrimitiveType CChannels::GetPrimitiveType(void)
{
	size			j;
	CChannel*		psChannel;
	EPrimitiveType	eType;
	size			uiOffsets;

	//The channels' one type, or PT_Undefined if they are of different types.
	uiOffsets = masChannelOffsets.NumElements();
	if (uiOffsets == 0)
	{
		return PT_Undefined;
	}

	eType = masChannelOffsets.Get(0)->eType;
	for (j = 1; j < uiOffsets; j++)
	{
		psChannel = masChannelOffsets.Get(j);
		if (eType != psChannel->eType)
		{
			return PT_Undefined;
		}
	}
	return eType;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::GetAllPrimitiveTypes(CArrayInt* paiPrimitiveTypes)
{
	size		j;
	CChannel*	psChannel;
	size		uiOffsets;

	uiOffsets = masChannelOffsets.NumElements();

	paiPrimitiveTypes->Init();
	for (j = 0; j < uiOffsets; j++)
	{
		psChannel = masChannelOffsets.Get(j);
		paiPrimitiveTypes->AddIfUnique((int)psChannel->eType);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::GetChannelsForType(EPrimitiveType eType, CArraySize* paiChannels)
{
	size		j;
	CChannel*	psChannel;
	size		uiOffsets;

	uiOffsets = masChannelOffsets.NumElements();

	paiChannels->Init();

	for (j = 0; j < uiOffsets; j++)
	{
		psChannel = masChannelOffsets.Get(j);
		if (psChannel->eType == eType)
		{
			paiChannels->Add(psChannel->iChannel);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CChannels::IsOnlyBasicTypes(void) const
{
	return mbOnlyBasicTypes;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::SetByteStride(size iByteStride)
{
	miByteStride = iByteStride;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::SetBitStrideFromByteStride(void)
{
	miBitStride = miByteStride*8;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannels::Dump(lsize iLineLength)
{
	size		i;
	lsize		uiStart;
	CChannel*	psChannel;
	const char*	szTypeName;
	CChars		c;
	lsize		iRemain;
	lsize		uiData;
	size		uiOffsets;

	uiOffsets = masChannelOffsets.NumElements();

	c.Init();

	for (i = 0; i < uiOffsets; i++)
	{
		psChannel = masChannelOffsets.Get(i);
		szTypeName = gcTypeNames.GetPrettyName(psChannel->eType);
		c.Append("Channel[");
		c.Append(psChannel->iChannel);
		c.Append("]: Type[");
		c.Append(szTypeName);
		c.Append("], ByteOffset[");
		c.Append(psChannel->miByteOffset);
		c.Append("], BitOffset[");
		c.Append(psChannel->miBitOffset);
		c.Append("]\n");
	}

	c.Append("Number of elements[");
	c.Append(miSize);
	c.Append("], Data array size[");
	c.Append(mabData.NumElements());
	c.Append("]\n");

	c.Append("ByteStride[");
	c.Append(miByteStride);
	c.Append("]\n");
	c.Append("BitStride[");
	c.Append(miBitStride);
	c.Append("]\n");

	if (iLineLength != 0)
	{
		uiData = mabData.NumElements();
		for (uiStart = 0; uiStart < uiData; uiStart += iLineLength)
		{
			iRemain = uiData - uiStart;
			if (iRemain > iLineLength)
			{
				iRemain = iLineLength;
			}
			c.AppendHexLoHi(mabData.Get(uiStart), (size)iRemain);
			c.AppendNewLine();
		}
	}
	c.Dump();
	c.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EPrimitiveType CChannels::GetLargestPrimitiveType(void)
{
	CChannel*		pcChannel;
	size			i;
	EPrimitiveType	eLargeType;
	size			iLargeSize;
	size			iSize;
	size			uiOffsets;

	//This (correctly) doesn't handle embedded structs.  An external channel should only contain primitive types.

	eLargeType = PT_Undefined;
	iLargeSize = MAX_SIZE;
	uiOffsets = masChannelOffsets.NumElements();
	for (i = 0; i < uiOffsets; i++)
	{
		pcChannel = masChannelOffsets.Get(i);
		iSize = pcChannel->miByteSize;
		if (((iSize > iLargeSize) || (iLargeSize == MAX_SIZE)) && (iSize != CHANNEL_NON_ALIGNED_BYTES))
		{
			iLargeSize = iSize;
			eLargeType = pcChannel->eType;
		}
	}
	return eLargeType;
}

