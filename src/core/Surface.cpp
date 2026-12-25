// Surface.cpp: CSurfaceTable
#include "surface.h"
#include "weather.h"

float
CSurfaceTable::GetAdhesiveLimit(CColPoint &colpoint)
{
	int32 a = GetAdhesionGroup(colpoint.surfaceA.type);
	int32 b = GetAdhesionGroup(colpoint.surfaceB.type);
	return ms_aAdhesiveLimitTable[b * NUMADHESIVEGROUPS + a];
}

int32
CSurfaceTable::GetAdhesionGroup(uint8 surface)
{
	switch(surface){
	case SURFACE_PED:
	case SURFACE_RUBBER:
	case SURFACE_WHEELBASE:
		return ADHESIVE_RUBBER;
	case SURFACE_MUD_DRY:
	case SURFACE_CAR:
	case SURFACE_GLASS:
	case SURFACE_TRANSPARENT_CLOTH:
	case SURFACE_GARAGE_DOOR:
	case SURFACE_CAR_PANEL:
	case SURFACE_THICK_METAL_PLATE:
	case SURFACE_SCAFFOLD_POLE:
	case SURFACE_LAMP_POST:
	case SURFACE_FIRE_HYDRANT:
	case SURFACE_GIRDER:
	case SURFACE_METAL_CHAIN_FENCE:
	case SURFACE_PLASTIC:
	case SURFACE_CONTAINER:
	case SURFACE_NEWS_VENDOR:
	case SURFACE_TRANSPARENT_STONE:
	case SURFACE_METAL_GATE:
		return ADHESIVE_HARD;
	case SURFACE_DEFAULT:
	case SURFACE_TARMAC:
	case SURFACE_PAVEMENT:
	case SURFACE_WOOD_CRATES:
	case SURFACE_WOOD_BENCH:
	case SURFACE_WOOD_SOLID:
	case SURFACE_CONCRETE_BEACH:
		return ADHESIVE_ROAD;
	case SURFACE_GRASS:
	case SURFACE_GRAVEL:
	case SURFACE_HEDGE:
	case SURFACE_STEEP_CLIFF:
	case SURFACE_CARDBOARDBOX:
		return ADHESIVE_LOOSE;
	case SURFACE_SAND:
	case SURFACE_SAND_BEACH:
		return ADHESIVE_SAND;
	case SURFACE_WATER:
		return ADHESIVE_WET;
	default:
		return ADHESIVE_ROAD;
	}
}

float
CSurfaceTable::GetWetMultiplier(uint8 surface)
{
	switch(surface){
	case SURFACE_GRASS:
	case SURFACE_CAR:
	case SURFACE_GLASS:
	case SURFACE_GARAGE_DOOR:
	case SURFACE_CAR_PANEL:
	case SURFACE_THICK_METAL_PLATE:
	case SURFACE_SCAFFOLD_POLE:
	case SURFACE_LAMP_POST:
	case SURFACE_FIRE_HYDRANT:
	case SURFACE_GIRDER:
	case SURFACE_METAL_CHAIN_FENCE:
	case SURFACE_PED:
	case SURFACE_RUBBER:
	case SURFACE_PLASTIC:
	case SURFACE_STEEP_CLIFF:
	case SURFACE_CONTAINER:
	case SURFACE_NEWS_VENDOR:
	case SURFACE_WHEELBASE:
	case SURFACE_METAL_GATE:
		return 1.0f - CWeather::WetRoads * 0.3f;
	case SURFACE_DEFAULT:
	case SURFACE_TARMAC:
	case SURFACE_MUD_DRY:
	case SURFACE_PAVEMENT:
	case SURFACE_TRANSPARENT_CLOTH:
	case SURFACE_WOOD_CRATES:
	case SURFACE_WOOD_BENCH:
	case SURFACE_WOOD_SOLID:
	case SURFACE_HEDGE:
	case SURFACE_CARDBOARDBOX:
	case SURFACE_TRANSPARENT_STONE:
	case SURFACE_CONCRETE_BEACH:
		return 1.0f - CWeather::WetRoads * 0.2f;
	case SURFACE_SAND:
	case SURFACE_SAND_BEACH:
		return CWeather::WetRoads * 0.5f + 1.0f;
	default:
		return 1.0f;
	}
}

bool
CSurfaceTable::IsSoftLanding(uint8 surface)
{
	switch(surface){
	case SURFACE_GRASS:
	case SURFACE_SAND:
	case SURFACE_SAND_BEACH:
		return true;
	default:
		return false;
	}
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
float *CSurfaceTable::ms_aAdhesiveLimitTable;	// 0x3D9B9C
