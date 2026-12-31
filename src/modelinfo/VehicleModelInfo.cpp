// CVehicleModelInfo
#include "illegalcopy.h"
#include "animblend.h"
#include "visibility.h"
#include "general.h"
#include "weather.h"
#include "vehicle.h"
#include "handling.h"
#include "modelindices.h"

#ifdef LCS_LIBRW
#include "native.h"
#endif
#ifndef LCS_LIBRW
extern "C" {
char *strstr(const char *, const char *);
int strncmp(const char *, const char *, size_t);
}
#endif

//! MAYBE: a helper of ours, whether the original had one is not known
inline bool // CGeneral::faststrncmp with another layout of the loop?
StartsWith(const char *str1, const char *str2, uint32 count)
{
	for (uint32 i = 0; i < count; i++) {
		if (*str1 != *str2)
			return true;
		if (*str1 == '\0')
			return false;
		str1++;
		str2++;
	}
	return false;
}

enum { // flags of ms_vehicleDescs, names as in Vice City (0x1: a dummy without a node of its own)
	VEHICLE_FLAG_DUMMY = 0x1,
	VEHICLE_FLAG_COLLAPSE = 0x2,
	VEHICLE_FLAG_ADD_WHEEL = 0x4,
	VEHICLE_FLAG_POS = 0x8,
	VEHICLE_FLAG_DOOR = 0x10,
	VEHICLE_FLAG_LEFT = 0x20,
	VEHICLE_FLAG_RIGHT = 0x40,
	VEHICLE_FLAG_FRONT = 0x80,
	VEHICLE_FLAG_REAR = 0x100,
	VEHICLE_FLAG_COMP = 0x200,
	VEHICLE_FLAG_DRAWLAST = 0x400,
	VEHICLE_FLAG_WINDSCREEN = 0x800,
	VEHICLE_FLAG_ANGLECULL = 0x1000,
	VEHICLE_FLAG_REARDOOR = 0x2000,
	VEHICLE_FLAG_FRONTDOOR = 0x4000
};
CVehicleModelInfo::Info *CVehicleModelInfo::mspInfo = nil;
// Parts of the vehicle models: name, id of the node (or number of the position or extra part), flags
static RslObjectNameIdAssocation carIds[] = { // 397fc8
	{ "wheel_rf_dummy", 1, VEHICLE_FLAG_ADD_WHEEL | VEHICLE_FLAG_RIGHT },
	{ "wheel_rm_dummy", 2, VEHICLE_FLAG_ADD_WHEEL | VEHICLE_FLAG_RIGHT },
	{ "wheel_rb_dummy", 3, VEHICLE_FLAG_ADD_WHEEL | VEHICLE_FLAG_RIGHT },
	{ "wheel_lf_dummy", 4, VEHICLE_FLAG_ADD_WHEEL | VEHICLE_FLAG_LEFT },
	{ "wheel_lm_dummy", 5, VEHICLE_FLAG_ADD_WHEEL | VEHICLE_FLAG_LEFT },
	{ "wheel_lb_dummy", 6, VEHICLE_FLAG_ADD_WHEEL | VEHICLE_FLAG_LEFT },
	{ "bump_front_dummy", 7, VEHICLE_FLAG_COLLAPSE | VEHICLE_FLAG_FRONT },
	{ "bonnet_dummy", 17, VEHICLE_FLAG_COLLAPSE }, { "wing_rf_dummy", 9, VEHICLE_FLAG_COLLAPSE },
	{ "wing_rr_dummy", 10, VEHICLE_FLAG_COLLAPSE | VEHICLE_FLAG_RIGHT },
	{ "door_rf_dummy", 11,
		VEHICLE_FLAG_COLLAPSE | VEHICLE_FLAG_DOOR | VEHICLE_FLAG_RIGHT | VEHICLE_FLAG_ANGLECULL |
			VEHICLE_FLAG_FRONTDOOR },
	{ "door_rr_dummy", 12,
		VEHICLE_FLAG_COLLAPSE | VEHICLE_FLAG_DOOR | VEHICLE_FLAG_RIGHT | VEHICLE_FLAG_REAR | VEHICLE_FLAG_ANGLECULL |
			VEHICLE_FLAG_REARDOOR },
	{ "wing_lf_dummy", 13, VEHICLE_FLAG_COLLAPSE }, { "wing_lr_dummy", 14, VEHICLE_FLAG_COLLAPSE | VEHICLE_FLAG_LEFT },
	{ "door_lf_dummy", 15,
		VEHICLE_FLAG_COLLAPSE | VEHICLE_FLAG_DOOR | VEHICLE_FLAG_LEFT | VEHICLE_FLAG_ANGLECULL |
			VEHICLE_FLAG_FRONTDOOR },
	{ "door_lr_dummy", 16,
		VEHICLE_FLAG_COLLAPSE | VEHICLE_FLAG_DOOR | VEHICLE_FLAG_LEFT | VEHICLE_FLAG_REAR | VEHICLE_FLAG_ANGLECULL |
			VEHICLE_FLAG_REARDOOR },
	{ "boot_dummy", 18, VEHICLE_FLAG_COLLAPSE | VEHICLE_FLAG_REAR },
	{ "bump_rear_dummy", 8, VEHICLE_FLAG_COLLAPSE | VEHICLE_FLAG_REAR },
	{ "windscreen_dummy", 19,
		VEHICLE_FLAG_COLLAPSE | VEHICLE_FLAG_FRONT | VEHICLE_FLAG_DRAWLAST | VEHICLE_FLAG_WINDSCREEN },
	{ "ped_frontseat", 2, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_POS },
	{ "ped_backseat", 3, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_POS },
	{ "headlights", 0, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_POS },
	{ "taillights", 1, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_POS }, { "exhaust", 4, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_POS },
	{ "extra1", 0, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_COMP | VEHICLE_FLAG_DRAWLAST },
	{ "extra2", 0, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_COMP | VEHICLE_FLAG_DRAWLAST },
	{ "extra3", 0, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_COMP | VEHICLE_FLAG_DRAWLAST },
	{ "extra4", 0, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_COMP | VEHICLE_FLAG_DRAWLAST },
	{ "extra5", 0, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_COMP | VEHICLE_FLAG_DRAWLAST },
	{ "extra6", 0, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_COMP | VEHICLE_FLAG_DRAWLAST }, { nil, 0, 0 }
};
static RslObjectNameIdAssocation boatIds[] = { // 398140
	{ "boat_moving_hi", 1, 0 }, { "boat_rudder_hi", 3, 0 }, { "boat_flap_left", 4, 0 }, { "boat_flap_right", 5, 0 },
	{ "boat_rearflap_left", 6, 0 }, { "boat_rearflap_right", 7, 0 }, { "windscreen", 2, VEHICLE_FLAG_WINDSCREEN },
	{ "ped_frontseat", 0, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_POS }, { nil, 0, 0 }
};
static RslObjectNameIdAssocation trainIds[] = { // 3981b0
	{ "door_lhs_dummy", 1, VEHICLE_FLAG_COLLAPSE | VEHICLE_FLAG_LEFT },
	{ "door_rhs_dummy", 2, VEHICLE_FLAG_COLLAPSE | VEHICLE_FLAG_LEFT },
	{ "light_front", 0, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_POS },
	{ "light_rear", 1, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_POS },
	{ "ped_left_entry", 2, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_POS | VEHICLE_FLAG_DOOR },
	{ "ped_mid_entry", 3, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_POS | VEHICLE_FLAG_DOOR },
	{ "ped_right_entry", 4, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_POS | VEHICLE_FLAG_DOOR }, { nil, 0, 0 }
};
static RslObjectNameIdAssocation ferryIds[] = { // 398210
	{ "door_front_dummy", 1, VEHICLE_FLAG_COLLAPSE | VEHICLE_FLAG_LEFT },
	{ "door_back_dummy", 3, VEHICLE_FLAG_COLLAPSE | VEHICLE_FLAG_LEFT },
	{ "ramp_front_dummy", 2, VEHICLE_FLAG_COLLAPSE | VEHICLE_FLAG_LEFT },
	{ "ramp_back_dummy", 4, VEHICLE_FLAG_COLLAPSE | VEHICLE_FLAG_LEFT },
	{ "light_front", 0, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_POS },
	{ "light_rear", 1, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_POS },
	{ "chim_left", 2, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_POS },
	{ "ped_point", 3, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_POS | VEHICLE_FLAG_DOOR },
	{ "car1_dummy", 4, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_POS | VEHICLE_FLAG_DOOR },
	{ "car2_dummy", 5, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_POS | VEHICLE_FLAG_DOOR },
	{ "car3_dummy", 6, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_POS | VEHICLE_FLAG_DOOR },
	{ "car4_dummy", 7, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_POS | VEHICLE_FLAG_DOOR }, { nil, 0, 0 }
};
static RslObjectNameIdAssocation heliIds[] = { // 3982b0
	{ "chassis_dummy", 1, VEHICLE_FLAG_COLLAPSE }, { "toprotor", 2, 0 }, { "backrotor", 3, 0 }, { "tail", 4, 0 },
	{ "topknot", 5, 0 }, { "skid_left", 6, 0 }, { "skid_right", 7, 0 }, { nil, 0, 0 }
};
static RslObjectNameIdAssocation planeIds[] = { // 398310
	{ "wheel_front_dummy", 2, 0 }, { "wheel_rear_dummy", 3, 0 },
	{ "light_tailplane", 2, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_POS },
	{ "light_left", 0, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_POS },
	{ "light_right", 1, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_POS }, { nil, 0, 0 }
};
static RslObjectNameIdAssocation bikeIds[] = { // 398358
	{ "chassis_dummy", 1, 0 }, { "forks_front", 2, 0 }, { "forks_rear", 3, 0 }, { "wheel_front", 4, 0 },
	{ "wheel_rear", 5, 0 }, { "mudguard", 6, 0 }, { "handlebars", 7, 0 },
	{ "ped_frontseat", 2, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_POS },
	{ "ped_backseat", 3, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_POS },
	{ "headlights", 0, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_POS },
	{ "taillights", 1, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_POS }, { "exhaust", 4, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_POS },
	{ "extra1", 0, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_COMP | VEHICLE_FLAG_DRAWLAST },
	{ "extra2", 0, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_COMP | VEHICLE_FLAG_DRAWLAST },
	{ "extra3", 0, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_COMP | VEHICLE_FLAG_DRAWLAST },
	{ "extra4", 0, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_COMP | VEHICLE_FLAG_DRAWLAST },
	{ "extra5", 0, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_COMP | VEHICLE_FLAG_DRAWLAST },
	{ "extra6", 0, VEHICLE_FLAG_DUMMY | VEHICLE_FLAG_COMP | VEHICLE_FLAG_DRAWLAST }, { nil, 0, 0 }
};
RslObjectNameIdAssocation *CVehicleModelInfo::ms_vehicleDescs[] = { carIds, boatIds, trainIds, heliIds, planeIds,
	bikeIds, ferryIds }; // 398440, by vehicle type

