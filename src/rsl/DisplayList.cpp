// The display lists and the state of the texture unit (0x2B51B0-0x2B5BE0). Names of the functions mostly ours, see
// display.h
#include "display.h"
#include "pixelformats.h"

extern "C" void *memset(void *, int, unsigned int);
extern "C" void FlushCache(int32 mode);
extern "C" int32 atexit(void (*)());

// 0x212680-0x212930, DmaController.cpp
void DmaInit();
void DmaSetup(int32 channel, int32 fromMemory, int32 transferTag, int32 interrupt, int32 unk, int32 skip, int32 size);
void DmaSendChainDouble(void *start, void *tag);
void DmaSend(int32 channel, void *tag);
bool DmaWait(int32 channel, int32 timeout); // 1: finished
// 0x2D9360-0x2D9B80
void WaitForVBlank();
void AddVBlankCallback(int32 (*function)(void *), void *data);
void SwapPictures();
int32 GetDrawnPictureAddress();
int32 GetShownPictureAddress();
int32 GetScreenWidth();
int32 GetScreenHeight();
extern "C" void sceGsResetGraph(int16 mode, int16 inter, int16 omode, int16 ffmode);
extern "C" void sceGsResetPath();

int32 gDmaTimeout = 100000000; // 0x3D72E8
int32 gRepeatPicture = 0; // 0x3D72EC: the list could not be drawn, show the old picture again
int32 gSkipDmaWait = 0;  // 0x3D72F0, never set
sDisplayList gDisplayList; // 0x43EA70
cGSDevice gGSDevice;  // 0x60B780
uint64 gCopyPacket[12];  // 0x60B7B0

sDisplayList::sDisplayList()
{
	memset(this, 0, sizeof(sDisplayList));
	m_ready = -1;
	m_building = -1;
	m_drawing = m_ready;
}

static int32 VBlankCallback(void *data); // 0x2B5508

void
sDisplayList::Open()
{
	m_inFrame = 0;
	DmaInit();
	DmaSetup(1, 1, 1, 0, 0, 0, 0);
	AddVBlankCallback(VBlankCallback, nil);
}

// Copies the picture that is shown to the one that is drawn
void
CopyPicture(uint64 *packet) // 0x2B5250
{
	uint32 dest = GetDrawnPictureAddress() << 11;
	uint32 source = GetShownPictureAddress() << 11;
	uint32 width = GetScreenWidth();
	uint32 height = GetScreenHeight();
	packet[0] = 0x70000005;  // DMA: end, 5 quadwords
	((uint32 *)packet)[2] = 0;
	((uint32 *)packet)[3] = 0x50000005; // VIF: direct
	packet[2] = 1ULL << 60 | 0x8004; // 4 registers
	packet[3] = 0xE;
	packet[5] = GS_BITBLTBUF;
	packet[4] =
		(uint64)(width >> 6) << 48 | (uint64)(dest >> 6) << 32 | (uint64)(width >> 6) << 16 | (uint64)(source >> 6);
	packet[7] = GS_TRXPOS;
	packet[6] = 0;
	packet[9] = GS_TRXREG;
	packet[8] = (uint64)height << 32 | width;
	packet[11] = GS_TRXDIR;
	packet[10] = 2;  // from the memory of the GS to itself
	FlushCache(0);
	DmaSend(1, packet);
	DmaWait(1, 1000);
}

void
RepeatPicture() // 0x2B5370
{
	if (gRepeatPicture)
		CopyPicture(gCopyPacket);
}

// Waits for the picture before; when it does not end the hardware is reset
void
sDisplayList::SendBuffer()
{
	gRepeatPicture = 0;
	if (gSkipDmaWait || DmaWait(1, gDmaTimeout) != 1) {
		gRepeatPicture = 1;
		sceGsResetGraph(0, 1, 2, 0);
		sceGsResetPath();
		DebugPrintf("Resyncing Paths\n");
	}
}

void
sDisplayList::EndFrame()
{
	while (m_drawing != -1)
		WaitForVBlank();
	int32 buffer = m_building;
	uint8 *tag = m_current;
	Add(0x70000000); // DMA: end
	Add((uint64)0);
	uint8 *start = m_buffers[buffer];
	FlushCache(0);
	SendBuffer();
	m_ready = -1;
	DmaSendChainDouble(start, tag);
	WaitForVBlank();
	while ((uint32)m_vblanks < 2)
		WaitForVBlank(); // 30 pictures a second at most
	m_vblanks = 0;
	m_ready = m_building;
	SwapPictures();
	m_building = -1;
	m_current = nil;
	m_inFrame = 0;
}

static int32
VBlankCallback(void *data)
{
	gDisplayList.VBlank();
	PC_ONLY(return 0;)
}

void
sDisplayList::VBlank()
{
	m_vblanks++;
}

void
sDisplayList::WaitForDrawing()
{
	while (m_drawing != -1)
		WaitForVBlank();
	if (m_ready != -1)
		SendBuffer();
}

