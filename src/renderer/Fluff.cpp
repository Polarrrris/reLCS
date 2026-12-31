// Fluff.cpp: things that turn (fans, radar, light beam, blimp), scrolling signs, trails and banners of planes
#include "fluff.h"
#include "camera.h"
#include "clock.h"
#include "coronas.h"
#include "general.h"
#include "modelindices.h"
#include "pointlights.h"
#include "render.h"
#include "statlines.h"
#include "stats.h"
#include "timecycle.h"
#include "timer.h"
#include "weather.h"
#include "world.h"
#include "scriptpath.h"
#include "object.h"

extern "C" int sprintf(char *buf, const char *format, ...);

extern "C" size_t strlen(const char *s);
#include "cranes.h"
extern RslTexture *gpRubbishTexture[4];

enum {
	SCROLL_BUSINESS,
	SCROLL_TRAFFIC,
	SCROLL_ENTERTAINMENT,
	SCROLL_AIRPORT_DOORS,
	SCROLL_AIRPORT_FRONT,
	SCROLL_STORE,
	SCROLL_USED_CARS
};

uint8 ScrollCharSet[59 * 5] = {
	0x00,
	0x00,
	0x00,
	0x00,
	0x00, // ' '
	0x00,
	0x00,
	0x1D,
	0x00,
	0x00, // '!'
	0x00,
	0x00,
	0x00,
	0x00,
	0x00, // '"'
	0x0A,
	0x1F,
	0x0A,
	0x1F,
	0x0A, // '#'
	0x00,
	0x09,
	0x1F,
	0x12,
	0x00, // '$'
	0x18,
	0x18,
	0x00,
	0x03,
	0x03, // '%'
	0x00,
	0x00,
	0x00,
	0x00,
	0x00, // '&'
	0x00,
	0x00,
	0x00,
	0x00,
	0x00, // '''
	0x01,
	0x02,
	0x04,
	0x08,
	0x10, // '('
	0x00,
	0x00,
	0x18,
	0x00,
	0x00, // ')'
	0x15,
	0x04,
	0x1F,
	0x04,
	0x15, // '*'
	0x00,
	0x04,
	0x0E,
	0x04,
	0x00, // '+'
	0x00,
	0x00,
	0x03,
	0x00,
	0x00, // ','
	0x00,
	0x04,
	0x04,
	0x04,
	0x00, // '-'
	0x00,
	0x00,
	0x01,
	0x00,
	0x00, // '.'
	0x00,
	0x00,
	0x00,
	0x00,
	0x00, // '/'
	0x0E,
	0x11,
	0x11,
	0x11,
	0x0E, // '0'
	0x01,
	0x09,
	0x1F,
	0x01,
	0x01, // '1'
	0x03,
	0x15,
	0x15,
	0x15,
	0x09, // '2'
	0x11,
	0x11,
	0x15,
	0x15,
	0x0A, // '3'
	0x02,
	0x06,
	0x0A,
	0x1F,
	0x02, // '4'
	0x1D,
	0x15,
	0x15,
	0x15,
	0x12, // '5'
	0x0E,
	0x15,
	0x15,
	0x15,
	0x12, // '6'
	0x18,
	0x10,
	0x13,
	0x14,
	0x18, // '7'
	0x0A,
	0x15,
	0x15,
	0x15,
	0x0A, // '8'
	0x08,
	0x15,
	0x15,
	0x15,
	0x0E, // '9'
	0x00,
	0x00,
	0x0A,
	0x00,
	0x00, // ':'
	0x18,
	0x18,
	0x00,
	0x03,
	0x03, // ';'
	0x04,
	0x08,
	0x1F,
	0x08,
	0x04, // '<'
	0x00,
	0x0A,
	0x0A,
	0x0A,
	0x00, // '='
	0x04,
	0x02,
	0x1F,
	0x02,
	0x04, // '>'
	0x10,
	0x10,
	0x15,
	0x14,
	0x1D, // '?'
	0x00,
	0x1C,
	0x14,
	0x1C,
	0x00, // '@'
	0x0F,
	0x12,
	0x12,
	0x12,
	0x0F, // 'A'
	0x1F,
	0x15,
	0x15,
	0x15,
	0x0A, // 'B'
	0x0E,
	0x11,
	0x11,
	0x11,
	0x0A, // 'C'
	0x1F,
	0x11,
	0x11,
	0x11,
	0x0E, // 'D'
	0x1F,
	0x15,
	0x15,
	0x11,
	0x11, // 'E'
	0x1F,
	0x14,
	0x14,
	0x10,
	0x10, // 'F'
	0x0E,
	0x11,
	0x15,
	0x15,
	0x06, // 'G'
	0x1F,
	0x04,
	0x04,
	0x04,
	0x1F, // 'H'
	0x11,
	0x11,
	0x1F,
	0x11,
	0x11, // 'I'
	0x02,
	0x01,
	0x01,
	0x01,
	0x1E, // 'J'
	0x1F,
	0x04,
	0x0C,
	0x12,
	0x01, // 'K'
	0x1F,
	0x01,
	0x01,
	0x01,
	0x01, // 'L'
	0x1F,
	0x08,
	0x06,
	0x08,
	0x1F, // 'M'
	0x1F,
	0x08,
	0x04,
	0x02,
	0x1F, // 'N'
	0x0E,
	0x11,
	0x11,
	0x11,
	0x0E, // 'O'
	0x1F,
	0x12,
	0x12,
	0x12,
	0x0C, // 'P'
	0x0C,
	0x12,
	0x12,
	0x13,
	0x0D, // 'Q'
	0x1F,
	0x14,
	0x14,
	0x16,
	0x09, // 'R'
	0x09,
	0x15,
	0x15,
	0x15,
	0x02, // 'S'
	0x10,
	0x10,
	0x1F,
	0x10,
	0x10, // 'T'
	0x1E,
	0x01,
	0x01,
	0x01,
	0x1E, // 'U'
	0x1C,
	0x02,
	0x01,
	0x02,
	0x1C, // 'V'
	0x1E,
	0x01,
	0x06,
	0x01,
	0x1E, // 'W'
	0x11,
	0x0A,
	0x04,
	0x0A,
	0x11, // 'X'
	0x18,
	0x04,
	0x03,
	0x04,
	0x18, // 'Y'
	0x11,
	0x13,
	0x15,
	0x19,
	0x11, // 'Z'
};

uint16 CMovingThings::Num;
CMovingThing CMovingThings::aMovingThings[NUMMOVINGTHINGS];
CMovingThing CMovingThings::StartCloseList;
CMovingThing CMovingThings::EndCloseList;
CScrollBar aScrollBars[12];

CScriptPath CScriptPaths::aArray[3];

CPlaneTrail CPlaneTrails::aArray[6];
CPlaneBanner CPlaneBanners::aArray[5];

