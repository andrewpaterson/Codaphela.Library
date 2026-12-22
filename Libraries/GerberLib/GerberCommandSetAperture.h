#ifndef __GERBER_COMMAND_SET_APERTURE_H__
#define __GERBER_COMMAND_SET_APERTURE_H__
#include "BaseLib/PrimitiveTypes.h"
#include "GerberCommand.h"


class CGerberCommandSetAperture : public CGerberCommand
{
protected:
	uint32	muiDCode;

public:
	void	Init(uint32 uiDCode);
	void	Kill(void);

	bool	IsSetAperture(void) const;

	uint32	GetDCode(void) const;
	void	SetDCode(uint32 uiDCode);
};


#endif // __GERBER_COMMAND_SET_APERTURE_H__