RslNode *FindNodeFromIdCB(RslNode *node, void *data);

RslObject *
CVehicleModelInfo::CreateInstance(RslMatrix *matrix)
{
	return CElementGroupModelInfo::CreateInstance(matrix);
}

CVehicleModelInfo::CVehicleModelInfo() : CElementGroupModelInfo(MITYPE_VEHICLE)
{
	int32 j;
	uint32 i;
	for (j = 0; j < NUM_VEHICLE_POSITIONS; j++)
		m_positions[j] = CVector(0.0f, 0.0f, 0.0f);
	m_numColours = 0;
	for (i = 0; i < NUM_FIRST_MATERIALS; i++)
		m_materials1[i] = nil;
	for (i = 0; i < NUM_SECOND_MATERIALS; i++)
		m_materials2[i] = nil;
	m_vehAnimFileIndex = -1;
	unk_184 = 0.3f;
}

void
CVehicleModelInfo::SetAnimFile(const char *file)
{
	if (strcasecmp(file, "null") == 0) {
		m_vehAnimFileIndex = -1;
		return;
	}
	m_vehAnimFileName = new char[strlen(file) + 1];
	strcpy(m_vehAnimFileName, file);
}

void
CVehicleModelInfo::ConvertAnimFileIndex()
{
	if (m_vehAnimFileIndex != -1) {
		int32 index = CAnimManager::GetAnimationBlockIndex(m_vehAnimFileName);
		delete[] m_vehAnimFileName;
		m_vehAnimFileIndex = index;
	}
}

