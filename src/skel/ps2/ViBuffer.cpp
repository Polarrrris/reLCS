// Film player: the video stream on its way to the IPU. The data are a ring of pieces of 2 KB, a ring of DMA tags points
// to them (0x224208-0x2251D4). Names ours
#include "movie.h"

#define REG32(address) (*(volatile uint32 *)(address))
#define IPU_CMD REG32(0x10002000)
#define IPU_CTRL REG32(0x10002010)
#define IPU_BP REG32(0x10002020)
#define D3_CHCR REG32(0x1000B000)
#define D3_MADR REG32(0x1000B010)
#define D3_QWC REG32(0x1000B020)
#define D4_CHCR REG32(0x1000B400)
#define D4_MADR REG32(0x1000B410)
#define D4_QWC REG32(0x1000B420)
#define D4_TADR REG32(0x1000B430)
#define D_ENABLER REG32(0x1000F520)
#define D_ENABLEW REG32(0x1000F590)

enum { DMA_REFE = 0, DMA_NEXT = 2, DMA_REF = 3 };
#define DMA_START 0x100

static int32
GetPiece(sViBuffer *f, uint32 address) // 0x224208
{
	if (address == PHYSICAL(f->m_num * sizeof(sDmaTag) + (uint32)f->m_tags + sizeof(sDmaTag)))
		return 0;
	return (address - (uint32)f->m_data) / VI_PIECE_SIZE;
}

// The control register of a channel may be written only while all DMA is held
static void
SetD3Chcr(uint32 value) // 0x224250
{
	DIntr();
	D_ENABLEW = D_ENABLER | 0x10000;
	D3_CHCR = value;
	D_ENABLEW = D_ENABLER & ~0x10000;
	EIntr();
}

static void
SetD4Chcr(uint32 value) // 0x2242C0
{
	DIntr();
	D_ENABLEW = D_ENABLER | 0x10000;
	D4_CHCR = value;
	D_ENABLEW = D_ENABLER & ~0x10000;
	EIntr();
}

static void
SetTag(sDmaTag *tag, uint32 address, uint32 id, uint32 qwc) // 0x224330
{
	tag->value = (uint64)address << 32 | (uint64)id << 28 | qwc;
}

// 0x224358
int32
ViBufferCreate(sViBuffer *f, uint8 *data, sDmaTag *tags, int32 num, sTimeStamp *timeStamps, int32 numTimeStamps)
{
	sSemaParam param;
	f->m_data = data;
	f->m_tags = (sDmaTag *)UNCACHED(tags);
	f->m_num = num;
	f->m_size = num * VI_PIECE_SIZE;
	f->m_timeStamps = timeStamps;
	f->m_numTimeStamps = numTimeStamps;
	param.initCount = 1;
	param.maxCount = 1;
	f->m_semaphore = CreateSema(&param);
	ViBufferReset(f);
	f->m_totalBytes = 0;
	return true;
}

int32
ViBufferReset(sViBuffer *f) // 0x2243D0
{
	int32 i;
	f->m_dmaStart = 0;
	f->m_dmaNum = 0;
	f->m_readBytes = 0;
	f->m_bActive = true;
	f->m_countTimeStamps = 0;
	f->m_putTimeStamp = 0;
	for (i = 0; i < f->m_numTimeStamps; i++) {
		f->m_timeStamps[i].pts = TS_NONE;
		f->m_timeStamps[i].dts = TS_NONE;
		f->m_timeStamps[i].pos = 0;
		f->m_timeStamps[i].len = 0;
	}
	for (i = 0; i < f->m_num; i++)
		SetTag(f->m_tags + i, PHYSICAL(i * VI_PIECE_SIZE + (uint32)f->m_data), DMA_REF, VI_PIECE_SIZE / 16);
	SetTag(f->m_tags + i, PHYSICAL(f->m_tags), DMA_NEXT, 0);
	D4_QWC = 0;
	D4_MADR = PHYSICAL(f->m_data);
	D4_TADR = PHYSICAL(f->m_tags);
	SetD4Chcr(5);
	return true;
}