void
CMovingThings::Init()
{
	StartCloseList.m_pNext = &EndCloseList;
	StartCloseList.m_pPrev = nil;
	EndCloseList.m_pNext = nil;
	EndCloseList.m_pPrev = &StartCloseList;

	CPlaneTrails::Init();
	CPlaneBanners::Init();
	CPointLights::Init();

	Num = 0;
	for (int32 i = 0; i < NUMMOVINGTHINGS; i++) {
		aMovingThings[i].m_nType = 0;
		aMovingThings[i].m_farAway = 0;
	}

	for (int32 i = 0; i < NUMSECTORS_X; i++)
		for (int32 j = 0; j < NUMSECTORS_Y; j++)
			for (CPtrNode *node = CWorld::GetSector(j, i)->m_lists[ENTITYLIST_BUILDINGS].first; node; node = node->next)
				PossiblyAddThisEntity((CEntity *)node->item);

	for (int32 i = 0; i < 5; i++) {
		CPtrNode *node = CWorld::ms_bigBuildingsList[i].first;
		while (node) {
			CEntity *ent = (CEntity *)node->item;
			node = node->next;
			PossiblyAddThisEntity(ent);
		}
	}

	aScrollBars[0].Init(
		CVector(228.8f, -669.0f, 39.5f), CVector(228.8f, -649.0f, 42.0f), SCROLL_BUSINESS, 255, 128, 0, 0.3f);
	aScrollBars[1].Init(CVector(-1089.41f, -584.224f, 13.246f), CVector(-1089.41f, -591.048f, 13.781f),
		SCROLL_AIRPORT_DOORS, 255, 0, 0, 0.11f);
	aScrollBars[2].Init(CVector(-1089.41f, -602.046f, 13.246f), CVector(-1089.41f, -608.87f, 13.781f),
		SCROLL_AIRPORT_DOORS, 0, 255, 0, 0.11f);
	aScrollBars[3].Init(CVector(-1089.41f, -619.817f, 13.246f), CVector(-1089.41f, -626.641f, 13.781f),
		SCROLL_AIRPORT_DOORS, 255, 128, 0, 0.11f);
	aScrollBars[4].Init(CVector(-754.078f, -633.509f, 18.911f), CVector(-754.078f, -609.86896f, 21.511f),
		SCROLL_AIRPORT_FRONT, 100, 100, 255, 0.3f);
	aScrollBars[5].Init(CVector(-754.078f, -586.672f, 18.911f), CVector(-754.078f, -563.032f, 21.511f),
		SCROLL_AIRPORT_FRONT, 100, 100, 255, 0.3f);
	aScrollBars[6].Init(
		CVector(85.473f, -1070.012f, 31.0f), CVector(129.473f, -1081.012f, 34.348f), SCROLL_STORE, 100, 100, 255, 0.3f);
	aScrollBars[7].Init(CVector(74.823f, -1086.379f, 30.251f), CVector(60.0f, -1082.412f, 32.909f),
		SCROLL_ENTERTAINMENT, 255, 255, 128, 0.3f);
	aScrollBars[8].Init(CVector(-29.465f, -1034.743f, 32.534f), CVector(-38.334f, -1032.459f, 33.679f),
		SCROLL_ENTERTAINMENT, 150, 255, 50, 0.11f);
	aScrollBars[9].Init(CVector(-36.959f, -1030.737f, 32.534f), CVector(-45.727f, -1028.053f, 33.679f),
		SCROLL_ENTERTAINMENT, 150, 255, 50, 0.11f);
	aScrollBars[10].Init(CVector(-45.375f, -1027.237f, 32.534f), CVector(-53.144f, -1024.754f, 33.679f),
		SCROLL_ENTERTAINMENT, 150, 255, 50, 0.11f);
	aScrollBars[11].Init(
		CVector(1208.2f, -63.321f, 19.6f), CVector(1213.222f, -70.217f, 21.057f), SCROLL_USED_CARS, 255, 128, 0, 0.3f);
}

void
CMovingThings::PossiblyAddThisEntity(CEntity *ent)
{
	if (ent->GetModelIndex() == gpModelIndices->MI_LIGHTBEAM)
		RegisterOne(ent, 1);
	else if (ent->GetModelIndex() == gpModelIndices->MI_AIRPORTRADAR)
		RegisterOne(ent, 2);
	else if (ent->GetModelIndex() == gpModelIndices->MI_MALLFAN ||
		ent->GetModelIndex() == gpModelIndices->MI_HOTELFAN_NIGHT ||
		ent->GetModelIndex() == gpModelIndices->MI_HOTELFAN_DAY ||
		ent->GetModelIndex() == gpModelIndices->MI_HOTROOMFAN)
		RegisterOne(ent, 3);
	else if (ent->GetModelIndex() == gpModelIndices->MI_BLIMP_NIGHT ||
		ent->GetModelIndex() == gpModelIndices->MI_BLIMP_DAY)
		RegisterOne(ent, 4);
}

void
CMovingThings::Shutdown()
{
	for (int32 i = 0; i < 12; i++)
		aScrollBars[i].SetVisibility(false);
}

void
CMovingThings::RegisterOne(CEntity *ent, uint16 type)
{
	if (Num < NUMMOVINGTHINGS) {
		aMovingThings[Num].m_pEntity = ent;
		aMovingThings[Num].m_nType = type;
		aMovingThings[Num].m_farAway = 0;
		aMovingThings[Num].m_vecPosn = ent->GetPosition();
		aMovingThings[Num].AddToList(&StartCloseList);
		Num++;
	} else
		debug("**************** NEED MORE SPACE FOR MOVING OBJECTS (FLUFF.H)\n");
}

void
CMovingThings::Update()
{
	CPlaneBanners::Update();
	CPlaneTrails::Update();

	int16 i;
	int32 block = (uint16)CTimer::GetFrameCounter() % 8; // frames to process all of them
	for (i = (block * NUMMOVINGTHINGS) / 8; i < ((block + 1) * NUMMOVINGTHINGS) / 8; i++)
		if (aMovingThings[i].m_farAway == 1)
			aMovingThings[i].Update();
	for (i = 0; i < Num; i++)
		if (aMovingThings[i].m_farAway == 0)
			aMovingThings[i].Update();

	for (int32 j = 0; j < 12; j++)
		if (aScrollBars[j].IsVisible() || (j + CTimer::GetFrameCounter()) % 8 == 0)
			aScrollBars[j].Update();
}

void
CMovingThings::Render()
{
	for (uint32 i = 0; i < 12; i++)
		if (aScrollBars[i].IsVisible())
			aScrollBars[i].Render();
	CPlaneTrails::Render();
	CPlaneBanners::Render();
	CCranes::RenderCables();
}

static float maxUpdateDists[5] = { 100.0f, 1500.0f, 400.0f, 100.0f, 2000.0f };

// name ours
//! MAYBE: a helper of ours, whether the original had one is not known
static inline bool
IsNear2D(const CMatrix &a, const CMatrix &b, float dist)
{
	return Abs(a.px - b.px) < dist && Abs(a.py - b.py) < dist;
}

