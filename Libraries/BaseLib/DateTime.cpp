#include <time.h>
#include "DateTime.h"


//////////////////////////////////////////////////////////////////////////
//
// The machine's local date and time now, to the second the C library's
// clock gives.  One reading for both, so midnight can't fall between them.
//
//////////////////////////////////////////////////////////////////////////
void CDateTime::Init(void)
{
	Init(time(NULL));
}


//////////////////////////////////////////////////////////////////////////
//
// tTime as a local date and time.  A host's localtime can fail: that is
// 1970-01-01 00:00:00.
//
//////////////////////////////////////////////////////////////////////////
void CDateTime::Init(time_t tTime)
{
	tm*		psTime;
	int32	iSeconds;

	psTime = localtime(&tTime);
	if (!psTime)
	{
		mcDate.Init(1970, 1, 1);
		miNanosecondsInDay = 0;
		return;
	}
	mcDate.Init((int16)(psTime->tm_year + 1900), (int8)(psTime->tm_mon + 1), (int8)psTime->tm_mday);
	iSeconds = ((int32)psTime->tm_hour * 60 + psTime->tm_min) * 60 + psTime->tm_sec;
	miNanosecondsInDay = (int64)iSeconds * 1000000000;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDateTime::Save(CFileWriter* pcFileWriter)
{
	bool	bResult;

	bResult = mcDate.Save(pcFileWriter);
	bResult &= pcFileWriter->WriteInt64(miNanosecondsInDay);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDateTime::Load(CFileReader* pcFileReader)
{
	bool	bResult;

	bResult = mcDate.Load(pcFileReader);
	bResult &= pcFileReader->ReadInt64(&miNanosecondsInDay);
	return bResult;
}

