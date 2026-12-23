#ifndef __LOG_CONFIG_H__
#define __LOG_CONFIG_H__


//A CLogger's settings: whether it logs, writes to the console and breaks.
struct SLogConfig
{
	bool	bEnabled;
	bool	bDebugOutput;
	bool	bBreakOnError;
	bool	bBreakOnWarning;
};


#endif // __LOG_CONFIG_H__

