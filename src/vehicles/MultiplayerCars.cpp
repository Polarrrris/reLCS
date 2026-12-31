// MultiplayerCars.cpp: which cars a multiplayer game may use (left over from the PSP version)
#include "vehicle.h"
#include "stats.h"

int32 GetLevelOfCompleteness();
bool
IsCarAllowedInMultiplayer(uint32 model, bool special)
{
	if (model < MI_SPIDER)
		return false;
	if (model > MI_VCNMAV)
		return false;
	if (special) {
		switch (model) {
		case MI_TAXI:
		case MI_POLICE:
			if (GetLevelOfCompleteness() >= 0)
				return true;
			break;
		case MI_AMBULAN:
		case MI_FBICAR:
		case MI_BORGNINE:
		case MI_NOODLEBOY:
			if (GetLevelOfCompleteness() >= 1)
				return true;
			break;
		case MI_PIZZABOY:
			if (GetLevelOfCompleteness() >= 2)
				return true;
			break;
		case MI_BFINJECT:
			if (GetLevelOfCompleteness() >= 3)
				return true;
			break;
		case MI_MRWHOOP:
		case MI_CAMPVAN:
		case MI_BALLOT:
			if (GetLevelOfCompleteness() >= 4)
				return true;
			break;
		}
	}
	switch (model) {
	case MI_LANDSTAL:
	case MI_PEREN:
	case MI_PONY:
	case MI_KURUMA:
	case MI_BANSHEE:
	case MI_STALLION:
	case MI_BELLYUP:
	case MI_MAFIA:
	case MI_SHELBY:
	case MI_PCJ600:
	case MI_FAGGIO:
	case MI_SANCHEZ:
		if (GetLevelOfCompleteness() >= 0)
			return true;
		break;
	case MI_PATRIOT:
	case MI_RUMPO:
	case MI_MRWONGS:
	case MI_DIABLOS:
	case MI_HOTROD:
	case MI_SINDACCO:
	case MI_MANCHEZ:
		if (GetLevelOfCompleteness() >= 1)
			return true;
		break;
	case MI_SPIDER:
	case MI_STINGER:
	case MI_INFERNUS:
	case MI_CHEETAH:
	case MI_HEARSE:
	case MI_YARDIE:
	case MI_YAKUZA:
	case MI_PONTIAC:
	case MI_ESPRIT:
	case MI_FORELLI:
		if (GetLevelOfCompleteness() >= 2)
			return true;
		break;
	case MI_BOBCAT:
	case MI_SECURICA:
	case MI_CABBIE:
	case MI_COLUMB:
	case MI_HOODS:
		if (GetLevelOfCompleteness() >= 3)
			return true;
		break;
	case MI_IDAHO:
	case MI_SENTINEL:
	case MI_MANANA:
	case MI_BLISTA:
	case MI_MULE:
	case MI_MOONBEAM:
	case MI_ESPERANT:
	case MI_PANLANT:
	case MI_YANKEE:
		if (GetLevelOfCompleteness() >= 4)
			return true;
		break;
	}
	return false;
}
