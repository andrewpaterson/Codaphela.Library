#ifndef __EXCELLON_COMMAND_ATTRIBUTE_H__
#define __EXCELLON_COMMAND_ATTRIBUTE_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayChars.h"
#include "ExcellonCommand.h"


//A Gerber X2 attribute written as a comment, for example: ; #@! TA.AperFunction,Plated,PTH,ViaDrill
class CExcellonCommandAttribute : public CExcellonCommand
{
protected:
	CChars		mszName;
	CArrayChars	maszValues;

public:
	bool	Init(EExcellonCommandEnum eType, const char* szName, size uiLength);  //False if there's no memory for the name.
	void	Kill(void);

	bool	AddValue(const char* szValue, size uiLength);  //False if there's no memory for it.

	char*	NameText(void);
	size	NumValues(void) const;
	char*	ValueText(size uiIndex);
};


#endif // __EXCELLON_COMMAND_ATTRIBUTE_H__

