#ifndef __CODABASE_FORMAT_H__
#define __CODABASE_FORMAT_H__
#include "BaseLib/Codabase.h"


//The records changed by ChangeCodabaseFormat are more than these caches hold, so some are evicted as it goes.
#define CODABASE_FORMAT_DATA_CACHE		(1 KB)
#define CODABASE_FORMAT_INDEX_CACHE		(6 KB)
#define CODABASE_FORMAT_NAMES_CACHE		(6 KB)


//A small Codabase that every build writes, reads and changes, to check that they agree on its files: Input/Codabase64
//was written by a 64 bit build, and Input/Codabase64Old by one before emptied records were used again.  TestBaseLib uses it on the PC and the W65C816's simulator, and
//HCP65's TestHCP65Lib in a program on the HCP65 and on the PC around it.
//
//The int ones return 0, or the line of the check that failed.
CCodabase*	OpenCodabaseFormat(const char* szDirectory, bool bSmallCaches, EIndexWriteThrough eWriteThrough);
int			WriteCodabaseFormat(const char* szDirectory);
int			CheckCodabaseFormat(CCodabase* pcCodabase);
int			ChangeCodabaseFormat(const char* szDirectory, bool bSmallCaches, EIndexWriteThrough eWriteThrough);
int			CheckCodabaseFormatChanged(CCodabase* pcCodabase);


#endif // __CODABASE_FORMAT_H__

