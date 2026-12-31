#include "collision.h"
#include "game.h"
// Collision models that are built in code, for peds lying down, loose car parts, body parts and the docked ferry

#include "surface.h"

struct CTempColModels {
	static CColModel ms_colModelCutObj[10], ms_colModelPed2, ms_colModelPedGroundHit, ms_colModelDoor1,
		ms_colModelBumper1, ms_colModelPanel1;
	static CColModel ms_colModelBonnet1, ms_colModelBoot1, ms_colModelWheel1, ms_colModelBodyPart1,
		ms_colModelBodyPart2, ms_colModelFerryDocked;
	static void Initialise();
};
CTempColModels *gpTempColModels = nil; // 0x3D0F88
CColModel CTempColModels::ms_colModelCutObj[10];
CColModel CTempColModels::ms_colModelPed2;
CColModel CTempColModels::ms_colModelPedGroundHit;
CColModel CTempColModels::ms_colModelDoor1;
CColModel CTempColModels::ms_colModelBumper1;
CColModel CTempColModels::ms_colModelPanel1;
CColModel CTempColModels::ms_colModelBonnet1;
CColModel CTempColModels::ms_colModelBoot1;
CColModel CTempColModels::ms_colModelWheel1;
CColModel CTempColModels::ms_colModelBodyPart1;
CColModel CTempColModels::ms_colModelBodyPart2;
CColModel CTempColModels::ms_colModelFerryDocked;

static CColBox s_aFerryDockedBoxes[1];
static CColSphere s_aPedSpheres[3], s_aPed2Spheres[3], s_aPedGSpheres[4], s_aDoorSpheres[4], s_aBumperSpheres[4],
	s_aPanelSpheres[4];
static CColSphere s_aBonnetSpheres[4], s_aBootSpheres[4], s_aWheelSpheres[2], s_aBodyPartSpheres1[2],
	s_aBodyPartSpheres2[2];

#define SET_COLMODEL_SPHERES(colmodel, sphrs) \
	colmodel.numSpheres = sizeof(sphrs) / sizeof(sphrs[0]); \
	colmodel.spheres = sphrs; \
	colmodel.level = LEVEL_GENERIC
#define SET_BOUNDS(colmodel, radius, centre, min, max) \
	colmodel.boundingSphere.Set(radius, centre); \
	colmodel.boundingBox.Set(min, max)
#define SET_SURFACES(sphrs, n, surf) \
	for (int32 i = 0; i < n PC_ONLY(&&i < (int32)ARRAY_SIZE(sphrs)); i++) { \
		sphrs[i].surface.type = surf; \
		sphrs[i].surface.piece = 0; \
	}