void
CMovingThing::Update()
{
	float angle, c, s;

	switch (m_nType) {
	case 1: {
		angle = (CTimer::GetTimeInMilliseconds() % 0x4000) * (TWOPI / 0x4000);
		c = Cos(angle);
		s = Sin(angle);
		m_pEntity->rx = -s;
		m_pEntity->ry = c;
		m_pEntity->rz = 0.0f;
		m_pEntity->fx = 0.0f;
		m_pEntity->fy = 0.0f;
		m_pEntity->fz = 1.0f;
		m_pEntity->ux = c;
		m_pEntity->uy = s;
		m_pEntity->uz = 0.0f;
		if (CClock::ms_nGameClockHours > 19 || CClock::ms_nGameClockHours < 5) {
			if (IsNear2D(TheCamera, *m_pEntity, 600.0f)) {
				CVector delta = m_pEntity->GetPosition() - TheCamera.GetPosition();
				delta *= 1.0f / delta.Magnitude();
				float dot = DotProduct(delta, CVector(-s, c, 0.0f));
				if (dot < -0.92f) {
					CVector coors = m_pEntity->GetPosition() - 10.0f * delta;
					CCoronas::RegisterCorona(43, 128, 128, 100, 255, coors, 70.0f, 600.0f, CCoronas::TYPE_STAR,
						CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF,
						0.0f, false, 1.5f);
				}
			}
		}
		break;
	}
	case 2: {
		angle = (CTimer::GetTimeInMilliseconds() % 0x800) * (TWOPI / 0x800);
		c = Cos(angle);
		s = Sin(angle);
		m_pEntity->rx = c;
		m_pEntity->ry = s;
		m_pEntity->rz = 0.0f;
		m_pEntity->fx = -s;
		m_pEntity->fy = c;
		m_pEntity->fz = 0.0f;
		m_pEntity->ux = 0.0f;
		m_pEntity->uy = 0.0f;
		m_pEntity->uz = 1.0f;
		break;
	}
	case 3: {
		angle = (CTimer::GetTimeInMilliseconds() % 0x400) * (TWOPI / 0x400);
		c = Cos(angle);
		s = Sin(angle);
		m_pEntity->rx = c;
		m_pEntity->ry = s;
		m_pEntity->rz = 0.0f;
		m_pEntity->fx = -s;
		m_pEntity->fy = c;
		m_pEntity->fz = 0.0f;
		m_pEntity->ux = 0.0f;
		m_pEntity->uy = 0.0f;
		m_pEntity->uz = 1.0f;
		break;
	}
	case 4: {
		angle = (CTimer::GetTimeInMilliseconds() % 0x40000) * (TWOPI / 0x40000);
		c = Cos(angle);
		s = Sin(angle);
		m_pEntity->rx = -c;
		m_pEntity->ry = -s;
		m_pEntity->rz = 0.0f;
		m_pEntity->fx = s;
		m_pEntity->fy = -c;
		m_pEntity->fz = 0.0f;
		m_pEntity->ux = 0.0f;
		m_pEntity->uy = 0.0f;
		m_pEntity->uz = 1.0f;
		m_pEntity->px = 350.0f * c + -465.0f;
		m_pEntity->py = 350.0f * s + 1163.0f;
		m_pEntity->pz = 260.0f;
		break;
	}
	}

	m_pEntity->GetMatrix().UpdateRW();
	m_pEntity->UpdateRslNode();

	if (SQR(m_pEntity->GetPosition().x - TheCamera.GetPosition().x) +
			SQR(m_pEntity->GetPosition().y - TheCamera.GetPosition().y) <
		SQR(maxUpdateDists[m_nType])) {
		if (m_farAway == 1) {
			AddToList(&CMovingThings::StartCloseList);
			m_farAway = 0;
		}
	} else {
		if (m_farAway == 0) {
			RemoveFromList();
			m_farAway = 1;
		}
	}
}

void
CMovingThing::AddToList(CMovingThing *thing)
{
	m_pNext = thing->m_pNext;
	m_pPrev = thing;
	thing->m_pNext = this;
	m_pNext->m_pPrev = this;
}

void
CMovingThing::RemoveFromList()
{
	m_pNext->m_pPrev = m_pPrev;
	m_pPrev->m_pNext = m_pNext;
}

// writable arrays in .data, names ours
static char aMessage01[] = "SHARES DAV<15% JLI>18% MAM>32% STH<80%. . . "; // 387a98
static char aMessage02[] = "GANG WAR RAGES IN LIBERTY CITY . . . "; // 387ac8
static char aMessage03[] = "SHARES MJD>23% CJW<5% RAMMAN<7% HNTR>43% NJM>12% AAG>110%. . . "; // 387af0
static char aMessage04[] = "DRIVE SAFE . . . "; // 387b30
static char aMessage05[] = "VISIBILITY LOW ! "; // 387b48
static char aMessage06[] = "SNOW EXPECTED ! "; // 387b60
static char aMessage07[] = "ROAD DEATHS UP ! GOOD DRIVERS DRIVE NICE . . . "; // 387b78
static char aMessage08[] = "SPEEDING KILLS . . . SLOW DOWN . . . DELAYS EXPECTED. . . "; // 387ba8
static char aMessage09[] = "CONGESTION EASING . . . "; // 387be8
static char aMessage10[] = "CAUTION: CARJACKING CRIME WAVE HITS CITY . . . HAVE A NICE DAY . . . "; // 387c08
static char aMessage11[] =
	" THE TECHNICOLOR SPECTACULAR )JESUS, MARY AND JOSEPH!) IS A GODSEND! BEING SUNG ENTIRELY IN ARAMAIC, THE MUSICAL MAY BE DIFFICULT TO FOLLOW, BUT BOY THERE SURE ARE SOME SANDAL-TAPPING TUNES IN THERE ! "; // 387c50
static char aMessage12[] =
	" THE MUSICAL )WINGDING, SONS OF A BITCH TAKE FLIGHT) IS SLAYING THEM IN THEATERS ACROSS TOWN. CRITICS HAVE DESCRIBED IT AS )BLOWING THE COBWEBS OFF THE MUSICAL GENRE LIKE A DIVINE WIND) . . . IT)S AN EVENING OF MUSIC, DANCE, DEATH AND DESTRUCTION! INCLUDES THE HIT SONG )ALL YOUR BASE ARE BELONG TO USA). YOU ARE SURE TO LEAVE WITH A SMILE ON YOUR FAT FACE . . . "; // 387d20
static char aMessage13[] =
	" THE UNMISSABLE )GTA3, THE MUSICAL) IS STILL RUNNING IN LIBERTY CITY THEATERS AFTER 250 WEEKS . . . CONTROVERSY HAS PLAGUED THE PRODUCTION AFTER PRESSURE GROUPS URGED CONCERN OVER A POSSIBLE CAUSAL LINK BETWEEN THE PLAY AND THE END OF THE WORLD . . . "; // 387e90
