// The recording of games and chases (0x327078-0x3270A8). Both exist in the PS2 version as empty functions only; the
// states are always "off"
#include "game.h"

int16 CRecordDataForGame::RecordingState = 0; // 0x3D9CEC
uint8 CRecordDataForChase::Status = 0;  // 0x3D9C8C

void
CRecordDataForGame::Init()
{
	RecordingState = 0;
}
void
CRecordDataForGame::SaveOrRetrieveDataForThisFrame()
{
}
void
CRecordDataForChase::Init()
{
	Status = 0;
}
void
CRecordDataForChase::SaveOrRetrieveDataForThisFrame()
{
}
void
CRecordDataForChase::SaveOrRetrieveCarPositions()
{
}
void
CRecordDataForChase::ProcessControlCars()
{
}
bool
CRecordDataForChase::ShouldThisPadBeLeftAlone(uint8 pad)
{
	return false;
}