RslObject *
CVehicleModelInfo::CreateInstance()
{
	RslElementGroup *group = (RslElementGroup *)CElementGroupModelInfo::CreateInstance();
	if (group && m_numComps != 0 && strcmp(m_gameName, "POLICAR") != 0) {
		RslNode *root = (RslNode *)RslObjectGetParent(group);
		int32 comp = ChooseComponent();
		if (comp != -1 && m_comps[comp]) {
			RslElement *element = RslElementDuplicate(m_comps[comp]);
			RslNode *node = RslNodeCreate();
			RslNodeTransform(node, RslNodeGetMatrix((RslNode *)RslObjectGetParent(m_comps[comp])), rslCOMBINEREPLACE);
			RslElementSetNode(element, node);
			RslElementGroupAddElement(group, element);
			RslNodeAddChild(root, node);
		}
		mspInfo->m_compsUsed[0] = comp;
		comp = ChooseSecondComponent();
		if (comp != -1 && m_comps[comp]) {
			RslElement *element = RslElementDuplicate(m_comps[comp]);
			RslNode *node = RslNodeCreate();
			RslNodeTransform(node, RslNodeGetMatrix((RslNode *)RslObjectGetParent(m_comps[comp])), rslCOMBINEREPLACE);
			RslElementSetNode(element, node);
			RslElementGroupAddElement(group, element);
			RslNodeAddChild(root, node);
		}
		mspInfo->m_compsUsed[1] = comp;
	} else {
		mspInfo->m_compsUsed[0] = -1;
		mspInfo->m_compsUsed[1] = -1;
	}
	CStreaming::RegisterInstance(group);
	return (RslObject *)group;
}

void
CVehicleModelInfo::DeleteRslObject()
{
	RemoveWheels();
	for (uint32 i = 0; i < NUM_FIRST_MATERIALS; i++)
		CStreaming::UnregisterPointer(&m_materials1[i], 2);
	for (uint32 i = 0; i < NUM_SECOND_MATERIALS; i++)
		CStreaming::UnregisterPointer(&m_materials2[i], 2);
	if (m_numComps > 0) {
		CStreaming::UnregisterPointer(&m_comps, 2);
		for (uint32 j = 0; j < m_numComps; j++)
			CStreaming::UnregisterElement(m_comps[j], nil);
#ifdef LCS_LIBRW
		DestroyNativeElements(m_comps, m_numComps, RslElementGroupGetNode(m_group));
#endif
		m_comps = nil;
	}
	CElementGroupModelInfo::DeleteRslObject();
}

RslElement *
CVehicleModelInfo::HideDamagedElementCB(RslElement *element, void *data)
{
	RslNode *node = (RslNode *)RslObjectGetParent(element);
	if (strstr(GetNodeNodeName(node), "_dam")) {
		RslElementSetFlags(element, 0);
		CVisibilityComponents::SetElementFlag(element, ELEMENT_FLAG_DAM);
	} else if (strstr(GetNodeNodeName(node), "_ok"))
		CVisibilityComponents::SetElementFlag(element, ELEMENT_FLAG_OK);
	return element;
}

RslElement *
CVehicleModelInfo::HideAllComponentsElementCB(RslElement *element, void *data)
{
	if (CVisibilityComponents::GetElementId(element) & (intptr)data)
		RslElementSetFlags(element, 0);
	else
		RslElementSetFlags(element, 4); // render
	return element;
}

RslMaterial *
CVehicleModelInfo::HasAlphaMaterialCB(RslMaterial *material, void *data)
{
	if (RslMaterialGetColor(material)->a != 0xFF) {
		*(bool *)data = true;
		return nil;
	}
	return material;
}