void
ViBufferBeginPut(sViBuffer *f, uint8 **data1, int32 *size1, uint8 **data2, int32 *size2) // 0x224530
{
	WaitSema(f->m_semaphore);
	int32 used = f->m_dmaNum + 2; // two pieces stay free
	int32 space = (f->m_num - used) * VI_PIECE_SIZE - f->m_readBytes;
	int32 put = ((f->m_dmaStart + f->m_dmaNum) * VI_PIECE_SIZE + f->m_readBytes) % f->m_size;
	if (f->m_size - put >= space) {
		*data1 = f->m_data + put;
		*size1 = space;
		*data2 = nil;
		*size2 = 0;
	} else {
		*data1 = f->m_data + put;
		*size1 = f->m_size - put;
		*data2 = f->m_data;
		*size2 = space - (f->m_size - put);
	}
	SignalSema(f->m_semaphore);
}

void
ViBufferEndPut(sViBuffer *f, int32 size) // 0x224628
{
	WaitSema(f->m_semaphore);
	f->m_readBytes += size;
	f->m_totalBytes += size;
	SignalSema(f->m_semaphore);
}

// The pieces that are complete now go to the end of the chain
int32
ViBufferAddDma(sViBuffer *f) // 0x224680
{
	bool bNewData = false;
	WaitSema(f->m_semaphore);
	if (!f->m_bActive) {
		MovieError("DMA ADD not active\n");
		return false;
	}
	SetD4Chcr(5);
	uint32 chcr = D4_CHCR;
	int32 piece = GetPiece(f, D4_MADR);
	int32 done = (piece + f->m_num - f->m_dmaStart) % f->m_num;
	f->m_dmaStart = (f->m_dmaStart + done) % f->m_num;
	f->m_dmaNum -= done;
	//! MAYBE: start and first apart from each other are needed for the match
	int32 start = (f->m_dmaStart + f->m_dmaNum) % f->m_num;
	int32 num = f->m_readBytes / VI_PIECE_SIZE;
	f->m_readBytes -= num * VI_PIECE_SIZE;
	if (num > 0) {
		int32 last = f->m_num - 1;
		last = (f->m_dmaStart + f->m_dmaNum + last) % f->m_num;
		SetTag(f->m_tags + last, (uint32)(f->m_data + last * VI_PIECE_SIZE), DMA_REF, VI_PIECE_SIZE / 16);
		bNewData = true;
	}
	for (int32 first = start, i = 0; i < num; i++) {
		uint32 id = i == num - 1 ? DMA_REFE : DMA_REF;
		SetTag(f->m_tags + first, (uint32)(f->m_data + first * VI_PIECE_SIZE), id, VI_PIECE_SIZE / 16);
		first = (first + 1) % f->m_num;
	}
	f->m_dmaNum += num;
	if (f->m_dmaNum) {
		if (bNewData)
			chcr = (chcr & 0x0FFFFFFF) | DMA_REF << 28;
		SetD4Chcr(chcr | DMA_START);
	}
	SignalSema(f->m_semaphore);
	return true;
}

int32
ViBufferStopDma(sViBuffer *f) // 0x224880
{
	WaitSema(f->m_semaphore);
	f->m_bActive = false;
	SetD4Chcr(5);
	f->m_state.d4madr = D4_MADR;
	f->m_state.d4tadr = D4_TADR;
	f->m_state.d4qwc = D4_QWC;
	f->m_state.d4chcr = D4_CHCR;
	while (IPU_CTRL & 0xF0)
		;
	SetD3Chcr(0);
	f->m_state.d3madr = D3_MADR;
	f->m_state.d3qwc = D3_QWC;
	f->m_state.d3chcr = D3_CHCR;
	f->m_state.ipubp = IPU_BP;
	f->m_state.ipuctrl = IPU_CTRL;
	SignalSema(f->m_semaphore);
	return true;
}

#define IS_PIECE_IN_DMA(f, piece) \
	(((piece) + f->m_num - f->m_dmaStart) % f->m_num >= 0 && \
		((piece) + f->m_num - f->m_dmaStart) % f->m_num < f->m_dmaNum)

