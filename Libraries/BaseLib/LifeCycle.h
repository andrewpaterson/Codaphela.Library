#ifndef __LIFE_CYCLE_H__
#define __LIFE_CYCLE_H__
#include "IntegerHelper.h"
#include "ConstructorCall.h"
#include "Killable.h"


#define LIFE_CYCLE_FLAG_KILL 0x01
#define LIFE_CYCLE_FLAG_FREE 0x02
#define LIFE_CYCLE_FLAG_MASK 0x000000FF

#define LIFE_CYCLE_INITIALISED 0xB6A45B00
#define LIFE_CYCLE_KILLED      0x5D59B400

//Ends an object given to its holder: kills it and frees it as it was told to.
//Design page: Docs/libraries/baselib/types.md
template <class M>
class CLife
{
protected:
	M**		mppcLifeCycleObject;
	uint32	muiFlags;

public:

	void	_Init(void);
	void	Init(M** ppcLifeCycleObject, bool bMustFree, bool bMustKill);
	void	Kill(void);

	bool	MustKill(void);
	bool	MustFree(void);

	bool	IsInitialised(void) const;
	bool	HasLifeCycleObject(void) const;
	bool	IsKilled(void) const;
};


//An object handed over with whether the one given it must kill and free it.
//Design page: Docs/libraries/baselib/types.md
template <class M>
class CLifeInit
{
protected:
	M*		mpcLifeCycleObject;
	uint8	muiFlags;

public:
	void	Init(M* pcLifeCycleObject, bool bMustFree = true, bool bMustKill = true);
	void	Null(void);

	void	ConfigureLife(CLife<M>* pcLife, M** ppcLifeCycleObject);

	void	Kill(void);

	M*		GetLife(void) const;
	bool	MustKill(void);
	bool	MustFree(void);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template <class M>
void CLife<M>::_Init(void)
{
	mppcLifeCycleObject = NULL;
	muiFlags = 0;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template <class M>
void CLife<M>::Init(M** ppcLifeCycleObject, bool bMustFree, bool bMustKill)
{
	mppcLifeCycleObject = ppcLifeCycleObject;
	muiFlags = LIFE_CYCLE_INITIALISED;
	SetFlagInt(&muiFlags, LIFE_CYCLE_FLAG_FREE, bMustFree);
	SetFlagInt(&muiFlags, LIFE_CYCLE_FLAG_KILL, bMustKill);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template <class SpecificClass, class SuperClass, typename ... Args>
CLifeInit<SuperClass> LifeAlloc(Args&& ... args)
{
	CLifeInit<SuperClass>	cLife;
	SpecificClass*			pcLife;

	pcLife = NewMalloc<SpecificClass>();
	pcLife->Init(args...);
	cLife.Init(pcLife, true, true);
	return cLife;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template <class SuperClass>
CLifeInit<SuperClass> LifeLocal(SuperClass* pcLifeCycleObject)
{
	CLifeInit<SuperClass>	cLife;

	cLife.Init(pcLifeCycleObject, false, false);
	return cLife;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template <class SuperClass>
CLifeInit<SuperClass> LifeNull(void)
{
	CLifeInit<SuperClass>	cLife;
	cLife.Null();
	return cLife;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template <class M>
void CLifeInit<M>::Init(M* pcLifeCycleObject, bool bMustFree, bool bMustKill)
{
	mpcLifeCycleObject = pcLifeCycleObject;
	muiFlags = 0;
	SetFlagByte(&muiFlags, LIFE_CYCLE_FLAG_FREE, bMustFree);
	SetFlagByte(&muiFlags, LIFE_CYCLE_FLAG_KILL, bMustKill);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template <class M>
void CLifeInit<M>::Null(void)
{
	Init(NULL, false, false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template <class M>
void CLifeInit<M>::ConfigureLife(CLife<M>* pcLife, M** ppcLifeCycleObject)
{
	bool	bMustFree;
	bool	bMustKill;

	bMustFree = MustFree();
	bMustKill = MustKill();
	pcLife->Init(ppcLifeCycleObject, bMustFree, bMustKill);
	if (ppcLifeCycleObject)
	{
		*ppcLifeCycleObject = mpcLifeCycleObject;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Ends the object itself, for one that no receiver is given: as the
// receiver's CLife would, and nothing if it isn't to be killed or freed.
//
//////////////////////////////////////////////////////////////////////////
template <class M>
void CLifeInit<M>::Kill(void)
{
	CLife<M>	cLife;
	M*			pcObject;

	ConfigureLife(&cLife, &pcObject);
	cLife.Kill();
	Null();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template <class M>
M* CLifeInit<M>::GetLife(void) const
{
	return mpcLifeCycleObject;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template <class M>
bool CLifeInit<M>::MustKill(void)
{
	return FixBool(muiFlags & LIFE_CYCLE_FLAG_KILL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template <class M>
bool CLifeInit<M>::MustFree(void)
{
	return FixBool(muiFlags & LIFE_CYCLE_FLAG_FREE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template <class M>
void CLife<M>::Kill(void)
{
	CKillable*	pcKillable;

	if (mppcLifeCycleObject)
	{
		pcKillable = *mppcLifeCycleObject;
		if (pcKillable)
		{
			if (MustKill())
			{
				pcKillable->Kill();
			}
			if (MustFree())
			{
				free(*mppcLifeCycleObject);
			}
			*mppcLifeCycleObject = NULL;
		}
		mppcLifeCycleObject = NULL;
		muiFlags = (muiFlags & LIFE_CYCLE_FLAG_MASK) | LIFE_CYCLE_KILLED;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template <class M>
bool CLife<M>::MustKill(void)
{
	return FixBool(muiFlags & LIFE_CYCLE_FLAG_KILL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template <class M>
bool CLife<M>::MustFree(void)
{
	return FixBool(muiFlags & LIFE_CYCLE_FLAG_FREE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template <class M>
bool CLife<M>::IsInitialised(void) const
{
	return (muiFlags & ~0x000000FF) == LIFE_CYCLE_INITIALISED;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template <class M>
bool CLife<M>::HasLifeCycleObject(void) const
{
	if (mppcLifeCycleObject != NULL)
	{
		return *mppcLifeCycleObject != NULL;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template <class M>
bool CLife<M>::IsKilled(void) const
{
	return (muiFlags & ~0x000000FF) == LIFE_CYCLE_KILLED;
}


#endif // __LIFE_CYCLE_H__

