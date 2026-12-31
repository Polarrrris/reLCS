// What the player is doing, for the meaning of the keys (sdlinput.h). Compiled with the headers of the game, which do
// not go together with those of the system
#pragma once
int GameSituation(); // eSkelSituation
void GamePlace(float *place, int *hour, int *weather); // of the player, for the log
bool GameStickDownLooksUp(); // for SkelInputSetMouse
