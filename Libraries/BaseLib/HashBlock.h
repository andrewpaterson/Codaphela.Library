/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __HASH_BLOCK_H__
#define __HASH_BLOCK_H__
#include "ArrayBlock.h"
#include "DataFree.h"
#include "HashOf.h"


//A hash table of entries of one size, kept in the order they were added.
//Design page: Docs/libraries/baselib/collections.md
template<class SIZE>
class CHashBlockBase : public CMalloc
{
public:
	typedef typename SIZE::Count	Count;

protected:
	uint8*					mpuiEntries;		//The entries, muiEntrySize bytes each, in the order added.
	Count					muiNumEntries;
	Count					muiAllocatedEntries;
	Count					muiEntrySize;
	Count*					mauiSlots;		//An entry's index + 1, 0 for empty.  A power of two long, or NULL.
	Count					muiNumSlots;
	Count					muiKeyOffset;
	Count					muiKeySize;
	Count					muiValueOffset;
	Count					muiValueSize;
	HashEquals				mfEquals;		//NULL: keys are equal when their bytes are.
	CDataFree*				mpcDataFree;	//Given each value as it is removed or killed.

public:
	void	_Init(void);
	void	Init(Count uiEntrySize, Count uiKeyOffset, Count uiKeySize, Count uiValueOffset, Count uiValueSize, HashEquals fEquals);
	void	Init(CMallocator* pcMalloc, Count uiEntrySize, Count uiKeyOffset, Count uiKeySize, Count uiValueOffset, Count uiValueSize, HashEquals fEquals);
	void	Kill(void);
	void	ReInit(void);

	Count	Find(uint32 uiHash, const void* pvKey);
	void*	Get(uint32 uiHash, const void* pvKey);
	Count	Put(uint32 uiHash, const void* pvKey, bool* pbAdded = NULL);
	bool	Remove(uint32 uiHash, const void* pvKey);
	void	RemoveAt(Count uiIndex);
	bool	Reserve(Count uiNumElements);

	Count	NumElements(void) const;
	bool	IsEmpty(void) const;
	uint32	GetHash(Count uiIndex);
	void*	GetEntry(Count uiIndex);
	void*	GetKey(Count uiIndex);
	void*	GetValue(Count uiIndex);
	Count	GetEntrySize(void) const;
	Count	NumSlots(void) const;

	void	SetDataFreeCallback(CDataFree* pcDataFree);

	bool	Write(CFileWriter* pcFileWriter);
	bool	Read(CFileReader* pcFileReader);

protected:
	uint8*	Entry(Count uiIndex);
	bool	GrowEntries(Count uiNumEntries);
	void	FreeEntries(void);
	Count	HomeSlot(uint32 uiHash) const;
	Count	FindSlot(uint32 uiHash, const void* pvKey);
	bool	KeysEqual(const void* pvKey, const void* pvEntryKey);
	bool	Fits(Count uiNumElements);
	bool	Grow(Count uiNumElements);
	void	Rebuild(void);
	void	RemoveSlot(Count uiSlot);
	void	FreeValues(void);
};


extern template class CHashBlockBase<SArrayNaturalSize>;
extern template class CHashBlockBase<SArrayLargeSize>;


//A CHashBlockBase counted in size, as a class that can be declared ahead.
class CHashBlock : public CHashBlockBase<SArrayNaturalSize> {};
//A CHashBlockBase counted in lsize, as a class that can be declared ahead.
class CHashLargeBlock : public CHashBlockBase<SArrayLargeSize> {};


#endif // __HASH_BLOCK_H__