static char aMessage14[] =
	" THE OPERA IS MAKING A COMEBACK IN LIBERTY CITY AS PLANS ARE UNDERWAY TO STAGE MALBOLOKOV\222S )THE PEARLFISHER)S NECKLACE) . . .A TALE ABOUT A BOY, WHO IS REALLY A GIRL, THAT DANCES FOR A SUPPER OF PHEASANTS, THAT ARE REALLY HER BROTHER)S SHOES. ART CRITIC MORGAN MERRIWEATHER DESCRIBES IT AS )A DELIGHT . . . BOMBASTIC OCCLUSIONS ASIDE, IT)S AN INDULGENCE OF DIZZYING WONDERMENT) . . . L.C.TONIGHT SAYS, )SHE)S A HOTTIE!) "; // 387f90
static char aMessage15[] =
	" NOW PLAYING )HEAVY WEAPONS) BUFF T AND SUCK WILD REUNITE IN THE SEQUEL TO )WEAPONS OF ASS DISTRACTION). THE CHIPS ARE DOWN AND SO ARE THE IQ)S IN THIS SUMMER)S MONSTER BLOCKBUSTER. . . THE PRESIDENT)S ASS IS ON THE LINE. HE NEEDS A PLAN TO STOP FREEDOM BEING STOLEN BY THE BAD GUYS. STEP UP BUFF AND SUCK! IT)S TIME TO UNLEASH THE HEAVY WEAPONS AND )SUCK IT TO )EM!)"; // 388138
static char aMessage16[] =
	" COMING SOON . . . A SPECIAL PREVIEW NIGHT OF )FUBAR). AN EPIC URBAN BIOPIC ABOUT LIFE IN THE GHETTO WHEN YOU)RE A MILLIONAIRE GANGSTA RAPPER JUST TRYING TO GET BY AND KEEP IT REAL . . . STARS DB-P, FAITH W, AND BLACK LIGHTMAN . . . SEATS STILL AVAILABLE . . . "; // 3882a8
static char aMessage17[] =
	" STILL SHOWING: )BAD MAN RETURNS - THIS TIME IT)S POOR) . . . THE CHILDHOOD PSYCHOLOGICAL SCARS OF POTTY TRAINING TURNED MILLIONAIRE PLAYBOY BRUTE LAME INTO )BAD MAN), THE CRAP CRUSADER. CLOAKED IN DARKNESS, HE TRACKS DOWN ALL GRIME IN THE CITY! . . . IF YOU DON)T FLUSH, HE)LL FLUSH YOU! "; // 3883b0
static char aMessage18[] =
	" THIS WEEKEND)S MUST SEE MOVIE IS )LET)S MAKE FORMULA). THE HUGELY SUCCESSFUL COMEDY, ROMANCE, BUDDY-BUDDY, ACTION MOVIE SERIES CONTINUES WITH THE LATEST INSTALLMENT - )HONEY, I SHRUNK MY SKIDS). . . AND CATCH THIS ONE IF YOU CAN, )THE COMMON COLD). . . "; // 3884d8
static char aMessage19[] = "WELCOME TO LIBERTY CITY . . . FREEDOM\222S CRADLE AND GRAVE"; // 3885d8
static char aMessage20[] = "PLEASE HAVE YOUR PASSPORT READY . . . "; // 388618
static char aMessage21[] =
	"PLACE BRASS-KNUCKLES, FIREARMS, CHANGE AND OTHER METAL OBJECTS ON THE TRAY PLEASE . . . "; // 388640
static char aMessage22[] = "WELCOME TO FRANCIS INTERNATIONAL AIRPORT . . . "; // 3886a0
static char aMessage23[] = "PLEASE DO NOT LEAVE LUGGAGE UNATTENDED . . . "; // 3886d0
static char aMessage24[] = "FOLLOW 1 FOR LONG AND SHORT TERM PARKING "; // 388700
static char aMessage25[] = ")GRAND THEFT PORTO) OUT NOW . . . "; // 3888c0
static char aMessage26[] = "OUR STUFF IS CHEAPER THAN CHEAP . . . "; // 3888e8
static char aMessage27[] = "BUY 12 DVDS GET 1 VIDEO CASSETTE FREE . . . "; // 388910
static char aMessage28[] =
	"WE)RE CLOSING DOWN AGAIN! . . . YES! WE DID SO MUCH TRADE AT OUR LAST CLOSING DOWN SALE THAT WE)VE MANAGED TO STAY IN BUSINESS LONG ENOUGH TO HAVE ANOTHER ONE . . . "; // 388940
static char aMessage29[] = "SPECIAL OFFERS . . . SPECIAL OFFERS . . . SPECIAL OFFERS . . . "; // 3889e8
static char aMessage30[] = "APPLY FOR A STORE CARD AND GET 0% OFF YOUR FIRST PURCHASE . . . "; // 388a28
static char aMessage31[] =
	"RELEASED THIS WEEK: )NEW SKIDS ON THE POT) GREATEST HITS CD,)NUKED IDS): INCLUDES THEIR BIG CHART HITS )PUPPY PHAT LUVA) AND )BANGING STUFF) . . . "; // 388a70
static char aMessage32[] =
	"CHECK IN-STORE FOR THE PRODUCERS CUT DVD RELEASE OF THE CLASSIC SCIFI MOVIE )TOTAL REHAB) STARRING ARNOLD STEELONE. IT)S NOT VERY GOOD BUT IT CAME OUT ON TIME . . . "; // 388b08
static char aMessage33[] = "COME AND TAKE ONE OF OUR CARS FOR A SPIN TODAY. . .   "; // 388bb0
static char aMessage34[] = "CAPITAL AUTO SALES: STEERING WHEEL-Y GOOD DEALS YOUR WAY     "; // 388be8
static char aMessage35[] = "FINANCE ARRANGED AT 2000% APR. . . THAT)S A GREAT DEAL. . .  "; // 388c28
static char aMessage36[] = "WANT A TEST DRIVE? OUR SALESMEN ARE SURE TO TAKE YOU FOR A RIDE. . .  "; // 388c68
static char aMessage37[] =
	"OUR DEALS ARE SUCH A STEAL WE CAN)T KEEP PEOPLE OUT OF THE SHOWROOM. . . GRAB OUR CARS WHILE YOU CAN. . .   "; // 388cb0
static char aMessage38[] = "CAPITAL AUTO SALES: THE ONLY DEALER WITH THE INSIDE DOPE ON POTTY PRICES. . .   "; // 388d20
static char aMessage39[] = "PORTLAND)S NUMBER ONE DEALERSHIP. . .   "; // 388d78
static char aMessage40[] =
	"CAPITAL AUTO SALES FOR SHATTERING BREAKTHROUGH DEALS AND EASY AVAILABILITY. . .   "; // 388da8
static char aMessage41[] = "SALES PERSON REQUIRED. . . MUST HAVE GREAT TEETH. . . APPLY WITHIN. . .  "; // 388e00
static char aMessage42[] =
	"DON)T BE DRIVEN TO RUIN BY OTHER DEALERS. . .  BUY FROM US AND DRIVE YOURSELF. . .  "; // 388e50
