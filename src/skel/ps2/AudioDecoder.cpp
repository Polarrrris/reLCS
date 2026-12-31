// Film player: the sound. The stream starts with a header; what follows goes to a buffer of the IOP that the sound chip
// plays in a loop (0x1ec578-0x1ecdc8). Names ours
#include "movie.h"

// functions of libsdr
enum { sdSetParam = 0x8010, sdVoiceTransfer = 0x80D0, sdBlockTransfer = 0x80E0, sdBlockTransferStatus = 0x8100 };

static void GetFreeIopRange(
	uint8 **data1, int32 *size1, uint8 **data2, int32 *size2, sAudioDecoder *ad, int32 position);
static int32 SendRingToRing(uint8 *dest1, int32 destSize1, uint8 *dest2, int32 destSize2, uint8 *source1,
	int32 sourceSize1, uint8 *source2, int32 sourceSize2);
static int32 SendToIop(uint8 *dest, uint8 *source, int32 size);

int32
AudioDecoderCreate(sAudioDecoder *ad, uint8 *data, int32 size, int32 iopSize) // 0x1ec578
{
	ad->m_state = AD_STATE_INIT;
	ad->m_headerCount = 0;
	ad->m_data = data;
	ad->m_put = 0;
	ad->m_count = 0;
	ad->m_size = size;
	ad->m_totalBytes = 0;
	ad->m_totalBytesSent = 0;
	ad->m_iopBufferSize = iopSize;
	ad->m_iopLastPos = 0;
	ad->m_iopPausePos = 0;
	ad->m_iopBuffer = (int32)sceSifAllocIopHeap(iopSize);
	if (ad->m_iopBuffer < 0) {
		DebugPrintf("Cannot allocate IOP memory\n");
		return false;
	}
	DebugPrintf("IOP memory 0x%08x(size:%d) is allocated\n", ad->m_iopBuffer, iopSize);
	ad->m_iopZero = (int32)sceSifAllocIopHeap(sizeof(gMovie->m_silence));
	if (ad->m_iopZero < 0) {
		DebugPrintf("Cannot allocate IOP memory\n");
		return false;
	}
	DebugPrintf("IOP memory 0x%08x(size:%d) is allocated\n", ad->m_iopZero, sizeof(gMovie->m_silence));
	memset(gMovie->m_silence, 0, sizeof(gMovie->m_silence));
	SendToIop((uint8 *)ad->m_iopZero, gMovie->m_silence, sizeof(gMovie->m_silence));
	SetInputVolume(0x3FFF);
	return true;
}

int32
AudioDecoderDelete(sAudioDecoder *ad) // 0x1ec628
{
	sceSifFreeIopHeap((void *)ad->m_iopBuffer);
	sceSifFreeIopHeap((void *)ad->m_iopZero);
	AudioDecoderReset(ad);
	return true;
}

void
AudioDecoderPause(sAudioDecoder *ad) // 0x1ec668
{
	ad->m_state = AD_STATE_PAUSE;
	SetMasterVolume(0);
	ad->m_iopPausePos = (sceSdRemote(1, sdBlockTransfer, 0, 2, 0, 0) & 0x00FFFFFF) - ad->m_iopBuffer;
	sceSdRemote(1, sdVoiceTransfer, 0, 0, ad->m_iopZero, 0x4000, sizeof(gMovie->m_silence));
}

void
AudioDecoderResume(sAudioDecoder *ad) // 0x1ec6f0
{
	SetMasterVolume(0x7FFF);
	sceSdRemote(1, sdBlockTransfer, 0, 0x13, ad->m_iopBuffer, ad->m_iopBufferSize / 1024 * 1024,
		ad->m_iopBuffer + ad->m_iopPausePos);
	ad->m_state = AD_STATE_PLAY;
}

void
AudioDecoderStart(sAudioDecoder *ad) // 0x1ec760
{
	AudioDecoderResume(ad);
}

