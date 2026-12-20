#ifndef __LOG_TO_MEMORY_H__
#define __LOG_TO_MEMORY_H__
#include "MemoryFile.h"
#include "LogConfig.h"


//Catches what the logger writes between Start and Stop, for a test to check.
class CLogToMemory
{
private:
	CMemoryFile	mcMemoryFile;
	SLogConfig	msSilentConfig;
	bool		mbSetSilent;

public:
	void	Start(bool bSetSilent);
	void	Stop(char* szOutput, size uiOutputSize);
};


#endif // __LOG_TO_MEMORY_H__

