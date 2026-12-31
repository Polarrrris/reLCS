// Animation ids, groups, CAnimBlendAssociation and CAnimManager. Ids and flags read from the table at 0x399A68 (names
// of the animations in the game's data in comments where they differ from Vice City)
#pragma once
#include "rsl.h"
enum AnimationId {
	ANIM_STD_WALK,
	ANIM_STD_RUN,
	ANIM_STD_RUNFAST,
	ANIM_STD_IDLE,
	ANIM_STD_STARTWALK,
	ANIM_STD_RUNSTOP1,
	ANIM_STD_RUNSTOP2,
	ANIM_STD_IDLE_CAM,
	ANIM_STD_IDLE_HBHB,
	ANIM_STD_IDLE_TIRED,
	ANIM_STD_IDLE_BIGGUN,
	ANIM_STD_CHAT,
	ANIM_STD_HAILTAXI,
	ANIM_STD_KO_FRONT,
	ANIM_STD_KO_LEFT,
	ANIM_STD_KO_BACK,
	ANIM_STD_KO_RIGHT,
	ANIM_STD_KO_SHOT_FACE,
	ANIM_STD_KO_SHOT_STOMACH,
	ANIM_STD_KO_SHOT_ARM_L,
	ANIM_STD_KO_SHOT_ARM_R,
	ANIM_STD_KO_SHOT_LEG_L,
	ANIM_STD_KO_SHOT_LEG_R,
	ANIM_STD_SPINFORWARD_LEFT,
	ANIM_STD_SPINFORWARD_RIGHT,
	ANIM_STD_HIGHIMPACT_FRONT,
	ANIM_STD_HIGHIMPACT_LEFT,
	ANIM_STD_HIGHIMPACT_BACK,
	ANIM_STD_HIGHIMPACT_RIGHT,
	ANIM_STD_HITBYGUN_FRONT,
	ANIM_STD_HITBYGUN_LEFT,
	ANIM_STD_HITBYGUN_BACK,
	ANIM_STD_HITBYGUN_RIGHT,
	ANIM_STD_HIT_FRONT,
	ANIM_STD_HIT_LEFT,
	ANIM_STD_HIT_BACK,
	ANIM_STD_HIT_RIGHT,
	ANIM_STD_HIT_FLOOR, // 37
	ANIM_STD_HIT_WALL,
	ANIM_STD_HIT_FLOOR_FRONT,
	ANIM_STD_HIT_BEHIND,
	ANIM_STD_FIGHT_IDLE,
	ANIM_STD_FIGHT_2IDLE,
	ANIM_STD_FIGHT_SHUFFLE_F,
	ANIM_STD_PARTIAL_PUNCH, // 44 FIGHTppunch
	ANIM_STD_FIGHT_LHOOK,
	ANIM_STD_FIGHT_RHOOK,
	ANIM_STD_FIGHT_UPPERCUT,
	ANIM_STD_FIGHT_HEADBUTT,
	ANIM_STD_FIGHT_FRONTKICK,
	ANIM_STD_FIGHT_ROUNDHOUSE, // 45..50
	ANIM_STD_HIT_LHOOK,
	ANIM_STD_HIT_RHOOK,
	ANIM_STD_HIT_UPPERCUT,
	ANIM_STD_HIT_HEADBUTT,
	ANIM_STD_HIT_FRONTKICK,
	ANIM_STD_HIT_ROUNDHOUSE, // 51..56
	ANIM_STD_DETONATE,
	ANIM_STD_PUNCH,
	ANIM_STD_PARTIALPUNCH,
	ANIM_STD_KICKGROUND,
	ANIM_STD_THROW_UNDER,
	ANIM_STD_FIGHT_SHUFFLE_B, // 57 bomber
	ANIM_STD_JACKEDCAR_RHS,
	ANIM_STD_JACKEDCAR_LO_RHS,
	ANIM_STD_JACKEDCAR_LHS,
	ANIM_STD_JACKEDCAR_LO_LHS,
	ANIM_STD_QUICKJACK,
	ANIM_STD_QUICKJACKED, // 63
	ANIM_STD_CAR_ALIGN_DOOR_LHS,
	ANIM_STD_CAR_ALIGNHI_DOOR_LHS,
	ANIM_STD_CAR_OPEN_DOOR_LHS,
	ANIM_STD_CARDOOR_LOCKED_LHS,
	ANIM_STD_CAR_PULL_OUT_PED_LHS,
	ANIM_STD_CAR_PULL_OUT_PED_LO_LHS, // 69
	ANIM_STD_CAR_GET_IN_LHS,
	ANIM_STD_CAR_GET_IN_LO_LHS,
	ANIM_STD_CAR_CLOSE_DOOR_LHS,
	ANIM_STD_CAR_CLOSE_DOOR_LO_LHS,
	ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS,
	ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LO_LHS, // 75
	ANIM_STD_CAR_JUMP_IN_LO_LHS,
	ANIM_STD_GETOUT_LHS,
	ANIM_STD_GETOUT_LO_LHS,
	ANIM_STD_CAR_CLOSE_LHS, // 81
	ANIM_STD_CAR_ALIGN_DOOR_RHS,
	ANIM_STD_CAR_ALIGNHI_DOOR_RHS,
	ANIM_STD_CAR_OPEN_DOOR_RHS,
	ANIM_STD_CARDOOR_LOCKED_RHS,
	ANIM_STD_CAR_PULL_OUT_PED_RHS,
	ANIM_STD_CAR_PULL_OUT_PED_LO_RHS, // 85
	ANIM_STD_CAR_GET_IN_RHS,
	ANIM_STD_CAR_GET_IN_LO_RHS,
	ANIM_STD_CAR_CLOSE_DOOR_RHS,
	ANIM_STD_CAR_CLOSE_DOOR_LO_RHS,
	ANIM_STD_CAR_SHUFFLE_RHS,
	ANIM_STD_CAR_SHUFFLE_LO_RHS, // 91
	ANIM_STD_CAR_SIT,
	ANIM_STD_CAR_SIT_LO,
	ANIM_STD_CAR_SIT_P,
	ANIM_STD_CAR_SIT_P_LO,
	ANIM_STD_CAR_DRIVE_LEFT,
	ANIM_STD_CAR_DRIVE_RIGHT,
	ANIM_STD_CAR_DRIVE_LEFT_LO,
	ANIM_STD_CAR_DRIVE_RIGHT_LO, // 97
	ANIM_STD_CAR_DRIVEBY_LEFT,
	ANIM_STD_CAR_DRIVEBY_RIGHT,
	ANIM_STD_CAR_DRIVEBY_LEFT_LO,
	ANIM_STD_CAR_DRIVEBY_RIGHT_LO,
	ANIM_STD_CAR_LOOKBEHIND, // 105
	ANIM_STD_BOAT_DRIVE,
	ANIM_STD_BOAT_DRIVE_LEFT,
	ANIM_STD_BOAT_DRIVE_RIGHT,
	ANIM_STD_BOAT_LOOKBEHIND, // 110
	ANIM_STD_BIKE_PICKUP_LHS,
	ANIM_STD_BIKE_PICKUP_RHS,
	ANIM_STD_BIKE_PULLUP_LHS,
	ANIM_STD_BIKE_PULLUP_RHS,
	ANIM_STD_BIKE_ELBOW_LHS,
	ANIM_STD_BIKE_ELBOW_RHS,
	ANIM_STD_BIKE_FALLOFF,
	ANIM_STD_BIKE_FALLBACK, // 114
	ANIM_STD_GETOUT_RHS,
	ANIM_STD_GETOUT_LO_RHS,
	ANIM_STD_CAR_CLOSE_RHS,
	ANIM_STD_CAR_HOOKERTALK,
	ANIM_STD_TRAIN_GETIN,
	ANIM_STD_TRAIN_GETOUT,
	ANIM_STD_CRAWLOUT_LHS,
	ANIM_STD_CRAWLOUT_RHS,
	ANIM_STD_ROLLOUT_LHS,
	ANIM_STD_ROLLOUT_RHS, // 122
	ANIM_STD_GET_UP,
	ANIM_STD_GET_UP_LEFT,
	ANIM_STD_GET_UP_RIGHT,
	ANIM_STD_GET_UP_FRONT,
	ANIM_STD_JUMP_LAUNCH,
	ANIM_STD_JUMP_GLIDE,
	ANIM_STD_JUMP_LAND, // 132
	ANIM_STD_FALL,
	ANIM_STD_FALL_GLIDE,
	ANIM_STD_FALL_LAND,
	ANIM_STD_FALL_COLLAPSE,
	ANIM_STD_FALL_ONBACK,
	ANIM_STD_FALL_ONFRONT,
	ANIM_STD_EVADE_STEP,
	ANIM_STD_EVADE_DIVE, // 139
	ANIM_STD_COMMANDO_ROLL, // 147, new in LCS
	ANIM_STD_XPRESS_SCRATCH,
	ANIM_STD_ROADCROSS,
	ANIM_STD_TURN180,
	ANIM_STD_ARREST,
	ANIM_STD_DROWN,
	ANIM_STD_DUCK_DOWN,
	ANIM_STD_DUCK_LOW,
	ANIM_STD_DUCK_WEAPON,
	ANIM_STD_RBLOCK_SHOOT, // 148
	ANIM_STD_HANDSUP,
	ANIM_STD_HANDSCOWER,
	ANIM_STD_PARTIAL_FUCKU,
	ANIM_STD_PHONE_IN,
	ANIM_STD_PHONE_OUT,
	ANIM_STD_PHONE_TALK,
	ANIM_STD_SEAT_DOWN,
	ANIM_STD_SEAT_UP,
	ANIM_STD_SEAT_IDLE,
	ANIM_STD_SEAT_RVRS,
	ANIM_STD_ATM,
	ANIM_STD_ABSEIL, // 157
	ANIM_STD_NUM, // 169
	ANIM_STD_VAN_OPEN_DOOR_REAR_LHS,
	ANIM_STD_VAN_GET_IN_REAR_LHS,
	ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS,
	ANIM_STD_VAN_GET_OUT_REAR_LHS,
	ANIM_STD_VAN_OPEN_DOOR_REAR_RHS,
	ANIM_STD_VAN_GET_IN_REAR_RHS,
	ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS,
	ANIM_STD_VAN_GET_OUT_REAR_RHS, // 170
	ANIM_STD_COACH_OPEN_LHS,
	ANIM_STD_COACH_OPEN_RHS,
	ANIM_STD_COACH_GET_IN_LHS,
	ANIM_STD_COACH_GET_IN_RHS,
	ANIM_STD_COACH_GET_OUT_LHS, // 178
	ANIM_BIKE_RIDE,
	ANIM_BIKE_READY,
	ANIM_BIKE_LEFT,
	ANIM_BIKE_RIGHT,
	ANIM_BIKE_LEANB,
	ANIM_BIKE_LEANF,
	ANIM_BIKE_WALKBACK,
	ANIM_BIKE_JUMPON_LHS,
	ANIM_BIKE_JUMPON_RHS,
	ANIM_BIKE_KICK,
	ANIM_BIKE_HIT, // 183
	ANIM_BIKE_GETOFF_LHS,
	ANIM_BIKE_GETOFF_RHS,
	ANIM_BIKE_GETOFF_BACK,
	ANIM_BIKE_DRIVEBY_LHS,
	ANIM_BIKE_DRIVEBY_RHS,
	ANIM_BIKE_DRIVEBY_FORWARD,
	ANIM_BIKE_RIDE_P, // 194
	ANIM_ATTACK_1,
	ANIM_ATTACK_2,
	ANIM_ATTACK_EXTRA1,
	ANIM_ATTACK_EXTRA2,
	ANIM_ATTACK_3, // 201
	ANIM_WEAPON_FIRE = ANIM_ATTACK_1,
	ANIM_WEAPON_CROUCHFIRE,
	ANIM_WEAPON_FIRE_2ND = ANIM_WEAPON_CROUCHFIRE,
	ANIM_WEAPON_RELOAD,
	ANIM_WEAPON_CROUCHRELOAD,
	ANIM_WEAPON_FIRE_3RD,
	ANIM_THROWABLE_THROW = ANIM_ATTACK_1,
	ANIM_THROWABLE_THROWU,
	ANIM_THROWABLE_START_THROW,
	ANIM_MELEE_ATTACK = ANIM_ATTACK_1,
	ANIM_MELEE_ATTACK_2ND,
	ANIM_MELEE_ATTACK_START,
	ANIM_MELEE_IDLE_FIGHTMODE,
	ANIM_MELEE_ATTACK_FINISH,
	ANIM_SUNBATHE_IDLE,
	ANIM_SUNBATHE_DOWN,
	ANIM_SUNBATHE_UP,
	ANIM_SUNBATHE_ESCAPE,
	ANIM_MEDIC_CPR, // 206
	ANIM_PLAYER_IDLE1,
	ANIM_PLAYER_IDLE2,
	ANIM_PLAYER_IDLE3,
	ANIM_PLAYER_IDLE4, // 211
	ANIM_RIOT_ANGRY,
	ANIM_RIOT_ANGRY_B,
	ANIM_RIOT_CHANT,
	ANIM_RIOT_PUNCHES,
	ANIM_RIOT_SHOUT,
	ANIM_RIOT_CHALLENGE,
	ANIM_RIOT_FUCKYOU, // 215
	ANIM_STRIP_A,
	ANIM_STRIP_B,
	ANIM_STRIP_C,
	ANIM_STRIP_D,
	ANIM_STRIP_E,
	ANIM_STRIP_F,
	ANIM_STRIP_G, // 222
	ANIM_MPNOTE,
	ANIM_MPNOTE_LOOP // 229; 231..272 are the scripted animations of single missions
};
enum AssocGroupId {
	ASSOCGRP_STD,
	ASSOCGRP_VAN,
	ASSOCGRP_COACH,
	ASSOCGRP_BIKE_STANDARD,
	ASSOCGRP_BIKE_VESPA,
	ASSOCGRP_BIKE_HARLEY,
	ASSOCGRP_BIKE_DIRT,
	ASSOCGRP_UNARMED,
	ASSOCGRP_SCREWDRIVER,
	ASSOCGRP_KNIFE,
	ASSOCGRP_BASEBALLBAT,
	ASSOCGRP_GOLFCLUB,
	ASSOCGRP_CHAINSAW,
	ASSOCGRP_PYTHON,
	ASSOCGRP_COLT,
	ASSOCGRP_SHOTGUN,
	ASSOCGRP_BUDDY,
	ASSOCGRP_TEC,
	ASSOCGRP_UZI,
	ASSOCGRP_RIFLE,
	ASSOCGRP_M60,
	ASSOCGRP_SNIPER,
	ASSOCGRP_THROW,
	ASSOCGRP_FLAMETHROWER, // 7
	ASSOCGRP_ROCKETLAUNCHER, // 24, new in LCS
	ASSOCGRP_MEDIC,
	ASSOCGRP_SUNBATHE,
	ASSOCGRP_PLAYER_IDLE,
	ASSOCGRP_RIOT,
	ASSOCGRP_STRIP,
	ASSOCGRP_LANCE, // 25
	ASSOCGRP_PLAYER,
	ASSOCGRP_PLAYERROCKET,
	ASSOCGRP_PLAYER1ARMED,
	ASSOCGRP_PLAYER2ARMED,
	ASSOCGRP_PLAYERBBBAT, // 31
	ASSOCGRP_AICHAINSAW, // 36, new in LCS
	ASSOCGRP_PLAYERCHAINSAW,
	ASSOCGRP_SHUFFLE,
	ASSOCGRP_OLD,
	ASSOCGRP_GANG1,
	ASSOCGRP_GANG2,
	ASSOCGRP_FAT,
	ASSOCGRP_OLDFAT,
	ASSOCGRP_JOGGER,
	ASSOCGRP_WOMAN,
	ASSOCGRP_WOMANSHOP,
	ASSOCGRP_BUSYWOMAN,
	ASSOCGRP_SEXYWOMAN,
	ASSOCGRP_FATWOMAN,
	ASSOCGRP_OLDWOMAN,
	ASSOCGRP_JOGWOMAN,
	ASSOCGRP_PANICCHUNKY,
	ASSOCGRP_SKATE, // 37
	ASSOCGRP_PLAYERBACK,
	ASSOCGRP_PLAYERLEFT,
	ASSOCGRP_PLAYERRIGHT,
	ASSOCGRP_ROCKETBACK,
	ASSOCGRP_ROCKETLEFT,
	ASSOCGRP_ROCKETRIGHT, // 54
	ASSOCGRP_MPNOTE // 60; 61..79 belong to single missions
};
enum {
	ASSOC_RUNNING = 1,
	ASSOC_REPEAT = 2,
	ASSOC_DELETEFADEDOUT = 4,
	ASSOC_FADEOUTWHENDONE = 8,
	ASSOC_PARTIAL = 0x10,
	ASSOC_MOVEMENT = 0x20,
	ASSOC_HAS_TRANSLATION = 0x40,
	ASSOC_HAS_X_TRANSLATION = 0x80,
	ASSOC_WALK = 0x100,
	ASSOC_IDLE = 0x200,
	ASSOC_NOWALK = 0x400,
	ASSOC_BLOCK = 0x800,
	ASSOC_FRONTAL = 0x1000,
	ASSOC_DRIVING = 0x2000
};
class CVector2D;
struct RslQuat {
	RslV3 imag;
	float real;
};
#ifndef LCS_LIBRW
struct RslTAnimInterpFrame {
	RslTAnimInterpFrame *prev;
	float time;
	RslQuat q;
	RslV3 t;
}; // size 0x24, rotation at 0x8 ok, translation at 0x18 ok
struct RslTAnimAnimation {
	int32 unk_0, numFrames, flags;
	float duration;
	RslTAnimInterpFrame *frames;
}; // size 0x14, 0x4.. ok
typedef RslTAnimInterpFrame RslTAnimKeyFrame; // a frame of RslTAnimAnimation, name ours
inline RslTAnimKeyFrame *
RslTAnimAnimationGetFrames(RslTAnimAnimation *anim)
{
	return anim->frames;
}
#else
struct RslTAnimInterpFrame {
	rw::HAnimKeyFrame *keyFrame1, *keyFrame2;
	RslQuat q;
	RslV3 t;
}; // rw::HAnimInterpFrame
struct RslTAnimKeyFrame {
	rw::HAnimKeyFrame *prev;
	float time;
	RslQuat q;
	RslV3 t;
}; // rw::HAnimKeyFrame
inline RslTAnimKeyFrame *
RslTAnimAnimationGetFrames(RslTAnimAnimation *anim)
{
	return (RslTAnimKeyFrame *)anim->keyframes;
}
#endif
enum RslTAnimTreeFlag { rslTANIM_NOMATRICES = 2 }; // name ours
class CVector;
class CVector2D;
struct AnimBlendNodeData { // size 0x18
	enum {
		IGNORE_ROTATION = 2,
		IGNORE_TRANSLATION = 4,
		VELOCITY_EXTRACTION = 8,
		VELOCITY_EXTRACTION_3D = 0x10,
		OFFSCREEN = 0x20
	};
	uint8 flag; // 0x0 ok
	RslV3 resetPos; // 0x4
	union {
		RslTAnimInterpFrame *hanimFrame;
		RslNode *node;
	}; // 0x10 ok
	int32 nodeID; // 0x14 ok
};
class CAnimBlendSequence;
class CAnimBlendTree {
public: // size 0x24 (the hierarchy of Vice City)
	CAnimBlendSequence *sequences; // 0x00 ok
	char name[0x18]; // 0x04 ok, strncpy with 24
	int16 numSequences; // 0x1C ok
	int16 unk_1E;
	float totalLength; // 0x20 ok
	void Shutdown();
	void SetName(const char *name);
	void CalcTotalTime();
	void RemoveQuaternionFlips();
	void RemoveAnimSequences();
};
struct CAnimBlendLink {
	CAnimBlendLink *next, *prev;
};
struct CAnimBlendElementGroupData { // size 0x14, after CAnimBlendClumpData of Vice City
	CAnimBlendLink link; // 0x0
	int32 numNodes;  // 0x8
	union {
		CVector *velocity3d;
		CVector2D *velocity2d;
	}; // 0xC ok
	AnimBlendNodeData *nodes; // 0x10 ok
	void PrependLink(CAnimBlendLink *l)
	{
		if (link.next)
			link.next->prev = l;
		l->next = link.next;
		l->prev = &link;
		link.next = l;
	} // name ours
	CAnimBlendElementGroupData(); // 0x337D88
	~CAnimBlendElementGroupData();
	void SetNumberOfBones(int32 n);
	void ForAllNodes(void (*callback)(AnimBlendNodeData *, void *), void *arg);
};
class CAnimBlendNode;
struct CAnimBlock;
class CAnimBlendAssociation {
public: // size 0x44
	CAnimBlendAssociation *next, *prev; // 0x00
	uint16 flags;  // 0x08 ok
	int16 unk_A;
	float timeStep;  // 0x0C ok
	float blendAmount; // 0x10 ok
	int32 unk_14;  // 0x14, set to 0 by the constructors
	int32 numNodes;  // 0x18 ok
	CAnimBlendNode *nodes; // 0x1C ok
	CAnimBlendTree *hierarchy; // 0x20 ok
	float blendDelta; // 0x24 ok
	float currentTime; // 0x28 ok
	float speed;  // 0x2C ok
	int16 animId;  // 0x30 ok
	int16 GetAnimId() const { return animId; } // name ours; keeps separate compares apart (CPed::PlayFootSteps)
	int16 groupId;  // 0x32 ok, CAnimBlendAssocGroup::CreateAssociations
	int32 callbackType; // 0x34 ok, 1 = finish, 2 = delete
	void (*callback)(CAnimBlendAssociation *, void *); // 0x38 ok
	void *callbackArg; // 0x3C ok
	int32 unk_40;  // 0x40, 0 in the constructor, 1 in CAnimManager::AddAnimation
	float GetBlendAmount(float weight) { return flags & ASSOC_PARTIAL ? blendAmount : blendAmount * weight; }
	bool IsRunning() { return !!(flags & ASSOC_RUNNING); }
	bool IsRepeating() { return !!(flags & ASSOC_REPEAT); }
	bool IsPartial() { return !!(flags & ASSOC_PARTIAL); }
	bool IsMovement() { return !!(flags & ASSOC_MOVEMENT); }
	void SetRun() { flags |= ASSOC_RUNNING; }
	float GetTimeLeft() { return hierarchy->totalLength - currentTime; }
	float GetCurrentTime() const { return currentTime; } // name ours
	float GetTotalLength() const { return hierarchy->totalLength; } // name ours
	float GetTimeStep() const { return timeStep; } // name ours
	float GetProgress() { return currentTime / hierarchy->totalLength; }
	CAnimBlendAssociation();
	CAnimBlendAssociation(CAnimBlendAssociation &other);
	~CAnimBlendAssociation();
	void SetCurrentTime(float time);
	void SyncAnimation(CAnimBlendAssociation *other);
	CAnimBlendNode *GetNode(int32 i);
	void Start(float time);
	void SetDeleteCallback(void (*callback)(CAnimBlendAssociation *, void *), void *arg);
	void SetFinishCallback(void (*callback)(CAnimBlendAssociation *, void *), void *arg);
	void Remove();
	void Init(RslElementGroup *group, CAnimBlendTree *hier);
	void Init(CAnimBlendAssociation &other);
	void AllocateAnimBlendNodeArray(int32 n);
	void FreeAnimBlendNodeArray();
	void SetBlend(float amount, float delta)
	{
		blendAmount = amount;
		blendDelta = delta;
	} // inline in the original
	bool UpdateTime(float timeDelta, float relSpeed);
	bool UpdateBlend(float timeDelta);
	void SetFlags(int32 f) { flags |= f; }
	uint32 HasFlag(uint32 f) const { return flags & f; } // name ours
	void ClearFlags(int32 f) { flags &= ~f; } // name ours: CPlayerPed::SetRealMoveAnim has the mask as -2 in a register
	void SetAnimId(int32 id) { animId = id; } // names ours; the original reads the words whole
	void SetGroupId(int32 id) { groupId = id; }
};
class CAnimBlendAssocGroup {
public: // size 0x14
	CAnimBlock *animBlock; // 0x00 ok
	CAnimBlendAssociation *assocList; // 0x04 ok
	int32 numAssociations; // 0x08 ok
	int32 firstAnimId; // 0x0C ok
	int32 groupId; // 0x10 ok
	CAnimBlendAssocGroup(); // 1b9678, clears the first four words
	void CreateAssociations(const char *name);
	void CreateAssociations(const char *blockName, const char *animNames, const char *modelNames, int32 stride);
	void CreateAssociations(const char *blockName, RslElementGroup *group, const char **animNames, int32 numAssocs);
	void DestroyAssociations();
	CAnimBlendAssociation *GetAnimation(const char *name);
	CAnimBlendAssociation *GetAnimation(uint32 id);
	CAnimBlendAssociation *CopyAnimation(const char *name);
	CAnimBlendAssociation *CopyAnimation(uint32 id);
	int32 GetNumAssociations() const { return numAssociations; }
};
struct CAnimBlock {
	char name[20];
	bool4 isLoaded;
	int16 refCount;
	int32 firstIndex, numAnims;
	void *chunk;
}; // size 0x28, refCount at 0x18 ok
struct RslStream;
struct AnimAssocDesc {
	int32 animId, flags;
};
struct AnimAssocDefinition {
	const char *name, *blockName;
	int32 modelIndex, numAnims;
	const char **animNames;
	AnimAssocDesc *animDescs;
}; // size 0x18
#define NUM_ANIM_ASSOC_GROUPS 84 // loops of CreateAnimAssocGroups and RemoveAnimBlock
class CAnimManager {
public:
	static AnimAssocDefinition ms_aAnimAssocDefinitions[NUM_ANIM_ASSOC_GROUPS]; // 0x399A68
	static CAnimBlock *GetAnimationBlock(const char *name);
	static int32 GetAnimationBlockIndex(const char *name);
	static CAnimBlendTree *GetAnimation(const char *name, CAnimBlock *block);
	static const char *GetAnimGroupName(AssocGroupId group);
	static CAnimBlendAssociation *CreateAnimAssociation(AssocGroupId group, AnimationId anim);
	static CAnimBlendAssociation *GetAnimAssociation(AssocGroupId group, AnimationId anim);
	static CAnimBlendAssociation *AddAnimation(RslElementGroup *clump, AssocGroupId group, AnimationId anim);
	static CAnimBlendAssociation *AddAnimationAndSync(
		RslElementGroup *clump, CAnimBlendAssociation *sync, AssocGroupId group, AnimationId anim);
	static CAnimBlendAssociation *BlendAnimation(
		RslElementGroup *clump, AssocGroupId group, AnimationId anim, float delta);
	static void CreateAnimAssocGroups();
	struct Data {
		CAnimBlendTree *trees;
		CAnimBlock *animBlocks;
		int32 numAnimations, numAnimBlocks;
		CAnimBlendAssocGroup *assocGroups;
	}; // size 0x14 ok (the next object in GAME.DTZ)	// name ours; the trees of all animations at 0x0, groups at 0x10
	static Data *mspInst;
	static CAnimBlock *GetAnimationBlock(int32 block) { return &mspInst->animBlocks[block]; }
	static void LoadAnimBlock(int32 block, void *data, void *chunk);
	static void LoadAnimFile(RslStream *stream, bool compress, const char (*uncompressedAnims)[32]);
	static void RemoveLastAnimFile(bool all);
	static void RemoveAnimBlock(int32 block);
	static void AddAnimBlockRef(int32 block);
	static void RemoveAnimBlockRef(int32 block);
	static void RemoveAnimBlockRefWithoutDelete(int32 block);
	static int32 GetNumRefsToAnimBlock(int32 block);
	static bool IsAnimPlaying(RslElementGroup *clump, AnimationId anim);
};
CAnimBlendAssociation *RslAnimBlendElementGroupGetFirstAssociation(RslElementGroup *group);
CAnimBlendAssociation *RslAnimBlendElementGroupGetFirstAssociation(RslElementGroup *group, uint32 mask);
CAnimBlendAssociation *RslAnimBlendElementGroupGetAssociation(RslElementGroup *group, uint32 id);
CAnimBlendAssociation *RslAnimBlendGetNextAssociation(CAnimBlendAssociation *assoc);
CAnimBlendAssociation *RslAnimBlendGetNextAssociation(CAnimBlendAssociation *assoc, uint32 mask);
void RslAnimBlendElementGroupSetBlendDeltas(RslElementGroup *group, uint32 mask, float delta);
void RslAnimBlendElementGroupRemoveAssociations(RslElementGroup *group, uint32 mask);
void RslAnimBlendElementGroupRemoveAllAssociations(RslElementGroup *group);
void RslAnimBlendElementGroupInit(RslElementGroup *group);
AnimBlendNodeData *RslAnimBlendElementGroupFindNode(
	RslElementGroup *group, const char *name); // the second argument is the key of the name in LCS