// What the IPU had read already but not used has to be sent again
int32
ViBufferRestartDma(sViBuffer *f) // 0x224990
{
	uint32 bp = f->m_state.ipubp;
	uint32 bit = bp & 0x7F;
	uint32 inFifo = (bp >> 16 & 3) + (bp >> 8 & 0xF);
	uint32 madr = f->m_state.d4madr - (inFifo << 4);
	uint32 qwc = f->m_state.d4qwc + inFifo;
	uint32 chcr = f->m_state.d4chcr | DMA_START;
	uint32 tadr = f->m_state.d4tadr;
	WaitSema(f->m_semaphore);
	if (madr < (uint32)f->m_data) {
		qwc = ((uint32)f->m_data - madr) >> 4;
		tadr = PHYSICAL(f->m_tags);
		madr += f->m_num * VI_PIECE_SIZE;
		uint32 id = f->m_state.d4madr == (uint32)f->m_data ||
				f->m_state.d4madr == (uint32)(f->m_data + f->m_num * VI_PIECE_SIZE)
			? DMA_REFE
			: DMA_REF;
		chcr = (f->m_state.d4chcr & 0x0FFFFFFF) | id << 28 | DMA_START;
		if (!IS_PIECE_IN_DMA(f, 0)) {
			f->m_dmaStart = f->m_num - 1;
			f->m_dmaNum++;
		}
	} else {
		int32 oldPiece = GetPiece(f, f->m_state.d4madr);
		int32 piece = GetPiece(f, madr);
		if (oldPiece != piece) {
			qwc = ((uint32)f->m_data + oldPiece * VI_PIECE_SIZE - madr) >> 4;
			tadr = PHYSICAL(oldPiece * 16 + (uint32)f->m_tags);
			uint32 id = f->m_data + (f->m_state.d4madr - (uint32)f->m_data) % (f->m_num * VI_PIECE_SIZE) ==
					f->m_data + (f->m_dmaStart + f->m_dmaNum) % f->m_num * VI_PIECE_SIZE
				? DMA_REFE
				: DMA_REF;
			chcr = (f->m_state.d4chcr & 0x0FFFFFFF) | id << 28 | DMA_START;
			if (!IS_PIECE_IN_DMA(f, piece)) {
				f->m_dmaStart = piece;
				f->m_dmaNum++;
			}
		}
	}
	if (f->m_state.d3madr && f->m_state.d3qwc) {
		D3_MADR = f->m_state.d3madr;
		D3_QWC = f->m_state.d3qwc;
		SetD3Chcr(f->m_state.d3chcr | DMA_START);
	}
	if (f->m_dmaNum) {
		while ((int32)IPU_CTRL < 0)
			;
		IPU_CMD = bit;
		while ((int32)IPU_CTRL < 0)
			;
	}
	D4_MADR = madr;
	D4_TADR = tadr;
	D4_QWC = qwc;
	if (f->m_dmaNum)
		SetD4Chcr(chcr);
	IPU_CTRL = f->m_state.ipuctrl;
	f->m_bActive = true;
	SignalSema(f->m_semaphore);
	return true;
}

int32
ViBufferDelete(sViBuffer *f) // 0x224CC0
{
	SetD4Chcr(5);
	D4_QWC = 0;
	D4_MADR = 0;
	D4_TADR = 0;
	DeleteSema(f->m_semaphore);
	return true;
}

int32
ViBufferCount(sViBuffer *f) // 0x224D18
{
	WaitSema(f->m_semaphore);
	int32 count = f->m_dmaNum * VI_PIECE_SIZE + f->m_readBytes;
	SignalSema(f->m_semaphore);
	return count;
}

void
ViBufferFlush(sViBuffer *f) // 0x224d68
{
	WaitSema(f->m_semaphore);
	f->m_readBytes = (f->m_readBytes + VI_PIECE_SIZE - 1) / VI_PIECE_SIZE * VI_PIECE_SIZE;
	SignalSema(f->m_semaphore);
}

