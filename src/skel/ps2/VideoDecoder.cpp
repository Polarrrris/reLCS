// Film player: the video (0x2b68e8-0x2b7148). Names ours
#include "movie.h"

static int32 MpegCallback0(sMpeg *mp, sMpegCallbackData *data, void *arg);
static int32 CopyToStream(uint8 *dest1, int32 destSize1, uint8 *dest2, int32 destSize2, uint8 *source1,
	int32 sourceSize1, uint8 *source2, int32 sourceSize2);

// 0x2b68e8
int32
VideoDecoderCreate(sVideoDecoder *vd, uint8 *work, int32 workSize, uint8 *data, sDmaTag *tags, int32 num,
	sTimeStamp *timeStamps, int32 numTimeStamps)
{
	sceMpegCreate(&vd->m_mpeg, work, workSize);
	sceMpegAddCallback(&vd->m_mpeg, 0, MpegCallback0, nil);
	sceMpegAddCallback(&vd->m_mpeg, 1, MpegNoData, nil);
	sceMpegAddCallback(&vd->m_mpeg, 2, MpegStopDma, nil);
	sceMpegAddCallback(&vd->m_mpeg, 3, MpegRestartDma, nil);
	sceMpegAddCallback(&vd->m_mpeg, 5, MpegTimeStamp, nil);
	VideoDecoderReset(vd);
	ViBufferCreate(&vd->m_buffer, data, tags, num, timeStamps, numTimeStamps);
	return true;
}

int32
VideoDecoderSetStream(sVideoDecoder *vd, int32 type, int32 channel, tMpegCallback func, void *data) // 0x2b69f0
{
	sceMpegAddStrCallback(&vd->m_mpeg, type, channel, func, data);
	return true;
}

void
VideoDecoderBeginPut(sVideoDecoder *vd, uint8 **data1, int32 *size1, uint8 **data2, int32 *size2) // 0x2b6a10
{
	ViBufferBeginPut(&vd->m_buffer, data1, size1, data2, size2);
}

void
VideoDecoderEndPut(sVideoDecoder *vd, int32 size) // 0x2b6a30
{
	ViBufferEndPut(&vd->m_buffer, size);
}

void
VideoDecoderReset(sVideoDecoder *vd) // 0x2b6a50
{
	vd->m_state = VD_STATE_NORMAL;
}

int32
VideoDecoderDelete(sVideoDecoder *vd) // 0x2b6a58
{
	ViBufferDelete(&vd->m_buffer);
	sceMpegDelete(&vd->m_mpeg);
	return true;
}

uint32
VideoDecoderGetState(sVideoDecoder *vd) // 0x2b6a98
{
	return vd->m_state;
}

uint32
VideoDecoderSetState(sVideoDecoder *vd, uint32 state) // 0x2b6aa0
{
	uint32 old = vd->m_state;
	vd->m_state = state;
	return old;
}

int32
VideoDecoderPutTimeStamp(sVideoDecoder *vd, int64 pts, int64 dts, uint8 *data, int32 size) // 0x2b6ab0
{
	sTimeStamp ts;
	ts.pts = pts;
	ts.dts = dts;
	ts.pos = data - vd->m_buffer.m_data;
	ts.len = size;
	return ViBufferPutTimeStamp(&gMovie->m_video.m_buffer, &ts);
}

int32
VideoDecoderInputCount(sVideoDecoder *vd) // 0x2b6af8
{
	return ViBufferCount(&vd->m_buffer);
}

// Adds the end code to the stream; does nothing and returns 0 if there is no room for it
int32
VideoDecoderFlush(sVideoDecoder *vd) // 0x2b6b20
{
	uint8 endCode[4] = { 0x00, 0x00, 0x01, 0xB7 };
	uint8 *data1, *data2;
	int32 size1, size2;
	VideoDecoderBeginPut(vd, &data1, &size1, &data2, &size2);
	if (size1 + size2 < 4)
		return false;
	int32 count = CopyToStream((uint8 *)UNCACHED(data1), size1, (uint8 *)UNCACHED(data2), size2, endCode, 4, nil, 0);
	VideoDecoderEndPut(&gMovie->m_video, count);
	ViBufferFlush(&vd->m_buffer);
	if (vd->m_state == VD_STATE_NORMAL)
		vd->m_state = VD_STATE_FLUSH;
	return true;
}

