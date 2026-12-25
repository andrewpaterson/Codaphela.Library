#ifndef __INDEX_ACCESS_H__
#define __INDEX_ACCESS_H__
#include "Chars.h"
#include "PrimitiveTypes.h"
#include "IndexTreeIterator.h"


//Typed keys and values over an index, PutIntInt and the rest; values copied.
//Design page: Docs/libraries/baselib/collections.md
class CIndexAccess
{
public:
			void	Init(void);
	virtual bool	Kill(void);

	virtual bool	Flush(void)= 0;
	virtual int64	NumElements(void) const =0;
	virtual bool	ValidateIndex(void) =0;
	virtual void	Dump(void) =0;

			bool	PutLongPtr(int64 lliKey, void* pvPointer);
			bool	PutLongShort(int64 lliKey, int16 iData);
			bool	PutLongInt(int64 lliKey, int32 iData);
			bool	PutLongChar(int64 lliKey, char cData);
			bool	PutLongString(int64 lliKey, const char* pszData);
			bool	PutLongData(int64 lliKey, void* pvData, size iDataSize);
			bool	PutLongLong(int64 lliKey, int64 lliData);
			bool	PutShortPtr(int16 iKey, void* pvPointer);
			bool	PutShortShort(int16 iKey, int16 iData);
			bool	PutShortInt(int16 iKey, int32 iData);
			bool	PutShortLong(int16 iKey, int64 lliData);
			bool	PutShortChar(int16 iKey, char cData);
			bool	PutShortString(int16 iKey, char* pszData);
			bool	PutShortData(int16 iKey, void* pvData, size iDataSize);
			bool	PutIntPtr(int32 iKey, void* pvPointer);
			bool	PutIntShort(int32 iKey, int16 iData);
			bool	PutIntInt(int32 iKey, int32 iData);
			bool	PutIntLong(int32 iKey, int64 lliData);
			bool	PutIntChar(int32 iKey, char cData);
			bool	PutIntString(int32 iKey, const char* pszData);
			bool	PutIntData(int32 iKey, void* pvData, size iDataSize);
			bool	PutStringPtr(const char* pszKey, void* pvPointer);
			bool	PutStringData(const char* pszKey, const void* pvData, size iDataSize);
			bool	PutStringChar(const char* pszKey, char cData);
			bool	PutStringShort(char* pszKey, int16 iData);
			bool	PutStringInt(const char* pszKey, int32 iData);
			bool	PutStringLong(const char* pszKey, int64 lliData);
			bool	PutStringString(const char* pszKey, const char* pszData);
			bool	PutKeyData(uint8* puiKey, size iKeySize, void* pvData, size iDataSize);
			bool	PutKeyShort(uint8* puiKey, size iKeySize, int16 iData);
			bool	PutKeyInt(uint8* puiKey, size iKeySize, int32 iData);
			bool	PutKeyLong(uint8* puiKey, size iKeySize, int64 iData);
			bool	PutKeyString(uint8* puiKey, size iKeySize, const char* pszData);

