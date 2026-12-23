#ifndef __SHARED_MUTEX_H__
#define __SHARED_MUTEX_H__
#include "PrimitiveTypes.h"


//Large enough to hold a Windows SRWLOCK or a Linux pthread_rwlock_t (56 bytes on x86-64).
#define SHARED_MUTEX_HANDLE_SIZE	64


//A reader/writer lock between the threads of one process.
//Design page: Docs/libraries/baselib/platform.md
class CSharedMutex
{
protected:
	alignas(8) uint8	maMutex[SHARED_MUTEX_HANDLE_SIZE];

public:
	void	Init(void);
	void	Kill(void);

	void	Lock(void);
	void	Unlock(void);
	void	LockShared(void);
	void	UnlockShared(void);
};


#endif // __SHARED_MUTEX_H__