RslElement *
CVehicleModelInfo::SetElementRendererCB(RslElement *element, void *data)
{
	RslElementGroup *group = (RslElementGroup *)data;
	const char *name = GetNodeNodeName((RslNode *)RslObjectGetParent(element));
	bool alpha = false;
	RslGeometryForAllMaterials(RslElementGetGeometry(element), HasAlphaMaterialCB, &alpha);
	if (strstr(name, "_hi") || !CGeneral::faststrncmp(name, "extra", 5)) {
		if (alpha || strncmp(name, "windscreen", 10) == 0)
			CVisibilityComponents::SetElementRenderCallback(
				element, CVisibilityComponents::RenderVehicleHiDetailAlphaCB);
		else
			CVisibilityComponents::SetElementRenderCallback(element, CVisibilityComponents::RenderVehicleHiDetailCB);
	} else if (strstr(name, "_lo")) {
		RslElementGroupRemoveElement(group, element);
		RslElementDestroy(element);
		element = nil;
	} else if (strstr(name, "_vlo"))
		CVisibilityComponents::SetElementRenderCallback(element, CVisibilityComponents::RenderVehicleReallyLowDetailCB);
	else
		CVisibilityComponents::SetElementRenderCallback(element, nil);
	if (element)
		HideDamagedElementCB(element, nil);
	return element;
}

RslElement *
CVehicleModelInfo::SetElementRendererCB_RealHeli(RslElement *element, void *data)
{
	RslElementGroup *group = (RslElementGroup *)data;
	const char *name = GetNodeNodeName((RslNode *)RslObjectGetParent(element));
	bool alpha = false;
	RslGeometryForAllMaterials(RslElementGetGeometry(element), HasAlphaMaterialCB, &alpha);
	if (strncmp(name, "toprotor", 8) == 0)
		CVisibilityComponents::SetElementRenderCallback(element, CVisibilityComponents::RenderVehicleRotorAlphaCB);
	else if (strncmp(name, "rearrotor", 9) == 0)
		CVisibilityComponents::SetElementRenderCallback(element, CVisibilityComponents::RenderVehicleTailRotorAlphaCB);
	else if (strstr(name, "_hi") || !CGeneral::faststrncmp(name, "extra", 5)) {
		if (alpha)
			CVisibilityComponents::SetElementRenderCallback(
				element, CVisibilityComponents::RenderVehicleHiDetailAlphaCB);
		else if (strncmp(name, "windscreen", 10) == 0)
			CVisibilityComponents::SetElementRenderCallback(
				element, CVisibilityComponents::RenderVehicleHiDetailAlphaCB);
		else
			CVisibilityComponents::SetElementRenderCallback(element, CVisibilityComponents::RenderVehicleHiDetailCB);
	} else if (strstr(name, "_lo")) {
		RslElementGroupRemoveElement(group, element);
		RslElementDestroy(element);
		element = nil;
	} else if (strstr(name, "_vlo"))
		CVisibilityComponents::SetElementRenderCallback(element, CVisibilityComponents::RenderVehicleReallyLowDetailCB);
	else
		CVisibilityComponents::SetElementRenderCallback(element, nil);
	if (element)
		HideDamagedElementCB(element, nil);
	return element;
}

RslElement *
CVehicleModelInfo::SetElementRendererCB_BigVehicle(RslElement *element, void *data)
{
	const char *name = GetNodeNodeName((RslNode *)RslObjectGetParent(element));
	bool alpha = false;
	RslGeometryForAllMaterials(RslElementGetGeometry(element), HasAlphaMaterialCB, &alpha);
	if (strstr(name, "_hi") || !CGeneral::faststrncmp(name, "extra", 5)) {
		if (alpha)
			CVisibilityComponents::SetElementRenderCallback(
				element, CVisibilityComponents::RenderVehicleHiDetailAlphaCB_BigVehicle);
		else
			CVisibilityComponents::SetElementRenderCallback(
				element, CVisibilityComponents::RenderVehicleHiDetailCB_BigVehicle);
	} else if (strstr(name, "_lo")) {
		if (alpha)
			CVisibilityComponents::SetElementRenderCallback(
				element, CVisibilityComponents::RenderVehicleLowDetailAlphaCB_BigVehicle);
		else
			CVisibilityComponents::SetElementRenderCallback(
				element, CVisibilityComponents::RenderVehicleLowDetailCB_BigVehicle);
	} else if (strstr(name, "_vlo"))
		CVisibilityComponents::SetElementRenderCallback(
			element, CVisibilityComponents::RenderVehicleReallyLowDetailCB_BigVehicle);
	else
		CVisibilityComponents::SetElementRenderCallback(element, nil);
	HideDamagedElementCB(element, nil);
	return element;
}

RslElement *
CVehicleModelInfo::SetElementRendererCB_Boat(RslElement *element, void *data)
{
	RslElementGroup *group = (RslElementGroup *)data;
	const char *name = GetNodeNodeName((RslNode *)RslObjectGetParent(element));
	if (strcmp(name, "boat_hi") == 0 || !CGeneral::faststrncmp(name, "extra", 5))
		CVisibilityComponents::SetElementRenderCallback(element, CVisibilityComponents::RenderVehicleHiDetailCB_Boat);
	else if (strstr(name, "_hi"))
		CVisibilityComponents::SetElementRenderCallback(element, CVisibilityComponents::RenderVehicleHiDetailCB);
	else if (strstr(name, "_lo")) {
		RslElementGroupRemoveElement(group, element);
		RslElementDestroy(element);
	} else if (strstr(name, "_vlo"))
		CVisibilityComponents::SetElementRenderCallback(element, CVisibilityComponents::RenderVehicleLoDetailCB_Boat);
	else
		CVisibilityComponents::SetElementRenderCallback(element, nil);
	HideDamagedElementCB(element, nil);
	return element;
}

