#ifndef __CODABASE_VERSIONS_H__
#define __CODABASE_VERSIONS_H__
#include "MapLongTemplate.h"
#include "MapStringTemplate.h"
#include "NamedIndexedData.h"


class CArrayChars;


//A record as it was before a commit changed it, its name and data after it.
class CVersion
{
public:
	int64		iValidUntil;
	CVersion*	pcNext;
	//noinspection LockConsistency: made, then read, with the Codabase's mcMutex held, which a commit takes by LockWritten.
	bool		bExists;
	//noinspection LockConsistency: as bExists.
	int32		iNameLength;
	lsize		uiDataSize;

	char*	GetName(void) const;
	void*	GetData(void) const;
};


//The index a name had before a commit changed it.
struct SNameVersion
{
	int64			iValidUntil;
	SNameVersion*	psNext;
	OIndex			oi;
};


//Old versions of records and names, kept while a read transaction needs them.
class CCodabaseVersions
{
protected:
	CMapLongTemplate<CVersion*>			mcRecords;
	CMapStringTemplate<SNameVersion*>	mcNames;

public:
	void			Init(void);
	void			Kill(void);

	bool			SaveRecord(int64 iValidUntil, OIndex oi, CNamedIndexedData* pcStore);
	bool			SaveName(int64 iValidUntil, const char* szName, CNamedIndexedData* pcStore);

	CVersion*		FindRecord(OIndex oi, int64 iSnapshot);
	bool			FindName(const char* szName, int64 iSnapshot, OIndex* poi);

	void			RemoveUpTo(int64 iOldestSnapshot);

	bool			GetIndices(CArrayOIndex* paoi);
	bool			GetNames(CArrayChars* paszNames);
	lsize			NumVersions(void);
};


#endif // __CODABASE_VERSIONS_H__

