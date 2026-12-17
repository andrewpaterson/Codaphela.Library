#ifndef __TEST_GERBER_PARSER_H__
#define __TEST_GERBER_PARSER_H__
#include "BaseLib/ErrorTypes.h"


class CGerberCommands;


ETristate	ParseGerberText(char* szText, CGerberCommands* pcCommands);
ETristate	ParseGerberFile(char* szName, CGerberCommands* pcCommands);
ETristate	ParseGerberFile(char* szDirectory, char* szName, CGerberCommands* pcCommands);


#endif // __TEST_GERBER_PARSER_H__
