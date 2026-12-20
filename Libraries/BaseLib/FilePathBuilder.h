#ifndef __FILE_PATH_BUILDER_H__
#define __FILE_PATH_BUILDER_H__
#include "Chars.h"


//Joins names into one path, putting the system's file separator between them.
class CFilePathBuilder
{
private:
	CChars	szPath;

public:
	char*	Build(const char* szElements, ...);
	void	Kill(void);
};


#endif // __FILE_PATH_BUILDER_H__

