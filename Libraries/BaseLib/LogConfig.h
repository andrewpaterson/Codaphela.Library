#ifndef __LOG_CONFIG_H__
#define __LOG_CONFIG_H__


//A CLogger's settings: whether it logs, writes to the console and breaks.
struct SLogConfig
{
	bool	bEnabled;
	bool	bDebugOutput;
	//noinspection LockConsistency: a debugging switch: a thread logging as it is changed breaks, or not, as it was a moment before.
	bool	bBreakOnError;
	//noinspection LockConsistency: as bBreakOnError.
	bool	bBreakOnWarning;
};


#endif // __LOG_CONFIG_H__

