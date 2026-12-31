// CAnimManager (0x1F72D0-0x1F8760) and the table of animation groups. Shape after animation/AnimManager.cpp of reVC,
// code and data from LCS. The tables were generated from the executable (0x398980-0x399A68 and the small data at
// 0x3D7ED0).
#include "animblend.h"
#include "modelinfo.h"
#include "general.h"

struct RslStream;
uint32 RslStreamRead(RslStream *stream, void *buffer, uint32 length);
extern "C" int strncmp(const char *, const char *, size_t);
uint32 EnsureSpaceForBigFile(uint32 size);
void AnimBlockRemoved(int32 block);

// 0x398980
static const char *aManNames[] = {
	"walk_civi",
	"run_civi",
	"sprint_panic",
	"idle_stance",
	"walk_start",
	"run_stop",
	"run_stopR",
	"idle_hbhb",
	"idle_hbhb",
	"idle_tired",
	"idle_armed",
	"idle_chat",
	"idle_taxi",
	"KO_shot_front",
	"KO_shot_front",
	"KO_shot_front",
	"KO_shot_front",
	"KO_shot_face",
	"KO_shot_stom",
	"KO_shot_arml",
	"KO_shot_armR",
	"KO_shot_legl",
	"KO_shot_legR",
	"BIKE_fall_off",
	"BIKE_fall_off",
	"KO_skid_front",
	"KO_spin_R",
	"KO_skid_back",
	"KO_spin_L",
	"SHOT_partial",
	"SHOT_leftP",
	"SHOT_partial",
	"SHOT_rightP",
	"HIT_front",
	"HIT_L",
	"HIT_back",
	"HIT_R",
	"FLOOR_hit",
	"HIT_wall",
	"FLOOR_hit_f",
	"HIT_behind",
	"FIGHTIDLE",
	"FIGHT2IDLE",
	"FIGHTsh_F",
	"FIGHTppunch",
	"l_hook",
	"r_hook",
	"uppercut",
	"headbutt",
	"frontkick",
	"roundhouse",
	"hit_l_hook",
	"hit_r_hook",
	"hit_uppercut",
	"hit_headbutt",
	"hit_frontkick",
	"hit_rhouse",
	"bomber",
	"punchR",
	"FIGHTppunch",
	"KICK_floor",
	"WEAPON_throwu",
	"FIGHTsh_back",
	"car_jackedRHS",
	"car_LjackedRHS",
	"car_jackedLHS",
	"car_LjackedLHS",
	"CAR_Qjack",
	"CAR_Qjacked",
	"CAR_align_LHS",
	"CAR_alignHI_LHS",
	"CAR_open_LHS",
	"CAR_doorlocked_LHS",
	"CAR_pullout_LHS",
	"CAR_pulloutL_LHS",
	"CAR_getin_LHS",
	"CAR_getinL_LHS",
	"CAR_closedoor_LHS",
	"CAR_closedoorL_LHS",
	"CAR_rolldoor",
	"CAR_rolldoorLO",
	"CAR_jumpin_LHS",
	"CAR_getout_LHS",
	"CAR_getoutL_LHS",
	"CAR_close_LHS",
	"CAR_align_RHS",
	"CAR_alignHI_RHS",
	"CAR_open_RHS",
	"CAR_doorlocked_RHS",
	"CAR_pullout_RHS",
	"CAR_pulloutL_RHS",
	"CAR_getin_RHS",
	"CAR_getinL_RHS",
	"CAR_closedoor_RHS",
	"CAR_closedoorL_RHS",
	"CAR_shuffle_RHS",
	"CAR_Lshuffle_RHS",
	"CAR_sit",
	"CAR_Lsit",
	"CAR_sitp",
	"CAR_sitpLO",
	"DRIVE_L",
	"Drive_R",
	"Drive_LO_l",
	"Drive_LO_R",
	"Driveby_L",
	"Driveby_R",
	"DrivebyL_L",
	"DrivebyL_R",
	"CAR_LB",
	"DRIVE_BOAT",
	"DRIVE_BOAT_L",
	"DRIVE_BOAT_R",
	"DRIVE_BOAT_back",
	"BIKE_pickupR",
	"BIKE_pickupL",
	"BIKE_pullupR",
	"BIKE_pullupL",
	"BIKE_elbowR",
	"BIKE_elbowL",
	"BIKE_fall_off",
	"BIKE_fallR",
	"CAR_getout_RHS",
	"CAR_getoutL_RHS",
	"CAR_close_RHS",
	"car_hookertalk",
	"TRAIN_getin",
	"TRAIN_getout",
	"CAR_crawloutRHS",
	"CAR_crawloutRHS",
	"CAR_rollout_LHS",
	"CAR_rollout_RHS",
	"Getup",
	"Getup",
	"Getup",
	"Getup_front",
	"JUMP_launch",
	"JUMP_glide",
	"JUMP_land",
	"FALL_fall",
	"FALL_glide",
	"FALL_land",
	"FALL_collapse",
	"FALL_back",
	"FALL_front",
	"EV_step",
	"EV_dive",
	"commando_roll",
	"XPRESSscratch",
	"roadcross",
	"TURN_180",
	"ARRESTgun",
	"DROWN",
	"DUCK_down",
	"DUCK_low",
	"WEAPON_crouch",
	"RBLOCK_Cshoot",
	"handsup",
	"handsCOWER",
	"FUCKU",
	"PHONE_in",
	"PHONE_out",
	"PHONE_talk",
	"SEAT_down",
	"SEAT_up",
	"SEAT_idle",
	"SEAT_down",
	"ATM",
	"abseil",
};
// 0x398C28
static AnimAssocDesc aManDescs[] = {
	{ ANIM_STD_WALK, ASSOC_REPEAT | ASSOC_MOVEMENT | ASSOC_HAS_TRANSLATION | ASSOC_WALK },
	{ ANIM_STD_RUN, ASSOC_REPEAT | ASSOC_MOVEMENT | ASSOC_HAS_TRANSLATION | ASSOC_WALK },
	{ ANIM_STD_RUNFAST, ASSOC_REPEAT | ASSOC_MOVEMENT | ASSOC_HAS_TRANSLATION | ASSOC_WALK },
	{ ANIM_STD_IDLE, ASSOC_REPEAT },
	{ ANIM_STD_STARTWALK, ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_RUNSTOP1, ASSOC_DELETEFADEDOUT | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_RUNSTOP2, ASSOC_DELETEFADEDOUT | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_IDLE_CAM, ASSOC_REPEAT | ASSOC_PARTIAL },
	{ ANIM_STD_IDLE_HBHB, ASSOC_REPEAT | ASSOC_PARTIAL },
	{ ANIM_STD_IDLE_TIRED, ASSOC_REPEAT },
	{ ANIM_STD_IDLE_BIGGUN, ASSOC_REPEAT | ASSOC_PARTIAL },
	{ ANIM_STD_CHAT, ASSOC_REPEAT | ASSOC_PARTIAL },
	{ ANIM_STD_HAILTAXI, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_KO_FRONT, ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION | ASSOC_FRONTAL },
	{ ANIM_STD_KO_LEFT, ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION | ASSOC_FRONTAL },
	{ ANIM_STD_KO_BACK, ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION | ASSOC_FRONTAL },
	{ ANIM_STD_KO_RIGHT, ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION | ASSOC_FRONTAL },
	{ ANIM_STD_KO_SHOT_FACE, ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_KO_SHOT_STOMACH, ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION | ASSOC_FRONTAL },
	{ ANIM_STD_KO_SHOT_ARM_L, ASSOC_PARTIAL | ASSOC_FRONTAL },
	{ ANIM_STD_KO_SHOT_ARM_R, ASSOC_PARTIAL | ASSOC_FRONTAL },
	{ ANIM_STD_KO_SHOT_LEG_L, ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_KO_SHOT_LEG_R, ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_SPINFORWARD_LEFT, ASSOC_PARTIAL },
	{ ANIM_STD_SPINFORWARD_RIGHT, ASSOC_PARTIAL },
	{ ANIM_STD_HIGHIMPACT_FRONT, ASSOC_PARTIAL },
	{ ANIM_STD_HIGHIMPACT_LEFT, ASSOC_PARTIAL },
	{ ANIM_STD_HIGHIMPACT_BACK, ASSOC_PARTIAL | ASSOC_FRONTAL },
	{ ANIM_STD_HIGHIMPACT_RIGHT, ASSOC_PARTIAL },
	{ ANIM_STD_HITBYGUN_FRONT, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_NOWALK },
	{ ANIM_STD_HITBYGUN_LEFT, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_NOWALK },
	{ ANIM_STD_HITBYGUN_BACK, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_NOWALK },
	{ ANIM_STD_HITBYGUN_RIGHT, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_NOWALK },
	{ ANIM_STD_HIT_FRONT, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_HIT_LEFT, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_HIT_BACK, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_HIT_RIGHT, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_HIT_FLOOR, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL },
	{ ANIM_STD_HIT_WALL, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_HIT_FLOOR_FRONT, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_FRONTAL },
	{ ANIM_STD_HIT_BEHIND, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_FIGHT_IDLE, ASSOC_REPEAT },
	{ ANIM_STD_FIGHT_2IDLE, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_FIGHT_SHUFFLE_F, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_PARTIAL_PUNCH, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_NOWALK },
	{ ANIM_STD_FIGHT_LHOOK, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_FIGHT_RHOOK, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_FIGHT_UPPERCUT, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_FIGHT_HEADBUTT, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_FIGHT_FRONTKICK, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_FIGHT_ROUNDHOUSE, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_HIT_LHOOK, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_HIT_RHOOK, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_HIT_UPPERCUT, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_HIT_HEADBUTT, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_HIT_FRONTKICK, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_HIT_ROUNDHOUSE, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_DETONATE, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_PUNCH, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_PARTIALPUNCH, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_KICKGROUND, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_THROW_UNDER, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_FIGHT_SHUFFLE_B, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_JACKEDCAR_RHS, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL },
	{ ANIM_STD_JACKEDCAR_LO_RHS, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL },
	{ ANIM_STD_JACKEDCAR_LHS, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL },
	{ ANIM_STD_JACKEDCAR_LO_LHS, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL },
	{ ANIM_STD_QUICKJACK, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_QUICKJACKED, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL },
	{ ANIM_STD_CAR_ALIGN_DOOR_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CAR_ALIGNHI_DOOR_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CAR_OPEN_DOOR_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CARDOOR_LOCKED_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CAR_PULL_OUT_PED_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CAR_PULL_OUT_PED_LO_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CAR_GET_IN_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CAR_GET_IN_LO_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CAR_CLOSE_DOOR_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CAR_CLOSE_DOOR_LO_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LO_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CAR_JUMP_IN_LO_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_GETOUT_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_GETOUT_LO_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CAR_CLOSE_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CAR_ALIGN_DOOR_RHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CAR_ALIGNHI_DOOR_RHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CAR_OPEN_DOOR_RHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CARDOOR_LOCKED_RHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CAR_PULL_OUT_PED_RHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CAR_PULL_OUT_PED_LO_RHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CAR_GET_IN_RHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CAR_GET_IN_LO_RHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CAR_CLOSE_DOOR_RHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CAR_CLOSE_DOOR_LO_RHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CAR_SHUFFLE_RHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CAR_SHUFFLE_LO_RHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CAR_SIT, ASSOC_DELETEFADEDOUT },
	{ ANIM_STD_CAR_SIT_LO, ASSOC_DELETEFADEDOUT },
	{ ANIM_STD_CAR_SIT_P, ASSOC_DELETEFADEDOUT },
	{ ANIM_STD_CAR_SIT_P_LO, ASSOC_DELETEFADEDOUT },
	{ ANIM_STD_CAR_DRIVE_LEFT, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_DRIVING },
	{ ANIM_STD_CAR_DRIVE_RIGHT, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_DRIVING },
	{ ANIM_STD_CAR_DRIVE_LEFT_LO, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_DRIVING },
	{ ANIM_STD_CAR_DRIVE_RIGHT_LO, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_DRIVING },
	{ ANIM_STD_CAR_DRIVEBY_LEFT, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_DRIVING },
	{ ANIM_STD_CAR_DRIVEBY_RIGHT, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_DRIVING },
	{ ANIM_STD_CAR_DRIVEBY_LEFT_LO, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_DRIVING },
	{ ANIM_STD_CAR_DRIVEBY_RIGHT_LO, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_DRIVING },
	{ ANIM_STD_CAR_LOOKBEHIND, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_DRIVING },
	{ ANIM_STD_BOAT_DRIVE, ASSOC_DELETEFADEDOUT | ASSOC_DRIVING },
	{ ANIM_STD_BOAT_DRIVE_LEFT, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_DRIVING },
	{ ANIM_STD_BOAT_DRIVE_RIGHT, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_DRIVING },
	{ ANIM_STD_BOAT_LOOKBEHIND, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_DRIVING },
	{ ANIM_STD_BIKE_PICKUP_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_BIKE_PICKUP_RHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_BIKE_PULLUP_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_BIKE_PULLUP_RHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_BIKE_ELBOW_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_BIKE_ELBOW_RHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_BIKE_FALLOFF, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_BIKE_FALLBACK, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_GETOUT_RHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_GETOUT_LO_RHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CAR_CLOSE_RHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CAR_HOOKERTALK, ASSOC_REPEAT | ASSOC_PARTIAL },
	{ ANIM_STD_TRAIN_GETIN, ASSOC_DELETEFADEDOUT },
	{ ANIM_STD_TRAIN_GETOUT, ASSOC_DELETEFADEDOUT | ASSOC_FADEOUTWHENDONE },
	{ ANIM_STD_CRAWLOUT_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_CRAWLOUT_RHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_ROLLOUT_LHS,
		ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION | ASSOC_HAS_X_TRANSLATION | ASSOC_FRONTAL },
	{ ANIM_STD_ROLLOUT_RHS,
		ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION | ASSOC_HAS_X_TRANSLATION | ASSOC_FRONTAL },
	{ ANIM_STD_GET_UP, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_GET_UP_LEFT, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_GET_UP_RIGHT, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_GET_UP_FRONT, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_JUMP_LAUNCH, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_JUMP_GLIDE, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL },
	{ ANIM_STD_JUMP_LAND, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_FALL, ASSOC_DELETEFADEDOUT },
	{ ANIM_STD_FALL_GLIDE, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL },
	{ ANIM_STD_FALL_LAND, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_FALL_COLLAPSE, ASSOC_REPEAT | ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_FALL_ONBACK, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL },
	{ ANIM_STD_FALL_ONFRONT, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_FRONTAL },
	{ ANIM_STD_EVADE_STEP, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_EVADE_DIVE, ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION | ASSOC_FRONTAL },
	{ ANIM_STD_COMMANDO_ROLL, ASSOC_HAS_TRANSLATION | ASSOC_FRONTAL },
	{ ANIM_STD_XPRESS_SCRATCH, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
	{ ANIM_STD_ROADCROSS, ASSOC_REPEAT | ASSOC_PARTIAL },
	{ ANIM_STD_TURN180, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_ARREST, ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_DROWN, ASSOC_PARTIAL },
	{ ANIM_STD_DUCK_DOWN, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL },
	{ ANIM_STD_DUCK_LOW, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL },
	{ ANIM_STD_DUCK_WEAPON, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL },
	{ ANIM_STD_RBLOCK_SHOOT, ASSOC_RUNNING },
	{ ANIM_STD_HANDSUP, ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_HANDSCOWER, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_STD_PARTIAL_FUCKU, ASSOC_DELETEFADEDOUT | ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_NOWALK },
	{ ANIM_STD_PHONE_IN, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_PHONE_OUT, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_PHONE_TALK, ASSOC_REPEAT | ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL },
	{ ANIM_STD_SEAT_DOWN, ASSOC_DELETEFADEDOUT | ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_SEAT_UP, ASSOC_DELETEFADEDOUT | ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_SEAT_IDLE, ASSOC_REPEAT | ASSOC_DELETEFADEDOUT | ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_SEAT_RVRS, ASSOC_DELETEFADEDOUT | ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_ATM, ASSOC_DELETEFADEDOUT | ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_ABSEIL, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL },
};
// 0x399170
static AnimAssocDesc aMpnoteDescs[] = {
	{ ANIM_MPNOTE, ASSOC_PARTIAL | ASSOC_IDLE },
	{ ANIM_MPNOTE_LOOP, ASSOC_REPEAT | ASSOC_PARTIAL | ASSOC_IDLE },
};
// 0x399180
static AnimAssocDesc aCs_MiscDescs[] = {
	{ 231, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
	{ 232, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
	{ 233, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
	{ 234, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
	{ 235, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
	{ 236, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
	{ 237, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
	{ 238, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
};
// 0x3991C0
static AnimAssocDesc aJdt2Descs[] = {
	{ 241, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
	{ 242, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
};
// 0x3991D0
static AnimAssocDesc aJdt5Descs[] = {
	{ 244, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
	{ 245, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
};
// 0x3991E0
static AnimAssocDesc aJdt6Descs[] = {
	{ 246, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
	{ 247, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
};
// 0x3991F0
static AnimAssocDesc aMar2Descs[] = {
	{ 249, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
	{ 250, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
	{ 251, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
	{ 252, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
};
// 0x399210
static AnimAssocDesc aMar3Descs[] = {
	{ 253, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
	{ 254, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
	{ 255, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
};
// 0x399228
static AnimAssocDesc aSal2Descs[] = {
	{ 257, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
	{ 258, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
};
// 0x399238
static AnimAssocDesc aSal3Descs[] = {
	{ 259, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
	{ 260, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
	{ 261, ASSOC_PARTIAL | ASSOC_IDLE },
};
// 0x399250
static AnimAssocDesc aSal4Descs[] = {
	{ 262, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
	{ 263, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
};
// 0x399260
static AnimAssocDesc aSal6Descs[] = {
	{ 264, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
	{ 265, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
};
// 0x399270
static AnimAssocDesc aVic3Descs[] = {
	{ 268, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
	{ 269, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
};
// 0x399280
static AnimAssocDesc aVic4Descs[] = {
	{ 270, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
	{ 271, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
	{ 272, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
};
// 0x399298
static AnimAssocDesc aTouristDescs[] = {
	{ 274, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
	{ 275, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
	{ 276, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
};
// 0x3992B0
static const char *aCoachNames[] = {
	"COACH_opnL",
	"COACH_opnR",
	"COACH_inL",
	"COACH_inR",
	"COACH_outL",
};
// 0x3992C8
static AnimAssocDesc aCoachDescs[] = {
	{ ANIM_STD_COACH_OPEN_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_COACH_OPEN_RHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_COACH_GET_IN_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_COACH_GET_IN_RHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_COACH_GET_OUT_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
};
// 0x3992F0
static const char *aVanNames[] = {
	"VAN_openL",
	"VAN_getinL",
	"VAN_closeL",
	"VAN_getoutL",
	"VAN_open",
	"VAN_getin",
	"VAN_close",
	"VAN_getout",
};
// 0x399310
static AnimAssocDesc aVanDescs[] = {
	{ ANIM_STD_VAN_OPEN_DOOR_REAR_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_VAN_GET_IN_REAR_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_VAN_GET_OUT_REAR_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_VAN_OPEN_DOOR_REAR_RHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_VAN_GET_IN_REAR_RHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STD_VAN_GET_OUT_REAR_RHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
};
// 0x399350
static const char *aBikesNames[] = {
	"BIKEs_Ride",
	"BIKEs_Still",
	"BIKEs_Left",
	"BIKEs_Right",
	"BIKEs_Back",
	"BIKEs_Fwd",
	"BIKEs_pushes",
	"BIKEs_jumponR",
	"BIKEs_jumponL",
	"BIKEs_kick",
	"BIKEs_hit",
	"BIKEs_getoffRHS",
	"BIKEs_getoffLHS",
	"BIKEs_getoffBACK",
	"BIKEs_drivebyLHS",
	"BIKEs_drivebyRHS",
	"BIKEs_drivebyFT",
	"BIKEs_passenger",
};
// 0x399398
static const char *aBikevNames[] = {
	"BIKEv_Ride",
	"BIKEv_Still",
	"BIKEv_Left",
	"BIKEv_Right",
	"BIKEv_Back",
	"BIKEv_Fwd",
	"BIKEv_pushes",
	"BIKEv_jumponR",
	"BIKEv_jumponL",
	"BIKEv_kick",
	"BIKEv_hit",
	"BIKEv_getoffRHS",
	"BIKEv_getoffLHS",
	"BIKEv_getoffBACK",
	"BIKEv_drivebyLHS",
	"BIKEv_drivebyRHS",
	"BIKEv_drivebyFT",
	"BIKEv_passenger",
};
// 0x3993E0
static const char *aBikehNames[] = {
	"BIKEh_Ride",
	"BIKEh_Still",
	"BIKEh_Left",
	"BIKEh_Right",
	"BIKEh_Back",
	"BIKEh_Fwd",
	"BIKEh_pushes",
	"BIKEh_jumponR",
	"BIKEh_jumponL",
	"BIKEh_kick",
	"BIKEh_hit",
	"BIKEh_getoffRHS",
	"BIKEh_getoffLHS",
	"BIKEh_getoffBACK",
	"BIKEh_drivebyLHS",
	"BIKEh_drivebyRHS",
	"BIKEh_drivebyFT",
	"BIKEh_passenger",
};
// 0x399428
static const char *aBikedNames[] = {
	"BIKEd_Ride",
	"BIKEd_Still",
	"BIKEd_Left",
	"BIKEd_Right",
	"BIKEd_Back",
	"BIKEd_Fwd",
	"BIKEd_pushes",
	"BIKEd_jumponR",
	"BIKEd_jumponL",
	"BIKEd_kick",
	"BIKEd_hit",
	"BIKEd_getoffRHS",
	"BIKEd_getoffLHS",
	"BIKEd_getoffBACK",
	"BIKEd_drivebyLHS",
	"BIKEd_drivebyRHS",
	"BIKEd_drivebyFT",
	"BIKEd_passenger",
};
// 0x399470
static AnimAssocDesc aBikesDescs[] = {
	{ ANIM_BIKE_RIDE, ASSOC_DELETEFADEDOUT },
	{ ANIM_BIKE_READY, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_DRIVING },
	{ ANIM_BIKE_LEFT, ASSOC_PARTIAL | ASSOC_DRIVING },
	{ ANIM_BIKE_RIGHT, ASSOC_PARTIAL | ASSOC_DRIVING },
	{ ANIM_BIKE_LEANB, ASSOC_PARTIAL | ASSOC_DRIVING },
	{ ANIM_BIKE_LEANF, ASSOC_PARTIAL | ASSOC_DRIVING },
	{ ANIM_BIKE_WALKBACK, ASSOC_REPEAT | ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_DRIVING },
	{ ANIM_BIKE_JUMPON_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_BIKE_JUMPON_RHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_BIKE_KICK, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_BIKE_HIT, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_BIKE_GETOFF_LHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_BIKE_GETOFF_RHS, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_BIKE_GETOFF_BACK, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
	{ ANIM_BIKE_DRIVEBY_LHS, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_DRIVING },
	{ ANIM_BIKE_DRIVEBY_RHS, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_DRIVING },
	{ ANIM_BIKE_DRIVEBY_FORWARD, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_DRIVING },
	{ ANIM_BIKE_RIDE_P, ASSOC_DELETEFADEDOUT | ASSOC_DRIVING },
};
// 0x399500
static const char *aUnarmedNames[] = {
	"punchR",
	"KICK_floor",
	"FIGHTppunch",
};
// 0x399510
static const char *aScrewdrvNames[] = {
	"r_hook",
	"r_hook",
	"FIGHTppunch",
	"FIGHTIDLE",
	"r_hook",
};
// 0x399528
static const char *aKnifeNames[] = {
	"WEAPON_knife_1",
	"WEAPON_knife_2",
	"knife_part",
	"WEAPON_knifeidle",
	"WEAPON_knife_3",
};
// 0x399540
static const char *aBaseballNames[] = {
	"WEAPON_bat_h",
	"WEAPON_bat_v",
	"BAT_PART",
	"WEAPON_bat_h",
	"WEAPON_golfclub",
};
// 0x399558
static const char *aGolfclubNames[] = {
	"WEAPON_bat_h",
	"WEAPON_golfclub",
	"BAT_PART",
	"WEAPON_bat_h",
	"WEAPON_bat_v",
};
// 0x399570
static const char *aChainsawNames[] = {
	"WEAPON_csaw",
	"WEAPON_csawlo",
	"csaw_part",
};
// 0x399580
static const char *aPythonNames[] = {
	"python_fire",
	"python_crouchfire",
	"python_reload",
	"python_crouchreload",
};
// 0x399590
static const char *aColt45Names[] = {
	"colt45_fire",
	"colt45_crouchfire",
	"colt45_reload",
	"colt45_crouchreload",
	"colt45_cop",
};
// 0x3995A8
static const char *aBuddyNames[] = {
	"buddy_fire",
	"buddy_crouchfire",
	"buddy_reload",
};
// 0x3995B8
static const char *aTecNames[] = {
	"TEC_fire",
	"TEC_crouchfire",
	"TEC_reload",
	"TEC_crouchreload",
};
// 0x3995C8
static const char *aUziNames[] = {
	"UZI_fire",
	"UZI_crouchfire",
	"UZI_reload",
	"UZI_crouchreload",
};
// 0x3995D8
static const char *aRifleNames[] = {
	"RIFLE_fire",
	"RIFLE_crouchfire",
	"RIFLE_load",
	"RIFLE_crouchload",
};
// 0x3995E8
static const char *aM60Names[] = {
	"M60_fire",
	"M60_fire",
	"M60_reload",
};
// 0x3995F8
static const char *aSniperNames[] = {
	"sniper_fire",
	"sniper_fire",
	"sniper_reload",
};
// 0x399608
static const char *aGrenadeNames[] = {
	"WEAPON_throw",
	"WEAPON_throwu",
	"WEAPON_start_throw",
};
// 0x399618
static const char *aRocketlaNames[] = {
	"rocket_fire",
	"rocket_fire",
	"rocket_reload",
};
// 0x399628
static AnimAssocDesc aUnarmedDescs[] = {
	{ ANIM_ATTACK_1, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_ATTACK_2, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_ATTACK_EXTRA1, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_NOWALK },
	{ ANIM_ATTACK_EXTRA2, ASSOC_REPEAT },
	{ ANIM_ATTACK_3, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION },
};
// 0x399650
static AnimAssocDesc aPythonDescs[] = {
	{ ANIM_ATTACK_1, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_ATTACK_2, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_ATTACK_EXTRA1, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_ATTACK_EXTRA2, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_ATTACK_3, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
};
// 0x399678
static AnimAssocDesc aBaseballDescs[] = {
	{ ANIM_ATTACK_1, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_ATTACK_2, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_ATTACK_EXTRA1, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_ATTACK_EXTRA2, ASSOC_REPEAT },
	{ ANIM_ATTACK_3, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
};
// 0x3996A0
static const char *aSunbatheNames[] = {
	"bather",
};
// 0x3996B0
static AnimAssocDesc aSunbatheDescs[] = {
	{ ANIM_SUNBATHE_IDLE, ASSOC_REPEAT | ASSOC_PARTIAL },
};
// 0x3996D0
static const char *aPlayidlesNames[] = {
	"stretch",
	"time",
	"shldr",
	"strleg",
};
// 0x3996E0
static AnimAssocDesc aPlayidlesDescs[] = {
	{ ANIM_PLAYER_IDLE1, ASSOC_DELETEFADEDOUT | ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_PLAYER_IDLE2, ASSOC_DELETEFADEDOUT | ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_PLAYER_IDLE3, ASSOC_DELETEFADEDOUT | ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_PLAYER_IDLE4, ASSOC_DELETEFADEDOUT | ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
};
// 0x399700
static const char *aRiotNames[] = {
	"riot_angry",
	"riot_angry_b",
	"riot_chant",
	"riot_punches",
	"riot_shout",
	"riot_challenge",
	"riot_fuku",
};
// 0x399720
static AnimAssocDesc aRiotDescs[] = {
	{ ANIM_RIOT_ANGRY, ASSOC_REPEAT | ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_RIOT_ANGRY_B, ASSOC_REPEAT | ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_RIOT_CHANT, ASSOC_REPEAT | ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_RIOT_PUNCHES, ASSOC_REPEAT | ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_RIOT_SHOUT, ASSOC_REPEAT | ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_RIOT_CHALLENGE, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_RIOT_FUCKYOU, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
};
// 0x399758
static const char *aStripNames[] = {
	"strip_A",
	"strip_B",
	"strip_C",
	"strip_D",
	"strip_E",
	"strip_F",
	"strip_G",
};
// 0x399778
static AnimAssocDesc aStripDescs[] = {
	{ ANIM_STRIP_A, ASSOC_REPEAT | ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STRIP_B, ASSOC_REPEAT | ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STRIP_C, ASSOC_REPEAT | ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STRIP_D, ASSOC_REPEAT | ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STRIP_E, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STRIP_F, ASSOC_REPEAT | ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
	{ ANIM_STRIP_G, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
};
// 0x3997B0
static const char *aPlayerNames[] = {
	"walk_player",
	"run_player",
	"SPRINT_civi",
	"IDLE_STANCE",
	"walk_start",
};
// 0x3997C8
static const char *aPlayerrocketNames[] = {
	"walk_rocket",
	"run_rocket",
	"sprint_rocket",
	"idle_rocket",
	"walk_start_rocket",
};
// 0x3997E0
static const char *aPlayer1ArmedNames[] = {
	"walk_player",
	"run_1armed",
	"SPRINT_civi",
	"IDLE_STANCE",
	"walk_start",
};
// 0x3997F8
static const char *aPlayer2ArmedNames[] = {
	"walk_armed",
	"run_armed",
	"playersprint_armed",
	"idle_armed",
	"walk_start_armed",
};
// 0x399810
static const char *aPlayercsawNames[] = {
	"walk_csaw",
	"run_csaw",
	"sprint_csaw",
	"IDLE_csaw",
	"walk_start_csaw",
};
// 0x399828
static const char *aAicsaw2Names[] = {
	"walk_aicsaw",
	"run_aicsaw",
	"run_aicsaw",
	"IDLE_csaw",
	"walk_start_aicsaw",
};
// 0x399840
static const char *aPlayerbackNames[] = {
	"walk_back",
	"run_back",
	"run_back",
	"IDLE_STANCE",
	"walk_start_back",
};
// 0x399858
static const char *aPlayerleftNames[] = {
	"walk_left",
	"run_left",
	"run_left",
	"IDLE_STANCE",
	"walk_start_left",
};
// 0x399870
static const char *aPlayerrightNames[] = {
	"walk_right",
	"run_right",
	"run_right",
	"IDLE_STANCE",
	"walk_start_right",
};
// 0x399888
static const char *aRocketbackNames[] = {
	"walk_rocket_back",
	"run_rocket_back",
	"run_rocket_back",
	"idle_rocket",
	"walkst_rocket_back",
};
// 0x3998A0
static const char *aRocketleftNames[] = {
	"walk_rocket_left",
	"run_rocket_left",
	"run_rocket_left",
	"idle_rocket",
	"walkst_rocket_left",
};
// 0x3998B8
static const char *aRocketrightNames[] = {
	"walk_rocket_right",
	"run_rocket_right",
	"run_rocket_right",
	"idle_rocket",
	"walkst_rocket_right",
};
// 0x3998D0
static const char *aCs_MiscNames[] = {
	"IDLE_look",
	"IDLE_no",
	"IDLE_yes",
	"IDLE_chat2",
	"IDLE_cough",
	"IDLE_giggle_female",
	"IDLE_tough_chat",
	"IDLE_cell_talk",
};
// 0x3998F0
static const char *aMar2Names[] = {
	"MAR2_cell_answer",
	"MAR2_cell_end",
	"MAR2_cell_talk",
	"MAR2_foot_tap",
};
// 0x399900
static const char *aMar3Names[] = {
	"MAR3_hoochy",
	"MAR3_note_idle",
	"MAR3_note_pick",
};
// 0x399910
static const char *aSal3Names[] = {
	"SAL3_seated_talk",
	"SAL3_seated_idle",
	"SAL3_sit_down",
};
// 0x399920
static const char *aVic4Names[] = {
	"VIC4_carry_box",
	"VIC4_cell_look",
	"VIC4_crate_idle",
};
// 0x399930
static const char *aTouristNames[] = {
	"tourist3",
	"tourist2",
	"tourist1",
};
// 0x399940
static AnimAssocDesc aPlayerleftDescs[] = {
	{ ANIM_STD_WALK, ASSOC_REPEAT | ASSOC_MOVEMENT | ASSOC_HAS_TRANSLATION | ASSOC_HAS_X_TRANSLATION | ASSOC_WALK },
	{ ANIM_STD_RUN, ASSOC_REPEAT | ASSOC_MOVEMENT | ASSOC_HAS_TRANSLATION | ASSOC_HAS_X_TRANSLATION | ASSOC_WALK },
	{ ANIM_STD_RUNFAST, ASSOC_REPEAT | ASSOC_MOVEMENT | ASSOC_HAS_TRANSLATION | ASSOC_HAS_X_TRANSLATION | ASSOC_WALK },
	{ ANIM_STD_IDLE, ASSOC_REPEAT },
	{ ANIM_STD_STARTWALK, ASSOC_HAS_TRANSLATION | ASSOC_HAS_X_TRANSLATION },
};
// 0x399968
static const char *aShuffleNames[] = {
	"WALK_shuffle",
	"RUN_civi",
	"SPRINT_civi",
	"IDLE_STANCE",
};
// 0x399978
static const char *aOldmanNames[] = {
	"walk_old",
	"run_civi",
	"sprint_civi",
	"idle_stance",
};
// 0x399988
static const char *aGang1Names[] = {
	"walk_gang1",
	"run_gang1",
	"sprint_civi",
	"idle_stance",
};
// 0x399998
static const char *aGang2Names[] = {
	"walk_gang2",
	"run_gang1",
	"sprint_civi",
	"idle_stance",
};
// 0x3999A8
static const char *aFatmanNames[] = {
	"walk_fat",
	"run_civi",
	"woman_runpanic",
	"idle_stance",
};
// 0x3999B8
static const char *aOldfatmanNames[] = {
	"walk_fatold",
	"run_fatold",
	"woman_runpanic",
	"idle_stance",
};
// 0x3999C8
static const char *aJoggerNames[] = {
	"JOG_maleA",
	"run_civi",
	"sprint_civi",
	"idle_stance",
};
// 0x3999D8
static const char *aWomanNames[] = {
	"woman_walknorm",
	"woman_run",
	"woman_runpanic",
	"woman_idlestance",
};
// 0x3999E8
static const char *aShoppingNames[] = {
	"woman_walkshop",
	"woman_run",
	"woman_run",
	"woman_idlestance",
};
// 0x3999F8
static const char *aBusywomanNames[] = {
	"woman_walkbusy",
	"woman_run",
	"woman_runpanic",
	"woman_idlestance",
};
// 0x399A08
static const char *aSexywomanNames[] = {
	"woman_walksexy",
	"woman_run",
	"woman_runpanic",
	"woman_idlestance",
};
// 0x399A18
static const char *aOldwomanNames[] = {
	"woman_walkold",
	"woman_run",
	"woman_runpanic",
	"woman_idlestance",
};
// 0x399A28
static const char *aFatwomanNames[] = {
	"walk_fat",
	"woman_run",
	"woman_runpanic",
	"woman_idlestance",
};
// 0x399A38
static const char *aJogwomanNames[] = {
	"JOG_maleB",
	"woman_run",
	"woman_runpanic",
	"woman_idlestance",
};
// 0x399A48
static const char *aPanicchunkyNames[] = {
	"run_fatold",
	"woman_runpanic",
	"woman_runpanic",
	"idle_stance",
};
// 0x399A58
static const char *aSkateNames[] = {
	"skate_run",
	"skate_sprint",
	"skate_sprint",
	"skate_idle",
};
// 0x3D7ED0
static AnimAssocDesc aDonh2Descs[] = {
	{ 239, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
};
// 0x3D7ED8
static AnimAssocDesc aDonh3Descs[] = {
	{ 240, ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_IDLE },
};
// 0x3D7EE0
static AnimAssocDesc aJdt4Descs[] = {
	{ 243, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
};
// 0x3D7EE8
static AnimAssocDesc aMar1Descs[] = {
	{ 248, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
};
// 0x3D7EF0
static AnimAssocDesc aSal1Descs[] = {
	{ 256, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
};
// 0x3D7EF8
static AnimAssocDesc aSal7Descs[] = {
	{ 266, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
};
// 0x3D7F00
static AnimAssocDesc aVic2Descs[] = {
	{ 267, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
};
// 0x3D7F08
static AnimAssocDesc aVic6Descs[] = {
	{ 273, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
};
// 0x3D7F10
static AnimAssocDesc aMac2Descs[] = {
	{ 277, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
};
// 0x3D7F18
static AnimAssocDesc aVic7Descs[] = {
	{ 278, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL | ASSOC_IDLE },
};
// 0x3D7F20
static const char *aShotgunNames[] = {
	"shotgun_fire",
	"shotgun_crouchfire",
};
// 0x3D7F28
static const char *aFlameNames[] = {
	"FLAME_fire",
};
// 0x3D7F40
static const char *aLanceNames[] = {
	"lance",
};
// 0x3D7F50
static const char *aMedicNames[] = {
	"CPR",
};
// 0x3D7F58
static AnimAssocDesc aMedicDescs[] = {
	{ ANIM_MEDIC_CPR, ASSOC_FADEOUTWHENDONE | ASSOC_PARTIAL },
};
// 0x3D7FC0
static const char *aMpnoteNames[] = {
	"MPNote",
	"MPNoteloop",
};
// 0x3D7FD0
static const char *aDonh2Names[] = {
	"DONH2_camera",
};
// 0x3D7FD8
static const char *aDonh3Names[] = {
	"DONH3_happy",
};
// 0x3D7FE0
static const char *aJdt2Names[] = {
	"JDT2_anxious_talk",
	"JDT2_shrug",
};
// 0x3D7FE8
static const char *aJdt4Names[] = {
	"JDT4_dildo_talk",
};
// 0x3D7FF0
static const char *aJdt5Names[] = {
	"JDT5_calm_down",
	"JDT5_point",
};
// 0x3D7FF8
static const char *aJdt6Names[] = {
	"JDT6_pickup",
	"JDT6_doorknock",
};
// 0x3D8000
static const char *aMar1Names[] = {
	"MAR1_skirt",
};
// 0x3D8008
static const char *aSal1Names[] = {
	"SAL1_briefcase_down",
};
// 0x3D8010
static const char *aSal2Names[] = {
	"SAL2_idle_seated",
	"SAL2_seat_to_stand",
};
// 0x3D8018
static const char *aSal4Names[] = {
	"SAL4_dustdown",
	"SAL4_girlrun",
};
// 0x3D8020
static const char *aSal6Names[] = {
	"SAL6_angry_seated",
	"SAL6_idle_seated",
};
// 0x3D8028
static const char *aSal7Names[] = {
	"SAL7_lookout",
};
// 0x3D8030
static const char *aVic2Names[] = {
	"VIC2_point_angry",
};
// 0x3D8038
static const char *aVic3Names[] = {
	"VIC3_waft",
	"VIC3_pickup_roll",
};
// 0x3D8040
static const char *aVic6Names[] = {
	"VIC6_cell_angry",
};
// 0x3D8048
static const char *aMac2Names[] = {
	"MAC2_plead",
};
// 0x3D8050
static const char *aVic7Names[] = {
	"VIC7_prod_with_foot",
};

AnimAssocDefinition CAnimManager::ms_aAnimAssocDefinitions[NUM_ANIM_ASSOC_GROUPS] = {
	// 0x399A68
	{ "man", "ped", 1, 169, aManNames, aManDescs }, // ASSOCGRP_STD
	{ "van", "van", 1, 8, aVanNames, aVanDescs }, // ASSOCGRP_VAN
	{ "coach", "coach", 1, 5, aCoachNames, aCoachDescs }, // ASSOCGRP_COACH
	{ "bikes", "bikes", 1, 18, aBikesNames, aBikesDescs }, // ASSOCGRP_BIKE_STANDARD
	{ "bikev", "bikev", 1, 18, aBikevNames, aBikesDescs }, // ASSOCGRP_BIKE_VESPA
	{ "bikeh", "bikeh", 1, 18, aBikehNames, aBikesDescs }, // ASSOCGRP_BIKE_HARLEY
	{ "biked", "biked", 1, 18, aBikedNames, aBikesDescs }, // ASSOCGRP_BIKE_DIRT
	{ "unarmed", "ped", 1, 3, aUnarmedNames, aUnarmedDescs }, // ASSOCGRP_UNARMED
	{ "screwdrv", "ped", 1, 5, aScrewdrvNames, aUnarmedDescs }, // ASSOCGRP_SCREWDRIVER
	{ "knife", "knife", 1, 5, aKnifeNames, aUnarmedDescs }, // ASSOCGRP_KNIFE
	{ "baseball", "baseball", 1, 5, aBaseballNames, aBaseballDescs }, // ASSOCGRP_BASEBALLBAT
	{ "golfclub", "baseball", 1, 5, aGolfclubNames, aBaseballDescs }, // ASSOCGRP_GOLFCLUB
	{ "chainsaw", "chainsaw", 1, 3, aChainsawNames, aUnarmedDescs }, // ASSOCGRP_CHAINSAW
	{ "python", "python", 1, 4, aPythonNames, aPythonDescs }, // ASSOCGRP_PYTHON
	{ "colt45", "colt45", 1, 5, aColt45Names, aPythonDescs }, // ASSOCGRP_COLT
	{ "shotgun", "shotgun", 1, 2, aShotgunNames, aPythonDescs }, // ASSOCGRP_SHOTGUN
	{ "buddy", "buddy", 1, 3, aBuddyNames, aPythonDescs }, // ASSOCGRP_BUDDY
	{ "tec", "tec", 1, 4, aTecNames, aPythonDescs }, // ASSOCGRP_TEC
	{ "uzi", "uzi", 1, 4, aUziNames, aPythonDescs }, // ASSOCGRP_UZI
	{ "rifle", "rifle", 1, 4, aRifleNames, aPythonDescs }, // ASSOCGRP_RIFLE
	{ "m60", "m60", 1, 3, aM60Names, aPythonDescs }, // ASSOCGRP_M60
	{ "sniper", "sniper", 1, 3, aSniperNames, aPythonDescs }, // ASSOCGRP_SNIPER
	{ "grenade", "grenade", 1, 3, aGrenadeNames, aPythonDescs }, // ASSOCGRP_THROW
	{ "flame", "flame", 1, 1, aFlameNames, aPythonDescs }, // ASSOCGRP_FLAMETHROWER
	{ "rocketla", "rocketla", 1, 3, aRocketlaNames, aPythonDescs }, // ASSOCGRP_ROCKETLAUNCHER
	{ "medic", "medic", 1, 1, aMedicNames, aMedicDescs }, // ASSOCGRP_MEDIC
	{ "sunbathe", "sunbathe", 1, 1, aSunbatheNames, aSunbatheDescs }, // ASSOCGRP_SUNBATHE
	{ "playidles", "playidles", 1, 4, aPlayidlesNames, aPlayidlesDescs }, // ASSOCGRP_PLAYER_IDLE
	{ "riot", "riot", 1, 7, aRiotNames, aRiotDescs }, // ASSOCGRP_RIOT
	{ "strip", "strip", 1, 7, aStripNames, aStripDescs }, // ASSOCGRP_STRIP
	{ "lance", "lance", 1, 1, aLanceNames, aSunbatheDescs }, // ASSOCGRP_LANCE
	{ "player", "ped", 1, 5, aPlayerNames, aManDescs }, // ASSOCGRP_PLAYER
	{ "playerrocket", "ped", 1, 5, aPlayerrocketNames, aManDescs }, // ASSOCGRP_PLAYERROCKET
	{ "player1armed", "ped", 1, 5, aPlayer1ArmedNames, aManDescs }, // ASSOCGRP_PLAYER1ARMED
	{ "player2armed", "ped", 1, 5, aPlayer2ArmedNames, aManDescs }, // ASSOCGRP_PLAYER2ARMED
	{ "playerBBBat", "ped", 1, 5, aPlayer1ArmedNames, aManDescs }, // ASSOCGRP_PLAYERBBBAT
	{ "aicsaw2", "ped", 1, 5, aAicsaw2Names, aManDescs }, // ASSOCGRP_AICHAINSAW
	{ "playercsaw", "ped", 1, 5, aPlayercsawNames, aManDescs }, // ASSOCGRP_PLAYERCHAINSAW
	{ "shuffle", "ped", 1, 4, aShuffleNames, aManDescs }, // ASSOCGRP_SHUFFLE
	{ "oldman", "ped", 1, 4, aOldmanNames, aManDescs }, // ASSOCGRP_OLD
	{ "gang1", "ped", 1, 4, aGang1Names, aManDescs }, // ASSOCGRP_GANG1
	{ "gang2", "ped", 1, 4, aGang2Names, aManDescs }, // ASSOCGRP_GANG2
	{ "fatman", "ped", 1, 4, aFatmanNames, aManDescs }, // ASSOCGRP_FAT
	{ "oldfatman", "ped", 1, 4, aOldfatmanNames, aManDescs }, // ASSOCGRP_OLDFAT
	{ "jogger", "ped", 1, 4, aJoggerNames, aManDescs }, // ASSOCGRP_JOGGER
	{ "woman", "ped", 1, 4, aWomanNames, aManDescs }, // ASSOCGRP_WOMAN
	{ "shopping", "ped", 1, 4, aShoppingNames, aManDescs }, // ASSOCGRP_WOMANSHOP
	{ "busywoman", "ped", 1, 4, aBusywomanNames, aManDescs }, // ASSOCGRP_BUSYWOMAN
	{ "sexywoman", "ped", 1, 4, aSexywomanNames, aManDescs }, // ASSOCGRP_SEXYWOMAN
	{ "fatwoman", "ped", 1, 4, aFatwomanNames, aManDescs }, // ASSOCGRP_FATWOMAN
	{ "oldwoman", "ped", 1, 4, aOldwomanNames, aManDescs }, // ASSOCGRP_OLDWOMAN
	{ "jogwoman", "ped", 1, 4, aJogwomanNames, aManDescs }, // ASSOCGRP_JOGWOMAN
	{ "panicchunky", "ped", 1, 4, aPanicchunkyNames, aManDescs }, // ASSOCGRP_PANICCHUNKY
	{ "skate", "skate", 1, 4, aSkateNames, aManDescs }, // ASSOCGRP_SKATE
	{ "playerback", "ped", 1, 5, aPlayerbackNames, aManDescs }, // ASSOCGRP_PLAYERBACK
	{ "playerleft", "ped", 1, 5, aPlayerleftNames, aPlayerleftDescs }, // ASSOCGRP_PLAYERLEFT
	{ "playerright", "ped", 1, 5, aPlayerrightNames, aPlayerleftDescs }, // ASSOCGRP_PLAYERRIGHT
	{ "rocketback", "ped", 1, 5, aRocketbackNames, aManDescs }, // ASSOCGRP_ROCKETBACK
	{ "rocketleft", "ped", 1, 5, aRocketleftNames, aPlayerleftDescs }, // ASSOCGRP_ROCKETLEFT
	{ "rocketright", "ped", 1, 5, aRocketrightNames, aPlayerleftDescs }, // ASSOCGRP_ROCKETRIGHT
	{ "MPNote", "MPNote", 1, 2, aMpnoteNames, aMpnoteDescs }, // ASSOCGRP_MPNOTE
	{ "CS_MISC", "CS_MISC", 1, 8, aCs_MiscNames, aCs_MiscDescs }, // 61
	{ "DONH2", "DONH2", 1, 1, aDonh2Names, aDonh2Descs }, // 62
	{ "DONH3", "DONH3", 1, 1, aDonh3Names, aDonh3Descs }, // 63
	{ "JDT2", "JDT2", 1, 2, aJdt2Names, aJdt2Descs }, // 64
	{ "JDT4", "JDT4", 1, 1, aJdt4Names, aJdt4Descs }, // 65
	{ "JDT5", "JDT5", 1, 2, aJdt5Names, aJdt5Descs }, // 66
	{ "JDT6", "JDT6", 1, 2, aJdt6Names, aJdt6Descs }, // 67
	{ "MAR1", "MAR1", 1, 1, aMar1Names, aMar1Descs }, // 68
	{ "MAR2", "MAR2", 1, 4, aMar2Names, aMar2Descs }, // 69
	{ "MAR3", "MAR3", 1, 3, aMar3Names, aMar3Descs }, // 70
	{ "SAL1", "SAL1", 1, 1, aSal1Names, aSal1Descs }, // 71
	{ "SAL2", "SAL2", 1, 2, aSal2Names, aSal2Descs }, // 72
	{ "SAL3", "SAL3", 1, 3, aSal3Names, aSal3Descs }, // 73
	{ "SAL4", "SAL4", 1, 2, aSal4Names, aSal4Descs }, // 74
	{ "SAL6", "SAL6", 1, 2, aSal6Names, aSal6Descs }, // 75
	{ "SAL7", "SAL7", 1, 1, aSal7Names, aSal7Descs }, // 76
	{ "VIC2", "VIC2", 1, 1, aVic2Names, aVic2Descs }, // 77
	{ "VIC3", "VIC3", 1, 2, aVic3Names, aVic3Descs }, // 78
	{ "VIC4", "VIC4", 1, 3, aVic4Names, aVic4Descs }, // 79
	{ "VIC6", "VIC6", 1, 1, aVic6Names, aVic6Descs }, // 80
	{ "TOURIST", "TOURIST", 1, 3, aTouristNames, aTouristDescs }, // 81
	{ "MAC2", "MAC2", 1, 1, aMac2Names, aMac2Descs }, // 82
	{ "VIC7", "VIC7", 1, 1, aVic7Names, aVic7Descs }, // 83
};

void
SetAnimManagerData(CAnimManager::Data *data)
{
	CAnimManager::mspInst = data;
} // 0x1F72C8

CAnimBlock *
CAnimManager::GetAnimationBlock(const char *name)
{
	int32 i;

	for (i = 0; i < mspInst->numAnimBlocks; i++)
		if (strcasecmp(mspInst->animBlocks[i].name, name) == 0)
			return &mspInst->animBlocks[i];
	return nil;
}

int32
CAnimManager::GetAnimationBlockIndex(const char *name)
{
	CAnimBlock *block = GetAnimationBlock(name);
	if (block == nil)
		return -1;
	return block - mspInst->animBlocks;
}

CAnimBlendTree *
CAnimManager::GetAnimation(const char *name, CAnimBlock *block)
{
	int32 i;
	CAnimBlendTree *tree = &mspInst->trees[block->firstIndex];

	for (i = 0; i < block->numAnims; i++) {
		if (strcasecmp(tree->name, name) == 0)
			return tree;
		tree++;
	}
	return nil;
}

const char *
CAnimManager::GetAnimGroupName(AssocGroupId group)
{
	return ms_aAnimAssocDefinitions[group].name;
}

CAnimBlendAssociation *
CAnimManager::CreateAnimAssociation(AssocGroupId group, AnimationId anim)
{
	return mspInst->assocGroups[group].CopyAnimation(anim);
}

CAnimBlendAssociation *
CAnimManager::GetAnimAssociation(AssocGroupId group, AnimationId anim)
{
	return mspInst->assocGroups[group].GetAnimation(anim);
}

//! MAYBE: a helper of ours, whether the original had one is not known
inline void
PrependAssociation(
	CAnimBlendElementGroupData *data, CAnimBlendAssociation *anim) // CAnimBlendLink::Prepend of Vice City
{
	if (data->link.next)
		data->link.next->prev = (CAnimBlendLink *)anim;
	anim->next = (CAnimBlendAssociation *)data->link.next;
	anim->prev = (CAnimBlendAssociation *)data;
	data->link.next = (CAnimBlendLink *)anim;
}

CAnimBlendAssociation *
CAnimManager::AddAnimation(RslElementGroup *group, AssocGroupId groupId, AnimationId animId)
{
	CAnimBlendAssociation *anim = CreateAnimAssociation(groupId, animId);
	CAnimBlendElementGroupData *data = RslElementGroupGetAnimBlend(group);
	if (anim->flags & ASSOC_MOVEMENT) {
		CAnimBlendAssociation *sync;
		for (sync = (CAnimBlendAssociation *)data->link.next; sync; sync = sync->next)
			if (sync->flags & ASSOC_MOVEMENT)
				break;
		if (sync) {
			anim->SyncAnimation(sync);
			anim->flags |= ASSOC_RUNNING;
		} else
			anim->Start(0.0f);
	} else
		anim->Start(0.0f);

	anim->unk_40 = 1;
	PrependAssociation(data, anim);
	return anim;
}

CAnimBlendAssociation *
CAnimManager::AddAnimationAndSync(
	RslElementGroup *group, CAnimBlendAssociation *sync, AssocGroupId groupId, AnimationId animId)
{
	CAnimBlendAssociation *anim = CreateAnimAssociation(groupId, animId);
	CAnimBlendElementGroupData *data = RslElementGroupGetAnimBlend(group);
	if (anim->flags & ASSOC_MOVEMENT && sync) {
		anim->SyncAnimation(sync);
		anim->flags |= ASSOC_RUNNING;
	} else
		anim->Start(0.0f);

	PrependAssociation(data, anim);
	anim->unk_40 = 1;
	return anim;
}

CAnimBlendAssociation *
CAnimManager::BlendAnimation(RslElementGroup *group, AssocGroupId groupId, AnimationId animId, float delta)
{
	CAnimBlendAssociation *anim, *movementAnim, *found;
	int32 removePrevAnim;
	found = nil;
	removePrevAnim = 0;
	movementAnim = nil;
	CAnimBlendElementGroupData *data = RslElementGroupGetAnimBlend(group);
	bool isMovement = GetAnimAssociation(groupId, animId)->HasFlag(ASSOC_MOVEMENT) != 0;
	bool isPartial = GetAnimAssociation(groupId, animId)->HasFlag(ASSOC_PARTIAL) != 0;

	for (anim = (CAnimBlendAssociation *)data->link.next; anim; anim = anim->next) {
		if (isMovement && anim->flags & ASSOC_MOVEMENT)
			movementAnim = anim;
		if (anim->animId == animId)
			found = anim;
		else {
			if ((anim->HasFlag(ASSOC_PARTIAL) != 0) == isPartial) {
				if (anim->blendAmount > 0.0f) {
					float blendDelta = -delta * anim->blendAmount;
					if (blendDelta < anim->blendDelta || !isPartial)
						anim->blendDelta = blendDelta;
				} else
					anim->blendDelta = -1.0f;
				anim->flags |= ASSOC_DELETEFADEDOUT;
				removePrevAnim = 1;
			}
		}
	}
	if (found == nil) {
		found = AddAnimationAndSync(group, movementAnim, groupId, animId);
		if (!removePrevAnim && !isPartial) {
			found->blendAmount = 1.0f;
			return found;
		}
		found->blendDelta = delta;
		found->blendAmount = 0.0f;
	} else {
		found->blendDelta = (1.0f - found->blendAmount) * delta;
		if ((found->flags & ASSOC_RUNNING) == 0 && found->currentTime == found->hierarchy->totalLength)
			found->Start(0.0f);
	}
	return found;
}

void
CAnimManager::CreateAnimAssocGroups()
{
	int32 i;
	uint32 j;

	for (i = 0; i < NUM_ANIM_ASSOC_GROUPS; i++) {
		mspInst->assocGroups[i].groupId = i;
		CAnimBlock *block = GetAnimationBlock(ms_aAnimAssocDefinitions[i].blockName);
		if (block == nil || !block->isLoaded || mspInst->assocGroups[i].animBlock)
			continue;

		CBaseModelInfo *mi = CModelInfo::GetModelInfo(ms_aAnimAssocDefinitions[i].modelIndex);
		mi->GetRslObject(); // result unused
		RslElementGroup *group = (RslElementGroup *)mi->CreateInstance();
		RslAnimBlendElementGroupInit(group);
		mspInst->assocGroups[i].firstAnimId = ms_aAnimAssocDefinitions[i].animDescs[0].animId;
		mspInst->assocGroups[i].CreateAssociations(ms_aAnimAssocDefinitions[i].blockName, group,
			ms_aAnimAssocDefinitions[i].animNames, ms_aAnimAssocDefinitions[i].numAnims);
		for (j = 0; j < mspInst->assocGroups[i].GetNumAssociations(); j++) {
			const AnimAssocDesc *desc = &ms_aAnimAssocDefinitions[i].animDescs[j];
			mspInst->assocGroups[i].GetAnimation(desc->animId)->SetFlags(desc->flags);
		}
		if (IsElementGroupSkinned(group))
			RslElementGroupForAllElements(group, ElementRemoveAnimFromSkinCB, nil);
		RslElementGroupDestroy(group);
	}
}

#define ROUNDSIZE(x) (x) = ((x) + 3) & ~3
struct IfpHeader {
	char ident[4];
	int32 size;
};

//! MAYBE: this helper and the next one are ours, whether the original had them is not known
inline const char *
GetAnimName(const CAnimBlendTree *tree)
{
	return tree->name;
}

inline CQuaternion
ReadRotation(const float *fbuf)
{
	return CQuaternion(fbuf[0], fbuf[1], fbuf[2], fbuf[3]);
}

inline void
SetRotation(KeyFrame *frame, const CQuaternion &rot) // names ours
{
	CompressedAnimQuat q;
	q.x.v = FloatToHalf(rot.x);
	q.y.v = FloatToHalf(rot.y);
	q.z.v = FloatToHalf(rot.z);
	q.w.v = FloatToHalf(rot.w);
	frame->rotation.x.v = q.x.v;
	frame->rotation.y.v = q.y.v;
	frame->rotation.z.v = q.z.v;
	frame->rotation.w.v = q.w.v;
}
inline void
SetTranslation(KeyFrameTrans *frame, const CVector &trans)
{
	frame->translation.x.v = FloatToHalf(trans.x);
	frame->translation.y.v = FloatToHalf(trans.y);
	frame->translation.z.v = FloatToHalf(trans.z);
}

void
CAnimManager::LoadAnimFile(RslStream *stream, bool compress, const char (*uncompressedAnims)[32])
{
	IfpHeader anpk, dgan, info;
	char buf[256];
	int32 i, j, l;

	RslStreamRead(stream, &anpk, sizeof(IfpHeader));
	ROUNDSIZE(anpk.size);
	RslStreamRead(stream, &info, sizeof(IfpHeader));
	ROUNDSIZE(info.size);
	RslStreamRead(stream, buf, info.size);
	CAnimBlock *block = GetAnimationBlock(buf + 4);
	if (block == nil) {
		block = &mspInst->animBlocks[mspInst->numAnimBlocks++];
		strncpy(block->name, buf + 4, 20);
		block->numAnims = *(int32 *)buf;
		block->firstIndex = mspInst->numAnimations;
	} else if (block->numAnims == 0) {
		block->numAnims = *(int32 *)buf;
		block->firstIndex = mspInst->numAnimations;
	}

	debug("Loading ANIMS %s\n", block->name);
	block->isLoaded = true;
	block->chunk = nil;

	int32 animIndex = block->firstIndex;
	for (j = 0; j < block->numAnims; j++) {
		// animation name
		RslStreamRead(stream, &info, sizeof(IfpHeader));
		ROUNDSIZE(info.size);
		RslStreamRead(stream, buf, info.size);
		CAnimBlendTree *tree = &mspInst->trees[animIndex++];
		tree->SetName(buf);

		if (uncompressedAnims)
			for (i = 0; uncompressedAnims[i][0]; i++)
				if (strcasecmp(uncompressedAnims[i], tree->name) == 0)
					debug("Loading %s uncompressed\n", tree->name);

		// number of sequences
		RslStreamRead(stream, &dgan, sizeof(IfpHeader));
		ROUNDSIZE(dgan.size);
		RslStreamRead(stream, &info, sizeof(IfpHeader));
		ROUNDSIZE(info.size);
		RslStreamRead(stream, buf, info.size);
		int32 numSequences = *(int32 *)buf;
		tree->numSequences = numSequences;
		tree->sequences = new CAnimBlendSequence[numSequences];

		for (i = 0; i < numSequences; i++) {
			RslStreamRead(stream, &info, sizeof(IfpHeader));
			ROUNDSIZE(info.size);
			RslStreamRead(stream, &info, sizeof(IfpHeader));
			ROUNDSIZE(info.size);
			RslStreamRead(stream, buf, info.size);
			CAnimBlendSequence *seq = &tree->sequences[i];
			seq->SetName(buf);
			if (info.size == 44)
				seq->SetBoneTag(*(int32 *)(buf + 40));
			if (*(int32 *)(buf + 28) == 0)
				continue;

			bool hasScale = false;
			RslStreamRead(stream, &info, sizeof(IfpHeader));
			bool hasTranslation = false;
			if (strncmp(info.ident, "KRTS", 4) == 0) {
				hasScale = true;
				seq->SetNumFrames(*(int32 *)(buf + 28), true, false);
			} else if (strncmp(info.ident, "KRT0", 4) == 0) {
				hasTranslation = true;
				seq->SetNumFrames(*(int32 *)(buf + 28), true, false);
			} else if (strncmp(info.ident, "KR00", 4) == 0)
				seq->SetNumFrames(*(int32 *)(buf + 28), false, false);
			if (CKeyGen::GetUppercaseKey("L Toe") == seq->nameKey)
				debug("anim %s has toe keyframes\n", GetAnimName(tree));

			for (l = 0; l < seq->numFrames; l++) {
				KeyFrame *frame;
				if (hasScale) {
					float fbuf[11];
					RslStreamRead(stream, fbuf, sizeof(fbuf));
					CQuaternion rot;
					rot = ReadRotation(fbuf);
					rot.Invert();
					frame = seq->GetKeyFrame(l);
					SetRotation(frame, rot);
					CVector trans(fbuf[4], fbuf[5], fbuf[6]);
					SetTranslation((KeyFrameTrans *)frame, trans);
					// the scale fbuf[7..9] is dropped
					frame->deltaTime.v = FloatToHalf(fbuf[10]);
				} else if (hasTranslation) {
					float fbuf[8];
					RslStreamRead(stream, fbuf, sizeof(fbuf));
					CQuaternion rot;
					rot = ReadRotation(fbuf);
					rot.Invert();
					frame = seq->GetKeyFrame(l);
					SetRotation(frame, rot);
					CVector trans(fbuf[4], fbuf[5], fbuf[6]);
					SetTranslation((KeyFrameTrans *)frame, trans);
					frame->deltaTime.v = FloatToHalf(fbuf[7]);
				} else {
					float fbuf[5];
					RslStreamRead(stream, fbuf, sizeof(fbuf));
					CQuaternion rot;
					rot = ReadRotation(fbuf);
					rot.Invert();
					frame = seq->GetKeyFrame(l);
					SetRotation(frame, rot);
					frame->deltaTime.v = FloatToHalf(fbuf[4]);
				}
			}
		}
		tree->RemoveQuaternionFlips();
		tree->CalcTotalTime();
	}
	if (animIndex > mspInst->numAnimations)
		mspInst->numAnimations = animIndex;
}

#ifdef LCS_64
#include "../rw/DiscObjects.h"
static void *gAnimChunks[60], *gAnimObjects[60]; // for each block: copy of the chunk, the trees made from it
#endif

//! MAYBE: a helper of ours, whether the original had one is not known
inline void
UnloadAnimBlock(CAnimBlock *block) // name ours
{
	uint32 i;

	if (block->chunk) {
		for (i = 0; i < (uint32)block->numAnims; i++)
			CStreaming::UnregisterPointer(&CAnimManager::mspInst->trees[block->firstIndex + i], 4);
		CStreaming::UnregisterPointer(&block->chunk, 4);
		cSmallHeap::msInstance.Free(block->chunk);
	}
	block->chunk = nil;
#ifdef LCS_64
	int32 id = block - CAnimManager::mspInst->animBlocks;
	if (gAnimChunks[id]) {
		cMainMemoryManager::Instance()->Free(gAnimChunks[id]);
		cDiscObjects::FreeMemory(gAnimObjects[id]);
		gAnimChunks[id] = gAnimObjects[id] = nil;
	}
#endif
}

void
CAnimManager::RemoveLastAnimFile(bool all)
{
	int32 i;

	mspInst->numAnimBlocks--;
	mspInst->numAnimations = mspInst->animBlocks[mspInst->numAnimBlocks].firstIndex;
	if (all) {
		for (i = 0; i < mspInst->animBlocks[mspInst->numAnimBlocks].numAnims; i++)
			mspInst->trees[i + mspInst->animBlocks[mspInst->numAnimBlocks].firstIndex].Shutdown();
	} else
		UnloadAnimBlock(GetAnimationBlock(mspInst->numAnimBlocks));
	mspInst->animBlocks[mspInst->numAnimBlocks].isLoaded = false;
}

void
CAnimManager::RemoveAnimBlock(int32 id)
{
	int32 i;
	CAnimBlock *block = GetAnimationBlock(id);

	debug("Removing ANIMS %s\n", block->name);
	for (i = 0; i < NUM_ANIM_ASSOC_GROUPS; i++)
		if (mspInst->assocGroups[i].animBlock == block)
			mspInst->assocGroups[i].DestroyAssociations();
	UnloadAnimBlock(block);
	block->isLoaded = false;
	block->refCount = 0;
}

void
CAnimManager::AddAnimBlockRef(int32 id)
{
	GetAnimationBlock(id)->refCount++;
}

void
CAnimManager::RemoveAnimBlockRef(int32 id)
{
	if (--GetAnimationBlock(id)->refCount == 0) {
		CStreaming::RemoveModel(STREAM_OFFSET_ANIM + id);
		AnimBlockRemoved(id);
	}
}

void
CAnimManager::RemoveAnimBlockRefWithoutDelete(int32 id)
{
	GetAnimationBlock(id)->refCount--;
}

int32
CAnimManager::GetNumRefsToAnimBlock(int32 id)
{
	return GetAnimationBlock(id)->refCount;
}

bool
CAnimManager::IsAnimPlaying(RslElementGroup *group, AnimationId anim)
{
	CAnimBlendAssociation *assoc;

	for (assoc = (CAnimBlendAssociation *)RslElementGroupGetAnimBlend(group); assoc; assoc = assoc->next)
		if (assoc->animId != 0) //! @bug the parameter is not used
			return true;
	return false;
}

void
CAnimManager::LoadAnimBlock(int32 id, void *data, void *chunk)
{
	uint32 i;
	CAnimBlock *block = GetAnimationBlock(id);
	CAnimBlendTree **trees = (CAnimBlendTree **)data;

#ifdef LCS_64
	{
		base::sChunkHeader *header = (base::sChunkHeader *)data - 1;
		cDiscObjects disc(header, "animation");
		trees = (CAnimBlendTree **)disc.Array(
			cDiscObjects::Address(data), DISC_POINTERS, block->numAnims, DISC_CAnimBlendTree);
		for (i = 0; i < (uint32)block->numAnims; i++) {
			CAnimBlendTree *tree = disc.Of(trees[i], DISC_CAnimBlendTree, 1);
			disc.Of(tree->sequences, DISC_CAnimBlendSequence, tree->numSequences);
		}
		disc.Finish();
		disc.NumUnused();
		gAnimChunks[id] = header;
		gAnimObjects[id] = disc.TakeMemory();
	}
#endif
	for (i = 0; i < (uint32)block->numAnims; i++) {
		CAnimBlendTree *tree = &mspInst->trees[block->firstIndex + i];
		*tree = *trees[i];
		CStreaming::RegisterPointer(tree, 4, true);
	}
	CreateAnimAssocGroups();
	block->chunk = chunk;
	block->isLoaded = true;
	CStreaming::RegisterPointer(&block->chunk, 4, true);
}

CAnimManager::Data *CAnimManager::mspInst;
