#ifndef __GERBER_COMMAND_APERTURE_DEFINE_H__
#define __GERBER_COMMAND_APERTURE_DEFINE_H__
#include "BaseLib/Chars.h"
#include "GerberNumbers.h"
#include "GerberCommand.h"


class CNumber;


class CGerberCommandApertureDefine : public CGerberCommand
{
protected:
	uint32				muiDCode;
	CChars				mszTemplate;
	CArrayGerberNumber	macParameters;

public:
	bool		Init(uint32 uiDCode, size iTemplateLength);  //False if there's no memory for the template's name.
	void		Kill(void);

	bool		IsApertureDefine(void) const;

	uint32		GetDCode(void) const;
	void		SetDCode(uint32 uiDCode);
	char*		TemplateText(void);
	void		SetTemplate(const char* szTemplate);

	CNumber*	AddParameter(CNumber* pcParameter);
	size		NumParameters(void) const;
	CNumber*	GetParameter(size uiIndex);
};


#endif // __GERBER_COMMAND_APERTURE_DEFINE_H__