//! MAYBE: a helper of ours, whether the original had one is not known
static inline bool
IsInRegion(int32 pos, int32 start, int32 len, int32 size)
{
	return (pos + size - start) % size < len;
}

// New data overwrite the data that the oldest time stamps belong to
int32
ViBufferModifyTimeStamps(sViBuffer *f, sTimeStamp *ts) // 0x224DC0
{
	bool bGoOn = true;
	//! MAYBE: a variable of 16 bits is needed for the match
	int16 noTime = TS_NONE;
	int32 i = (f->m_putTimeStamp - f->m_countTimeStamps + f->m_numTimeStamps) % f->m_numTimeStamps;
	int32 size = f->m_num * VI_PIECE_SIZE;
	if (f->m_countTimeStamps > 0) {
		sTimeStamp *t;
		while (bGoOn && (t = f->m_timeStamps + i)->len && ts->len) {
			if (IsInRegion(t->pos, ts->pos, ts->len, size)) {
				int32 len = MIN(ts->pos + ts->len - t->pos, t->len);
				t->pos = (t->pos + len) % size;
				t->len -= len;
				if (t->len == 0) {
					if (t->pts >= 0) {
						t->pts = noTime;
						t->dts = noTime;
						t->pos = 0;
						t->len = 0;
					}
					int32 count = f->m_countTimeStamps - 1;
					f->m_countTimeStamps = count < 0 ? 0 : count;
				}
			} else
				bGoOn = false;
			i = (i + 1) % f->m_numTimeStamps;
		}
	}
	return 0;
}

int32
ViBufferPutTimeStamp(sViBuffer *f, sTimeStamp *ts) // 0x224F20
{
	int32 result = false;
	WaitSema(f->m_semaphore);
	if (f->m_countTimeStamps < f->m_numTimeStamps) {
		ViBufferModifyTimeStamps(f, ts);
		if (ts->pts >= 0 || ts->dts >= 0) {
			f->m_timeStamps[f->m_putTimeStamp].pts = ts->pts;
			f->m_timeStamps[f->m_putTimeStamp].dts = ts->dts;
			f->m_timeStamps[f->m_putTimeStamp].pos = ts->pos;
			f->m_timeStamps[f->m_putTimeStamp].len = ts->len;
			f->m_countTimeStamps++;
			f->m_putTimeStamp = (f->m_putTimeStamp + 1) % f->m_numTimeStamps;
		}
		result = true;
	}
	SignalSema(f->m_semaphore);
	return result;
}

// The time stamp for the place where the IPU is reading
int32
ViBufferGetTimeStamp(sViBuffer *f, sTimeStamp *ts) // 0x225030
{
	uint32 madr = D4_MADR;
	uint32 bp = IPU_BP;
	uint32 inFifo = (bp >> 16 & 3) + (bp >> 8 & 0xF);
	int32 bit = f->m_state.ipubp & 0x7F;
	int32 size = f->m_num * VI_PIECE_SIZE;
	bool bFound = false;
	madr -= inFifo << 4;
	WaitSema(f->m_semaphore);
	madr += bit >> 3;
	ts->dts = ts->pts = TS_NONE;
	int32 pos = (madr + size - (uint32)f->m_data) % size;
	int32 count = f->m_countTimeStamps;
	int32 put = f->m_putTimeStamp;
	for (int32 i = 0; i < count && !bFound; i++) {
		int32 n = (put - count + f->m_numTimeStamps + i) % f->m_numTimeStamps;
		if (IsInRegion(pos, f->m_timeStamps[n].pos, f->m_timeStamps[n].len, size)) {
			bFound = true;
			ts->pts = f->m_timeStamps[n].pts;
			ts->dts = f->m_timeStamps[n].dts;
			f->m_timeStamps[n].pts = TS_NONE;
			f->m_timeStamps[n].dts = TS_NONE;
			f->m_countTimeStamps -= MIN(f->m_countTimeStamps, 1);
		}
	}
	SignalSema(f->m_semaphore);
	return true;
}
