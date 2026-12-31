// Work on a memory card in small steps, one call of UpdateMemoryCardQueue per frame (0x211480-0x212604). Nothing in the
// released game calls it and nothing sets a command, CMemoryCard does all the work; all names are ours
#include "illegalcopy.h"
#include "types.h"
#include "libmc.h"

enum eCardCommand {
	CARD_IDLE, // asks for the state of the card
	CARD_WAIT_INFO, // before a command: is there a card of the PS2?
	CARD_FORMAT,
	CARD_FIND_DIRECTORY,
	CARD_MAKE_DIRECTORY,
	CARD_COUNT_FILES,
	CARD_LIST_DIRECTORIES,
	CARD_DIRECTORY_SIZE,
	CARD_FIND_FILE,
	CARD_DELETE_FILE,
	CARD_READ_FILE,
	CARD_WRITE_FILE,
	NUM_CARD_COMMANDS
};

struct sCardInfo {
	int32 m_type, m_free, m_format;
};
struct sCardResult {
	int32 m_succeeded, m_step, m_result;
};

struct sCardRequest {
	int32 m_port, m_slot; // 0x00
	sceMcTblGetDir *m_directories; // 0x08: CARD_LIST_DIRECTORIES
	sceMcTblGetDir *m_entry; // 0x0C: CARD_FIND_FILE
	int32 unk_10;
	int32 *m_exists; // 0x14
	int32 *m_directorySize; // 0x18: in KB
	int32 unk_1C;
	int32 *m_numFiles; // 0x20
	void *m_buffer; // 0x24
	int32 *m_fileSize; // 0x28
	int32 m_firstDirectory; // 0x2C
	int32 m_maxDirectories; // 0x30
	int32 *m_numDirectories; // 0x34
	int32 m_size; // 0x38: of the buffer
	char m_directory[32]; // 0x3C
	char m_file[32]; // 0x5C
	char m_listName[32]; // 0x7C: beginning of the names to list
};

enum { NUM_DIRECTORIES = 16, NUM_FILES = 20 };

int32 unk_3D5630 = 0; // not used
int32 gCardCommand = CARD_IDLE; // 0x3D5634
int32 gLastCardCommand = CARD_IDLE; // 0x3D5638
int32 gNextCardCommand = -1; // 0x3D563C
int32 gCardStep = 0; // 0x3D5640
sCardInfo gCardInfo = { -1, -1, -1 }; // 0x3925F8
int32 gCardError = 0; // 0x3D5644
int32 gCardFile = -1; // 0x3D5648
extern const sCardRequest gNoCardRequest = { -1, -1 }; // 0x3B83E0
sCardResult gCardResults[NUM_CARD_COMMANDS]; // 0x42B5C0
char gCardRegion[8]; // 0x3D98B8
char gCardProduct[16]; // 0x42B650
sCardRequest gCardRequest; // 0x42B660
sceMcTblGetDir gCardDirectories[NUM_DIRECTORIES]; // 0x42B700
sceMcTblGetDir gCardFiles[NUM_FILES]; // 0x42BB00

void
ResetMemoryCardQueue()
{
	gLastCardCommand = gCardCommand;
	gNextCardCommand = -1;
	gCardCommand = CARD_IDLE;
	gCardStep = 0;
	gCardRequest = gNoCardRequest;
}

static void
FinishCommand(int32 succeeded, int32 result)
{
	gCardResults[gCardCommand].m_succeeded = succeeded;
	gCardResults[gCardCommand].m_step = gCardStep;
	gCardResults[gCardCommand].m_result = result;
	ResetMemoryCardQueue();
}

// The functions of the commands get what sceMcSync has returned: status 1 is that the last call has ended

static void
FormatCard(int32 function, int32 result, int32 status)
{
	switch (gCardStep) {
	case 0: {
		int32 error = sceMcFormat(gCardRequest.m_port, gCardRequest.m_slot);
		if (error < 0) {
			gCardError = error;
			FinishCommand(false, error);
		} else
			gCardStep++;
		break;
	}
	case 1:
		if (status == 1) {
			if (result < 0) {
				gCardError = result;
				FinishCommand(false, result);
			} else
				FinishCommand(true, 0);
		}
		break;
	}
}

static bool
CountFiles(int32 function, int32 result, int32 status)
{
	char path[64];

	switch (gCardStep) {
	case 0:
		*gCardRequest.m_numFiles = 0;
		sprintf(path, "/%s%s%s/*", gCardRegion, gCardProduct, gCardRequest.m_directory);
		gCardError = sceMcGetDir(gCardRequest.m_port, gCardRequest.m_slot, path, 0, NUM_FILES, gCardFiles);
		gCardStep++;
		break;
	case 1:
		if (status == 1) {
			if (result < 0) {
				gCardError = result;
				FinishCommand(false, result);
				return false;
			}
			*gCardRequest.m_numFiles += result;
			*gCardRequest.m_numFiles -= 2; // . and ..
			FinishCommand(true, 0);
		}
		break;
	}
	return true;
}

