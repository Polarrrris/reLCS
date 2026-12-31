// Film player: the demultiplexer hands over the parts of the stream, they are copied out of the ring for the file
// (0x174c88-0x174fe0). Names ours
#include "movie.h"

static int32 CopyRingToRing(uint8 *dest1, int32 destSize1, uint8 *dest2, int32 destSize2, uint8 *source1,
	int32 sourceSize1, uint8 *source2, int32 sourceSize2);

int32
VideoCallback(sMpeg *mp, sMpegCallbackData *data, void *arg) // 0x174c88
{
	sReadBuffer *buffer = (sReadBuffer *)arg;
	uint8 *source = data->str.data;
	uint32 length = data->str.length;
	uint8 *dest1, *dest2;
	int32 size1, size2;
	int32 first = MIN(uint32(buffer->m_data + buffer->m_size - source), length);
	int32 second = length - first;
	VideoDecoderBeginPut(&gMovie->m_video, &dest1, &size1, &dest2, &size2);
	int32 count = CopyRingToRing(
		(uint8 *)UNCACHED(dest1), size1, (uint8 *)UNCACHED(dest2), size2, source, first, buffer->m_data, second);
	if (count > 0) {
		if (!VideoDecoderPutTimeStamp(&gMovie->m_video, data->str.pts, data->str.dts, dest1, count))
			MovieError("pts buffer overflow\n");
	}
	VideoDecoderEndPut(&gMovie->m_video, count);
	return count > 0;
}

int32
AudioCallback(sMpeg *mp, sMpegCallbackData *data, void *arg) // 0x174dc8
{
	sReadBuffer *buffer = (sReadBuffer *)arg;
	uint8 *dest1, *dest2;
	int32 size1, size2;
	uint8 *source = data->str.data + 4; // after the number of the substream
	int32 length = data->str.length - 4;
	if (source >= buffer->m_data + buffer->m_size)
		source -= buffer->m_size;
	int32 first = MIN(buffer->m_data + buffer->m_size - source, length);
	int32 second = length - first;
	AudioDecoderBeginPut(&gMovie->m_audio, &dest1, &size1, &dest2, &size2);
	int32 count = CopyRingToRing(dest1, size1, dest2, size2, source, first, buffer->m_data, second);
	AudioDecoderEndPut(&gMovie->m_audio, count);
	return count > 0;
}

// Copies all or nothing; both sides can consist of two pieces
// 0x174eb0
static int32
CopyRingToRing(uint8 *dest1, int32 destSize1, uint8 *dest2, int32 destSize2, uint8 *source1, int32 sourceSize1,
	uint8 *source2, int32 sourceSize2)
{
	if (destSize1 + destSize2 < sourceSize1 + sourceSize2)
		return 0;
	if (sourceSize1 >= destSize1) {
		memcpy(dest1, source1, destSize1);
		memcpy(dest2, source1 + destSize1, sourceSize1 - destSize1);
		memcpy(dest2 + sourceSize1 - destSize1, source2, sourceSize2);
	} else if (sourceSize2 >= destSize1 - sourceSize1) {
		memcpy(dest1, source1, sourceSize1);
		memcpy(dest1 + sourceSize1, source2, destSize1 - sourceSize1);
		memcpy(dest2, source2 + destSize1 - sourceSize1, sourceSize2 - (destSize1 - sourceSize1));
	} else {
		memcpy(dest1, source1, sourceSize1);
		memcpy(dest1 + sourceSize1, source2, sourceSize2);
	}
	return sourceSize1 + sourceSize2;
}