void
CTempColModels::Initialise()
{
	for (int32 i = 0; i < 10; i++) {
		SET_BOUNDS(ms_colModelCutObj[i], 2.0f, CVector(0.0f, 0.0f, 0.0f), CVector(-2.0f, -2.0f, -2.0f),
			CVector(2.0f, 2.0f, 2.0f));
		ms_colModelCutObj[i].level = LEVEL_GENERIC;
	}

	// standing ped: heights above the feet, 1.0 below the origin. No model uses these spheres any more
	s_aPedSpheres[0].radius = 0.35f;
	s_aPedSpheres[1].radius = 0.35f;
	s_aPedSpheres[2].radius = 0.35f;
	s_aPedSpheres[0].center = CVector(0.0f, 0.0f, 0.75f - 1.0f);
	s_aPedSpheres[1].center = CVector(0.0f, 0.0f, 1.15f - 1.0f);
	s_aPedSpheres[2].center = CVector(0.0f, 0.0f, 1.55f - 1.0f);
	SET_SURFACES(s_aPedSpheres, 4, SURFACE_PED); //! @bug one too many

	s_aPed2Spheres[0].radius = 0.3f;
	s_aPed2Spheres[1].radius = 0.4f;
	s_aPed2Spheres[2].radius = 0.3f;
	s_aPed2Spheres[0].center = CVector(0.0f, 0.35f, -0.9f);
	s_aPed2Spheres[1].center = CVector(0.0f, 0.0f, -0.9f);
	s_aPed2Spheres[2].center = CVector(0.0f, -0.35f, -0.9f);
	SET_SURFACES(s_aPed2Spheres, 3, SURFACE_PED);
	SET_BOUNDS(
		ms_colModelPed2, 2.0f, CVector(0.0f, 0.0f, 0.0f), CVector(-0.7f, -0.7f, -1.2f), CVector(0.7f, 0.7f, 0.0f));
	SET_COLMODEL_SPHERES(ms_colModelPed2, s_aPed2Spheres);

	// ped lying on the ground
	s_aPedGSpheres[0].radius = 0.35f;
	s_aPedGSpheres[1].radius = 0.35f;
	s_aPedGSpheres[2].radius = 0.35f;
	s_aPedGSpheres[3].radius = 0.3f;
	s_aPedGSpheres[0].center = CVector(0.0f, 0.6f - 1.0f, -0.9f);
	s_aPedGSpheres[1].center = CVector(0.0f, 0.9f - 1.0f, -0.9f);
	s_aPedGSpheres[2].center = CVector(0.0f, 1.25f - 1.0f, -0.9f);
	s_aPedGSpheres[3].center = CVector(0.0f, 1.65f - 1.0f, -0.9f);
	for (int32 i = 0; i < 4; i++)
		s_aPedGSpheres[i].surface.type = SURFACE_PED;
	s_aPedGSpheres[0].surface.piece = 4;
	s_aPedGSpheres[1].surface.piece = 1;
	s_aPedGSpheres[2].surface.piece = 0;
	s_aPedGSpheres[3].surface.piece = 6;
	SET_BOUNDS(ms_colModelPedGroundHit, 2.0f, CVector(0.0f, 0.0f, 0.0f), CVector(-0.4f, -1.0f, -1.25f),
		CVector(0.4f, 1.2f, -0.5f));
	SET_COLMODEL_SPHERES(ms_colModelPedGroundHit, s_aPedGSpheres);

	// only three of the four door spheres are filled in
	s_aDoorSpheres[0].radius = 0.15f;
	s_aDoorSpheres[1].radius = 0.15f;
	s_aDoorSpheres[2].radius = 0.25f;
	s_aDoorSpheres[0].center = CVector(0.0f, -0.25f, -0.35f);
	s_aDoorSpheres[1].center = CVector(0.0f, -0.95f, -0.35f);
	s_aDoorSpheres[2].center = CVector(0.0f, -0.6f, 0.25f);
	SET_SURFACES(s_aDoorSpheres, 3, SURFACE_CAR_PANEL);
	SET_BOUNDS(
		ms_colModelDoor1, 1.5f, CVector(0.0f, -0.6f, 0.0f), CVector(-0.3f, 0.0f, -0.6f), CVector(0.3f, -1.2f, 0.6f));
	ms_colModelDoor1.numSpheres = 3;
	ms_colModelDoor1.spheres = s_aDoorSpheres;
	ms_colModelDoor1.level = LEVEL_GENERIC;

	s_aBumperSpheres[0].radius = 0.15f;
	s_aBumperSpheres[1].radius = 0.15f;
	s_aBumperSpheres[2].radius = 0.15f;
	s_aBumperSpheres[3].radius = 0.15f;
	s_aBumperSpheres[0].center = CVector(0.85f, -0.05f, 0.0f);
	s_aBumperSpheres[1].center = CVector(0.4f, 0.05f, 0.0f);
	s_aBumperSpheres[2].center = CVector(-0.4f, 0.05f, 0.0f);
	s_aBumperSpheres[3].center = CVector(-0.85f, -0.05f, 0.0f);
	SET_SURFACES(s_aBumperSpheres, 4, SURFACE_CAR_PANEL);
	SET_BOUNDS(
		ms_colModelBumper1, 2.2f, CVector(0.0f, 0.0f, 0.0f), CVector(-1.2f, -0.3f, -0.2f), CVector(1.2f, 0.3f, 0.2f));
	SET_COLMODEL_SPHERES(ms_colModelBumper1, s_aBumperSpheres);

	s_aPanelSpheres[0].radius = 0.15f;
	s_aPanelSpheres[1].radius = 0.15f;
	s_aPanelSpheres[2].radius = 0.15f;
	s_aPanelSpheres[3].radius = 0.15f;
	s_aPanelSpheres[0].center = CVector(0.15f, 0.45f, 0.0f);
	s_aPanelSpheres[1].center = CVector(0.15f, -0.45f, 0.0f);
	s_aPanelSpheres[2].center = CVector(-0.15f, -0.45f, 0.0f);
	s_aPanelSpheres[3].center = CVector(-0.15f, 0.45f, 0.0f);
	SET_SURFACES(s_aPanelSpheres, 4, SURFACE_CAR_PANEL);
	SET_BOUNDS(
		ms_colModelPanel1, 1.4f, CVector(0.0f, 0.0f, 0.0f), CVector(-0.3f, -0.6f, -0.15f), CVector(0.3f, 0.6f, 0.15f));
	SET_COLMODEL_SPHERES(ms_colModelPanel1, s_aPanelSpheres);

	s_aBonnetSpheres[0].radius = 0.2f;
	s_aBonnetSpheres[1].radius = 0.2f;
	s_aBonnetSpheres[2].radius = 0.2f;
	s_aBonnetSpheres[3].radius = 0.2f;
	s_aBonnetSpheres[0].center = CVector(-0.4f, 0.1f, 0.0f);
	s_aBonnetSpheres[1].center = CVector(-0.4f, 0.9f, 0.0f);
	s_aBonnetSpheres[2].center = CVector(0.4f, 0.1f, 0.0f);
	s_aBonnetSpheres[3].center = CVector(0.4f, 0.9f, 0.0f);
	SET_SURFACES(s_aBonnetSpheres, 4, SURFACE_CAR_PANEL);
	SET_BOUNDS(
		ms_colModelBonnet1, 1.7f, CVector(0.0f, 0.5f, 0.0f), CVector(-0.7f, -0.2f, -0.3f), CVector(0.7f, 1.2f, 0.3f));
	SET_COLMODEL_SPHERES(ms_colModelBonnet1, s_aBonnetSpheres);

	s_aBootSpheres[0].radius = 0.2f;
	s_aBootSpheres[1].radius = 0.2f;
	s_aBootSpheres[2].radius = 0.2f;
	s_aBootSpheres[3].radius = 0.2f;
	s_aBootSpheres[0].center = CVector(-0.4f, -0.1f, 0.0f);
	s_aBootSpheres[1].center = CVector(-0.4f, -0.6f, 0.0f);
	s_aBootSpheres[2].center = CVector(0.4f, -0.1f, 0.0f);
	s_aBootSpheres[3].center = CVector(0.4f, -0.6f, 0.0f);
	SET_SURFACES(s_aBootSpheres, 4, SURFACE_CAR_PANEL);
	SET_BOUNDS(
		ms_colModelBoot1, 1.4f, CVector(0.0f, -0.4f, 0.0f), CVector(-0.7f, -0.9f, -0.3f), CVector(0.7f, 0.2f, 0.3f));
	SET_COLMODEL_SPHERES(ms_colModelBoot1, s_aBootSpheres);

	s_aWheelSpheres[0].radius = 0.35f;
	s_aWheelSpheres[1].radius = 0.35f;
	s_aWheelSpheres[0].center = CVector(-0.3f, 0.0f, 0.0f);
	s_aWheelSpheres[1].center = CVector(0.3f, 0.0f, 0.0f);
	SET_SURFACES(s_aWheelSpheres, 4, SURFACE_WHEELBASE); //! @bug two too many
	SET_BOUNDS(
		ms_colModelWheel1, 1.4f, CVector(0.0f, 0.0f, 0.0f), CVector(-0.7f, -0.4f, -0.4f), CVector(0.7f, 0.4f, 0.4f));
	SET_COLMODEL_SPHERES(ms_colModelWheel1, s_aWheelSpheres);

	s_aBodyPartSpheres1[0].radius = 0.2f;
	s_aBodyPartSpheres1[1].radius = 0.2f;
	s_aBodyPartSpheres1[0].center = CVector(0.0f, 0.0f, 0.0f);
	s_aBodyPartSpheres1[1].center = CVector(0.8f, 0.0f, 0.0f);
	SET_SURFACES(s_aBodyPartSpheres1, 2, SURFACE_PED);
	SET_BOUNDS(
		ms_colModelBodyPart1, 0.7f, CVector(0.4f, 0.0f, 0.0f), CVector(-0.3f, -0.3f, -0.3f), CVector(1.1f, 0.3f, 0.3f));
	SET_COLMODEL_SPHERES(ms_colModelBodyPart1, s_aBodyPartSpheres1);

	s_aBodyPartSpheres2[0].radius = 0.15f;
	s_aBodyPartSpheres2[1].radius = 0.15f;
	s_aBodyPartSpheres2[0].center = CVector(0.0f, 0.0f, 0.0f);
	s_aBodyPartSpheres2[1].center = CVector(0.5f, 0.0f, 0.0f);
	SET_SURFACES(s_aBodyPartSpheres2, 2, SURFACE_PED);
	SET_BOUNDS(ms_colModelBodyPart2, 0.5f, CVector(0.25f, 0.0f, 0.0f), CVector(-0.2f, -0.2f, -0.2f),
		CVector(0.7f, 0.2f, 0.2f));
	SET_COLMODEL_SPHERES(ms_colModelBodyPart2, s_aBodyPartSpheres2);

	s_aFerryDockedBoxes[0].Set(
		CVector(-6.3f, -22.78f, -2.0f), CVector(6.3f, 22.78f, 2.8f), SURFACE_THICK_METAL_PLATE, 0);
	SET_BOUNDS(ms_colModelFerryDocked, 35.0f, CVector(0.0f, -0.0f, 0.0f), s_aFerryDockedBoxes[0].min,
		s_aFerryDockedBoxes[0].max);
	ms_colModelFerryDocked.numBoxes = 1;
	ms_colModelFerryDocked.boxes = s_aFerryDockedBoxes;
	ms_colModelFerryDocked.numSpheres = 0;
	ms_colModelFerryDocked.spheres = 0;
	ms_colModelFerryDocked.level = LEVEL_GENERIC;
}
