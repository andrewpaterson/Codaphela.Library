#ifndef __GERBER_COMMAND_ATTRIBUTE_H__
#define __GERBER_COMMAND_ATTRIBUTE_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayChars.h"
#include "GerberCommand.h"


class CGerberCommandAttribute : public CGerberCommand
{
protected:
	CChars			mszName;
	CArrayChars		mszValues;

public:
	bool	Init(EGerberCommandEnum eType, size iNameLength);  //False if there's no memory for the name.
	void	Kill(void);

	char*	AddValue(size iValueLength);  //NULL if there's no memory for it.

	char*	NameText(void);

	size	NumValues(void) const;
	char*	ValueText(size uiIndex);
};


#endif // __GERBER_COMMAND_ATTRIBUTE_H__

