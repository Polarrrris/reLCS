// CMattRenderer (0x1122c8-0x112860): draws the world with the help of cWorldStream
#include "mattrenderer.h"
#include "renderer.h"
#include "waterlevel.h"
#include "world.h"
#include "clock.h"
#include "pools.h"
#include "vehicle.h"
#include "coronas.h"
#include "render.h"
#include "display.h"

extern int32 gbLighting;

void ClearDepthBuffer(int32 contexts, uint32 mask,
	bool zwrite); // 263fd8, name ours: sets the frame buffer (inverted mask) and depth buffer registers of the contexts
void DrawFullScreenAlpha(uint32 colour); // 2640e8, name ours: draws a rectangle over the screen
void SoftenPicture(); // draws in white if 3d7498 is set

namespace base {
template<> void cSingleton<CMattRenderer>::CreateInstance();
}

void
MattRenderScene()
{
	CMattRenderer::Instance()->Render();
}

CMattRenderer::CMattRenderer() : m_numFrames(0) {}

void
CMattRenderer::Reset()
{
	m_numFrames = 0;
	m_others.clear();
	for (_STL::list<CEntity *>::iterator it = m_entities.begin(); it != m_entities.end(); ++it)
		(*it)->bImBeingRendered = false;
	m_entities.clear();
}

void
CMattRenderer::ResetRenderStates()
{
}

void
CMattRenderer::RenderWater()
{
	gbLighting = false;
	CWaterLevel::RenderWater();
	WorldStream.SetViewMatrix();

	// the inside of the boats: written to the alpha of the picture, there is no water where it is set
	ClearDepthBuffer(3, 0xFF000000, true);
	SetGSRegister(GS_TEST_1, 0x30003);
	FlushState();
	DrawFullScreenAlpha(0xFF000000);
	SetGSRegister(GS_TEST_1, 0x50003);
	CVehiclePool *pool = CPools::ms_pVehiclePool;
	for (int32 i = 0; i < pool->GetSize(); i++) {
		CVehicle *veh = pool->GetSlot(i);
		if (veh && veh->m_vehType == VEHICLE_TYPE_BOAT)
			((CBoat *)veh)->RenderWaterOutPolys();
	}
	ClearDepthBuffer(3, 0xFFFFFF, false);
	SetGSRegister(GS_TEST_1, 0x5C003);
	SetGSRegister(GS_TEST_2, 0x5C003);
	CWaterLevel::RenderTransparentWater();
	ClearDepthBuffer(3, 0xFFFFFFFF, false);
	SetGSRegister(GS_TEST_1, 0x58003);
	SetGSRegister(GS_TEST_2, 0x58003);
	bool lighting =
		true; //! MAYBE: only for the register of the constant; the original has it ready before RenderTransparentWater
	FlushState();
	gbLighting = lighting;
}

void
CMattRenderer::Render()
{
	CWorld::AdvanceCurrentScanCode();
	m_numFrames++;
	ResetRenderStates();
	CRenderer::ClearLists();
	CClock::CalcEnvMapTimeMultiplicator();
	RenderWater();
	CClock::ms_EnvMapTimeMultiplicator = 1.0f;
	gbLighting = true;
	WorldStream.ClearDynamics();
	CRenderer::ConstructRenderList();
	WorldStream.Render(0);
	ResetRenderStates();
	gbLighting = true;
	CRenderer::PreRender();
	CCoronas::RenderReflections();
	WorldStream.Render(1);
	CRenderer::RenderRoads();
	CRenderer::RenderEverythingBarRoads();
	SoftenPicture();
	CRenderer::RenderFadingInEntities();
}

//! GUESS: some object whose constructor stores nothing stood here, of which kind is not known
CVector2D gUnkMattRenderer;

namespace base {
template<> CMattRenderer *cSingleton<CMattRenderer>::mspInstance =
	nil; // behind its first use; perhaps a template of the header in the original

template<> void
cSingleton<CMattRenderer>::CreateInstance()
{
	mspInstance = new CMattRenderer;
	cResidentList::Instance()->Add(mspInstance);
}
}
