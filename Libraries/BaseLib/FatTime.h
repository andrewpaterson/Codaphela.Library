#ifndef __FAT_TIME_H__
#define __FAT_TIME_H__
#include "PrimitiveTypes.h"
#include <time.h>


int64 FatDecodeDateTime(uint16 date, uint16 time);
void FatEncodeDateTime(time_t tTime, uint16* puiDate, uint16* puiTime);
uint16 GetSystemClockDate(void);
uint16 GetSystemClockTime(void);

struct SFatRawDirectoryEntry;
void FatSetCreateDateTime(SFatRawDirectoryEntry* psEntry);
void FatSetModifyDateTime(SFatRawDirectoryEntry* psEntry);


#endif // __FAT_TIME_H__

