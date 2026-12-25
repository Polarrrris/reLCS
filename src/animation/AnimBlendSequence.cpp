// CAnimBlendSequence (0x1455F8-0x145BD8) and the half float helpers. Shape after animation/AnimBlendSequence.cpp of reVC, code from LCS
#include "animblend.h"
uint32 EnsureSpaceForBigFile(uint32 size);	// 0x331E10

CAnimBlendSequence::CAnimBlendSequence()
{
	type = 0;
	numFrames = 0;
	keyFrames = nil;
	boneTag = -1;
}

CAnimBlendSequence::~CAnimBlendSequence()
{
	if(keyFrames){
		CStreaming::UnregisterPointer(&keyFrames, 0);
		cSmallHeap::msInstance.Free(keyFrames);
		keyFrames = nil;
	}
}

void
CAnimBlendSequence::SetName(const char *name)
{
	nameKey = CKeyGen::GetUppercaseKey(name);
}

void
CAnimBlendSequence::SetBoneTag(int32 tag)
{
	if(tag == -1)
		return;
	boneTag = tag;
	type |= KF_BONETAG;
}

void
CAnimBlendSequence::SetNumFrames(int32 n, bool translation, bool compress)
{
	if(translation){
		type |= KF_ROT | KF_TRANS;
		if(!compress)
			keyFrames = cSmallHeap::msInstance.Allocate(EnsureSpaceForBigFile(n * sizeof(KeyFrameTrans)));
	}else{
		type |= KF_ROT;
		if(!compress)
			keyFrames = cSmallHeap::msInstance.Allocate(EnsureSpaceForBigFile(n * sizeof(KeyFrame)));
	}
	sMemoryBlock *block = (sMemoryBlock*)keyFrames - 1;
	block->flags |= MEMBLOCK_MOVABLE;
	CStreaming::RegisterPointer(&keyFrames, 0, true);
	numFrames = n;
}

void
CAnimBlendSequence::RemoveQuaternionFlips()
{
	int32 i;
	KeyFrame *frame;

	if(GetNumFrames() < 2)
		return;

	frame = GetKeyFrame(0);
	CQuaternion last = frame->rotation;
	for(i = 1; i < numFrames; i++){
		frame = GetKeyFrame(i);
		CQuaternion rot = frame->rotation;
		if(DotProduct(last, rot) < 0.0f){
			frame->rotation.x = -frame->rotation.x;
			frame->rotation.y = -frame->rotation.y;
			frame->rotation.z = -frame->rotation.z;
			frame->rotation.w = -frame->rotation.w;
		}
		last = frame->rotation;
	}
}

inline uint32
HalfToFloatBits(uint16 half)	// name ours
{
	if((half & 0x7FFF) == 0)
		return half << 16;
	return half >> 15 << 31 | ((half >> 10 & 0x1F) + 0x70) << 23 | (half & 0x3FF) << 13;
}

float
HalfToFloat(uint16 half)
{
	uint32 f;
	if(half & 0x7FFF){
		f = half >> 15 << 31 | ((half >> 10 & 0x1F) + 0x70) << 23 | (half & 0x3FF) << 13;
		return *(float*)&f;
	}
	f = half << 16;
	return *(float*)&f;
}

inline uint16
FloatBitsToHalf(int32 i)	// name ours
{
	int32 mant = i & 0x7FFFFF;
	int32 exp = (i >> 23 & 0xFF) - 127;
	uint32 sign = (uint32)i >> 31;
	if(exp < -14){
		exp = -15;
		mant = 0;
	}else if(exp > 15){
		if(exp == 128){
			exp = 16;
			if(mant){
				if(mant & 0x40000)
					mant = (i & 0x3FF) | 0x400;
				else
					mant = i & 0x3FF;
			}
		}else{
			exp = 16;
			mant = 0;
		}
	}else
		mant >>= 13;
	return sign << 15 | (exp + 15 & 0x1F) << 10 | mant;
}

uint16
FloatToHalf(float f)
{
	return FloatBitsToHalf(*(int32*)&f);
}

uint16
SubtractHalf(uint16 a, uint16 b)
{
	uint32 fa = HalfToFloatBits(a);
	uint32 fb = HalfToFloatBits(b);
	float f = *(float*)&fa - *(float*)&fb;
	return FloatBitsToHalf(*(int32*)&f);
}