bool
sDisplayList::IsInUse(int32 buffer)
{
	if (m_ready == buffer)
		return DmaWait(1, 32) != 1;
	bool inUse = false;
	if (buffer == m_building || buffer == m_drawing)
		inUse = true;
	return inUse;
}

void
sDisplayList::BeginFrame()
{
	m_inFrame = 1;
	if (m_building == -1) {
		m_frame++;
		int32 buffer = m_frame & 1;
		while (m_drawing == buffer)
			WaitForVBlank();
		if (m_ready == buffer)
			SendBuffer();
	}
}

void
sDisplayList::SelectBuffer()
{
	m_inFrame = 1;
	if (m_building == -1) {
		int32 buffer = m_frame & 1;
		m_building = buffer;
		m_current = m_buffers[buffer];
		m_end = m_buffers[buffer] + BUFFERSIZE;
	}
}

void
SetGSRegister(sDisplayList *, int32 reg, uint64 value)
{
	int32 n = gNumGSRegisters;
	gaGSRegisters[n].reg = reg;
	gaGSRegisters[n].value = value;
	gNumGSRegisters = n + 1;
}

cGSDevice::cGSDevice() { Flush(); }

void
cGSDevice::Flush()
{
	memset(this, 0x88, sizeof(cGSDevice));
	m_textures[0] = nil;
	m_textures[1] = nil;
}

void
cGSDevice::SetTextureScale(float u, float v)
{
	if (u != m_scaleU || v != m_scaleV) {
		m_scaleU = u;
		m_scaleV = v;
		static cTextureMatrix matrix; // 0x43EA40
		matrix.Set(u, 0.0f, v, 0.0f);
		Draw3DSetTextureMatrix(&matrix);
	}
}

void
cGSDevice::GetWrap(int32 &u, int32 &v)
{
	u = m_wrapU != 0;
	v = m_wrapV != 0;
}

void
cGSDevice::SetWrap(int32 u, int32 v)
{
	if (u != m_wrapU || v != m_wrapV) {
		m_wrapU = u;
		m_wrapV = v;
		uint32 clamp = 0;
		if (u)
			clamp |= 1;
		if (v)
			clamp |= 4;
		SetGSRegister(&gDisplayList, GS_CLAMP_1, clamp);
	}
}

// The texture coordinates stay between min and max
void
cGSDevice::SetRegion(int32 u, int32 v, int32 minU, int32 maxU, int32 minV, int32 maxV)
{
	if (u != m_wrapU || v != m_wrapV) {
		m_wrapU = u;
		m_wrapV = v;
		uint64 clamp = 0;
		if (u) {
			clamp |= 2;
			clamp |= (uint32)(minU << 4);
			clamp |= (uint32)(maxU << 14);
		}
		if (v) {
			clamp |= 8;
			clamp |= (uint64)(uint32)minV << 24;
			clamp |= (uint64)(uint32)maxV << 34;
		}
		SetGSRegister(&gDisplayList, GS_CLAMP_1, clamp);
	}
}

void
cGSDevice::SetShaderConstantArrayVec4F(int32 bias)
{
	if (m_mipmapBias != bias || gMipmapFactor != m_mipmapFactor) {
		m_mipmapBias = bias;
		if (gMipmapFactor != m_mipmapFactor) {
			m_mipmapFactor = gMipmapFactor;
			m_mipmapFactorLog = Log2(gMipmapFactor) * 16.0f;
		}
		SetMipmapBias(0, 0, bias + m_mipmapFactorLog, 0);
	}
}

// The colours of a texture lie behind its smaller pictures
void
cGSDevice::SetTextureStage(C_Texture *texture, int32 stage, int32 isOpaque)
{
	if (texture != m_textures[stage]) {
		m_textures[stage] = texture;
		if (texture) {
			uint32 logWidth = texture->logWidth;
			uint32 logHeight = texture->logHeight;
			uint32 size = (texture->depth << logWidth >> 3) << logHeight;
			uint32 format = PSM_T4;
			if (texture->depth == 8)
				format = PSM_T8;
			uint8 *colours = (uint8 *)texture->data;
			uint32 i = 0;
			uint8 *data = colours;
			for (; i != texture->numMipmaps; i++) {
				colours += size;
				size >>= 2;
			}
			int32 numColours = texture->depth == 8 ? 256 : 16;
			uint32 numMipmaps = texture->numMipmaps;
			bool alpha = false;
			if (isOpaque == 0)
				alpha = true;
			LoadClut(stage, colours, 0, numColours, 0);
			LoadTexture(stage, format, logWidth, logHeight, numMipmaps, alpha, 0xFF, data, texture->swizzled);
		}
	}
}

void
cGSDevice::FlushTextures()
{
	SetDirty(DIRTY_TEX0);
	ResetGSState();
}

struct sQuad {
	uint64 a, b;
};

uint32
sDisplayList::GetUsed() // 0x1D0318
{
	uint8 *buffer = m_buffers[m_building];
	sQuad *beforeStart = (sQuad *)(buffer - sizeof(sQuad));
	uint8 *end = buffer + BUFFERSIZE;
	return ((sQuad *)m_current - beforeStart) * sizeof(sQuad) + (end - m_end);
}