static char aMessage43[] = "WWW.ROCKSTARGAMES.COM    "; // 388ea8
static char aMessage44[] = "WWW.GRANDTHEFTAUTO3.COM    "; // 388ec8
static char aMessage45[] = "WWW.ROCKSTARGAMES.COM    "; // 388ee8
static char aMessage46[] = "WWW.ROCKSTARLEEDS.COM    "; // 388f08
static char aMessage47[] = "WWW.ROCKSTARLEEDS.COM    "; // 388f28
static char aMessage48[] = "WWW.ROCKSTARLEEDS.COM    "; // 388f48
static char aTunnel1[] = "FIRST PHASE LIBERTY TUNNEL ABOUT TO BE COMPLETED . . .   ";
static char aTunnel2[] = "FIRST PHASE LIBERTY TUNNEL HAS BEEN COMPLETED . . .   ";
static char aTunnel3[] = "LIBERTY TUNNEL HAS BEEN OPENED TO ALL TRAFFIC . . .   ";
static char aBridge1[] = "THE GRAND OPENING OF CALLAHAN BRIDGE IS ONLY DAYS AWAY. . . ";
static char aBridge2[] = "LONG DELAYS BEHIND US AS CALLAHAN BRIDGE IS NEARLY COMPLETED . . . ";
static char aBridge3[] = "WORK SHY STRIKERS RETURN TO THEIR JOBS . . . STAUNTON LIFT BRIDGE IS OPERATIONAL AGAIN ";

const char *
FindTunnelMessage()
{
	if (CStats::CommercialPassed)
		return aTunnel3;
	if (CStats::IndustrialPassed)
		return aTunnel2;
	return aTunnel1;
}

const char *
FindBridgeMessage()
{
	if (CStats::CommercialPassed)
		return aBridge3;
	if (CStats::IndustrialPassed)
		return aBridge2;
	return aBridge1;
}

char String_Time[] = "THE TIME IS 12:34    ";
const char *
FindTimeMessage()
{
	String_Time[12] = '0' + CClock::GetHours() / 10;
	String_Time[13] = '0' + CClock::GetHours() % 10;
	String_Time[15] = '0' + CClock::GetMinutes() / 10;
	String_Time[16] = '0' + CClock::GetMinutes() % 10;
	return String_Time;
}

static char EmptyMessage[] = ". ";

void
CScrollBar::Init(CVector pos1, CVector pos2, uint8 type, uint8 red, uint8 green, uint8 blue, float scale)
{
	for (int32 i = 0; i < 40; i++)
		m_MessageBar[i] = 0;
	m_pMessage = EmptyMessage;
	m_MessageCurrentChar = 0;
	m_MessageLength = strlen(m_pMessage);
	m_Counter = 0;
	m_bVisible = false;
	m_Position = pos1;
	m_Type = type;
	m_Size.x = (pos2.x - pos1.x) * 0.025f;
	m_Size.y = (pos2.y - pos1.y) * 0.025f;
	m_Size.z = (pos2.z - pos1.z) * 0.2f;
	m_uRed = red;
	m_uGreen = green;
	m_uBlue = blue;
	m_fScale = scale * 2.0f;
}

void
CScrollBar::Update()
{
	float distance =
		Sqrt(SQR(TheCamera.GetPosition().x - m_Position.x) + SQR(TheCamera.GetPosition().y - m_Position.y));
	if (distance > 100.0f) {
		m_bVisible = false;
		return;
	}
	m_bVisible = true;
	if (distance < 75.0f)
		m_fIntensity = 1.0f;
	else
		m_fIntensity = 1.0f - (distance - 75.0f) * 0.04f;

	uint32 counter = ++m_Counter % 8;
	if (counter == 0 && ++m_MessageCurrentChar >= m_MessageLength) {
		// the message is through: take another one
		const char *previousMessage = m_pMessage;
		switch (m_Type) {
		case SCROLL_BUSINESS:
			while (previousMessage == m_pMessage) {
				switch (CGeneral::GetRandomNumber() % 7) {
				case 0: m_pMessage = aMessage01; break;
				case 1: m_pMessage = aMessage02; break;
				case 2: m_pMessage = aMessage03; break;
				case 3: m_pMessage = FindTunnelMessage(); break;
				case 4: m_pMessage = FindBridgeMessage(); break;
				case 5: m_pMessage = FindTimeMessage(); break;
				case 6:
					if (CMenuManager::m_PrefsLanguage == 1 || CMenuManager::m_PrefsLanguage == 2)
						m_pMessage = FindTimeMessage();
					else
						m_pMessage = aMessage44;
					break;
				}
			}
			break;
		case SCROLL_TRAFFIC:
			while (previousMessage == m_pMessage) {
				switch (CGeneral::GetRandomNumber() % 8) {
				case 0: m_pMessage = aMessage04; break;
				case 1: m_pMessage = aMessage07; break;
				case 2: m_pMessage = aMessage08; break;
				case 3: m_pMessage = aMessage09; break;
				case 4:
					if (CWeather::Foggyness > 0.5f)
						m_pMessage = aMessage05;
					else if (CWeather::WetRoads > 0.5f)
						m_pMessage = aMessage06;
					else
						m_pMessage = aMessage10;
					break;
				case 5: m_pMessage = FindTunnelMessage(); break;
				case 6: m_pMessage = FindBridgeMessage(); break;
				case 7: m_pMessage = FindTimeMessage(); break;
				}
			}
			//! @bug no break: the next loop is reached, but it has nothing left to do
		case SCROLL_ENTERTAINMENT:
			while (previousMessage == m_pMessage) {
				switch (CGeneral::GetRandomNumber() % 12) {
				case 0: m_pMessage = aMessage11; break;
				case 1: m_pMessage = aMessage12; break;
				case 2: m_pMessage = aMessage13; break;
				case 3: m_pMessage = aMessage14; break;
				case 4: m_pMessage = aMessage15; break;
				case 5: m_pMessage = aMessage16; break;
				case 6: m_pMessage = aMessage17; break;
				case 7: m_pMessage = aMessage18; break;
				case 8: m_pMessage = FindTunnelMessage(); break;
				case 9: m_pMessage = FindBridgeMessage(); break;
				case 10: m_pMessage = FindTimeMessage(); break;
				case 11: m_pMessage = aMessage45; break;
				}
			}
			break;
		case SCROLL_AIRPORT_DOORS:
			while (previousMessage == m_pMessage) {
				switch (CGeneral::GetRandomNumber() % 5) {
				case 0: m_pMessage = aMessage19; break;
				case 1: m_pMessage = aMessage20; break;
				case 2: m_pMessage = aMessage21; break;
				case 3: m_pMessage = FindTimeMessage(); break;
				case 4: m_pMessage = aMessage48; break;
				}
			}
			break;
		case SCROLL_AIRPORT_FRONT:
			while (previousMessage == m_pMessage) {
				switch (CGeneral::GetRandomNumber() % 4) {
				case 0: m_pMessage = aMessage22; break;
				case 1: m_pMessage = aMessage23; break;
				case 2: m_pMessage = aMessage24; break;
				case 3: m_pMessage = FindTimeMessage(); break;
				}
			}
			break;
		case SCROLL_STORE:
			while (previousMessage == m_pMessage) {
				switch (CGeneral::GetRandomNumber() % 11) {
				case 0: m_pMessage = aMessage43; break;
				case 1: m_pMessage = aMessage25; break;
				case 2: m_pMessage = aMessage26; break;
				case 3: m_pMessage = aMessage27; break;
				case 4: m_pMessage = aMessage28; break;
				case 5: m_pMessage = aMessage29; break;
				case 6: m_pMessage = aMessage30; break;
				case 7: m_pMessage = aMessage31; break;
				case 8: m_pMessage = aMessage32; break;
				case 9: m_pMessage = FindTimeMessage(); break;
				case 10: m_pMessage = aMessage47; break;
				}
			}
			break;
		case SCROLL_USED_CARS:
			while (previousMessage == m_pMessage) {
				switch (CGeneral::GetRandomNumber() % 12) {
				case 0: m_pMessage = aMessage33; break;
				case 1: m_pMessage = aMessage34; break;
				case 2: m_pMessage = aMessage35; break;
				case 3: m_pMessage = aMessage36; break;
				case 4: m_pMessage = aMessage37; break;
				case 5: m_pMessage = aMessage38; break;
				case 6: m_pMessage = aMessage39; break;
				case 7: m_pMessage = aMessage40; break;
				case 8: m_pMessage = aMessage41; break;
				case 9:
					if (CMenuManager::m_PrefsLanguage == 1 || CMenuManager::m_PrefsLanguage == 2)
						m_pMessage = aMessage33;
					else
						m_pMessage = aMessage42;
					break;
				case 10: m_pMessage = FindTimeMessage(); break;
				case 11: m_pMessage = aMessage46; break;
				}
			}
			break;
		}
		m_MessageLength = strlen(m_pMessage);
		m_MessageCurrentChar = 0;
	}

	for (int32 i = 0; i < 39; i++)
		m_MessageBar[i] = m_MessageBar[i + 1];
	m_MessageBar[39] = counter < 5
		? ScrollCharSet
			  [((PC_ONLY(m_pMessage[m_MessageCurrentChar] == '\222' ? ')' :) m_pMessage[m_MessageCurrentChar]) - ' ') *
					  5 +
				  counter]
		: 0;
}