void
AudioDecoderReset(sAudioDecoder *ad) // 0x1ec780
{
	AudioDecoderPause(ad);
	ad->m_state = AD_STATE_INIT;
	ad->m_headerCount = 0;
	ad->m_put = 0;
	ad->m_count = 0;
	ad->m_totalBytes = 0;
	ad->m_totalBytesSent = 0;
	ad->m_iopLastPos = 0;
	ad->m_iopPausePos = 0;
}

void
AudioDecoderBeginPut(sAudioDecoder *ad, uint8 **data1, int32 *size1, uint8 **data2, int32 *size2) // 0x1ec7c8
{
	if (ad->m_state == AD_STATE_INIT) {
		*data1 = (uint8 *)&ad->m_header + ad->m_headerCount;
		*size1 = sizeof(sSpuHeader) + sizeof(sSpuBody) - ad->m_headerCount;
		*data2 = ad->m_data;
		*size2 = ad->m_size;
		return;
	}
	int32 space = ad->m_size - ad->m_count;
	if (ad->m_size - ad->m_put >= space) {
		*data1 = ad->m_data + ad->m_put;
		*size1 = space;
		*data2 = nil;
		*size2 = 0;
	} else {
		*data1 = ad->m_data + ad->m_put;
		*size1 = ad->m_size - ad->m_put;
		*data2 = ad->m_data;
		*size2 = space - (ad->m_size - ad->m_put);
	}
}

void
AudioDecoderEndPut(sAudioDecoder *ad, int32 size) // 0x1ec878
{
	if (ad->m_state == AD_STATE_INIT) {
		uint32 rest = sizeof(sSpuHeader) + sizeof(sSpuBody) - ad->m_headerCount;
		int32 header = rest < size ? rest : size;
		ad->m_headerCount += header;
		if (ad->m_headerCount >= sizeof(sSpuHeader) + sizeof(sSpuBody)) {
			ad->m_state = AD_STATE_PRESET;
			DebugPrintf("-------- audio information --------------------\n");
			DebugPrintf("[%c%c%c%c]\n"
						"header size:                            %d\n"
						"type(0:PCM big, 1:PCM little, 2:ADPCM): %d\n"
						"sampling rate:                          %dHz\n"
						"channels:                               %d\n"
						"interleave size:                        %d\n"
						"interleave start block address:         %d\n"
						"interleave end block address:           %d\n",
				ad->m_header.m_id[0], ad->m_header.m_id[1], ad->m_header.m_id[2], ad->m_header.m_id[3],
				ad->m_header.m_size, ad->m_header.m_type, ad->m_header.m_rate, ad->m_header.m_numChannels,
				ad->m_header.m_interSize, ad->m_header.m_loopStart, ad->m_header.m_loopEnd);
			DebugPrintf("[%c%c%c%c]\n"
						"data size:                              %d\n",
				ad->m_body.m_id[0], ad->m_body.m_id[1], ad->m_body.m_id[2], ad->m_body.m_id[3], ad->m_body.m_size);
		}
		size -= header;
	}
	ad->m_put = (ad->m_put + size) % ad->m_size;
	ad->m_count += size;
	ad->m_totalBytes += size;
}

bool
AudioDecoderIsPreset(sAudioDecoder *ad) // 0x1ec8f8
{
	return ad->m_totalBytesSent >= ad->m_iopBufferSize;
}

int32
AudioDecoderSendToIop(sAudioDecoder *ad) // 0x1ec910
{
	uint8 *dest1, *dest2;
	int32 destSize1, destSize2;
	int32 count = 0;
	switch (ad->m_state) {
	case AD_STATE_INIT: return 0;
	case AD_STATE_PRESET:
		dest1 = (uint8 *)ad->m_iopBuffer + ad->m_totalBytesSent % ad->m_iopBufferSize;
		destSize1 = ad->m_iopBufferSize - ad->m_totalBytesSent;
		dest2 = nil;
		destSize2 = 0;
		break;
	case AD_STATE_PLAY: {
		int32 position = (sceSdRemote(1, sdBlockTransferStatus, 0) & 0x00FFFFFF) - ad->m_iopBuffer;
		GetFreeIopRange(&dest1, &destSize1, &dest2, &destSize2, ad, position);
	} break;
	case AD_STATE_PAUSE: return 0;
	}
	int32 size = ad->m_count / 1024 * 1024;
	int32 start = (ad->m_put - ad->m_count + ad->m_size) % ad->m_size;
	uint8 *source = ad->m_data + start;
	int32 size1 = MIN(ad->m_size - start, size);
	int32 size2 = size - size1;
	if (destSize1 + destSize2 >= 1024 && size1 + size2 >= 1024)
		count = SendRingToRing(dest1, destSize1, dest2, destSize2, source, size1, ad->m_data, size2);
	ad->m_count -= count;
	ad->m_totalBytesSent += count;
	ad->m_iopLastPos = (ad->m_iopLastPos + count) % ad->m_iopBufferSize;
	return count;
}

