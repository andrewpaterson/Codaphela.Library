#ifndef __GERBER_COMMAND_COMMENT_H__
#define __GERBER_COMMAND_COMMENT_H__
#include "BaseLib/Chars.h"
#include "GerberCommand.h"


class CGerberCommandComment : public CGerberCommand
{
protected:
	CChars	szComment;

public:
	bool	Init(size iCommentLength);  //False if there's no memory for the comment.
	void	Kill(void);

	bool	IsComment(void) const;

	char*	Text(void);
};


#endif // __GERBER_COMMAND_H__