void
CScrollBar::Render()
{
	CVector centre = m_Position;
	centre.x += m_Size.x * 20.0f;
	centre.y += m_Size.y * 20.0f;
	centre.z += m_Size.z * 2.5f; // not used below
	if (!TheCamera.IsSphereVisible(m_Position, (Abs(m_Size.x) + Abs(m_Size.y)) * 20.0f * 2.0f))
		return;

	CSprite::InitSpriteBuffer();
	uint8 r = m_uRed * m_fIntensity;
	uint8 g = m_uGreen * m_fIntensity;
	uint8 b = m_uBlue * m_fIntensity;
	uint8 halfR = r / 2;
	uint8 halfG = g / 2;
	uint8 halfB = b / 2;
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDONE);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
	RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERLINEAR);
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpCoronaTexture[0]));
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)true);

	// two columns and rows of the size of a dot, every second one is drawn
	for (int32 i = 1; i < 40; i++) {
		for (int32 j = 0; j < 5; j++) {
			if (((i + j * 5) & 0x1F) == 0)
				continue;
			//! @bug y is not halved (102828, no multiplication before 10283c), signs along y are twice as wide
			CVector coors = m_Position + CVector(i * m_Size.x * 0.5f, i * m_Size.y, j * m_Size.z * 0.5f);
			CVector screen;
			if (m_MessageBar[i] & (1 << j)) {
				float w, h;
				if (CSprite::CalcScreenCoors(coors, &screen, &w, &h, true))
					CSprite::RenderBufferedOneXLUSprite(
						screen.x, screen.y, screen.z, w * m_fScale, h * m_fScale, r, g, b, 255, 1.0f / screen.z, 255);
			} else if (m_MessageBar[i - 1] & (1 << j)) {
				float w, h;
				if (CSprite::CalcScreenCoors(coors, &screen, &w, &h, true))
					CSprite::RenderBufferedOneXLUSprite(screen.x, screen.y, screen.z, w * m_fScale * 0.8f,
						h * m_fScale * 0.8f, halfR, halfG, halfB, 255, 1.0f / screen.z, 255);
			}
		}
	}
	CSprite::FlushSpriteBuffer();
}

void
CScriptPaths::Init()
{
	for (int32 i = 0; i < 3; i++)
		aArray[i].Clear();
}

void
CScriptPaths::Update()
{
	for (int32 i = 0; i < 3; i++)
		aArray[i].Update();
}

void
CScriptPath::Clear()
{
	if (m_pNode)
		delete[] m_pNode;
	m_pNode = nil;
	m_numNodes = 0;
	for (int32 i = 0; i < 6; i++)
		m_pObjects[i] = nil;
	m_state = SCRIPT_PATH_DISABLED;
}

// The nodes are not loaded here: LCS builds the file name and does nothing with it
void
CScriptPath::InitialiseOne(int32 numNodes, float length)
{
	char dest[32];
	sprintf(dest, "data\\paths\\spath%d.dat", numNodes);
	m_fSpeed = 1.0f;
	m_fPosition = 0.0f;
	m_fObjectLength = length;
	m_state = SCRIPT_PATH_INITIALIZED;
}

void
CScriptPath::SetObjectToControl(CObject *pObj)
{
	int32 i = 0;
	while (i < 6 && m_pObjects[i])
		i++;
	m_pObjects[i] = pObj;
	pObj->RegisterReference((CEntity **)&m_pObjects[i]);
	pObj->m_phy_flagA08 = false;
	m_state = SCRIPT_PATH_ACTIVE;
}