AnimBlendNodeData *RslAnimBlendElementGroupFindBone(RslElementGroup *group, uint32 bone);
void RslAnimBlendElementGroupFillNodeArray(RslElementGroup *group, AnimBlendNodeData **nodes);
bool RslAnimBlendElementGroupIsInitialized(RslElementGroup *group);
enum RslOpCombineType { rslCOMBINEREPLACE, rslCOMBINEPRECONCAT, rslCOMBINEPOSTCONCAT };
RslMatrix *RslMatrixTransform(RslMatrix *matrix, const RslMatrix *transform, RslOpCombineType op);
RslQuat *RslQuatRotate(RslQuat *quat, const RslV3 *axis, float angle, RslOpCombineType op);
void RslQuatConvertToMatrix(const RslQuat *quat, RslMatrix *matrix);
RslMatrix *RslMatrixCreate();
RslMatrix *RslMatrixTransform(RslMatrix *matrix, const RslMatrix *transform, RslOpCombineType op);
int32 RslTAnimIDGetIndex(RslTAnimTree *tree, int32 id);
RslMatrix *RslTAnimTreeGetMatrixArray(RslTAnimTree *tree);
enum RslStreamType { rslSTREAMFILENAME = 2 };
enum RslStreamAccessType { rslSTREAMREAD = 1 };
RslStream *RslStreamOpen(RslStreamType type, RslStreamAccessType access, const void *data);
bool RslStreamClose(RslStream *stream, void *data);
RslStream *RslStreamSkip(RslStream *stream, uint32 offset);
uint32 RslStreamRead(RslStream *stream, void *buf, uint32 len);
