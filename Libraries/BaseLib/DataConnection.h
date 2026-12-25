#ifndef __DATA_CONNECTION_H__
#define __DATA_CONNECTION_H__
#include "DataReader.h"


//What a connection has been given since its last commit, as CObjects tells it (CDataConnection::SetWorldState).
enum EWorldState
{
	WS_Whole,		//Every change made so far, or the user hasn't said: it may be committed.
	WS_Partial,		//Some of the changes, saved as objects were freed or destroyed.  The rest are still in memory.
	WS_Discarded,	//Some of the changes, and the rest will never come.
};


//How far the commit that StartCommit started is (CDataConnection::CommitProgress).
enum ECommitProgress
{
	CP_None,		//Whatever was started is durable.
	CP_UnderWay,	//It is still being written.
	CP_Failed,		//It wasn't made, and nor can any after it be.
};


//Reading and writing objects by index or name.
class CDataConnection : public CDataReader
{
public:
	virtual bool	Add(OIndex oi, void* pvData, lsize uiDataSize) =0;
	virtual bool	Add(OIndex oi, const char* szName, void* pvData, lsize uiDataSize) =0;
	virtual bool	Add(OIndex oi, CChars* pszName, void* pvData, lsize uiDataSize) =0;

	virtual bool	Set(OIndex oi, void* pvData) =0;
	virtual bool	Set(OIndex oi, void* pvData, lsize uiDataSize) =0;
	virtual bool	Set(const char* szName, void* pvData) =0;
	virtual bool	Set(const char* szName, void* pvData, lsize uiDataSize) =0;
	virtual bool	Set(CChars* pszName, void* pvData) =0;
	virtual bool	Set(CChars* pszName, void* pvData, lsize uiDataSize) =0;

	virtual bool	Put(OIndex oi, void* pvData, lsize uiDataSize) =0;
	virtual bool	Put(OIndex oi, const char* szName, void* pvData, lsize uiDataSize) =0;
	virtual bool	Put(OIndex oi, CChars* pszName, void* pvData, lsize uiDataSize) =0;

	virtual bool	Remove(OIndex oi) =0;
	virtual bool	Remove(const char* szName) =0;
	virtual bool	Remove(CChars* pszName) =0;

	virtual bool	Flush(void) =0;
	virtual bool	Flush(bool bClearCache) =0;

	//Commits what has been written so far, as far as the connection commits, and goes on taking writes.
	virtual bool	CommitSoFar(void) =0;

	//The same, but a connection that can writes it on another thread while this goes on.
	virtual bool			StartCommit(void) { return CommitSoFar(); }
	virtual ECommitProgress	CommitProgress(void) { return CP_None; }

	//The bytes of what waits in memory to be committed.
	virtual lsize	UncommittedBytes(void) =0;

	virtual void	SetWorldState(EWorldState) {}
};


#endif // __DATA_CONNECTION_H__