static void
MakeDirectory(int32 function, int32 result, int32 status)
{
	char path[64];

	switch (gCardStep) {
	case 0:
		if (gCardInfo.m_free < 2) {
			FinishCommand(false, sceMcResFullDevice);
			break;
		}
		sprintf(path, "/%s%s%s", gCardRegion, gCardProduct, gCardRequest.m_directory);
		sceMcMkdir(gCardRequest.m_port, gCardRequest.m_slot, path);
		gCardStep++;
		break;
	case 1:
		if (status == 1) {
			if (result < 0) {
				gCardError = result;
				FinishCommand(false, result);
			} else
				FinishCommand(true, 0);
		}
		break;
	}
}

static void
FindDirectory(int32 function, int32 result, int32 status)
{
	char path[64];

	switch (gCardStep) {
	case 0: {
		sprintf(path, "/%s%s%s", gCardRegion, gCardProduct, gCardRequest.m_directory);
		int32 error = sceMcGetDir(gCardRequest.m_port, gCardRequest.m_slot, path, 0, 1, gCardDirectories);
		if (error < 0) {
			gCardError = error;
			FinishCommand(false, error);
		} else
			gCardStep++;
		break;
	}
	case 1:
		if (status == 1) {
			if (result > 0)
				*gCardRequest.m_exists = true;
			else
				*gCardRequest.m_exists = false;
			FinishCommand(true, 0);
		}
		break;
	}
}

static void
GetDirectorySize(int32 function, int32 result, int32 status)
{
	char path[64];
	int32 size = 0;

	switch (gCardStep) {
	case 0: {
		sprintf(path, "/%s%s%s/*", gCardRegion, gCardProduct, gCardRequest.m_directory);
		int32 error = sceMcGetDir(gCardRequest.m_port, gCardRequest.m_slot, path, 0, NUM_FILES, gCardFiles);
		if (error < 0) {
			gCardError = error;
			FinishCommand(false, error);
		} else
			gCardStep++;
		break;
	}
	case 1:
		if (status == 1) {
			if (result >= 0) {
				if (result - 2 > NUM_FILES - 2) {
					FinishCommand(false, gCardError);
					break;
				}
				for (int32 i = 0; i < result; i++)
					size += (gCardFiles[i].FileSizeByte + 1023) / 1024;
				size += (result - 1) / 2; // 1 KB has two entries of a directory
				size += 2;
				*gCardRequest.m_directorySize = size;
			} else {
				*gCardRequest.m_directorySize = -1;
				gCardError = result;
			}
			FinishCommand(true, 0);
		}
		break;
	}
}

static void
ListDirectories(int32 function, int32 result, int32 status)
{
	static int32 numToRead = 0; // 0x3D5658
	static int32 numRead = 0; // 0x3D565C
	static int32 continueDirectory = 0; // 0x3D5660
	char path[64];

	sprintf(path, "/%s%s%s*", gCardRegion, gCardProduct, gCardRequest.m_listName);
	switch (gCardStep) {
	case 0:
		numToRead = gCardRequest.m_firstDirectory;
		numRead = 0;
		if (numToRead == 0) {
			gCardStep = 2;
			continueDirectory = 0;
		} else {
			// read as many as have to be left out
			continueDirectory = 1;
			if (numToRead > NUM_DIRECTORIES)
				numToRead = NUM_DIRECTORIES;
			int32 error = sceMcGetDir(gCardRequest.m_port, gCardRequest.m_slot, path, 0, numToRead, gCardDirectories);
			if (error < 0) {
				gCardError = error;
				FinishCommand(false, error);
			} else
				gCardStep = 1;
		}
		break;
	case 1:
		if (status == 1) {
			if (result < 0) {
				gCardError = result;
				FinishCommand(false, result);
			} else if (result < numToRead) {
				*gCardRequest.m_numDirectories = 0;
				FinishCommand(true, 0);
			} else {
				numRead += result;
				numToRead = gCardRequest.m_firstDirectory - numRead;
				if (numToRead == 0)
					gCardStep = 2;
				else {
					if (numToRead > NUM_DIRECTORIES)
						numToRead = NUM_DIRECTORIES;
					sceMcGetDir(gCardRequest.m_port, gCardRequest.m_slot, path, 1, numToRead, gCardDirectories);
				}
			}
		}
		break;
	case 2: {
		int32 error = sceMcGetDir(gCardRequest.m_port, gCardRequest.m_slot, path, continueDirectory,
			gCardRequest.m_maxDirectories, gCardRequest.m_directories);
		if (error < 0) {
			gCardError = error;
			FinishCommand(false, error);
		} else
			gCardStep = 3;
		break;
	}
	case 3:
		if (status == 1) {
			if (result < 0) {
				gCardError = result;
				FinishCommand(false, result);
			} else {
				*gCardRequest.m_numDirectories = result;
				FinishCommand(true, 0);
			}
		}
		break;
	}
}

