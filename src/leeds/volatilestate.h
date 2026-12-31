// Argument of the functions that are called when the volatile memory is taken or given back (cVolatileRam). The type
// name is from the symbol tables, the names of the values are ours
#pragma once
enum eVolatileCallbackState {
	VOLATILE_SUSPEND, // cVolatileRam::Lock(false)
	VOLATILE_UNK1,
	VOLATILE_UNK2, // no caller found; CFont::SuspendHandler drops the fonts
	VOLATILE_RESUME  // cVolatileRam::Lock(true)
};
