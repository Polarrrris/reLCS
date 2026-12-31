// Files and streams of the renderer library (0x2da938-0x2daf28). The files are read through a buffer of 32 kB
#include "rsllib.h"
#include "cdfile.h"
#include "basestring.h"

base::cStringT<char> gCurrentDirectory; // 3d9a90

struct RslFile { // name ours, size 0x14
	cUmdFile *file;
	int32 position;
	int32 bufferPosition; // -1: nothing in the buffer
	int32 bufferLength;
	uint8 *buffer;
};
enum { RSLFILE_BUFFERSIZE = 32768 };

void *
RslfOpen(const char *name, const char *mode)
{
	base::cStringT<char> path;
	{
		base::cStringT<char> *directory = &gCurrentDirectory;
		uint32 length = strlen(name);
		base::cStringT<char> full(directory->m_data, directory->m_length, name, length);
		path.SetImpl(full.m_data, full.m_length);
	}
	cUmdFile *umdFile = UmdOpen(path.m_data);
	if (umdFile) {
		RslFile *file = new RslFile;
		file->file = umdFile;
		file->bufferPosition = -1;
		file->position = 0;
		file->buffer = nil;
		return file;
	}
	return nil;
}

int32
RslfClose(void *f)
{
	RslFile *file = (RslFile *)f;
	UmdClose(file->file);
	delete[] file->buffer;
	delete file;
	return true;
}

uint32
RslfRead(void *buf, uint32 size, uint32 count, void *f) // 2daa90
{
	RslFile *file = (RslFile *)f;
	uint32 bytes = count * size;
	uint32 done = 0;
	while (done < bytes) {
		if ((file->position & ~(RSLFILE_BUFFERSIZE - 1)) != file->bufferPosition) {
			if (file->buffer == nil)
				file->buffer = new uint8[RSLFILE_BUFFERSIZE];
			file->bufferPosition = file->position & ~(RSLFILE_BUFFERSIZE - 1);
			UmdSeek(file->file, file->bufferPosition, 0);
			int32 left = UmdLength(file->file) - file->bufferPosition;
			file->bufferLength =
				UmdRead(file->file, file->buffer, RSLFILE_BUFFERSIZE < left ? RSLFILE_BUFFERSIZE : left);
		}
		int32 offset = file->position - file->bufferPosition;
		int32 available = file->bufferLength - offset;
		if (available == 0)
			break;
		int32 length = bytes - done;
		if (available < length)
			length = available;
		memcpy((uint8 *)buf + done, file->buffer + offset, length);
		done += length;
		file->position += length;
	}
	return done;
}

int32
RslfSeek(void *f, long offset, int32 origin)
{
	RslFile *file = (RslFile *)f;
	if (origin == 0)
		file->position = offset;
	else if (origin == 1)
		file->position += offset;
	else if (origin == 2)
		file->position = UmdLength(file->file) - offset;
	int32 size = UmdLength(file->file);
	int32 position = file->position;
	int32 result = 0;
	if (position >= 0)
		result = size < position ? size : position;
	return file->position = result;
}

extern "C" void
SkySetDirectory(const char *directory)
{
	gCurrentDirectory.SetImpl(directory, directory ? strlen(directory) : 0);
}

void
SkyRegisterFileOnCd(const char *name)
{
}

RslStream *
RslStreamOpen(RslStreamType streamType, RslStreamAccessType access, const void *data)
{
	int32 type = streamType;
	if (type == rslSTREAMFILENAME) {
		char mode[8];
		char *p = mode;
		if (access & 1)
			*p++ = 'r';
		if (access & 2)
			*p++ = 'w';
		p[0] = 'b';
		p[1] = '\0';
		void *file = RslfOpen((const char *)data, mode);
		if (file == nil)
			return nil;
		data = file;
		type = rslSTREAMFILE;
	}
	if (type == rslSTREAMFILE) {
		RslStream *stream = new RslStream;
		stream->type = type;
		stream->access = access;
		stream->file = (void *)data;
		return stream;
	}
	if (type == rslSTREAMMEMORY) {
		RslStream *stream = new RslStream;
		stream->type = type;
		stream->access = access;
		stream->memory = ((const RslMemory *)data)->start;
		stream->size = ((const RslMemory *)data)->length;
		stream->position = 0;
		return stream;
	}
	return nil;
}

bool
RslStreamClose(RslStream *stream, void *data)
{
	if (stream) {
		int32 type = stream->type;
		if (type == rslSTREAMFILE)
			RslfClose(stream->file);
		if (type != rslSTREAMFILE &&
			type != rslSTREAMMEMORY) //! FAKE: the type is tested for rslSTREAMFILE a second time
			return false;
		delete stream;
	}
	return true;
}

RslStream *
RslStreamSkip(RslStream *stream, uint32 offset)
{
	if (stream->type == rslSTREAMFILE) {
		RslfSeek(stream->file, offset, 1);
		return stream;
	}
	if (stream->type == rslSTREAMMEMORY) {
		uint32 left = stream->size - stream->position;
		if (left < offset)
			offset = left;
		stream->position += offset;
		return stream;
	}
	return nil;
}

uint32
RslStreamRead(RslStream *stream, void *buf, uint32 length)
{
	if (stream->type == rslSTREAMFILE)
		return RslfRead(buf, 1, length, stream->file);
	if (stream->type == rslSTREAMMEMORY) {
		uint32 left = stream->size - stream->position;
		if (left < length)
			length = left;
		memcpy(buf, stream->memory + stream->position, length);
		stream->position += length;
		return length;
	}
	return 0;
}
