#ifndef ACTION_DEVTOOLS_LOOSEFILES_H_
#define ACTION_DEVTOOLS_LOOSEFILES_H_

#include "../MallocFlags.h"

// settings.ini's LooseFileDir: a file in that folder named as in the disc's archives (07000015.bin, say) is loaded
// instead of the archive's copy, into the game's heap as allocType asks. NULL when the key is unset or the folder
// has no such file: the archive's copy is loaded as usual (LooseFiles.cpp).
void *LooseFiles_Load(const char *name, MallocFlags allocType, int *sizeOut);

#endif // ACTION_DEVTOOLS_LOOSEFILES_H_
