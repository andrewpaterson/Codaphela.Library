#ifndef __KILLABLE_H__
#define __KILLABLE_H__


class CChars;
//The interface of an object that can be killed without knowing its class.
//Design page: Docs/libraries/baselib/types.md
class CKillable
{
public:
	virtual void	Kill(void) =0;
	virtual void	Print(CChars* psz);  //Killable includes Print because having a separate CPrintable changes the size of pointers to inheriting objects.
};


#endif // __KILLABLE_H__

