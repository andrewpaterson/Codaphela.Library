#ifndef __BEHAVIOUR_FILE_H__
#define __BEHAVIOUR_FILE_H__
#include "StandardLib/Pointer.h"


#define BEHAVIOUR_FILE_NAME	"Saved"


//Saves an object that was named BEHAVIOUR_FILE_NAME.  After it the caller lets go of every pointer it has, calls
//RestartObjects, gives gcObjects the classes' constructors and calls ReadBehaviourFile.
void		WriteBehaviourFile(CPointer pObject);
void		RestartObjects(void);
CPointer	ReadBehaviourFile(void);


#endif // __BEHAVIOUR_FILE_H__

