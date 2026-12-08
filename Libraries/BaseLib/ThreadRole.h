/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#ifndef __THREAD_ROLE_H__
#define __THREAD_ROLE_H__


//Which thread code runs on and which threads it waits for, for the Analyse command's ThreadRole check (HCP65-IDE's
//InspectionLib; CommonLibraries' ThreadSafetyPlan.txt step 26).  The check reads the marks from the index; they
//change nothing a compiler makes.
//
//A thread's name is declared once, at namespace scope, in a header of the program's:
//
//  THREAD_NAME(Edits);
//
//A mark names a declared thread, so a misspelt name doesn't compile.  It goes on a line of its own, followed by a
//semicolon, before a declaration in a class or a namespace, and applies to that declaration (as a "//noinspection"
//comment does).  One in a function's body, or with no declaration after it, marks nothing, and the check reports it:
//
//  THREAD_ROLE(Edits);       a thread object (a CWorkerThreadJobs, a CNativeThread): a function given to its Run or
//                            Start runs on the thread, and its Wait or Join waits for the thread.
//  THREAD_RUNS(Edits);       a function handing a job (a function pointer argument) on to the thread.
//  THREAD_WAITS(Runner);     a function waiting for the thread by other means (a condition variable).
//  THREAD_RESUMES(Runner);   a function letting a thread it waited for go on (the end of a pause): LockConsistency
//                            takes the thread as quiet between the wait and this (ThreadSafetyPlan.txt step 27).
//  THREAD_ON(Window);        a function that runs on the thread: an assertion, reported if the check works out
//                            otherwise.  One name a mark; a function on several threads has a mark for each.
//
//Each expands to a static_assert naming the thread's declaration (which compiles in a function's body too).  A
//program's main thread is Window.
#define THREAD_NAME(Name)		struct SThreadName_##Name
#define THREAD_ROLE(Name)		static_assert(sizeof(SThreadName_##Name*) != 0, "Thread role")
#define THREAD_RUNS(Name)		static_assert(sizeof(SThreadName_##Name*) != 0, "Thread runs")
#define THREAD_WAITS(Name)		static_assert(sizeof(SThreadName_##Name*) != 0, "Thread waits")
#define THREAD_RESUMES(Name)	static_assert(sizeof(SThreadName_##Name*) != 0, "Thread resumes")
#define THREAD_ON(Name)			static_assert(sizeof(SThreadName_##Name*) != 0, "Thread on")


THREAD_NAME(Window);


#endif // __THREAD_ROLE_H__

