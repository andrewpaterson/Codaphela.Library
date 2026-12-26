#ifndef __TRACE_VALUE_H__
#define __TRACE_VALUE_H__
#include "BaseLib/Chars.h"


enum ETraceValue
{
	TV_Low,
	TV_High,
	TV_Unsettled,
	TV_Undriven,
};


struct STraceValue
{
	ETraceValue	eValue;

	void	Init(void);
	void	Init(ETraceValue eTraceValue);
	void	Init(bool bValue);
	bool	IsHigh(void) const;
	bool	IsLow(void) const;

	void	Invert(void);

	void	Print(CChars* psz);
};


//How many of a gate's inputs are at each level.  One that's unsettled isn't counted.
struct STraceValueCounts
{
	size	uiHighs;
	size	uiLows;
	size	uiUndriven;

	void	Init(void);
	void	Add(STraceValue sValue);
};


#endif // __TRACE_VALUE_H__

