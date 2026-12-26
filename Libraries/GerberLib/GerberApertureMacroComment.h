#ifndef __GERBER_APERTURE_MACRO_COMMENT_H__
#define __GERBER_APERTURE_MACRO_COMMENT_H__
#include "BaseLib/Chars.h"
#include "GerberApertureMacro.h"


class CGerberApertureMacroComment : public CGerberApertureMacro
{
protected:
	CChars	szComment;

public:
	bool	Init(size uiCommentLength);  //False if there's no memory for the comment.
	void	Kill(void);

	bool	IsComment(void) const;

	char*	Text(void);
};


#endif // __GERBER_APERTURE_MACRO_COMMENT_H__