void
CScriptPath::Update()
{
	if (m_state != SCRIPT_PATH_ACTIVE)
		return;

	m_fPosition += CTimer::GetTimeStep() * m_fSpeed / 50.0f;
	m_fPosition = MaxOp(MinOp(m_fPosition, m_fTotalLength), 0.0f);

	if (m_pObjects[0] || m_pObjects[1] || m_pObjects[2] || m_pObjects[3] || m_pObjects[4] || m_pObjects[5]) {
		CVector pos1, pos2;
		FindCoorsFromDistanceOnPath(MaxOp(m_fPosition - m_fObjectLength / 2.0f, 0.0f), &pos1.x, &pos1.y, &pos1.z);
		FindCoorsFromDistanceOnPath(
			MinOp(m_fPosition + m_fObjectLength / 2.0f, m_fTotalLength), &pos2.x, &pos2.y, &pos2.z);

		CVector newUp, newForward, newRight;
		newForward = pos2 - pos1;
		newForward.Normalise();
		newUp = CVector(0.0f, 0.0f, 1.0f);
		newRight = CrossProduct(newForward, newUp);
		newRight.Normalise();
		newUp = CrossProduct(newRight, newForward);

		for (int32 i = 0; i < 6; i++) {
			if (m_pObjects[i]) {
				CMatrix prevMat(*m_pObjects[i]);
				CVector newMoveSpeed, newTurnSpeed, prevPosition;
				prevPosition = m_pObjects[i]->GetPosition();

				m_pObjects[i]->SetPosition((pos1 + pos2) * 0.5f);
				m_pObjects[i]->rx = newRight.x;
				m_pObjects[i]->ry = newRight.y;
				m_pObjects[i]->rz = newRight.z;
				m_pObjects[i]->ux = newUp.x;
				m_pObjects[i]->uy = newUp.y;
				m_pObjects[i]->uz = newUp.z;
				m_pObjects[i]->fx = newForward.x;
				m_pObjects[i]->fy = newForward.y;
				m_pObjects[i]->fz = newForward.z;
				m_pObjects[i]->UpdateRW();
				m_pObjects[i]->UpdateRslNode();

				if (m_pObjects[i]->bIsBIGBuilding == 0 && prevPosition != m_pObjects[i]->GetPosition())
					m_pObjects[i]->RemoveAndAdd();

				m_pObjects[i]->UpdateRW();
				m_pObjects[i]->UpdateRslNode();

				newMoveSpeed = CVector(
					m_pObjects[i]->px - prevMat.px, m_pObjects[i]->py - prevMat.py, m_pObjects[i]->pz - prevMat.pz);
				newMoveSpeed *= 1.0f / CTimer::GetTimeStep();
				m_pObjects[i]->m_vecMoveSpeed = newMoveSpeed;

				float heading = Atan2(-m_pObjects[i]->GetForward().x, m_pObjects[i]->GetForward().y);
				float deltaAngle =
					CGeneral::LimitRadianAngle(heading - Atan2(-prevMat.GetForward().x, prevMat.GetForward().y));
				float turnSpeed = deltaAngle / CTimer::GetTimeStep();

				newTurnSpeed.x = 0.0f;
				newTurnSpeed.y = 0.0f;
				newTurnSpeed.z = turnSpeed;
				m_pObjects[i]->m_vecTurnSpeed = newTurnSpeed;
				m_pObjects[i]->m_vecMoveFriction = CVector(0.0f, 0.0f, 0.0f);
				m_pObjects[i]->m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
			}
		}
	}
}

void
CScriptPath::FindCoorsFromDistanceOnPath(float t, float *pX, float *pY, float *pZ)
{
	int32 i = 0;
	while (m_pNode[i + 1].t < t) {
		i++;
		if (i == m_numNodes - 1) {
			// do not go beyond the last node
			*pX = m_pNode[m_numNodes - 1].x;
			*pY = m_pNode[m_numNodes - 1].y;
			*pZ = m_pNode[m_numNodes - 1].z;
			return;
		}
	}
	float f = (t - m_pNode[i].t) / (m_pNode[i + 1].t - m_pNode[i].t);
	*pX = f * m_pNode[i + 1].x + (1.0f - f) * m_pNode[i].x;
	*pY = f * m_pNode[i + 1].y + (1.0f - f) * m_pNode[i].y;
	*pZ = f * m_pNode[i + 1].z + (1.0f - f) * m_pNode[i].z;
}

uint16 TrailIndices[32] = { 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13, 14,
	14, 15, 15, 16 };

void
CPlaneTrail::Init()
{
	for (int32 i = 0; i < 16; i++)
		m_time[i] = 0;
}

void
CPlaneTrail::Render(float visibility)
{
	int32 numVerts = 0;
	if (!TheCamera.IsSphereVisible(m_pos[0], 1000.0f))
		return;
	int32 alpha = visibility * 110.0f;
	if (alpha == 0)
		return;

	for (int32 i = 0; i < 16; i++) {
		uint32 time = CTimer::GetTimeInMilliseconds() - m_time[i];
		if (time > 30000)
			m_time[i] = 0;
		if (m_time[i] != 0) {
			float fade = Min(1.0f, (30000.0f - time) / 10000.0f);
			TempVertexBuffer[numVerts].SetRGBA(
				GS_COLOUR(255), GS_COLOUR(255), GS_COLOUR(255), GS_COLOUR((int32)(alpha * fade)));
			TempVertexBuffer[numVerts].SetPos(m_pos[i].x, m_pos[i].y, m_pos[i].z);
			numVerts++;
		}
	}
	if (numVerts > 1) {
		RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
		RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
		RslRenderStateSet(rslRENDERSTATETEXTURERASTER, nil);
		REPLAY(ReplayKey((uintptr)this);)
		if (Draw3DBegin(TempVertexBuffer, numVerts, nil, 0x18)) {
			Draw3DIndexedPrimitive(2, TrailIndices, (numVerts - 1) * 2);
			Draw3DEnd();
		}
		REPLAY(ReplayKey(0);)
	}
}

void
CPlaneTrail::RegisterPoint(CVector pos)
{
	bool newPoint = false;
	if (m_time[0] != 0 && CTimer::GetTimeInMilliseconds() - m_time[0] > 2000) {
		newPoint = true;
		for (int32 i = 15; i > 0; i--) {
			m_pos[i] = m_pos[i - 1];
			m_time[i] = m_time[i - 1];
		}
	}
	m_pos[0] = pos;
	if (newPoint || m_time[0] == 0)
		m_time[0] = CTimer::GetTimeInMilliseconds();
}

void
CPlaneTrails::Init()
{
	for (int32 i = 0; i < 6; i++)
		aArray[i].Init();
}

void
CPlaneTrails::Render()
{
	float visibility = Min(1.0f - CWeather::CloudCoverage, 1.0f - CWeather::Foggyness);
	visibility = Min(visibility, 1.0f - CWeather::Rain);
	visibility = MinF(
		Max(Max(pTimeCycle->m_nCurrentSkyTopRed, pTimeCycle->m_nCurrentSkyTopGreen), pTimeCycle->m_nCurrentSkyTopBlue) /
			256.0f,
		visibility);
	if (visibility > 0.0001f)
		for (int32 i = 0; i < 6; i++)
			aArray[i].Render(visibility);
}

void
CPlaneTrails::RegisterPoint(CVector pos, uint32 id)
{
	aArray[id].RegisterPoint(pos);
}

