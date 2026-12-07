#ifndef __TEST_GERBER_PARSER_H__
#define __TEST_GERBER_PARSER_H__
#include "BaseLib/ErrorTypes.h"


class CGerberCommands;


TRISTATE	ParseGerberText(char* szText, CGerberCommands* pcCommands);
TRISTATE	ParseGerberFile(char* szName, CGerberCommands* pcCommands);
TRISTATE	ParseGerberFile(char* szDirectory, char* szName, CGerberCommands* pcCommands);


#endif // __TEST_GERBER_PARSER_H__