			char*	GetLongString(int64 lliKey, char* pszDest, size uiMaxDataSize = 0);
			int16	GetLongShort(int64 lliKey, int16 iNullValue = -1);
			int32	GetLongInt(int64 lliKey, int32 iNullValue = -1);
			int64	GetLongLong(int64 lliKey, int64 lliNullValue = -1);
			char	GetLongChar(int64 lliKey, char cNullValue = -1);
			bool	GetLongData(int64 lliKey, void* pvData, size* piDataSize = NULL, size uiMaxDataSize = 0);
			void*	GetLongPtr(int64 lliKey);
			char*	GetShortString(int16 iKey, char* pszDest, size uiMaxDataSize = 0);
			int16	GetShortShort(int16 iKey, int16 iNullValue = -1);
			int32	GetShortInt(int16 iKey, int32 iNullValue = -1);
			int64	GetShortLong(int16 iKey, int64 iNullValue = -1LL);
			char	GetShortChar(int16 iKey, char cNullValue = -1);
			void*	GetShortPtr(int16 iKey);
			bool	GetShortData(int16 iKey, void* pvData, size* piDataSize = NULL, size uiMaxDataSize = 0);
			char*	GetIntString(int32 iKey, char* pszDest, size uiMaxDataSize = 0);
			int16	GetIntShort(int32 iKey, int16 iNullValue = -1);
			int32	GetIntInt(int32 iKey, int32 iNullValue = -1);
			int64	GetIntLong(int32 iKey, int64 iNullValue = -1LL);
			char	GetIntChar(int32 iKey, char cNullValue = -1);
			void*	GetIntPtr(int32 iKey);
			bool	GetIntData(int32 iKey, void* pvData, size* piDataSize = NULL, size uiMaxDataSize = 0);
			bool	GetStringData(const char* pszKey, void* pvData, size* piDataSize = NULL, size uiMaxDataSize = 0);
			char*	GetStringString(const char* pszKey, char* pszDest, size uiMaxDataSize = 0);
			CChars	GetStringString(const char* pszKey, size uiMaxDataSize = 0);
			char	GetStringChar(const char* pszKey, char cNullValue = -1);
			int16	GetStringShort(char* pszKey, int16 iNullValue = -1);
			int32	GetStringInt(const char* pszKey, int32 iNullValue = -1);
			int64	GetStringLong(const char* pszKey, int64 iNullValue = -1LL);
			void*	GetStringPtr(const char* pszKey);
			char*	GetKeyString(uint8* puiKey, size iKeySize, char* pszDest, size uiMaxDataSize = 0);
			bool	GetKeyData(uint8* puiKey, size iKeySize, void* pvData, size* piDataSize, size uiMaxDataSize = 0);
			int16	GetKeyShort(uint8* puiKey, size iKeySize, int16 iNullValue = -1);
			int32	GetKeyInt(uint8* puiKey, size iKeySize, int32 iNullValue = -1);
			int64	GetKeyLong(uint8* puiKey, size iKeySize, int64 iNullValue = -1);

			bool	HasShort(int16 iKey);
			bool	HasInt(int32 iKey);
			bool	HasLong(int64 lliKey);
			bool	HasString(const char* pszKey);
			bool	HasKey(uint8* puiKey, size iKeySize);

			bool	DeleteShort(int16 iKey);
			bool	DeleteInt(int32 iKey);
			bool	DeleteLong(int64 lliKey);
			bool	DeleteString(const char* pszKey);
			bool	DeleteKey(uint8* puiKey, size iKeySize);

			size	DataSizeLong(int16 iKey);
			size	DataSizeLong(int32 iKey);
			size	DataSizeLong(int64 lliKey);
			size	DataSizeString(char* pszKey);
			size	DataSizeKey(uint8* puiKey, size iKeySize);

			bool	FlushLong(int16 iKey);
			bool	FlushLong(int32 iKey);
			bool	FlushLong(int64 lliKey);
			bool	FlushString(const char* pszKey);
			bool	FlushKey(uint8* puiKey, size iKeySize);

			bool	EvictInt(int32 iKey);
			bool	EvictLong(int64 lliKey);
			bool	EvictString(const char* pszKey);
			bool	EvictKey(uint8* puiKey, size iKeySize);

public:
	virtual	CIndexTreeIterator*	CreateIterator(void) =0;
	virtual	void				FreeIterator(CIndexTreeIterator* pcIter) =0;

protected:
			bool	GetSized(uint8* puiKey, size iKeySize, void* pvData, size uiDataSize);
			char*	GetString(uint8* puiKey, size iKeySize, char* pszDest, size uiMaxDataSize);
			void*	GetPtr(uint8* puiKey, size iKeySize);

protected:
	virtual bool	Put(uint8* puiKey, size iKeySize, const void* pvData, size iDataSize) =0;
	virtual bool	Get(uint8* puiKey, size iKeySize, void* pvData, size* piDataSize, size uiMaxDataSize) =0;
	virtual size	DataSize(uint8* puiKey, size iKeySize) =0;
	virtual bool	Remove(uint8* puiKey, size iKeySize) =0;
	virtual bool	Has(uint8* puiKey, size iKeySize) =0;
	virtual bool	Flush(uint8* puiKey, size iKeySize) =0;
	virtual bool	Evict(uint8* puiKey, size iKeySize) =0;
};


#endif // __INDEX_ACCESS_H__