RslElement *
CVehicleModelInfo::SetElementRendererCB_Boat_Far(RslElement *element, void *data)
{
	RslElementGroup *group = (RslElementGroup *)data;
	const char *name = GetNodeNodeName((RslNode *)RslObjectGetParent(element));
	if (strcmp(name, "boat_hi") == 0 || !CGeneral::faststrncmp(name, "extra", 5))
		CVisibilityComponents::SetElementRenderCallback(
			element, CVisibilityComponents::RenderVehicleHiDetailCB_Boat_Far);
	else if (strstr(name, "_hi"))
		CVisibilityComponents::SetElementRenderCallback(element, CVisibilityComponents::RenderVehicleHiDetailCB);
	else if (strstr(name, "_lo")) {
		RslElementGroupRemoveElement(group, element);
		RslElementDestroy(element);
	} else if (strstr(name, "_vlo"))
		CVisibilityComponents::SetElementRenderCallback(
			element, CVisibilityComponents::RenderVehicleLoDetailCB_Boat_Far);
	else
		CVisibilityComponents::SetElementRenderCallback(element, nil);
	HideDamagedElementCB(element, nil);
	return element;
}

RslElement *
CVehicleModelInfo::SetElementRendererCB_Heli(RslElement *element, void *data)
{
	CVisibilityComponents::SetElementRenderCallback(element, nil);
	return element;
}

RslElement *
CVehicleModelInfo::SetElementRendererCB_Train(RslElement *element, void *data)
{
	const char *name = GetNodeNodeName((RslNode *)RslObjectGetParent(element));
	bool alpha = false;
	RslGeometryForAllMaterials(RslElementGetGeometry(element), HasAlphaMaterialCB, &alpha);
	if (strstr(name, "_hi")) {
		if (alpha)
			CVisibilityComponents::SetElementRenderCallback(element, CVisibilityComponents::RenderTrainHiDetailAlphaCB);
		else
			CVisibilityComponents::SetElementRenderCallback(element, CVisibilityComponents::RenderTrainHiDetailCB);
	} else if (strstr(name, "_vlo"))
		CVisibilityComponents::SetElementRenderCallback(
			element, CVisibilityComponents::RenderVehicleReallyLowDetailCB_BigVehicle);
	else
		CVisibilityComponents::SetElementRenderCallback(element, nil);
	HideDamagedElementCB(element, nil);
	return element;
}

RslElement *
CVehicleModelInfo::SetElementRendererCB_Ferry(RslElement *element, void *data)
{
	const char *name = GetNodeNodeName((RslNode *)RslObjectGetParent(element));
	bool alpha = false;
	RslGeometryForAllMaterials(RslElementGetGeometry(element), HasAlphaMaterialCB, &alpha);
	if (strstr(name, "_hi")) {
		if (alpha)
			CVisibilityComponents::SetElementRenderCallback(element, CVisibilityComponents::RenderTrainHiDetailAlphaCB);
		else
			CVisibilityComponents::SetElementRenderCallback(element, CVisibilityComponents::RenderTrainHiDetailCB);
	} else if (strstr(name, "_lo")) {
		if (alpha)
			CVisibilityComponents::SetElementRenderCallback(
				element, CVisibilityComponents::RenderVehicleLowDetailAlphaCB_BigVehicle);
		else
			CVisibilityComponents::SetElementRenderCallback(
				element, CVisibilityComponents::RenderVehicleLowDetailCB_BigVehicle);
	} else if (strstr(name, "_vlo"))
		CVisibilityComponents::SetElementRenderCallback(
			element, CVisibilityComponents::RenderVehicleReallyLowDetailCB_BigVehicle);
	else
		CVisibilityComponents::SetElementRenderCallback(element, nil);
	HideDamagedElementCB(element, nil);
	return element;
}

void
CVehicleModelInfo::SetElementRenderCallbacks()
{
	if (m_vehicleType == VEHICLE_TYPE_TRAIN)
		RslElementGroupForAllElements(m_group, SetElementRendererCB_Train, nil);
	else if (m_vehicleType == VEHICLE_TYPE_FERRY)
		RslElementGroupForAllElements(m_group, SetElementRendererCB_Ferry, nil);
	else if (m_vehicleType == VEHICLE_TYPE_HELI)
		RslElementGroupForAllElements(m_group, SetElementRendererCB_Heli, nil);
	else if (m_vehicleType == VEHICLE_TYPE_PLANE)
		RslElementGroupForAllElements(m_group, SetElementRendererCB_BigVehicle, nil);
	else if (m_vehicleType == VEHICLE_TYPE_BOAT) {
		if (strcmp(m_gameName, "REEFER") == 0)
			RslElementGroupForAllElements(m_group, SetElementRendererCB_Boat_Far, m_group);
		else
			RslElementGroupForAllElements(m_group, SetElementRendererCB_Boat, m_group);
	} else if (pmod_HandlingManager->GetHandlingData((uint8)m_handlingId)->Flags & HANDLING_IS_HELI)
		RslElementGroupForAllElements(m_group, SetElementRendererCB_RealHeli, m_group);
	else
		RslElementGroupForAllElements(m_group, SetElementRendererCB, m_group);
}
bool gbBlackCars = false; // 0x3D7430, name after Vice City
bool gbPinkCars = false; // 0x3D7434

