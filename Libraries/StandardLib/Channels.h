/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2009 Andrew Paterson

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
#ifndef __CHANNELS__H__
#define __CHANNELS__H__
#include <stdarg.h>
#include "BaseLib/ArraySize.h"
#include "BaseLib/ArrayInt.h"
#include "Unknown.h"
#include "Object.h"
#include "ObjectReader.h"
#include "ObjectWriter.h"
#include "ChannelDebugDescriptor.h"
#include "Channel.h"


class CChannels : public CObject
{
CONSTRUCTABLE(CChannels)
DESTRUCTABLE(CChannels)
protected:
	CArrayChannelOffset			masChannelOffsets;
	lsize						miSize;				//The number of 'pixels' in the channels (not the size in bytes).
	size						miByteStride;		//The number of bytes between 'pixels' zero if not a whole byte.
	size						miBitStride;		//The number of bits between pixels.
	bool						mbOnlyBasicTypes;	//Channels are only chars, shorts, ints, longs and floats.  Nothing bit'ty.

	CArrayLargeChar				mabData;
	uint8*						mpuiUserData;

	SChannelsChangingDesc*		mpsChangingDesc;
	uint8*						mpuiDataCache;		//A pointer to either mabData.pvArray or mpuiUserData

	CMapIntChannelDescriptor*	mpmicChannelDebugs;

public:
	void					Init(void);
	void					Init(lsize iSize, EPrimitiveType eType, size iFirst, ...);
	void					Init(lsize iSize, void* pvUserData, EPrimitiveType eType, size iFirst, ...);
	void					Init(CChannels* pcSource);
	void					Class(void) override;
	void					Free(void) override;

	void					ReInit(void);

	bool					Save(CObjectWriter* pcFile) override;
	bool					Load(CObjectReader* pcFile) override;

	void					BeginChange(void);

	void					SetSize(lsize iSize);
	void					AddChannel(SChannel* psChannel);
	void					AddChannel(size iChannel, EPrimitiveType eType, bool bReverse = false);
	void					AddChannel(size iChannel, EPrimitiveType eType, const char* szShortName, const char* szLongName = NULL, bool bReverse = false);
	void					AddChannel(size iChannel1, size iChannel2, EPrimitiveType eType, bool bReverse = false);
	void					AddChannel(size iChannel1, size iChannel2, size iChannel3, EPrimitiveType eType, bool bReverse = false);
	void					AddChannel(size iChannel1, size iChannel2, size iChannel3, size iChannel4, EPrimitiveType eType, bool bReverse = false);
	void					AddChannels(CArrayChannel* pasChannels);
	void					AddChannels(CChannels* pcSourceChannels);
	bool					RemoveChannel(size iChannel);
	void					SetData(void* pvMem);
	bool					CopyDataInto(void* pvUserData);
	void					ByteAlign(void);
	bool					RenameChannel(size iOldName, size iNewName);

	bool					EndChange(void);

	bool					IsChanging(void) const;
	bool					IsSameFormat(CChannels* psOther);
	bool					IsChannelRemoved(size iChannel);

	bool					Is8BitAligned(size iBitStart, size iBitLength);
	size					CalculateByteStride(size iBitStride);
	lsize					CalculateByteSize(size iBitStride, lsize iSize);
	void					AllocateData(void);
	void					FreeData(void);

	void					Copy(CChannels* pcData);
	void					CopyIntoInitialised(CChannels* pcSource);
	void					Black(void);
	void					White(void);
	void					Dump(lsize iLineLength);

	char*					GetData(void) const;
	bool					IsUserAllocated(void) const;
	CChannel*				GetChannel(size iChannel);
	size					GetNumChannels(void) const;
	CChannel*				GetChannelAtIndex(size iIndex);
	void					GetNative(lsize iPos, CChannel* pcChannel, void* pvDest);
	void					SetNative(lsize iPos, CChannel* pcChannel, void* pvSource);
	size					GetIndexOfChannel(CChannel* pcChannel);
	size					GetIndexOfChannel(size iChannel);
	bool					HasChannel(size iChannel);
	bool					HasChannel(size iChannel1, size iChannel2);
	bool					HasChannel(size iChannel1, size iChannel2, size iChannel3);
	bool					HasChannels(size iFirst, ...);
	lsize					GetSize(void) const;
	lsize					GetByteSize(void);
	CArrayChannelOffset*	GetChannelOffsets(void);
	size					GetByteStride(void) const;
	size					GetBitStride(void) const;
	const char*				GetChannelLongName(size iChannel);
	const char*				GetChannelShortName(size iChannel);

	size					NumChannels(void) const;
	void					GetAllChannels(CArraySize* paiChannels);
	void					GetAllChannels(CArrayChannel* pasChannels);
	EPrimitiveType			GetPrimitiveType(void);  //Returns PT_Undefined if more than one.
	void					GetAllPrimitiveTypes(CArrayInt* paiPrimitiveTypes);
	void					GetChannelsForType(EPrimitiveType eType, CArraySize* paiChannels);
	bool					IsOnlyBasicTypes(void) const;

	void					SetByteStride(size iByteStride);
	void					SetBitStrideFromByteStride(void);

	bool					IsValid(lsize iPos);
	void					SetChannelDebugNames(size iChannel, const char* szShortName, const char* szLongName);

	EPrimitiveType			GetLargestPrimitiveType(void);

protected:
	void					PrivateInit(void);
	void					PrivateInit(lsize iSize, void* pvUserData, EPrimitiveType eType, size iFirst, va_list vaMarker);
	void					Recalculate(void);
	bool					CanAddChannels(void);
	size					RemoveChangingChannels(void);
	void					RelayoutData(CArrayChannelOffset* pcOldChannels, size uiOldBitStride, lsize uiOldSize);
	void					FreeChangingDesc(void);
	bool					ValidateChanging(const char* szWhat);
	void					PrivateAddChannel(size iChannel, EPrimitiveType eType, bool bReverse);
	void					AddChannelsOfType(EPrimitiveType eType, size iFirst, va_list vaMarker);

	void					CopyChannelDebugs(CMapIntChannelDescriptor* mpmicSourceChannelDebugs);
};


#endif // __CHANNELS__H__

