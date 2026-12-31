#include "damagemanager.h"

float G_aComponentDamage[] = { 2.5f, 1.25f, 3.2f, 1.4f, 2.5f, 2.8f, 0.5f };

inline uint32
ldb(uint8 p, uint8 s, uint32 w)
{
	return (w >> p) & ((1 << s) - 1);
}
inline uint32
dpb(uint32 b, uint8 p, uint8 s, uint32 w)
{
	return (w & ~(((1 << s) - 1) << p)) | (b << p);
}

bool
CDamageManager::GetComponentGroup(tComponent component, tComponentGroup *componentGroup, uint8 *subComp)
{
	*subComp = -2;
	if (component >= COMPONENT_PANEL_FRONT_LEFT) {
		if (component >= COMPONENT_BUMPER_FRONT)
			*componentGroup = COMPGROUP_BUMPER;
		else
			*componentGroup = COMPGROUP_PANEL;
		*subComp = component - COMPONENT_PANEL_FRONT_LEFT;
		return true;
	} else if (component >= COMPONENT_DOOR_BONNET) {
		if (component == COMPONENT_DOOR_BONNET)
			*componentGroup = COMPGROUP_BONNET;
		else if (component == COMPONENT_DOOR_BOOT)
			*componentGroup = COMPGROUP_BOOT;
		else
			*componentGroup = COMPGROUP_DOOR;
		*subComp = component - COMPONENT_DOOR_BONNET;
		return true;
	} else if (component >= COMPONENT_WHEEL_FRONT_LEFT) {
		*componentGroup = COMPGROUP_WHEEL;
		*subComp = component - COMPONENT_WHEEL_FRONT_LEFT;
		return true;
	} else if (component >= COMPONENT_DEFAULT) {
		*componentGroup = COMPGROUP_DEFAULT;
		*subComp = COMPONENT_DEFAULT;
		return true;
	} else
		return false;
}

void
CDamageManager::ResetDamageStatus()
{
	int32 i;
	m_engineStatus = 0;
	for (i = 0; i < 4; i++)
		m_wheelStatus[i] = WHEEL_STATUS_OK;
	for (i = 0; i < 6; i++)
		m_doorStatus[i] = DOOR_STATUS_OK;
	m_lightStatus = 0;
	m_panelStatus = 0;
}

void
CDamageManager::SetLightStatus(eLights light, uint32 status)
{
	m_lightStatus = dpb(status, light * 2, 2, m_lightStatus);
}
int32
CDamageManager::GetLightStatus(eLights light)
{
	return ldb(light * 2, 2, m_lightStatus);
}
void
CDamageManager::SetPanelStatus(int32 panel, uint32 status)
{
	m_panelStatus = dpb(status, panel * 4, 4, m_panelStatus);
}
int32
CDamageManager::GetPanelStatus(int32 panel)
{
	return ldb(panel * 4, 4, m_panelStatus);
}
void
CDamageManager::SetWheelStatus(int32 wheel, uint32 status)
{
	m_wheelStatus[wheel] = status;
}
int32
CDamageManager::GetWheelStatus(int32 wheel)
{
	return m_wheelStatus[wheel];
}

void
CDamageManager::SetDoorStatus(int32 door, uint32 status)
{
	m_doorStatus[door] = status;
	if (unk_4 && door == 0 && status == DOOR_STATUS_SMASHED)
		m_doorStatus[0]++;
}

uint32
CDamageManager::GetDoorStatus(int32 door)
{
	return m_doorStatus[door];
}

void
CDamageManager::SetEngineStatus(uint32 status)
{
	if (status > 250)
		m_engineStatus = 250;
	else
		m_engineStatus = status;
}

uint32
CDamageManager::GetEngineStatus()
{
	return m_engineStatus;
}

bool
CDamageManager::ProgressDoorDamage(uint8 door)
{
	int32 status = GetDoorStatus(door);
	if (status == DOOR_STATUS_MISSING)
		return false;
	SetDoorStatus(door, status + 1);
	return true;
}

// emptied for LCS; the stack frame shows that a local array was left behind
bool
CDamageManager::ProgressEngineDamage(float unused)
{
	int32 unusedArray[4]; //! GUESS: unused, inferred from the size of the frame
	return false;
}

bool
CDamageManager::ProgressPanelDamage(uint8 panel)
{
	uint8 status = GetPanelStatus(panel);
	if (status == PANEL_STATUS_MISSING)
		return false;
	status++;
	SetPanelStatus(panel, status);
	return true;
}

bool
CDamageManager::ProgressWheelDamage(uint8 wheel)
{
	uint8 status = GetWheelStatus(wheel);
	if (status == WHEEL_STATUS_MISSING)
		return false;
	status++;
	SetWheelStatus(wheel, status);
	return true;
}

bool
CDamageManager::ApplyDamage(tComponent component, float damage, float unused)
{
	tComponentGroup group;
	uint8 subComp;

	GetComponentGroup(component, &group, &subComp);
	damage *= G_aComponentDamage[group];
	if (component == COMPONENT_PANEL_WINDSCREEN)
		damage *= 0.6f;
	if (damage > 150.0f) {
		switch (group) {
		case COMPGROUP_WHEEL: ProgressWheelDamage(subComp); break;
		case COMPGROUP_BONNET:
			if (damage > 220.0f)
				ProgressEngineDamage(unused);
		case COMPGROUP_DOOR:
		case COMPGROUP_BOOT: ProgressDoorDamage(subComp); break;
		case COMPGROUP_PANEL: SetLightStatus((eLights)subComp, LIGHT_STATUS_BROKEN);
		case COMPGROUP_BUMPER:
			if (damage > 220.0f &&
				(component == COMPONENT_PANEL_FRONT_LEFT || component == COMPONENT_PANEL_FRONT_RIGHT ||
					component == COMPONENT_PANEL_WINDSCREEN))
				ProgressEngineDamage(unused);
			ProgressPanelDamage(subComp);
			break;
		}
		return true;
	}
	return false;
}

void
CDamageManager::FuckCarCompletely()
{
	m_wheelStatus[0] = WHEEL_STATUS_MISSING;
	int16 i;
	for (i = 0; i < 6; i++)
		m_doorStatus[i] = DOOR_STATUS_MISSING;
	for (i = 0; i < 3; i++) {
		ProgressPanelDamage(COMPONENT_BUMPER_FRONT);
		ProgressPanelDamage(COMPONENT_BUMPER_REAR);
	}
	m_lightStatus = 0;
	m_panelStatus = 0;
	SetEngineStatus(250);
}
