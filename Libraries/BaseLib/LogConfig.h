#ifndef __LOG_CONFIG_H__
#define __LOG_CONFIG_H__


//What a CLogger does with a message: whether it logs at all, writes it to the debugger's output, and stops in
//the debugger on an error or a warning.
struct SLogConfig
{
	bool	bEnabled;
	bool	bDebugOutput;
	bool	bBreakOnError;
	bool	bBreakOnWarning;
};


#endif // __LOG_CONFIG_H__