int32
VideoDecoderIsFlushed(sVideoDecoder *vd) // 0x2b6bf8
{
	return VideoDecoderInputCount(vd) == 0 && sceMpegIsRefBuffEmpty(&vd->m_mpeg);
}

void
VideoDecoderMain(void *arg) // 0x2b6c40
{
	sVideoDecoder *vd = (sVideoDecoder *)arg;
	ViBufferReset(&vd->m_buffer);
	VoBufferReset(&gMovie->m_voBuffer);
	DecodeVideo(vd);
	while (gMovie->m_voBuffer.m_count)
		;
	VideoDecoderSetState(vd, VD_STATE_END);
}

int32
DecodeVideo(sVideoDecoder *vd) // 0x2b6cd0
{
	int32 result = 1;
	while (!sceMpegIsEnd(&vd->m_mpeg)) {
		if (VideoDecoderGetState(vd) == VD_STATE_ABORT) {
			result = -1;
			DebugPrintf("decode thread: aborted\n");
			break;
		}
		sPicture *picture;
		while (!(picture = VoBufferGetPicture(&gMovie->m_voBuffer)))
			SwitchThread();
		if (sceMpegGetPicture(&vd->m_mpeg, picture, MAX_BLOCKS) < 0)
			MovieError("sceMpegGetPicture() decode error");
		if (vd->m_mpeg.frameCount == 0) {
			int32 width = vd->m_mpeg.width;
			int32 height = vd->m_mpeg.height;
			for (int32 i = 0; i < gMovie->m_voBuffer.m_num; i++) {
				MakePictureTags(gMovie->m_voBuffer.m_tags[i].m_tags[0], gMovie->m_voBuffer.m_pictures[i].m_pixels, 0,
					width, height);
				MakePictureTags(gMovie->m_voBuffer.m_tags[i].m_tags[1], gMovie->m_voBuffer.m_pictures[i].m_pixels, 1,
					width, height);
			}
		}
		VoBufferIncCount(&gMovie->m_voBuffer);
		SwitchThread();
	}
	sceMpegReset(&vd->m_mpeg);
	return result;
}

static int32
MpegCallback0(sMpeg *mp, sMpegCallbackData *data, void *arg) // 0x2B6EC8
{
	DebugPrintf("%s\n", data->m_error.message);
	return true;
}

int32
MpegNoData(sMpeg *mp, sMpegCallbackData *data, void *arg) // 0x2b6ef0
{
	SwitchThread();
	ViBufferAddDma(&gMovie->m_video.m_buffer);
	return true;
}

int32
MpegStopDma(sMpeg *mp, sMpegCallbackData *data, void *arg) // 0x2b6f28
{
	ViBufferStopDma(&gMovie->m_video.m_buffer);
	return true;
}

int32
MpegRestartDma(sMpeg *mp, sMpegCallbackData *data, void *arg) // 0x2b6f58
{
	ViBufferRestartDma(&gMovie->m_video.m_buffer);
	return true;
}

int32
MpegTimeStamp(sMpeg *mp, sMpegCallbackData *data, void *arg) // 0x2b6f88
{
	sTimeStamp ts;
	ViBufferGetTimeStamp(&gMovie->m_video.m_buffer, &ts);
	data->ts.pts = ts.pts;
	data->ts.dts = ts.dts;
	return true;
}

// Copies all or nothing; both sides can consist of two pieces
// 0x2b6fd8
static int32
CopyToStream(uint8 *dest1, int32 destSize1, uint8 *dest2, int32 destSize2, uint8 *source1, int32 sourceSize1,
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
