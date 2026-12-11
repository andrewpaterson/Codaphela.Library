#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "FatCommon.h"
#include "FatTime.h"

// date/time macros
#define FAT_ENCODE_DATE(month, day, year)			((((uint16)((year) - 1980)) << 9) | ((uint16)(month) << 5) | (uint16)(day))
#define FAT_DECODE_DATE(date, month, day, year)		(year) = ((date) >> 9) + 1980);(month) = ((date & 0x1E0) >> 5);(day) = (date & 0x1F)
#define FAT_ENCODE_TIME(hour, minute, second)		(((uint16)(hour) << 11) | ((uint16)(minute) << 5) | ((uint16)(second) >> 1))
#define FAT_DECODE_TIME(time, hour, minute, second)	(hour) = ((time) >> 11); (minute) = (((time) & 0x7E0) >> 5); (secs) = (((time) & 0x1F) << 1)


//////////////////////////////////////////////////////////////////////////
//
// tTime as a FAT date and time, in local time.  FAT's dates are 1980 to
// 2107 and its seconds even: a time before 1980 (a machine with no clock
// has 1970) is 1980-01-01 00:00:00 and one after 2107 is 2107-12-31
// 23:59:58, not a date wrapped round.
//
//////////////////////////////////////////////////////////////////////////
void FatEncodeDateTime(time_t tTime, uint16* puiDate, uint16* puiTime)
{
	tm*		psTime;
	int		iYear;

	psTime = localtime(&tTime);
	iYear = psTime ? psTime->tm_year + 1900 : 1980;
	if ((psTime == NULL) || (iYear < 1980))
	{
		*puiDate = FAT_ENCODE_DATE(1, 1, 1980);
		*puiTime = FAT_ENCODE_TIME(0, 0, 0);
	}
	else if (iYear > 2107)
	{
		*puiDate = FAT_ENCODE_DATE(12, 31, 2107);
		*puiTime = FAT_ENCODE_TIME(23, 59, 58);
	}
	else
	{
		*puiDate = FAT_ENCODE_DATE(psTime->tm_mon + 1, psTime->tm_mday, iYear);
		*puiTime = FAT_ENCODE_TIME(psTime->tm_hour, psTime->tm_min, psTime->tm_sec);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint16 GetSystemClockDate(void)
{
	uint16	uiDate;
	uint16	uiTime;

	FatEncodeDateTime(time(NULL), &uiDate, &uiTime);
	return uiDate;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint16 GetSystemClockTime(void)
{
	uint16	uiDate;
	uint16	uiTime;

	FatEncodeDateTime(time(NULL), &uiDate, &uiTime);
	return uiTime;
}


//////////////////////////////////////////////////////////////////////////
//
// The entry's create date and time from one reading of the clock (one
// localtime, not one each).
//
//////////////////////////////////////////////////////////////////////////
void FatSetCreateDateTime(SFatRawDirectoryEntry* psEntry)
{
	uint16	uiDate;
	uint16	uiTime;

	FatEncodeDateTime(time(NULL), &uiDate, &uiTime);
	psEntry->uEntry.sFatRawCommon.uiCreateDate = uiDate;
	psEntry->uEntry.sFatRawCommon.uiCreateTime = uiTime;
}


//////////////////////////////////////////////////////////////////////////
//
// The entry's modify date and time from one reading of the clock.
//
//////////////////////////////////////////////////////////////////////////
void FatSetModifyDateTime(SFatRawDirectoryEntry* psEntry)
{
	uint16	uiDate;
	uint16	uiTime;

	FatEncodeDateTime(time(NULL), &uiDate, &uiTime);
	psEntry->uEntry.sFatRawCommon.uiModifyDate = uiDate;
	psEntry->uEntry.sFatRawCommon.uiModifyTime = uiTime;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 FatDecodeDateTime(uint16 date, uint16 time)
{
	//YYYYYYYMMMMDDDDD
	//0000000000011111
	//0000000111100000
	//1111111000000000
	//HHHHHMMMMMMSSSSS
	//0000000000011111
	//0000011111100000
	//1111100000000000
	//struct tm datetime;
	//time_t now;

	struct tm tm;
	tm.tm_year = ((date) >> 9) + 80;
	tm.tm_mon = (((date) & 0x1E0) >> 5) - 1;
	tm.tm_mday = (date) & 0x1F;
	tm.tm_hour = (time) >> 11;
	tm.tm_min = ((time) & 0x7E0) >> 5;
	tm.tm_sec = ((time) & 0x1F) << 1;
	tm.tm_isdst = -1;	//Not known: mktime works it out (it was left unset, so an hour could be added or taken).
	return (int64)mktime(&tm);
}