static void
FindFile(int32 function, int32 result, int32 status)
{
	char path[64];
	bool found = false;

	switch (gCardStep) {
	case 0: {
		if (gCardRequest.m_fileSize)
			*gCardRequest.m_fileSize = 0;
		sprintf(path, "/%s%s%s/*", gCardRegion, gCardProduct, gCardRequest.m_directory);
		int32 error = sceMcGetDir(gCardRequest.m_port, gCardRequest.m_slot, path, 0, NUM_FILES, gCardFiles);
		if (error < 0) {
			gCardError = error;
			FinishCommand(false, error);
		} else
			gCardStep++;
		break;
	}
	case 1:
		if (status == 1) {
			if (result < 0) {
				gCardError = result;
				FinishCommand(false, result);
				break;
			}
			if (result - 2 > NUM_FILES - 2) {
				FinishCommand(false, gCardError);
				break;
			}
			for (int32 i = 0; i < result && !found; i++) {
				found = strcmp(gCardRequest.m_file, (char *)gCardFiles[i].EntryName) == 0;
				if (found) {
					if (gCardRequest.m_fileSize)
						*gCardRequest.m_fileSize = gCardFiles[i].FileSizeByte;
					if (gCardRequest.m_entry)
						*gCardRequest.m_entry = gCardFiles[i];
				}
			}
			if (!found && gCardRequest.m_fileSize)
				*gCardRequest.m_fileSize = -1;
			FinishCommand(true, 0);
		}
		break;
	}
}

//! MAYBE: a helper of ours, whether the original had one is not known
static inline void
GetDirectoryPath(char *path, const sCardRequest &request)
{
	sprintf(path, "/%s%s%s", gCardRegion, gCardProduct, request.m_directory);
}

static void
WriteFile(int32 function, int32 result, int32 status)
{
	char path[64];
	int32 error;

	switch (gCardStep) {
	case 0:
		if (strlen(gCardRequest.m_directory) >= 10 || strlen(gCardRequest.m_file) > 32) {
			FinishCommand(false, gCardError);
			break;
		}
		GetDirectoryPath(path, gCardRequest);
		error = sceMcGetDir(gCardRequest.m_port, gCardRequest.m_slot, path, 0, 1, gCardDirectories);
		if (error < 0) {
			gCardError = error;
			FinishCommand(false, error);
		} else
			gCardStep = 1;
		break;
	case 1:
		if (status == 1) {
			if (result < 0) {
				gCardError = result;
				FinishCommand(false, result);
			} else if (result > 0) {
				sprintf(path, "/%s%s%s/*", gCardRegion, gCardProduct, gCardRequest.m_directory);
				error = sceMcGetDir(gCardRequest.m_port, gCardRequest.m_slot, path, 0, NUM_FILES, gCardFiles);
				if (error < 0) {
					gCardError = error;
					FinishCommand(false, error);
				} else
					gCardStep = 2;
			} else {
				gCardError = sceMcResNoEntry;
				FinishCommand(false, sceMcResNoEntry);
			}
		}
		break;
	case 2:
		if (status == 1) {
			if (result < 0) {
				gCardError = result;
				FinishCommand(false, result);
				break;
			}
			if (result - 2 > NUM_FILES - 2) {
				sprintf(path, "/%s%s%s/*", gCardRegion, gCardProduct, gCardRequest.m_directory);
				FinishCommand(false, gCardError);
				break;
			}
			sprintf(path, "/%s%s%s", gCardRegion, gCardProduct, gCardRequest.m_directory);
			error = sceMcChdir(gCardRequest.m_port, gCardRequest.m_slot, path, nil);
			if (error < 0) {
				gCardError = error;
				FinishCommand(false, error);
				break;
			}
			sceMcSync(0, nil, &gCardError);
			if (gCardError < 0) {
				FinishCommand(false, gCardError);
				break;
			}
			error = sceMcOpen(gCardRequest.m_port, gCardRequest.m_slot, gCardRequest.m_file, 0x202); // create and write
			if (error < 0) {
				gCardError = error;
				FinishCommand(false, error);
			} else
				gCardStep = 3;
		}
		break;
	case 3:
		if (status == 1) {
			if (result < 0) {
				gCardError = result;
				FinishCommand(false, result);
				break;
			}
			gCardFile = result;
			error = sceMcWrite(result, gCardRequest.m_buffer, gCardRequest.m_size);
			if (error < 0) {
				gCardError = error;
				FinishCommand(false, error);
			} else
				gCardStep = 4;
		}
		break;
	case 4:
		if (status == 1) {
			if (result < 0) {
				gCardError = result;
				FinishCommand(false, result);
			} else {
				sceMcClose(gCardFile);
				gCardStep = 5;
			}
		}
		break;
	case 5:
		if (status == 1) {
			if (result < 0) {
				gCardError = result;
				FinishCommand(false, result);
			} else {
				gCardFile = -1;
				FinishCommand(true, 0);
			}
		}
		break;
	}
}

