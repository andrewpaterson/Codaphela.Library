#ifndef __TEST_OBJECT_FREE_ORDERING_H__
#define __TEST_OBJECT_FREE_ORDERING_H__
#include "BaseLib/LogConfig.h"


class CMemoryFile;


void	StartCapturingLog(CMemoryFile* pcMemory, SLogConfig* psLogConfig);
void	StopCapturingLog(CMemoryFile* pcMemory, SLogConfig* psLogConfig, char* szLogged, size uiSize);


#endif // __TEST_OBJECT_FREE_ORDERING_H__
