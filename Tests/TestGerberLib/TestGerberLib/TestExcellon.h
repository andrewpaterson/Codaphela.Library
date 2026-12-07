#ifndef __TEST_EXCELLON_H__
#define __TEST_EXCELLON_H__
#include "BaseLib/ErrorTypes.h"


class CExcellonCommands;


TRISTATE	ParseExcellonText(char* szText, CExcellonCommands* pcCommands);
TRISTATE	ParseExcellonFile(char* szName, CExcellonCommands* pcCommands);


#endif // __TEST_EXCELLON_H__