RslObject *
CVehicleModelInfo::SetElementFlagCB(RslObject *object, void *data)
{
	CVisibilityComponents::SetElementFlag((RslElement *)object, (intptr)data);
	return object;
}

RslObject *
CVehicleModelInfo::ClearElementFlagCB(RslObject *object, void *data)
{
	CVisibilityComponents::ClearElementFlag((RslElement *)object, (intptr)data);
	return object;
}

int32 wheelIds[] = { 4, 6, 1, 3 }; // 0x398460: LF, LB, RF, RB

void
CVehicleModelInfo::GetWheelPosn(int32 n, CVector &pos)
{
	RslMatrix *m = RslNodeGetMatrix(GetNodeFromId(m_group, wheelIds[n]));
	pos.x = m->pos.x;
	pos.y = m->pos.y;
	pos.z = m->pos.z;
}

#define COMPRULE_RULE(comprule) (((comprule) & 0xF000) >> 12)
#define COMPRULE_COMPS(comprule) ((comprule) & 0xFFF)
#define COMPRULE_COMPN(comps, n) (((comps) >> 4 * (n)) & 0xF)
#define COMPRULE2_RULE(comprule) (((comprule) & 0xF0000000) >> 28)
#define COMPRULE2_COMPS(comprule) (((comprule) >> 16) & 0xFFF)

bool
IsValidCompRule(int32 rule)
{
	if (rule == 2) {
		if (CWeather::OldWeatherType == WEATHER_RAINY || CWeather::NewWeatherType == WEATHER_RAINY)
			return true;
		return false;
	}
	return true;
}

int32
GetListOfComponentsNotUsedByRules(uint32 comprules, int32 numComps, int32 *comps)
{
	int32 i, comp;
	int32 n = 0;
	int32 unused[6] = { 0, 1, 2, 3, 4, 5 };

	// first rule
	if (COMPRULE_RULE(comprules) && IsValidCompRule(COMPRULE_RULE(comprules))) {
		if (COMPRULE_RULE(comprules) == 4)
			return 0;
		for (i = 0; i < 3; i++) {
			comp = COMPRULE_COMPN(comprules, i);
			if (comp != 0xF)
				unused[comp] = 0xF;
		}
	}
	// second rule
	if (COMPRULE2_RULE(comprules) && IsValidCompRule(COMPRULE2_RULE(comprules)))
		for (i = 0; i < 3; i++) {
			comp = COMPRULE_COMPN(comprules, 4 + i);
			if (comp != 0xF)
				unused[comp] = 0xF;
		}

	for (i = 0; i < numComps; i++)
		if (unused[i] != 0xF) {
			*comps++ = i;
			n++;
		}
	return n;
}

int32
CountCompsInRule(int32 comps)
{
	int32 n;
	for (n = 0; comps != 0; comps >>= 4)
		if ((comps & 0xF) != 0xF)
			n++;
	return n;
}

int32
ChooseComponent(int32 rule, int32 comps)
{
	int32 n;
	switch (rule) {
	case 1: return COMPRULE_COMPN(comps, CGeneral::GetRandomNumberInRange(0, CountCompsInRule(comps)));
	case 2: // only valid in rain
		return COMPRULE_COMPN(comps, CGeneral::GetRandomNumberInRange(0, CountCompsInRule(comps)));
	case 3:
		n = CGeneral::GetRandomNumberInRange(-1, CountCompsInRule(comps));
		if (n != -1)
			return COMPRULE_COMPN(comps, n);
		return -1;
	case 4: return CGeneral::GetRandomNumberInRange(0, 5);
	}
	return -1;
}

int32
CVehicleModelInfo::ChooseComponent()
{
	int32 comp = -1;
	int32 comps[8];
	int32 n;

	if (mspInfo->m_compsToUse[0] != -2) {
		n = mspInfo->m_compsToUse[0];
		mspInfo->m_compsToUse[0] = -2;
		return n;
	} else {
		if (COMPRULE_RULE(m_compRules) && IsValidCompRule(COMPRULE_RULE(m_compRules)))
			comp = ::ChooseComponent(COMPRULE_RULE(m_compRules), COMPRULE_COMPS(m_compRules));
		else if (CGeneral::GetRandomNumberInRange(0, 3) < 2) {
			n = GetListOfComponentsNotUsedByRules(m_compRules, m_numComps, comps);
			if (n) {
				comp = CGeneral::GetRandomNumberInRange(0, n);
				comp = comps[comp];
			}
		}
	}
	return comp;
}

