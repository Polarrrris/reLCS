// MissionRetry.cpp: after a mission has failed the player can go back to its beginning
#pragma once
#include "types.h"
#define RETRY_FILE "/mission.retry" // on the card, outside of the directory of the game
void SaveBeforeMission(int32 mission); // the script MAIN starts a mission
void ProcessMissionRetry(); // in every tick of the game, after CGameLogic::Update
bool IsRetryOffered(); // the menu opens for the question, not for saving
void RetryMission(); // the player has chosen it in the menu
bool UseRetryFile(); // the page for loading is open: true: this save is to be loaded, not that of a slot
bool IsRetryLoading(); // the save that is being loaded is that of a mission: no messages about the card
void EndOfRetryLoading(); // the script MAIN has prepared the loaded game
