#ifndef __TEST_EXCELLON_H__
#define __TEST_EXCELLON_H__
#include "BaseLib/ErrorTypes.h"


class CExcellonCommands;


ETristate	ParseExcellonText(char* szText, CExcellonCommands* pcCommands);
ETristate	ParseExcellonFile(char* szName, CExcellonCommands* pcCommands);


#endif // __TEST_EXCELLON_H__