int32
CVehicleModelInfo::ChooseSecondComponent()
{
	int32 comp = -1;
	int32 comps[8];
	int32 n;

	if (mspInfo->m_compsToUse[1] != -2) {
		n = mspInfo->m_compsToUse[1];
		mspInfo->m_compsToUse[1] = -2;
		return n;
	} else {
		if (COMPRULE2_RULE(m_compRules) && IsValidCompRule(COMPRULE2_RULE(m_compRules)))
			comp = ::ChooseComponent(COMPRULE2_RULE(m_compRules), COMPRULE2_COMPS(m_compRules));
		else if (COMPRULE_RULE(m_compRules) && IsValidCompRule(COMPRULE_RULE(m_compRules)) &&
			CGeneral::GetRandomNumberInRange(0, 3) < 2) {
			n = GetListOfComponentsNotUsedByRules(m_compRules, m_numComps, comps);
			if (n) {
				comp = CGeneral::GetRandomNumberInRange(0, n);
				comp = comps[comp];
			}
		}
	}
	return comp;
}

void
CVehicleModelInfo::SetVehicleColour(uint8 c1, uint8 c2)
{
	RslMaterial **matp;

	RslRGBA col = mspInfo->vehicleColourTable[c1];
	matp = m_materials1;
	if (c1 != m_currentColour1) {
		col = mspInfo->vehicleColourTable[c1];
		for (; *matp; matp++) {
			RslMaterialSetRed(*matp, col.r);
			RslMaterialSetGreen(*matp, col.g);
			RslMaterialSetBlue(*matp, col.b);
		}
		m_currentColour1 = c1;
	}
	if (c2 != m_currentColour2) {
		matp = m_materials2;
		col = mspInfo->vehicleColourTable[c2];
		for (; *matp; matp++) {
			RslMaterialSetRed(*matp, col.r);
			RslMaterialSetGreen(*matp, col.g);
			RslMaterialSetBlue(*matp, col.b);
		}
		m_currentColour2 = c2;
	}
}

void
CVehicleModelInfo::ChooseVehicleColour(uint8 &col1, uint8 &col2)
{
	if (m_numColours == 0 || gbBlackCars) {
		col1 = 0;
		col2 = 0;
	} else if (gbPinkCars) {
		col1 = 68;
		col2 = 68;
	} else {
		m_lastColorVariation = (m_lastColorVariation + 1) % m_numColours;
		col1 = m_colours1[m_lastColorVariation];
		col2 = m_colours2[m_lastColorVariation];
		if (m_numColours > 1) {
			CVehicle *veh = FindPlayerVehicle();
			if (veh && CModelInfo::GetModelInfo(veh->GetModelIndex()) == this && veh->m_currentColour1 == col1 &&
				veh->m_currentColour2 == col2) {
				m_lastColorVariation = (m_lastColorVariation + 1) % m_numColours;
				col1 = m_colours1[m_lastColorVariation];
				col2 = m_colours2[m_lastColorVariation];
			}
		}
	}
}

void
CVehicleModelInfo::AvoidSameVehicleColour(uint8 *col1, uint8 *col2)
{
	int32 i, n;

	if (gbBlackCars) {
		*col1 = 0;
		*col2 = 0;
	} else if (gbPinkCars) {
		*col1 = 68;
		*col2 = 68;
	} else {
		if (m_numColours > 1)
			for (i = 0; i < 8; i++) {
				if (*col1 != m_lastColour1 || *col2 != m_lastColour2)
					break;
				n = CGeneral::GetRandomNumberInRange(0, m_numColours);
				*col1 = m_colours1[n];
				*col2 = m_colours2[n];
			}
		m_lastColour1 = *col1;
		m_lastColour2 = *col2;
	}
}

int32
CVehicleModelInfo::GetMaximumNumberOfPassengersFromNumberOfDoors(int32 id)
{
	int32 n;

	if (((CVehicleModelInfo *)CModelInfo::GetModelInfo(id))->m_vehicleType == VEHICLE_TYPE_BOAT)
		return 0;
	if (id == 197)
		n = 3;
	else if (id == 138)
		n = 2;
	else if (id == 213)
		n = 1;
	else
		n = (uint8)((CVehicleModelInfo *)CModelInfo::GetModelInfo(id))->m_numDoors;
	if (n == 0) {
		if (id == 169 || id == -963)
			return 0;
		return 1;
	}
	if (id == 165)
		return 8;
	return n - 1;
}