static void
ReadFile(int32 function, int32 result, int32 status)
{
	char path[64];
	int32 error;

	switch (gCardStep) {
	case 0:
		sprintf(path, "/%s%s%s", gCardRegion, gCardProduct, gCardRequest.m_directory);
		error = sceMcChdir(gCardRequest.m_port, gCardRequest.m_slot, path, nil);
		sceMcSync(0, nil, &gCardError);
		if (error < 0 || gCardError != 0) {
			FinishCommand(false, gCardError);
			break;
		}
		error = sceMcOpen(gCardRequest.m_port, gCardRequest.m_slot, gCardRequest.m_file, 1); // read
		sceMcSync(0, nil, &gCardFile);
		if (error < 0 || gCardFile < 0) {
			gCardError = gCardFile;
			FinishCommand(false, gCardError);
			break;
		}
		error = sceMcRead(gCardFile, gCardRequest.m_buffer, gCardRequest.m_size);
		if (error < 0) {
			gCardError = gCardFile;
			FinishCommand(false, gCardError);
			break;
		}
		gCardStep++;
		break;
	case 1:
		sceMcSync(0, nil, &gCardError);
		if (gCardError < 0) {
			FinishCommand(false, gCardError);
			break;
		}
		sceMcClose(gCardFile);
		sceMcSync(0, nil, &gCardError);
		gCardFile = -1;
		FinishCommand(true, 0);
		break;
	}
}

static void
DeleteFile(int32 function, int32 result, int32 status)
{
	char path[64];

	switch (gCardStep) {
	case 0: {
		sprintf(path, "/%s%s%s/%s", gCardRegion, gCardProduct, gCardRequest.m_directory, gCardRequest.m_file);
		int32 error = sceMcDelete(gCardRequest.m_port, gCardRequest.m_slot, path);
		if (error < 0) {
			gCardError = error;
			FinishCommand(false, error);
		} else
			gCardStep++;
		break;
	}
	case 1:
		if (status == 1) {
			if (result < 0) {
				gCardError = result;
				FinishCommand(false, result);
			} else
				FinishCommand(true, 0);
		}
		break;
	}
}

// Returns the command that is worked on, -1 without a card for the PS2
int32
UpdateMemoryCardQueue(int32 port, int32 slot, sCardInfo *info)
{
	int32 function = -1;
	int32 result = -1;
	int32 status = sceMcSync(1, &function, &result);
	if (status == 1)
		gCardError = result;
	switch (gCardCommand) {
	case CARD_WAIT_INFO:
		if (status == -1) {
			if (gCardInfo.m_type != sceMcTypePS2) {
				ResetMemoryCardQueue();
				return -1;
			}
			gCardCommand = gNextCardCommand;
			gNextCardCommand = -1;
		}
		break;
	case CARD_IDLE:
		if (gNextCardCommand == -1)
			sceMcGetInfo(port, slot, &gCardInfo.m_type, &gCardInfo.m_free, &gCardInfo.m_format);
		break;
	case CARD_FORMAT: FormatCard(function, result, status); break;
	case CARD_COUNT_FILES: CountFiles(function, result, status); break;
	case CARD_MAKE_DIRECTORY: MakeDirectory(function, result, status); break;
	case CARD_FIND_DIRECTORY: FindDirectory(function, result, status); break;
	case CARD_LIST_DIRECTORIES: ListDirectories(function, result, status); break;
	case CARD_DIRECTORY_SIZE: GetDirectorySize(function, result, status); break;
	case CARD_FIND_FILE: FindFile(function, result, status); break;
	case CARD_DELETE_FILE: DeleteFile(function, result, status); break;
	case CARD_READ_FILE: ReadFile(function, result, status); break;
	case CARD_WRITE_FILE: WriteFile(function, result, status); break;
	}
	if (info)
		*info = gCardInfo;
	return gCardCommand;
}
