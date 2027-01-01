// MouseLook.cpp: the mouse turns cameras and aims by angles, not as a stick. The PS2 has nothing like it: with a
// controller in use nothing here does anything
#pragma once
#include "types.h"
class CVector;
class CPad;
class CPed;
class CPlayerPed;
class CVehicle;

bool IsMouseUsed(); // keyboard and mouse are what the player uses
bool DoesMouseAim(); // and he aims where he looks, not at the next enemy
bool HasMouseMoved(); // in this tick
// adds what the mouse has moved in this tick to the angles of a camera: beta grows to the left, alpha upwards
void MouseTurns(float fov, float *beta, float *alpha);
float GetMouseTurn(); // in radians, the angle that it has turned a camera by in this tick
// the camera behind a car: true while the mouse turns it and for a second after, then it goes behind the car again
bool DoesMouseHoldCarCamera();
void MouseTurnsTurret(CVehicle *vehicle, float *angle, float most); // towards where the camera looks
// from one camera to the next the view stays: SeeMouseView in every tick, TakeMouseView by a camera that begins
enum { VIEW_WALKING = 1, VIEW_AIMING };
void SeeMouseView(int32 kind, const CVector &front);
bool TakeMouseView(int32 kinds, float *heading, float *alpha);
// free aim: the target that the player aims at. from: over the shoulder; the angles are degrees from the vertical
void MouseBeginsAiming(CPlayerPed *player);
bool MouseMovesTarget(CPlayerPed *player, const CVector &from, float minAngle, float maxAngle);
// Walking while the mouse aims: backwards and sideways with the animations that are on the disc (playerback, playerleft
// and so on) but not used by the game. There he stands still and the left stick moves the target
bool AimsOnFoot(CPlayerPed *player);
bool WalksWhileAiming(CPed *ped); // AimsOnFoot with keyboard and mouse
void StickMovesTarget(CPad *pad, float *leftRight, float *upDown); // the right one then
bool WalkWhileAiming(CPlayerPed *player, CPad *pad); // false: as in the original
bool SetAimWalkGroup(CPlayerPed *player); // true: the animations for this direction are set
// for the camera: the direction does not depend on the steps
void LookAlongAim(CVector *toTarget);
void TurnUpperBody(void *clump); // after the bones were moved, before the gun is pointed