void
CPlaneTrails::Update()
{
	CVector planePos;

	planePos = CVector(Sin((CTimer::GetTimeInMilliseconds() % 0x20000) * (TWOPI / 0x20000)) * 1590.0f,
		Cos((CTimer::GetTimeInMilliseconds() % 0x20000) * (TWOPI / 0x20000)) * 1200.0f, 550.0f);
	aArray[3].RegisterPoint(planePos);
	if (CClock::ms_nGameClockHours > 22 || CClock::ms_nGameClockHours < 7) {
		if (CTimer::GetTimeInMilliseconds() & 0x200)
			CCoronas::RegisterCorona(101, 255, 0, 0, 255, planePos, 5.0f, 2000.0f, CCoronas::TYPE_NORMAL,
				CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f,
				false, 1.5f);
		else
			CCoronas::UpdateCoronaCoors(101, planePos, 2000.0f, 0.0f);
	}

	planePos = CVector(Sin((CTimer::GetTimeInMilliseconds() % 0x20000) * (TWOPI / 0x20000)) * 1000.0f,
		Cos((CTimer::GetTimeInMilliseconds() % 0x20000) * (TWOPI / 0x20000)) * -1600.0f, 500.0f);
	aArray[4].RegisterPoint(planePos);
	if (CClock::ms_nGameClockHours > 21 || CClock::ms_nGameClockHours < 7) {
		if ((CTimer::GetTimeInMilliseconds() + 350) & 0x200)
			CCoronas::RegisterCorona(102, 255, 255, 128, 255, planePos, 5.0f, 2000.0f, CCoronas::TYPE_NORMAL,
				CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f,
				false, 1.5f);
		else
			CCoronas::UpdateCoronaCoors(102, planePos, 2000.0f, 0.0f);
	}

	planePos = CVector(Cos((CTimer::GetTimeInMilliseconds() % 0x20000) * (TWOPI / 0x20000)) * 1100.0f,
		Sin((CTimer::GetTimeInMilliseconds() % 0x20000) * (TWOPI / 0x20000)) * 700.0f, 600.0f);
	aArray[5].RegisterPoint(planePos);
	if (CClock::ms_nGameClockHours > 20 || CClock::ms_nGameClockHours < 6) {
		if ((CTimer::GetTimeInMilliseconds() + 200) & 0x200)
			CCoronas::RegisterCorona(103, 255, 255, 255, 255, planePos, 5.0f, 2000.0f, CCoronas::TYPE_NORMAL,
				CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f,
				false, 1.5f);
		else
			CCoronas::UpdateCoronaCoors(103, planePos, 2000.0f, 0.0f);
	}
}

void
CPlaneBanner::Init()
{
	for (int32 i = 0; i < 8; i++)
		m_pos[i] = CVector(i, 0.0f, -60.0f);
}

void
CPlaneBanner::Render()
{
	if (m_pos[0].z > -50.0f) {
		float camDist = (TheCamera.GetPosition() - m_pos[0]).Magnitude();
		if (TheCamera.IsSphereVisible(m_pos[4], 32.0f) && camDist < 300.0f) {
			TempBufferIndicesStored = 0;
			TempBufferVerticesStored = 0;
			uint8 alpha;
			if (camDist < 250.0f)
				alpha = 160;
			else
				alpha = (300.0f - camDist) / (300.0f - 250.0f) * 160.0f;

			TempVertexBuffer[TempBufferVerticesStored + 0].SetRGBA(
				GS_COLOUR(255), GS_COLOUR(255), GS_COLOUR(255), GS_COLOUR(alpha));
			TempVertexBuffer[TempBufferVerticesStored + 0].SetPos(m_pos[2].x, m_pos[2].y, m_pos[2].z);
			TempVertexBuffer[TempBufferVerticesStored + 1].SetRGBA(
				GS_COLOUR(255), GS_COLOUR(255), GS_COLOUR(255), GS_COLOUR(alpha));
			TempVertexBuffer[TempBufferVerticesStored + 1].SetPos(m_pos[2].x, m_pos[2].y, m_pos[2].z - 4.0f);
			TempVertexBuffer[TempBufferVerticesStored + 0].SetU(0.0f);
			TempVertexBuffer[TempBufferVerticesStored + 0].SetV(0.0f);
			TempVertexBuffer[TempBufferVerticesStored + 1].SetU(0.0f);
			TempVertexBuffer[TempBufferVerticesStored + 1].SetV(1.0f);
			TempBufferVerticesStored += 2;
			for (int32 i = 2; i < 8; i++) {
				TempBufferRenderIndexList[TempBufferIndicesStored + 0] = TempBufferVerticesStored - 2;
				TempBufferRenderIndexList[TempBufferIndicesStored + 1] = TempBufferVerticesStored - 1;
				TempBufferRenderIndexList[TempBufferIndicesStored + 2] = TempBufferVerticesStored + 1;
				TempBufferRenderIndexList[TempBufferIndicesStored + 3] = TempBufferVerticesStored - 2;
				TempBufferRenderIndexList[TempBufferIndicesStored + 4] = TempBufferVerticesStored + 1;
				TempBufferRenderIndexList[TempBufferIndicesStored + 5] = TempBufferVerticesStored;
				TempVertexBuffer[TempBufferVerticesStored + 0].SetRGBA(
					GS_COLOUR(255), GS_COLOUR(255), GS_COLOUR(255), GS_COLOUR(alpha));
				TempVertexBuffer[TempBufferVerticesStored + 0].SetPos(m_pos[i].x, m_pos[i].y, m_pos[i].z);
				TempVertexBuffer[TempBufferVerticesStored + 1].SetRGBA(
					GS_COLOUR(255), GS_COLOUR(255), GS_COLOUR(255), GS_COLOUR(alpha));
				TempVertexBuffer[TempBufferVerticesStored + 1].SetPos(m_pos[i].x, m_pos[i].y, m_pos[i].z - 4.0f);
				TempVertexBuffer[TempBufferVerticesStored + 0].SetU((i - 2.0f) / 5.0f);
				TempVertexBuffer[TempBufferVerticesStored + 0].SetV(0.0f);
				TempVertexBuffer[TempBufferVerticesStored + 1].SetU((i - 2.0f) / 5.0f);
				TempVertexBuffer[TempBufferVerticesStored + 1].SetV(1.0f);
				TempBufferIndicesStored += 6;
				TempBufferVerticesStored += 2;
			}
			RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
			RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)true);
			RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)true);
			RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
			RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
			RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
			RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpRubbishTexture[2]));
			if (Draw3DBegin(TempVertexBuffer, TempBufferVerticesStored, nil, 1)) {
				Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, TempBufferRenderIndexList, TempBufferIndicesStored);
				Draw3DEnd();
			}
			RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
			RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)false);
			RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)false);
			RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)false);
			TempBufferIndicesStored = 0;
			TempBufferVerticesStored = 0;
		}
	}
}

void
CPlaneBanner::Update()
{
	if (m_pos[0].z > -50.0f) {
		m_pos[0].z = Max(m_pos[0].z - CTimer::GetTimeStep() * 0.05f, -100.0f);
		for (int32 i = 1; i < 8; i++) {
			CVector dist;
			dist = m_pos[i] - m_pos[i - 1];
			float len = dist.Magnitude();
			if (len > 8.0f)
				m_pos[i] = m_pos[i - 1] + 8.0f / len * dist;
		}
	}
}

void
CPlaneBanner::RegisterPoint(CVector pos)
{
	m_pos[0] = pos;
}

void
CPlaneBanners::Init()
{
	for (int32 i = 0; i < 5; i++)
		aArray[i].Init();
}

void
CPlaneBanners::Render()
{
	for (int32 i = 0; i < 5; i++)
		aArray[i].Render();
}

void
CPlaneBanners::Update()
{
	for (int32 i = 0; i < 5; i++)
		aArray[i].Update();
}

void
CPlaneBanners::RegisterPoint(CVector pos, uint32 id)
{
	aArray[id].RegisterPoint(pos);
}