// The part of the buffer on the IOP that is played already
static void
GetFreeIopRange(uint8 **data1, int32 *size1, uint8 **data2, int32 *size2, sAudioDecoder *ad, int32 position) // 0x1ecac0
{
	int32 size = (position + ad->m_iopBufferSize - ad->m_iopLastPos - 1024) % ad->m_iopBufferSize;
	size = size / 1024 * 1024;
	if (ad->m_iopBufferSize - ad->m_iopLastPos >= size) {
		*data1 = (uint8 *)ad->m_iopBuffer + ad->m_iopLastPos;
		*size1 = size;
		*data2 = nil;
		*size2 = 0;
	} else {
		*data1 = (uint8 *)ad->m_iopBuffer + ad->m_iopLastPos;
		*size1 = ad->m_iopBufferSize - ad->m_iopLastPos;
		*data2 = (uint8 *)ad->m_iopBuffer;
		*size2 = size - (ad->m_iopBufferSize - ad->m_iopLastPos);
	}
}

// Copies as much as there is room for; both sides can consist of two pieces
// 0x1ecb68
static int32
SendRingToRing(uint8 *dest1, int32 destSize1, uint8 *dest2, int32 destSize2, uint8 *source1, int32 sourceSize1,
	uint8 *source2, int32 sourceSize2)
{
	if (destSize1 + destSize2 < sourceSize1 + sourceSize2) {
		int32 over = sourceSize1 + sourceSize2 - (destSize1 + destSize2);
		if (over >= sourceSize2) {
			sourceSize1 -= over - sourceSize2;
			sourceSize2 = 0;
		} else
			sourceSize2 -= over;
	}
	if (sourceSize1 >= destSize1) {
		SendToIop(dest1, source1, destSize1);
		SendToIop(dest2, source1 + destSize1, sourceSize1 - destSize1);
		SendToIop(dest2 + sourceSize1 - destSize1, source2, sourceSize2);
	} else if (sourceSize2 >= destSize1 - sourceSize1) {
		SendToIop(dest1, source1, sourceSize1);
		SendToIop(dest1 + sourceSize1, source2, destSize1 - sourceSize1);
		SendToIop(dest2, source2 + destSize1 - sourceSize1, sourceSize2 - (destSize1 - sourceSize1));
	} else {
		SendToIop(dest1, source1, sourceSize1);
		SendToIop(dest1 + sourceSize1, source2, sourceSize2);
	}
	return sourceSize1 + sourceSize2;
}

static int32
SendToIop(uint8 *dest, uint8 *source, int32 size) // 0x1eccb0
{
	sSifDma dma;
	if (size <= 0)
		return 0;
	dma.src = source;
	dma.dest = dest;
	dma.size = size;
	dma.mode = 0;
	FlushCache(0);
	int32 id = sceSifSetDma(&dma, 1);
	while (sceSifDmaStat(id) >= 0)
		;
	return size;
}

void
SetInputVolume(uint32 volume) // 0x1ecd30
{
	for (int32 i = 0; i < 2; i++) {
		sceSdRemote(1, sdSetParam, i | 0x980, volume);
		sceSdRemote(1, sdSetParam, i | 0xA80, volume);
	}
}

void
SetMasterVolume(uint32 volume) // 0x1ecd98
{
	sceSdRemote(1, sdSetParam, 0xF80, volume);
	sceSdRemote(1, sdSetParam, 0x1080, volume);
}