void
CVehicleModelInfo::LoadModel(void *data, const void *chunk)
{
	struct VehicleModelData { // name ours
		RslElementGroup *group;
		int8 numComps;
		RslElement **comps;
		RslMaterial *materials1[NUM_FIRST_MATERIALS];
		RslMaterial *materials2[NUM_SECOND_MATERIALS];
	};
	VehicleModelData *d = (VehicleModelData *)data;
	uint32 i;

	m_chunk = (void *)chunk;
#ifdef LCS_LIBRW // the structure of the file, with native objects in place of the pointers
	struct sDiscVehicleModel {
		uint32 group;
		int8 numComps;
		uint32 comps, materials1[NUM_FIRST_MATERIALS], materials2[NUM_SECOND_MATERIALS];
	};
	const sDiscVehicleModel *file = (const sDiscVehicleModel *)data;
	cNativeReader reader(data);
	VehicleModelData native;
	native.group = reader.Group(FromDisc(file->group));
	native.numComps = file->numComps;
	native.comps = file->numComps > 0 ? NativeElements(FromDisc(file->comps), file->numComps, &reader) : nil;
	for (i = 0; i < NUM_FIRST_MATERIALS; i++)
		native.materials1[i] = reader.Material(FromDisc(file->materials1[i]));
	for (i = 0; i < NUM_SECOND_MATERIALS; i++)
		native.materials2[i] = reader.Material(FromDisc(file->materials2[i]));
	d = &native;
	SetGroup(d->group, chunk);
#else
	CElementGroupModelInfo::LoadModel(d->group, chunk);
#endif
	for (i = 0; i < NUM_FIRST_MATERIALS; i++) {
		m_materials1[i] = d->materials1[i];
		if (m_materials1[i])
			CStreaming::RegisterPointer(&m_materials1[i], 2, true);
	}
	for (i = 0; i < NUM_SECOND_MATERIALS; i++) {
		m_materials2[i] = d->materials2[i];
		if (m_materials2[i])
			CStreaming::RegisterPointer(&m_materials2[i], 2, true);
	}
	m_numComps = d->numComps;
	if (m_numComps > 0) {
		m_comps = d->comps;
		CStreaming::RegisterPointer(&m_comps, 2, true);
		for (uint32 j = 0; j < m_numComps; j++) {
			LoadResource(m_comps[j]);
			CStreaming::RegisterElement(m_comps[j], nil);
		}
	} else
		m_comps = nil;
	m_currentColour1 = 0xFF;
	m_currentColour2 = 0xFF;

	RslObjectNameIdAssocation **desc = &ms_vehicleDescs[m_vehicleType];
	for (int32 j = 0; (*desc)[j].name; j++) {
		RslObjectIdAssociation assoc;
		if ((*desc)[j].flags & (VEHICLE_FLAG_COMP | VEHICLE_FLAG_POS))
			continue;
		assoc.node = nil;
		assoc.id = (*desc)[j].treeId;
		RslNodeForAllChildren((RslNode *)RslObjectGetParent(m_group), FindNodeFromIdCB, &assoc);
		if (assoc.node && (*desc)[j].flags & VEHICLE_FLAG_ADD_WHEEL && m_wheelId != -1) {
			RslElement *wheel = (RslElement *)CModelInfo::GetModelInfo(m_wheelId)->CreateInstance();
			RslNodeDestroy((RslNode *)RslObjectGetParent(wheel));
			RslElementSetNode(wheel, assoc.node);
			RslElementGroupAddElement(m_group, wheel);
			CVisibilityComponents::SetElementRenderCallback(wheel, CVisibilityComponents::RenderWheelElementCB);
			RslV3 s;
			RslV3 scale;
			memset(&scale, 0, sizeof(scale));
			scale.x = m_wheelScale;
			scale.y = m_wheelScale;
			scale.z = m_wheelScale;
			s = scale;
			RslNodeScale(assoc.node, &s, rslCOMBINEPRECONCAT);
#ifndef LCS_LIBRW // the group and its nodes are in the chunk, which may be moved
			CStreaming::RegisterPointer(&wheel->link.next, 2, true);
			CStreaming::RegisterPointer(&wheel->link.prev, 2, true);
			CStreaming::RegisterPointer(&wheel->object.parent, 2, true);
			CStreaming::RegisterPointer(&wheel->nodeLink.next, 2, true);
			CStreaming::RegisterPointer(&wheel->nodeLink.prev, 2, true);
			CStreaming::RegisterPointer(&wheel->group, 2, true);
#endif
		}
	}
}

RslObject *
RemoveWheelCB(RslObject *object, void *data)
{
	RslElement *element = (RslElement *)object;
	RslElementGroup *group = (RslElementGroup *)data;
	if (object->type == RSL_ELEMENT) {
		RslElementGroupRemoveElement(group, element);
#ifndef LCS_LIBRW
		CStreaming::UnregisterPointer(&element->link.next, 2);
		CStreaming::UnregisterPointer(&element->link.prev, 2);
		CStreaming::UnregisterPointer(&element->object.parent, 2);
		CStreaming::UnregisterPointer(&element->nodeLink.next, 2);
		CStreaming::UnregisterPointer(&element->nodeLink.prev, 2);
		CStreaming::UnregisterPointer(&element->group, 2);
#endif
		RslElementDestroy(element);
	}
	return object;
}

void
CVehicleModelInfo::RemoveWheels()
{
	RslObjectNameIdAssocation **desc = &ms_vehicleDescs[m_vehicleType];
	int32 i;
	for (i = 0; (*desc)[i].name; i++) {
		RslObjectIdAssociation assoc;
		if ((*desc)[i].flags & (VEHICLE_FLAG_COMP | VEHICLE_FLAG_POS))
			continue;
		assoc.node = nil;
		assoc.id = (*desc)[i].treeId;
		RslNodeForAllChildren((RslNode *)RslObjectGetParent(m_group), FindNodeFromIdCB, &assoc);
		if (assoc.node && (*desc)[i].flags & VEHICLE_FLAG_ADD_WHEEL && m_wheelId != -1)
			RslNodeForAllObjects(assoc.node, RemoveWheelCB, m_group);
	}
}

void
SetVehicleModelInfoData(void *data)
{
	CVehicleModelInfo::mspInfo = (CVehicleModelInfo::Info *)data;
} // 0x2B9B70

int
CVehicleModelInfo::GetAnimFileIndex()
{
	return m_vehAnimFileIndex;
}

namespace base {
class cRelocatableChunkClassInfo {
public:
	uint8 unk_0[4 * sizeof(void *)];
	cRelocatableChunkClassInfo(const char *name, const void *instance, int size);
};
}
static CVehicleModelInfo sInstance; // 60bc40, see SimpleModelInfo.cpp
static base::cRelocatableChunkClassInfo sClassInfo("CVehicleModelInfo", &sInstance, 0x24); // 60bdd0
