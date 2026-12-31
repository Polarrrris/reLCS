// The dump of GIF data of Sony's DMA debugger (0x1415E0-0x143F34): writes a register of the GS with all its fields to
// the text of a line. It belongs to skel/ps2/DmaCheck.c and renderer/DebugText.c; nothing in the released game
// calls it. The name disassembleRegister is in the program, the others are ours
#include "sonydebug.h"

#define GREEN(text) ESC "[32m" text ESC "[0m"
#define PURPLE(text) ESC "[35m" text ESC "[0m"
#define CYAN(text) ESC "[36m" text ESC "[0m"
#define WHITE(text) ESC "[37m" text ESC "[0m"
#define ALARM(text) ESC "[41m" ESC "[30m" ESC "[5m" text ESC "[0m"

// ways to write a field, its name comes first
#define TEXT_FIELD WHITE("%s") "=" GREEN("%s")
#define NUMBER_FIELD WHITE("%s") "=" GREEN("%d")
#define NUMBER_TEXT_FIELD WHITE("%s") "=" GREEN("%d") "(" CYAN("%s") ")"
#define HEX_FIELD WHITE("%s") "=" GREEN("0x%x")
#define HEX_TEXT_FIELD WHITE("%s") "=" GREEN("0x%x") "(" CYAN("%s") ")"
#define HEX2_FIELD WHITE("%s") "=" GREEN("0x%02x")
#define HEX2_TEXT_FIELD WHITE("%s") "=" GREEN("0x%02x") "(" CYAN("%s") ")"
#define HEX4_FIELD WHITE("%s") "=" GREEN("0x%04x")
#define HEX8_FIELD WHITE("%s") "=" GREEN("0x%08x")
#define CBP_FIELD WHITE("%s") "=" GREEN("0x%04x") " [CBP*64=" GREEN("0x%06x") "]"
#define CSM_FIELD "%s=" GREEN("CSM%d")
#define CSA_FIELD WHITE("%s") "=" GREEN("0x%02x") " [CSA*16=" GREEN("0x%04x") "]"

enum { NUM_GS_REGISTERS = 72, MAX_GS_FIELDS = 12, FIELD_NAME_LENGTH = 96 };

typedef struct {
	const char *m_name;
	const char *m_text;
	int32 m_first;
	int32 m_size; // in bits
} sGsField;

typedef struct {
	uint8 m_id;
	const char *m_name;
	const char *m_text;
	int32 m_numFields;
	sGsField m_fields[MAX_GS_FIELDS];
} sGsRegister;

// 0x389540: those of the drawing environment, then the privileged ones (0x80 to 0xC8: their address), then three for
// what the GIF does itself
sGsRegister gGsRegisters[NUM_GS_REGISTERS] = {
	{ 0x42, "ALPHA_1", "Alpha Blending settings", 5,
		{ { "A", "A", 0, 2 }, { "B", "B", 2, 2 }, { "C", "C", 4, 2 }, { "D", "D", 6, 2 }, { "FIX", "FIX", 32, 8 } } },
	{ 0x43, "ALPHA_2", "Alpha Blending settings", 5,
		{ { "A", "A", 0, 2 }, { "B", "B", 2, 2 }, { "C", "C", 4, 2 }, { "D", "D", 6, 2 }, { "FIX", "FIX", 32, 8 } } },
	{ 0x50, "BITBLTBUF", "Intra-Buffer Transmission settings", 6,
		{ { "SBP", "Source Buffer Base Pointer", 0, 14 }, { "SBW", "Source Buffer Width", 16, 6 },
			{ "SPSM", "Source Pixel Storage Format", 24, 6 }, { "DBP", "Destination Buffer Base Pointer", 32, 14 },
			{ "DBW", "Destination Buffer Width", 48, 6 }, { "DPSM", "Destination Pixel Storage Format", 56, 6 } } },
	{ 0x08, "CLAMP_1", "Texture Wrap mode", 6,
		{ { "WMS", "Wrap Mode (Horizontal)", 0, 2 }, { "WMT", "Wrap Mode (Vertical)", 2, 2 },
			{ "MINU", "Clamp Parameter in U dir. (MIN)", 4, 10 }, { "MAXU", "Clamp Parameter in U dir. (MAX)", 14, 10 },
			{ "MINV", "Clamp Parameter in V dir. (MIN)", 24, 10 },
			{ "MAXV", "Clamp Parameter in V dir. (MAX)", 34, 10 } } },
	{ 0x09, "CLAMP_2", "Texture Wrap mode", 6,
		{ { "WMS", "Wrap Mode (Horizontal)", 0, 2 }, { "WMT", "Wrap Mode (Vertical)", 2, 2 },
			{ "MINU", "Clamp Parameter in U dir. (MIN)", 4, 10 }, { "MAXU", "Clamp Parameter in U dir. (MAX)", 14, 10 },
			{ "MINV", "Clamp Parameter in V dir. (MIN)", 24, 10 },
			{ "MAXV", "Clamp Parameter in V dir. (MAX)", 34, 10 } } },
	{ 0x46, "COLCLAMP", "Colour Clamp control", 1, { { "CLAMP", "Colour Clamping Method", 0, 1 } } },
	{ 0x44, "DIMX", "Dither Matrix setting", 1, { { "DIMX", "Dither Matrix", 0, 1 } } },
	{ 0x45, "DTHE", "Dither Control", 0 },
	{ 0x4A, "FBA_1", "Alpha Correction value", 1,
		{ { "FBA", "MSB of Alpha value for drawing to Frame Buffer", 0, 1 } } },
	{ 0x4B, "FBA_2", "Alpha Correction value", 1,
		{ { "FBA", "MSB of Alpha value for drawing to Frame Buffer", 0, 1 } } },
	{ 0x61, "FINISH", "FINISH Event Occurence Request", 0 },
	{ 0x0A, "FOG", "Vertex Fog Value setting", 1, { { "F", "Fog", 56, 8 } } },
	{ 0x3D, "FOGCOL", "Distant Fog Colour settings", 3,
		{ { "FCR", "Fog Colour Red", 0, 8 }, { "FCG", "Fog Colour Green", 8, 8 },
			{ "FCB", "Fog Colour Blue", 16, 8 } } },
	{ 0x4C, "FRAME_1", "Frame Buffer setting", 4,
		{ { "FBP", "Frame Buffer Pointer", 0, 9 }, { "FBW", "Frame Buffer Width", 16, 6 },
			{ "PSM", "Pixel Storage Format", 24, 6 }, { "FBMSK", "Frame Buffer Drawing Mask", 32, 32 } } },
	{ 0x4D, "FRAME_2", "Frame Buffer setting", 4,
		{ { "FBP", "Frame Buffer Pointer", 0, 9 }, { "FBW", "Frame Buffer Width", 16, 6 },
			{ "PSM", "Pixel Storage Format", 24, 6 }, { "FBMSK", "Frame Buffer Drawing Mask", 32, 32 } } },
	{ 0x54, "HWREG", "Intra-Buffer Transmission Port", 2,
		{ { "DATA(L)", "DATA (Low 32 bits)", 0, 32 }, { "DATA(H)", "DATA (High 32 bits)", 32, 32 } } },
	{ 0x62, "LABEL", "LABEL Event Occurence Request", 2,
		{ { "ID", "Value written to SIGLBLID register", 0, 32 },
			{ "IDMSK", "Whether or not the corresponding SIGBLID bit is updated", 32, 32 } } },
	{ 0x34, "MIPTBP1_1", "MIPMAP settings (Level 1 to 3)", 6,
		{ { "TBP1", "MIPMAP Level 1 Texture Base Pointer", 0, 14 },
			{ "TBW1", "MIPMAP Level 1 Texture Buffer Width", 14, 6 },
			{ "TBP2", "MIPMAP Level 2 Texture Base Pointer", 20, 14 },
			{ "TBW2", "MIPMAP Level 2 Texture Buffer Width", 34, 6 },
			{ "TBP3", "MIPMAP Level 3 Texture Base Pointer", 40, 14 },
			{ "TBW3", "MIPMAP Level 3 Texture Buffer Width", 54, 6 } } },
	{ 0x35, "MIPTBP1_2", "MIPMAP settings (Level 1 to 3)", 6,
		{ { "TBP1", "MIPMAP Level 1 Texture Base Pointer", 0, 14 },
			{ "TBW1", "MIPMAP Level 1 Texture Buffer Width", 14, 6 },
			{ "TBP2", "MIPMAP Level 2 Texture Base Pointer", 20, 14 },
			{ "TBW2", "MIPMAP Level 2 Texture Buffer Width", 34, 6 },
			{ "TBP3", "MIPMAP Level 3 Texture Base Pointer", 40, 14 },
			{ "TBW3", "MIPMAP Level 3 Texture Buffer Width", 54, 6 } } },
	{ 0x36, "MIPTBP2_1", "MIPMAP settings (Level 4 to 6)", 6,
		{ { "TBP4", "MIPMAP Level 4 Texture Base Pointer", 0, 14 },
			{ "TBW4", "MIPMAP Level 4 Texture Buffer Width", 14, 6 },
			{ "TBP5", "MIPMAP Level 5 Texture Base Pointer", 20, 14 },
			{ "TBW5", "MIPMAP Level 5 Texture Buffer Width", 34, 6 },
			{ "TBP6", "MIPMAP Level 6 Texture Base Pointer", 40, 14 },
			{ "TBW6", "MIPMAP Level 6 Texture Buffer Width", 54, 6 } } },
	{ 0x37, "MIPTBP2_2", "MIPMAP settings (Level 4 to 6)", 6,
		{ { "TBP4", "MIPMAP Level 4 Texture Base Pointer", 0, 14 },
			{ "TBW4", "MIPMAP Level 4 Texture Buffer Width", 14, 6 },
			{ "TBP5", "MIPMAP Level 5 Texture Base Pointer", 20, 14 },
			{ "TBW5", "MIPMAP Level 5 Texture Buffer Width", 34, 6 },
			{ "TBP6", "MIPMAP Level 6 Texture Base Pointer", 40, 14 },
			{ "TBW6", "MIPMAP Level 6 Texture Buffer Width", 54, 6 } } },
	{ 0x7F, "NOP", "No Operation", 0 },
	{ 0x49, "PABE", "Pixel Level Alpha Blending control", 1,
		{ { "PABE", "Alpha Blending Control Performed in Units of Pixels", 0, 1 } } },
	{ 0x00, "PRIM", "Drawing Primitive settings", 9,
		{ { "PRIM", "Drawing Primitive Type", 0, 3 }, { "IIP", "Shading Method (Flat/Gouraud)", 3, 1 },
			{ "TME", "Texture Mapping", 4, 1 }, { "FGE", "Fogging", 5, 1 }, { "ABE", "Alpha Blending", 6, 1 },
			{ "AA1", "Anti-Aliasing", 7, 1 }, { "FST", "Method of specifying texture coords (STQ/UV)", 8, 1 },
			{ "CTXT", "Context", 9, 1 }, { "FIX", "Fragment Value Control", 10, 1 } } },
	{ 0x1B, "PRMODE", "Drawing Primitive Attribute settings", 8,
		{ { "IIP", "Shading Method (Flat/Gouraud)", 3, 1 }, { "TME", "Texture Mapping", 4, 1 },
			{ "FGE", "Fogging", 5, 1 }, { "ABE", "Alpha Blending", 6, 1 }, { "AA1", "Anti-Aliasing", 7, 1 },
			{ "FST", "Method of specifying texture coords (STQ/UV)", 8, 1 }, { "CTXT", "Context", 9, 1 },
			{ "FIX", "Fragment Value Control", 10, 1 } } },
	{ 0x1A, "PRMODECONT", "Enable Primitive Attribute setting", 1,
		{ { "AC", "Attributes of primitives specified by PRMODE (0) or PRIM (1)", 0, 1 } } },
	{ 0x01, "RGBAQ", "Vertex Colour setting", 5,
		{ { "R", "Red", 0, 8 }, { "G", "Green", 8, 8 }, { "B", "Blue", 16, 8 }, { "A", "Alpha", 24, 8 },
			{ "Q", "Q", 32, 32 } } },
	{ 0x22, "SCANMSK", "Raster Address Mask setting", 1, { { "MSK", "Even/odd row drawing control", 0, 2 } } },
	{ 0x40, "SCISSOR_1", "Scissoring Area settings", 4,
		{ { "SCAX0", "Drawing area upper left X coord", 0, 11 },
			{ "SCAX1", "Drawing area lower right X coord", 16, 11 },
			{ "SCAY0", "Drawing area upper left Y coord", 32, 11 },
			{ "SCAY1", "Drawing area lower right Y coord", 48, 11 } } },
	{ 0x41, "SCISSOR_2", "Scissoring Area settings", 4,
		{ { "SCAX0", "Drawing area upper left X coord", 0, 11 },
			{ "SCAX1", "Drawing area lower right X coord", 16, 11 },
			{ "SCAY0", "Drawing area upper left Y coord", 32, 11 },
			{ "SCAY1", "Drawing area lower right Y coord", 48, 11 } } },
	{ 0x60, "SIGNAL", "SIGNAL Event Occurence Request", 2,
		{ { "ID", "Value written to SIGLBLID register", 0, 32 },
			{ "IDMSK", "Whether or not the corresponding SIGBLID bit is updated", 32, 32 } } },
	{ 0x02, "ST", "Vertex Texture Coordinate setting", 2,
		{ { "S", "S Texture Coord", 0, 32 }, { "T", "T Texture Coord", 32, 32 } } },
	{ 0x47, "TEST_1", "Pixel Test Control", 8,
		{ { "ATE", "Alpha Test", 0, 1 }, { "ATST", "Alpha Test Method", 1, 3 },
			{ "AREF", "Alpha Value to be compared/referred to", 4, 8 },
			{ "AFAIL", "Processing method when Alpha Test fails", 12, 2 }, { "DATE", "Destination Alpha Test", 14, 1 },
			{ "DATM", "Destination Alpha Test Mode", 15, 1 }, { "ZTE", "Depth Test", 16, 1 },
			{ "ZTST", "Depth Test Method", 17, 2 } } },
	{ 0x48, "TEST_2", "Pixel Test Control", 8,
		{ { "ATE", "Alpha Test", 0, 1 }, { "ATST", "Alpha Test Method", 1, 3 },
			{ "AREF", "Alpha Value to be compared/referred to", 4, 8 },
			{ "AFAIL", "Processing method when Alpha Test fails", 12, 2 }, { "DATE", "Destination Alpha Test", 14, 1 },
			{ "DATM", "Destination Alpha Test Mode", 15, 1 }, { "ZTE", "Depth Test", 16, 1 },
			{ "ZTST", "Depth Test Method", 17, 2 } } },
	{ 0x06, "TEX0_1", "Texture information setting", 12,
		{ { "TBP0", "Texture Base Pointer", 0, 14 }, { "TBW", "Texture Buffer Width", 14, 6 },
			{ "PSM", "Pixel Storage Method", 20, 6 }, { "TW", "Texture width", 26, 4 },
			{ "TH", "Texture height", 30, 4 }, { "TCC", "Texture Colour Component", 34, 1 },
			{ "TFX", "Texture Function", 35, 2 }, { "CBP", "CLUT Buffer Base Pointer", 37, 14 },
			{ "CPSM", "CLUT Pixel Storage Format", 51, 4 }, { "CSM", "CLUT Storage Mode", 55, 1 },
			{ "CSA", "CLUT Entry Offset", 56, 5 }, { "CLD", "CLUT Buffer Load Control", 61, 3 } } },
	{ 0x07, "TEX0_2", "Texture information setting", 12,
		{ { "TBP0", "Texture Base Pointer", 0, 14 }, { "TBW", "Texture Buffer Width", 14, 6 },
			{ "PSM", "Pixel Storage Method", 20, 6 }, { "TW", "Texture width", 26, 4 },
			{ "TH", "Texture height", 30, 4 }, { "TCC", "Texture Colour Component", 34, 1 },
			{ "TFX", "Texture Function", 35, 2 }, { "CBP", "CLUT Buffer Base Pointer", 37, 14 },
			{ "CPSM", "CLUT Pixel Storage Format", 51, 4 }, { "CSM", "CLUT Storage Mode", 55, 1 },
			{ "CSA", "CLUT Entry Offset", 56, 5 }, { "CLD", "CLUT Buffer Load Control", 61, 3 } } },
	{ 0x14, "TEX1_1", "Texture information setting", 7,
		{ { "LCM", "LOD Calculation Method", 0, 1 }, { "MXL", "Maximum MIP Level (0-6)", 2, 3 },
			{ "MMAG", "Filter when Texture is expanded (LOD < 0)", 5, 1 },
			{ "MMIN", "Filter when Texture is reduced (LOD >= 0)", 6, 3 },
			{ "MTBA", "Base address specification of MIPMAP Texture 1", 9, 1 }, { "L", "LOD Parameter L", 19, 2 },
			{ "K", "LOD Parameter K", 32, 12 } } },
	{ 0x15, "TEX1_2", "Texture information setting", 7,
		{ { "LCM", "LOD Calculation Method", 0, 1 }, { "MXL", "Maximum MIP Level (0-6)", 2, 3 },
			{ "MMAG", "Filter when Texture is expanded (LOD < 0)", 5, 1 },
			{ "MMIN", "Filter when Texture is reduced (LOD >= 0)", 6, 3 },
			{ "MTBA", "Base address specification of MIPMAP Texture 1", 9, 1 }, { "L", "LOD Parameter L", 19, 2 },
			{ "K", "LOD Parameter K", 32, 12 } } },
	{ 0x16, "TEX2_1", "Texture information setting", 6,
		{ { "PSM", "Pixel Storage Method", 20, 6 }, { "CBP", "CLUT Buffer Base Pointer", 37, 14 },
			{ "CPSM", "CLUT Pixel Storage Format", 51, 4 }, { "CSM", "CLUT Storage Mode", 55, 4 },
			{ "CSA", "CLUT Entry Offset", 56, 5 }, { "CLD", "CLUT Buffer Load Control", 61, 3 } } },
	{ 0x17, "TEX2_2", "Texture information setting", 6,
		{ { "PSM", "Pixel Storage Method", 20, 6 }, { "CBP", "CLUT Buffer Base Pointer", 37, 14 },
			{ "CPSM", "CLUT Pixel Storage Format", 51, 4 }, { "CSM", "CLUT Storage Mode", 55, 4 },
			{ "CSA", "CLUT Entry Offset", 56, 5 }, { "CLD", "CLUT Buffer Load Control", 61, 3 } } },
	{ 0x3B, "TEXA", "Texture Alpha Value setting", 3,
		{ { "TA0", "'As' value referred to when A field is 0 in RGBA16 or RGB24 format", 0, 8 },
			{ "TA1", "'As' value referred to when A field is 1 in RGBA16 format", 32, 8 },
			{ "AEM", "Method of expanding Texture Alpha", 15, 1 } } },
	{ 0x1C, "TEXCLUT", "CLUT Position specication", 3,
		{ { "CBW", "CLUT Buffer Width", 0, 6 }, { "COU", "CLUT Offset U", 6, 6 },
			{ "COV", "CLUT Offset V", 12, 10 } } },
	{ 0x3F, "TEXFLUSH", "Texture Page Buffer disabling", 0 },
	{ 0x53, "TRXDIR", "Activate Intra-Buffer Transmission", 1, { { "XDIR", "Transmission direction", 0, 2 } } },
	{ 0x51, "TRXPOS", "Intra-Buffer Transmission Area settings", 5,
		{ { "SSAX", "X Coord of Upper Left Source Rectangluar Area", 0, 11 },
			{ "SSAY", "Y Coord of Upper Left Source Rectangluar Area", 16, 11 },
			{ "DSAX", "X Coord of Upper Left Dest Rectangluar Area", 32, 11 },
			{ "DSAY", "Y Coord of Upper Left Dest Rectangluar Area", 48, 11 },
			{ "DIR", "Pixel Transmission Order", 59, 2 } } },
	{ 0x52, "TRXREG", "Intra-Buffer Transmission Area settings", 2,
		{ { "RRW", "Width of Transmission Area", 0, 12 }, { "RRH", "Height of Transmission Area", 32, 12 } } },
	{ 0x03, "UV", "Vertex Texture Coordinate setting", 2,
		{ { "U", "Texel Coordinate U", 0, 16 }, { "V", "Texel Coordinate V", 16, 16 } } },
	{ 0x18, "XYOFFSET_1", "Offset value settings", 2, { { "OFX", "Offset X", 0, 16 }, { "OFY", "Offset Y", 32, 16 } } },
	{ 0x19, "XYOFFSET_2", "Offset value settings", 2, { { "OFX", "Offset X", 0, 16 }, { "OFY", "Offset Y", 32, 16 } } },
	{ 0x05, "XYZ2", "Vertex Coordinate Value settings", 3,
		{ { "X", "X", 0, 16 }, { "Y", "Y", 16, 16 }, { "Z", "Z", 32, 32 } } },
	{ 0x0D, "XYZ3", "Vertex Coordinate Value settings (ADC=1, no Kick)", 3,
		{ { "X", "X", 0, 16 }, { "Y", "Y", 16, 16 }, { "Z", "Z", 32, 32 } } },
	{ 0x04, "XYZF2", "Vertex Coordinate Value settings", 4,
		{ { "X", "X", 0, 16 }, { "Y", "Y", 16, 16 }, { "Z", "Z", 32, 24 }, { "F", "F", 56, 8 } } },
	{ 0x0C, "XYZF3", "Vertex Coordinate Value settings (ADC=1, no Kick)", 4,
		{ { "X", "X", 0, 16 }, { "Y", "Y", 16, 16 }, { "Z", "Z", 32, 24 }, { "F", "F", 56, 8 } } },
	{ 0x4E, "ZBUF_1", "Z-Buffer settings", 3,
		{ { "ZBP", "Z-Buffer Base Pointer", 0, 8 }, { "PSM", "Pixel Storage Format", 24, 4 },
			{ "ZMSK", "Z Value Drawing Mask", 32, 1 } } },
	{ 0x4F, "ZBUF_2", "Z-Buffer settings", 3,
		{ { "ZBP", "Z-Buffer Base Pointer", 0, 8 }, { "PSM", "Pixel Storage Format", 24, 4 },
			{ "ZMSK", "Z Value Drawing Mask", 32, 1 } } },
	{ 0x8E, "BGCOLOR", "Background Colour setting", 3,
		{ { "R", "R", 0, 8 }, { "G", "G", 8, 8 }, { "B", "B", 16, 8 } } },
	{ 0xC4, "BUSDIR", "Hist I/F Bus Switching", 1, { { "DIR", "Interface Transmission Direction", 0, 1 } } },
	{ 0xC0, "CSR", "System Status", 6,
		{ { "SIGNAL", "Signal Event Control", 0, 1 }, { "FINISH", "Finish Event Control", 1, 1 },
			{ "HSINT", "HSync Interrupt Control", 2, 1 }, { "VSINT", "VSync Interrupt Control", 3, 1 },
			{ "FLUSH", "Drawing Suspend and FIFO clear", 8, 1 }, { "RESET", "GS System Reset", 9, 1 } } },
	{ 0x87, "DISPFB1", "Rectangular Area Read Output Circuit 1", 5,
		{ { "FBP", "Frame Buffer Base Pointer", 0, 9 }, { "FBW", "Frame Buffer Width", 9, 6 },
			{ "PSM", "Pixel Storage Format", 15, 5 },
			{ "DBX", "X Position in Rectangular Area in Buffer (pixels)", 32, 11 },
			{ "DBY", "Y Position in Rectangular Area in Buffer (pixels)", 43, 11 } } },
	{ 0x89, "DISPFB2", "Rectangular Area Read Output Circuit 2", 5,
		{ { "FBP", "Frame Buffer Base Pointer", 0, 9 }, { "FBW", "Frame Buffer Width", 9, 6 },
			{ "PSM", "Pixel Storage Format", 15, 5 },
			{ "DBX", "X Position in Rectangular Area in Buffer (pixels)", 32, 11 },
			{ "DBY", "Y Position in Rectangular Area in Buffer (pixels)", 43, 11 } } },
	{ 0x88, "DISPLAY1", "Rectangular Area Read Output Circuit 1", 6,
		{ { "DX", "Display Area X Position (VCK Units)", 0, 12 },
			{ "DY", "Display Area Y Position (Raster Units)", 12, 11 },
			{ "DW", "Display Area Width (VCK Units)", 32, 12 }, { "DH", "Display Area Height (Pixel Units)", 44, 11 },
			{ "MAGH", "Magnification in H direction", 23, 4 }, { "MAGV", "Magnification in V direction", 27, 2 } } },
	{ 0x8A, "DISPLAY2", "Rectangular Area Read Output Circuit 2", 6,
		{ { "DX", "Display Area X Position (VCK Units)", 0, 12 },
			{ "DY", "Display Area Y Position (Raster Units)", 12, 11 },
			{ "DW", "Display Area Width (VCK Units)", 32, 12 }, { "DH", "Display Area Height (Pixel Units)", 44, 11 },
			{ "MAGH", "Magnification in H direction", 23, 4 }, { "MAGV", "Magnification in V direction", 27, 2 } } },
	{ 0x8B, "EXTBUF", "Feedback Write Buffer setting", 8,
		{ { "EXBP", "Base Pointer of buffer where data is written", 0, 14 },
			{ "EXBW", "Width of buffer where data is written", 14, 6 }, { "FBIN", "Input Source Selection", 20, 2 },
			{ "WFFMD", "Interlace mode", 22, 1 }, { "EMODA", "Input Alpha Processing Method", 23, 2 },
			{ "EMODC", "Input Colour Processing Method", 25, 2 },
			{ "WDX", "X Coordinate in rectangular area where input image data is written", 32, 11 },
			{ "WDY", "Y Coordinate in rectangular area where input image data is written", 43, 11 } } },
	{ 0x8C, "EXTDATA", "Feedback Write setting", 6,
		{ { "SX", "X Coordinate of rectangular area where input image is written", 0, 12 },
			{ "SY", "Y Coordinate of rectangular area where input image is written", 12, 11 },
			{ "SMPH", "H direction sampling rate (VCK Units)", 23, 4 }, { "SMPV", "V direction sampling rate", 27, 2 },
			{ "WW", "Rectangular Area Width", 32, 12 }, { "WH", "Rectangular Area Height", 44, 11 } } },
	{ 0x8D, "EXTWRITE", "Feedback Write Function control", 1,
		{ { "WRITE", "Activation/Deactivation of write", 0, 1 } } },
	{ 0xC1, "IMR", "Interrupt Mask control", 4,
		{ { "SIGMSK", "SIGNAL Event Interrupt Mask", 8, 1 }, { "FINISHMSK", "FINISH Event Interrupt Mask", 9, 1 },
			{ "HSMSK", "HSync Interrupt Mask", 10, 1 }, { "VSMSK", "VSync Interrupt Mask", 11, 1 } } },
	{ 0x80, "PMODE", "PCRTC Mode setting", 7,
		{ { "EN1", "Read Circuit 1 enable", 0, 1 }, { "EN2", "Read Circuit 2 enable", 1, 1 },
			{ "CRTMD", "CRT Output Switching", 2, 3 }, { "MMOD", "Alpha Value Selection for Alpha Blending", 5, 1 },
			{ "AMOD", "OUT1 Alpha Output Selection", 6, 1 }, { "SLBG", "Alpha Blending Method Selection", 7, 1 },
			{ "ALP", "Fixed Alpha Buffer Value (0xff = 1.0)", 8, 8 } } },
	{ 0xC8, "SIGLBLID", "Signal ID Value read", 2,
		{ { "SIGID", "ID Value set by SIGNAL Register", 0, 32 },
			{ "LABID", "ID Value set by LABEL Register", 32, 32 } } },
	{ 0x82, "SMODE2", "Video Synchronisation mode settings", 3,
		{ { "INT", "Interlace Mode Setting", 0, 1 }, { "FFMD", "Field/Frame setting", 1, 1 },
			{ "DPMS", "VESA DPMS Mode Setting", 2, 2 } } },
	{ 0xFD, "NOP", "(this isn't a real GS register)", 0 },
	{ 0xFE, "RESERVED", "*RESERVED* - 0xb is in a REGS field in GIFTAG.", 0 },
	{ 0xFF, "NOP", "No operation", 0 },
};

uint32 gGifQ = 0; // 0x3D0028, of the last ST register
int32 gGifVerbose = 1; // 0x3D002C
// 0x38CFC0
const char *gPrimitiveNames[] = { "Point", "Line", "Line Strip", "Tri", "Tri Strip", "Tri Fan", "Sprite", nil };
const char *gPrimFlagNames[] = { "IIP", "TME", "FGE", "ABE", "AA1", "FST", "CTXT", "FIX" }; // 0x38CFE0
// 0x38D000
const char *gPrimFlagTexts[] = { "Gouraud", "Textured", "Fog", "Alpha Blending", "AntiAliasing", "UV is used",
	"Context 2", "Fragment control fixed" };
// The registers of a GIFTAG. Nothing uses the table, and the original program has only its texts
static const char *const gGifTagRegisters[] = { "PRIM", "RGBAQ", "ST", "UV", "XYZF2", "XYZ2", "TEX0_1", "TEX0_2",
	"CLAMP_1", "CLAMP_2", "FOG", ALARM("*RESERVED*"), "XYZF3", "XYZ3", "A+D", "NOP" };
uint32 gGifAddress; // 0x3D9C98, of the data that is written
static char gPrimText[240]; // 0x3F9710, the size is not known

float
GifFixedToFloat(uint32 value, int32 hasSign, int32 whole, int32 fraction)
{
	float result = value & ((1 << (whole + fraction)) - 1);
	result /= 1 << fraction;
	if (hasSign && value >> (whole + fraction) & 1)
		result = -result;
	return result;
}

// Not in the program: nothing calls it and the linker removed it, only its text is still there (0x3A9420). Name and
// body are guesses
void
InitGifCheck(int32 argc, char **argv)
{
	int32 i;

	for (i = 1; i < argc; i++)
		if (strcmp(argv[i], "-nogifverbose") == 0)
			gGifVerbose = 0;
}

int32
GifMessage(int32 number, int32 kind, const char *text)
{
	return DebugMessage(number, kind, text);
}

//! @bug There are only eight flags: the ninth reads past the names, bit 11 would show the wrong ones.
char *
GetPrimText(uint32 prim, int32 withType, int32 verbose)
{
	uint32 flags;
	int32 i;

	gPrimText[0] = '\0';
	if (withType) {
		uint32 type = prim & 7;
		if (type == 7)
			strcat(gPrimText, ESC "[41m" ESC "[30m" ESC "[5m*ILLEGAL*");
		else {
			strcat(gPrimText, ESC "[32m");
			strcat(gPrimText, gPrimitiveNames[type]);
		}
		strcat(gPrimText, ESC "[0m: ");
	}
	flags = prim >> 3;
	for (i = 0; i < 9; i++)
		if (flags & (1 << i)) {
			if (verbose)
				DEBUG_addField(
					FIELD_VALUE, gPrimText, GREEN("%s") "(" CYAN("%s") ")", gPrimFlagNames[i], gPrimFlagTexts[i]);
			else
				DEBUG_addField(FIELD_VALUE, gPrimText, GREEN("%s"), gPrimFlagNames[i]);
		}
	return gPrimText;
}

const char *
GetPixelFormatName(uint32 format)
{
	switch (format) {
	case 0x00: return "PSMCT32";
	case 0x01: return "PSMCT24";
	case 0x02: return "PSMCT16";
	case 0x0A: return "PCMCT16S";
	case 0x12: return "PS-GPU24";
	case 0x13: return "PSMT8";
	case 0x14: return "PSMT4";
	case 0x1B: return "PSMT8H";
	case 0x24: return "PSMT4HL";
	case 0x2C: return "PSMT4HH";
	case 0x30: return "PSMZ32";
	case 0x31: return "PSMZ24";
	case 0x32: return "PSMZ16";
	case 0x3A: return "PSMZ16S";
	}
	return nil;
}

// Some bits out of the 64 of a register
uint32
GetGsBits(uint32 *data, int32 first, int32 size)
{
	uint32 value;

	if (first >= 32 || first + size <= 32) {
		if (first < 32)
			value = data[0];
		else {
			value = data[1];
			first -= 32;
		}
		value >>= first;
	} else {
		value = data[0] >> first;
		value &= (1 << (32 - first)) - 1;
		value |= data[1] << (32 - first);
	}
	if (size < 32)
		value &= (1 << size) - 1;
	return value;
}

// The name of the register, its two words and all its fields
//! @bug The search looks at one entry behind the table before it gives up; XYZ2 leaves out the argument for z; TRXPOS
//! prints its first field four times; DISPFB allows PSMT8 for register 7 instead of 0x87; "CSA is not zero" tests for
//! 1; DTHE has no fields in the table, its name and value were never set.
int32
disassembleRegister(uint32 id, uint32 *data, char *line)
{
	uint32 values[MAX_GS_FIELDS];
	char names[MAX_GS_FIELDS][FIELD_NAME_LENGTH];
	int32 result = 0;
	int32 index, i;

	index = 0;
	while (gGsRegisters[index].m_id != id && index < NUM_GS_REGISTERS)
		index++;
	if (index == NUM_GS_REGISTERS) {
		sprintf(gDebugInitError, ALARM("Invalid GS register encountered : %02x"), id);
		return GifMessage(730, DEBUG_FATAL, gDebugInitError);
	}
	DEBUG_addField(FIELD_NAME, line, ESC "[45m" ESC "[30mGS %-10s" ESC "[0m [" CYAN("%08x") "]",
		gGsRegisters[index].m_name, gGifAddress);
	if (gGifVerbose)
		DEBUG_addField(FIELD_VALUE, line, "[" PURPLE("%08x.%08x") "]", data[1], data[0]);
	DEBUG_addField(FIELD_VALUE, line, HEX2_FIELD, "Reg", gGsRegisters[index].m_id);
	if (gGifVerbose)
		DEBUG_addField(FIELD_VALUE, line, CYAN("%s"), gGsRegisters[index].m_text);
	for (i = 0; i < gGsRegisters[index].m_numFields; i++) {
		values[i] = GetGsBits(data, gGsRegisters[index].m_fields[i].m_first, gGsRegisters[index].m_fields[i].m_size);
		if (gGifVerbose)
			sprintf(names[i], WHITE("%s") ":" CYAN("%s"), gGsRegisters[index].m_fields[i].m_name,
				gGsRegisters[index].m_fields[i].m_text);
		else
			sprintf(names[i], WHITE("%s"), gGsRegisters[index].m_fields[i].m_name);
	}

	switch (gGsRegisters[index].m_id) {
	case 0x00:
	case 0x1B:
		DEBUG_addField(FIELD_VALUE, line, "%s=%s", gGsRegisters[index].m_id == 0 ? "PRIM" : "PRMODE",
			GetPrimText(data[0], gGsRegisters[index].m_id == 0, gGifVerbose));
		break;
	case 0x01: {
		float q = *(float *)&data[1];
		DEBUG_addField(FIELD_VALUE, line,
			"RGBA=(" GREEN("0x%02x") ", " GREEN("0x%02x") ", " GREEN("0x%02x") ", " GREEN("0x%02x") ")", values[0],
			values[1], values[2], values[3]);
		DEBUG_addField(FIELD_VALUE, line, "=(" GREEN("%d") ", " GREEN("%d") ", " GREEN("%d") ", " GREEN("%d") ")",
			values[0], values[1], values[2], values[3]);
		sprintf(gDebugInitError, "%f", q);
		DEBUG_addField(FIELD_VALUE, line, "Q=" GREEN("%s") " [" GREEN("0x%08x") "]", gDebugInitError, data[1]);
		break;
	}
	case 0x02: {
		float s = *(float *)&values[0];
		float t = *(float *)&values[1];
		sprintf(gDebugInitError, GREEN("%f") ", " GREEN("%f"), s, t);
		DEBUG_addField(FIELD_VALUE, line, "ST=(%s)", gDebugInitError);
		DEBUG_addField(FIELD_VALUE, line, "=[" GREEN("0x%08x") ", " GREEN("0x%08x") "]", data[0], data[1]);
		break;
	}
	case 0x03: {
		float u = GifFixedToFloat(values[0], false, 12, 4);
		float v = GifFixedToFloat(values[1], false, 12, 4);
		sprintf(gDebugInitError, GREEN("%f") "," GREEN("%f"), u, v);
		DEBUG_addField(FIELD_VALUE, line, "UV=(%s)", gDebugInitError);
		DEBUG_addField(FIELD_VALUE, line, "=(" GREEN("0x%04x") "," GREEN("0x%04x") ")", values[0], values[1]);
		break;
	}
	case 0x04:
	case 0x0C: {
		float x = GifFixedToFloat(values[0], false, 12, 4);
		float y = GifFixedToFloat(values[1], false, 12, 4);
		sprintf(gDebugInitError, GREEN("%f") "," GREEN("%f"), x, y);
		if (gGsRegisters[index].m_id == 0x0C)
			DEBUG_addField(FIELD_VALUE, line, ESC "[1m(No Kick) " ESC "[0m");
		DEBUG_addField(FIELD_VALUE, line, "XYZF=(%s, " GREEN("0x%x") ", " GREEN("0x%x") ")", gDebugInitError, values[2],
			values[3]);
		DEBUG_addField(FIELD_VALUE, line,
			"=(" GREEN("0x%04x") ", " GREEN("0x%04x") ", " GREEN("0x%06x") ", " GREEN("0x%02x") ")", values[0],
			values[1], values[2], values[3]);
		break;
	}
	case 0x05:
	case 0x0D: {
		float x = GifFixedToFloat(values[0], false, 12, 4);
		float y = GifFixedToFloat(values[1], false, 12, 4);
		sprintf(gDebugInitError, GREEN("%f") "," GREEN("%f"), x, y);
		if (gGsRegisters[index].m_id == 0x0D)
			DEBUG_addField(FIELD_VALUE, line, ESC "[1m(No Kick) " ESC "[0m");
		DEBUG_addField(FIELD_VALUE, line, "XYZ=(%s, " GREEN("0x%x") ")", gDebugInitError);
		DEBUG_addField(FIELD_VALUE, line, "=(" GREEN("0x%04x") ", " GREEN("0x%04x") ", " GREEN("0x%08x") ")", values[0],
			values[1], values[2]);
		break;
	}
	case 0x06:
	case 0x07: {
		const char *functions[4] = { "MODULATE", "DECAL", "HIGHLIGHT", "HIGHLIGHT2" };
		const char *loads[8] = { "Temp buff not changed", "Load to CSA position", "Load to CSA position, CBP0<-CBP",
			"Load to CSA position, CBP1<-CBP", "If CBP0<>CBP, then load and CBP0<-CBP",
			"If CBP1<>CBP, then load and CBP1<-CBP", "*RESERVED*", "*RESERVED*" };
		const char *clutFormat = GetPixelFormatName(values[8]);
		const char *format = GetPixelFormatName(values[2]);
		if (format == nil)
			format = ALARM("*UNKNOWN*");
		if (clutFormat == nil)
			clutFormat = ALARM("*UNKNOWN*");
		if (!(gGsRegisters[index].m_id & 0x10)) {
			DEBUG_addField(FIELD_VALUE, line, WHITE("%s") "=" GREEN("0x%04x") " [TBP*64=" GREEN("0x%06x") "]", names[0],
				values[0], values[0] << 6);
			DEBUG_addField(FIELD_VALUE, line, HEX2_FIELD, names[1], values[1]);
		}
		DEBUG_addField(FIELD_LINE, line, HEX_TEXT_FIELD, names[2], values[2], format);
		if (!(gGsRegisters[index].m_id & 0x10)) {
			DEBUG_addField(FIELD_LINE, line, TEXT_FIELD, names[5], values[5] ? "RGBA" : "RGB+TEXA");
			DEBUG_addField(FIELD_VALUE, line, TEXT_FIELD, names[6], functions[values[6]]);
			DEBUG_addField(
				FIELD_VALUE, line, HEX_FIELD " (=" GREEN("%d") " txls)", names[3], values[3], 1 << values[3]);
			DEBUG_addField(
				FIELD_VALUE, line, HEX_FIELD " (=" GREEN("%d") " txls)", names[4], values[4], 1 << values[4]);
		}
		DEBUG_addField(FIELD_LINE, line, CBP_FIELD, names[7], values[7], values[7] << 6);
		DEBUG_addField(FIELD_VALUE, line, HEX_TEXT_FIELD, names[8], values[8], clutFormat);
		DEBUG_addField(FIELD_VALUE, line, CSM_FIELD, names[9], values[9]);
		DEBUG_addField(FIELD_VALUE, line, CSA_FIELD, names[10], values[10], values[10] << 4);
		DEBUG_addField(FIELD_VALUE, line, HEX_TEXT_FIELD, names[11], values[11], loads[values[11]]);
		if (values[11] == 6 || values[11] == 7)
			result |= GifMessage(5030, DEBUG_FATAL, "Invalid load control parameter");
		if (values[10] == 1)
			result |= GifMessage(5030, DEBUG_FATAL, "CSM is 1, but CSA is not zero!!");
		if (GetPixelFormatName(values[2]) == nil || values[2] == 0x12)
			result |= GifMessage(5030, DEBUG_FATAL, "Invalid pixel storage format");
		if (values[8] != 0 && values[8] != 2 && values[8] != 10)
			result |= GifMessage(5030, DEBUG_FATAL, "Invalid clut storage format");
		break;
	}
	case 0x08:
	case 0x09: {
		const char *modes[4] = { "REPEAT", "CLAMP", "REGION_CLAMP", "REGION_REPEAT" };
		DEBUG_addField(FIELD_VALUE, line, HEX_TEXT_FIELD, names[0], values[0], modes[values[0]]);
		DEBUG_addField(FIELD_VALUE, line, HEX_TEXT_FIELD, names[1], values[1], modes[values[1]]);
		DEBUG_addField(FIELD_VALUE, line, HEX2_FIELD, names[2], values[2]);
		DEBUG_addField(FIELD_VALUE, line, HEX2_FIELD, names[3], values[3]);
		DEBUG_addField(FIELD_VALUE, line, HEX2_FIELD, names[4], values[4]);
		DEBUG_addField(FIELD_VALUE, line, HEX2_FIELD, names[5], values[5]);
		break;
	}
	case 0x0A: DEBUG_addField(FIELD_VALUE, line, HEX2_FIELD, names[0], values[0]); break;
	case 0x14:
	case 0x15: {
		const char *filters[8] = { "NEAREST", "LINEAR", "NEAREST_MIPMAP_NEAREST", "NEAREST_MIPMAP_LINEAR",
			"LINEAR_MIPMAP_NEAREST", "LINEAR_MIPMAP_LINEAR", ALARM("*RESERVED*"), ALARM("*RESERVED*") };
		const char *addresses[2] = { "Value specified by TBP1 & TBP2 used",
			"Base address of TBP1-3 automatically set" };
		float k = GifFixedToFloat(values[6], true, 7, 4);
		DEBUG_addField(FIELD_VALUE, line, TEXT_FIELD, names[0], values[0] ? "K" : "(log2(1/|Q|)<<L)+K");
		DEBUG_addField(FIELD_VALUE, line, NUMBER_FIELD, names[1], values[1]);
		DEBUG_addField(FIELD_VALUE, line, TEXT_FIELD, names[2], values[2] ? "LINEAR" : "NEAREST");
		DEBUG_addField(FIELD_VALUE, line, TEXT_FIELD, names[3], filters[values[3]]);
		DEBUG_addField(FIELD_VALUE, line, NUMBER_TEXT_FIELD, names[4], values[4], addresses[values[4]]);
		DEBUG_addField(FIELD_VALUE, line, HEX_FIELD, names[5], values[5]);
		sprintf(gDebugInitError, GREEN("%f"), k);
		DEBUG_addField(FIELD_VALUE, line, TEXT_FIELD, names[6], gDebugInitError);
		if (values[1] > 6)
			result |= GifMessage(5030, DEBUG_FATAL, "MXL is > 6");
		if (values[3] > 5)
			result |= GifMessage(5030, DEBUG_FATAL, "MMIN is set to a reserved value");
		break;
	}
	case 0x16:
	case 0x17: {
		const char *loads[8] = { "Temp buff not changed", "Load to CSA position", "Load to CSA position, CBP0<-CBP",
			"Load to CSA position, CBP1<-CBP", "If CBP0<>CBP, then load and CBP0<-CBP",
			"If CBP1<>CBP, then load and CBP1<-CBP", ALARM("*RESERVED*"), ALARM("*RESERVED*") };
		const char *clutFormat = GetPixelFormatName(values[2]);
		const char *format = GetPixelFormatName(values[0]);
		if (format == nil)
			format = ALARM("*UNKNOWN*");
		if (clutFormat == nil)
			clutFormat = ALARM("*UNKNOWN*");
		DEBUG_addField(FIELD_VALUE, line, HEX_TEXT_FIELD, names[0], values[0], format);
		DEBUG_addField(FIELD_VALUE, line, CBP_FIELD, names[1], values[1], values[1] << 6);
		DEBUG_addField(FIELD_VALUE, line, HEX_TEXT_FIELD, names[2], values[2], clutFormat);
		DEBUG_addField(FIELD_VALUE, line, CSM_FIELD, names[3], values[3]);
		DEBUG_addField(FIELD_VALUE, line, CSA_FIELD, names[4], values[4], values[4] << 4);
		DEBUG_addField(FIELD_VALUE, line, HEX_TEXT_FIELD, names[5], values[5], loads[values[5]]);
		if (values[5] == 6 || values[5] == 7)
			result |= GifMessage(5030, DEBUG_FATAL, "Invalid load control parameter");
		if (values[4] == 1)
			result |= GifMessage(5030, DEBUG_FATAL, "CSM is 1, but CSA is not zero!!");
		if (GetPixelFormatName(values[0]) == nil || values[0] == 0x12)
			result |= GifMessage(5030, DEBUG_FATAL, "Invalid pixel storage format");
		if (values[2] != 0 && values[2] != 2 && values[2] != 10)
			result |= GifMessage(5030, DEBUG_FATAL, "Invalid clut storage format");
		break;
	}
	case 0x18:
	case 0x19: {
		float x = GifFixedToFloat(values[0], false, 12, 4);
		float y = GifFixedToFloat(values[1], false, 12, 4);
		sprintf(gDebugInitError, GREEN("%f") ", " GREEN("%f"), x, y);
		DEBUG_addField(FIELD_VALUE, line, "OFX/Y=(%s)", gDebugInitError);
		DEBUG_addField(FIELD_VALUE, line, "=(" GREEN("0x%04x") ", " GREEN("0x%04x") ")", values[0], values[1]);
		break;
	}
	case 0x1A:
		DEBUG_addField(FIELD_VALUE, line, NUMBER_FIELD, names[0], values[0]);
		if (gGifVerbose)
			DEBUG_addField(FIELD_VALUE, line, CYAN("%s used"), values[0] ? "Enabled - PRIM" : "Disabled - PRMODE");
		break;
	case 0x1C:
		DEBUG_addField(FIELD_VALUE, line, HEX2_FIELD " [*64=" GREEN("0x%04x") "]", names[0], values[0], values[0] << 6);
		DEBUG_addField(FIELD_VALUE, line, HEX2_FIELD " [*16=" GREEN("0x%04x") "]", names[1], values[1], values[1] << 4);
		DEBUG_addField(FIELD_VALUE, line, HEX4_FIELD, names[2], values[2]);
		break;
	case 0x22: {
		const char *masks[4] = { "Not masked", "*RESERVED*", "Drawing with even Y coord is prohibited",
			"Drawing with odd Y coord is prohibited" };
		DEBUG_addField(FIELD_VALUE, line, NUMBER_FIELD, names[0], values[0]);
		if (gGifVerbose)
			DEBUG_addField(FIELD_VALUE, line, "(" CYAN("%s") ")", masks[values[0]]);
		if (values[0] == 1)
			result |= GifMessage(5030, DEBUG_FATAL, "Invalid Field Mask value");
		break;
	}
	case 0x34:
	case 0x35:
	case 0x36:
	case 0x37: {
		int32 level = gGsRegisters[index].m_id == 0x36 || gGsRegisters[index].m_id == 0x37 ? 4 : 1;
		DEBUG_addField(FIELD_VALUE, line, "TBP%d=" GREEN("0x%04x"), level, values[0]);
		DEBUG_addField(FIELD_VALUE, line, "TBW%d=" GREEN("0x%04x"), level, values[1]);
		level++;
		DEBUG_addField(FIELD_VALUE, line, "TBP%d=" GREEN("0x%04x"), level, values[2]);
		DEBUG_addField(FIELD_VALUE, line, "TBW%d=" GREEN("0x%04x"), level, values[3]);
		level++;
		DEBUG_addField(FIELD_VALUE, line, "TBP%d=" GREEN("0x%04x"), level, values[4]);
		DEBUG_addField(FIELD_VALUE, line, "TBW%d=" GREEN("0x%04x"), level, values[5]);
		break;
	}
	case 0x3B:
		DEBUG_addField(FIELD_VALUE, line, HEX2_FIELD, names[0], values[0]);
		DEBUG_addField(FIELD_VALUE, line, HEX2_FIELD, names[1], values[1]);
		DEBUG_addField(FIELD_VALUE, line, NUMBER_FIELD, names[2], values[2]);
		if (gGifVerbose)
			DEBUG_addField(FIELD_VALUE, line, "(" CYAN("%s") ")",
				values[2] ? "A=0 when R=G=B=0" : "Processed normally when R=G=B=0");
		break;
	case 0x3D:
		DEBUG_addField(FIELD_VALUE, line, "RGB=(" GREEN("0x%02x") ", " GREEN("0x%02x") ", " GREEN("0x%02x") ")",
			values[0], values[1], values[2]);
		DEBUG_addField(
			FIELD_VALUE, line, "=(" GREEN("%d") ", " GREEN("%d") ", " GREEN("%d") ")", values[0], values[1], values[2]);
		break;
	case 0x3F:
	case 0x61:
	case 0x7F: break;
	case 0x40:
	case 0x41:
		DEBUG_addField(FIELD_VALUE, line, HEX4_FIELD, names[0], values[0]);
		DEBUG_addField(FIELD_VALUE, line, HEX4_FIELD, names[1], values[1]);
		DEBUG_addField(FIELD_VALUE, line, HEX4_FIELD, names[2], values[2]);
		DEBUG_addField(FIELD_VALUE, line, HEX4_FIELD, names[3], values[3]);
		break;
	case 0x42:
	case 0x43: {
		const char *colours[4] = { "Cs", "Cd", "0", ALARM("*RESERVED*") };
		const char *alphas[4] = { "As", "Ad", "FIX", ALARM("*RESERVED*") };
		DEBUG_addField(FIELD_VALUE, line, TEXT_FIELD, names[0], colours[values[0]]);
		DEBUG_addField(FIELD_VALUE, line, TEXT_FIELD, names[1], colours[values[1]]);
		DEBUG_addField(FIELD_VALUE, line, TEXT_FIELD, names[2], alphas[values[2]]);
		DEBUG_addField(FIELD_VALUE, line, TEXT_FIELD, names[3], colours[values[3]]);
		DEBUG_addField(FIELD_VALUE, line, HEX2_FIELD, names[4], values[4]);
		DEBUG_addField(FIELD_VALUE, line, "Cv=(%s-%s)*%s>>7+%s", colours[values[0]], colours[values[1]],
			alphas[values[2]], colours[values[3]]);
		if (values[0] == 3 || values[1] == 3 || values[2] == 3 || values[3] == 3)
			result |= GifMessage(5030, DEBUG_FATAL, "Reserved value used in alpha formula!");
		break;
	}
	case 0x44: {
		uint32 x, y;
		for (y = 0; y < 4; y++)
			for (x = 0; x < 4; x++) {
				int32 row = y >= 2 ? data[1] : data[0];
				int32 value;
				if (y & 1)
					row >>= 16;
				value = row >> (x * 4) & 7;
				if (row >> (x * 4) & 4)
					value |= 0xFFFFFFF8;
				sprintf(gDebugInitError, GREEN("%2.3f"), (float)value);
				DEBUG_addField(FIELD_VALUE, line, gDebugInitError);
			}
		break;
	}
	case 0x45: DEBUG_addField(FIELD_VALUE, line, TEXT_FIELD, names[0], values[0] ? "ON" : "OFF"); break;
	case 0x46: DEBUG_addField(FIELD_VALUE, line, TEXT_FIELD, names[0], values[0] ? "CLAMP" : "MASK"); break;
	case 0x47:
	case 0x48: {
		const char *alphaTests[8] = { "NEVER: all fail", "ALWAYS: all pass", "LESS: A < AREF pass",
			"LEQUAL: A <= AREF pass", "EQUAL: A == AREF pass", "GEQUAL: A >= AREF pass", "GREATER: A > AREF pass",
			"NOTEQUAL: A <> AREF pass" };
		const char *failures[4] = { "KEEP: FB & Z-Buff NOT updated", "FB_ONLY: Only F-Buff updated",
			"ZB_ONLY: Only Z-Buff updated", "RGB_ONLY: Only F-Buff RGB updated" };
		const char *depthTests[4] = { "NEVER: All fail", "ALWAYS: all pass", "GEQUAL: Z >= Z-Buff pass",
			"GREATER: Z > Z-Buff pass" };
		DEBUG_addField(FIELD_VALUE, line, TEXT_FIELD, names[0], values[0] ? "ON" : "OFF");
		DEBUG_addField(FIELD_VALUE, line, NUMBER_TEXT_FIELD, names[1], values[1], alphaTests[values[1]]);
		DEBUG_addField(FIELD_VALUE, line, HEX2_FIELD, names[2], values[2]);
		DEBUG_addField(FIELD_VALUE, line, NUMBER_TEXT_FIELD, names[3], values[3], failures[values[3]]);
		DEBUG_addField(FIELD_VALUE, line, TEXT_FIELD, names[4], values[4] ? "ON" : "OFF");
		DEBUG_addField(
			FIELD_VALUE, line, NUMBER_FIELD " (" CYAN("pixels w/dest A=%d pass") ")", names[5], values[5], values[5]);
		DEBUG_addField(FIELD_VALUE, line, TEXT_FIELD, names[6], values[6] ? "ON" : "OFF");
		DEBUG_addField(FIELD_VALUE, line, NUMBER_TEXT_FIELD, names[7], values[7], depthTests[values[7]]);
		break;
	}
	case 0x49:
	case 0x4A:
	case 0x4B: DEBUG_addField(FIELD_VALUE, line, NUMBER_FIELD, names[0], values[0]); break;
	case 0x4C:
	case 0x4D: {
		const char *format = GetPixelFormatName(values[2]);
		if (format == nil)
			format = ALARM("*UNKNOWN*");
		DEBUG_addField(
			FIELD_VALUE, line, HEX4_FIELD " [*2048=" GREEN("0x%08x") "]", names[0], values[0], values[0] << 11);
		DEBUG_addField(FIELD_VALUE, line, HEX2_FIELD " (=" GREEN("%d") " pixels)", names[1], values[1], values[1] << 6);
		DEBUG_addField(FIELD_VALUE, line, NUMBER_TEXT_FIELD, names[2], values[2], format);
		DEBUG_addField(FIELD_VALUE, line, HEX8_FIELD, names[3], values[3]);
		if (values[2] != 0 && values[2] != 1 && values[2] != 2 && values[2] != 0x0A && values[2] != 0x30 &&
			values[2] != 0x31 && values[2] != 0x32 && values[2] != 0x3A)
			result |= GifMessage(5030, DEBUG_FATAL, "Unknown pixel storage format");
		break;
	}
	case 0x4E:
	case 0x4F: {
		const char *format = GetPixelFormatName(values[1] | 0x30);
		if (format == nil)
			format = ALARM("*UNKNOWN*");
		DEBUG_addField(FIELD_VALUE, line, "%s=" GREEN("0x%04x") " [*2048=" GREEN("0x%06x") "]", names[0], values[0],
			values[0] << 11);
		DEBUG_addField(FIELD_VALUE, line, HEX2_TEXT_FIELD, names[1], values[1], format);
		DEBUG_addField(FIELD_VALUE, line, NUMBER_FIELD, names[2], values[2]);
		if (gGifVerbose)
			DEBUG_addField(
				FIELD_VALUE, line, "(" CYAN("%s") ")", values[2] ? "ZBuffer is NOT updated" : "ZBuffer is updated");
		if (GetPixelFormatName(values[1] | 0x30) == nil)
			result |= GifMessage(5030, DEBUG_FATAL, "Invalid Z pixel storage format");
		break;
	}
	case 0x50: {
		const char *source = GetPixelFormatName(values[2]);
		const char *dest = GetPixelFormatName(values[5]);
		if (source == nil)
			source = ALARM("*UNKNOWN*");
		if (dest == nil)
			dest = ALARM("*UNKNOWN*");
		DEBUG_addField(FIELD_VALUE, line, HEX4_FIELD, names[0], values[0]);
		DEBUG_addField(FIELD_VALUE, line, HEX4_FIELD, names[1], values[1]);
		DEBUG_addField(FIELD_VALUE, line, HEX2_TEXT_FIELD, names[2], values[2], source);
		DEBUG_addField(FIELD_VALUE, line, HEX4_FIELD, names[3], values[3]);
		DEBUG_addField(FIELD_VALUE, line, HEX4_FIELD, names[4], values[4]);
		DEBUG_addField(FIELD_VALUE, line, HEX2_TEXT_FIELD, names[5], values[5], dest);
		if (GetPixelFormatName(values[2]) == nil || values[2] == 0x12)
			result |= GifMessage(5030, DEBUG_FATAL, "Invalid source pixel storage format");
		if (GetPixelFormatName(values[5]) == nil || values[5] == 0x12)
			result |= GifMessage(5030, DEBUG_FATAL, "Invalid dest pixel storage format");
		break;
	}
	case 0x51: {
		const char *directions[4] = { "Upper Left -> Lower Right", "Lower Left -> Upper Right",
			"Upper Right -> Lower Left", "Lower Right -> Upper Left" };
		DEBUG_addField(FIELD_VALUE, line, HEX4_FIELD, names[0], values[0]);
		DEBUG_addField(FIELD_VALUE, line, HEX4_FIELD, names[1], values[0]);
		DEBUG_addField(FIELD_VALUE, line, HEX4_FIELD, names[2], values[0]);
		DEBUG_addField(FIELD_VALUE, line, HEX4_FIELD, names[3], values[0]);
		DEBUG_addField(FIELD_VALUE, line, TEXT_FIELD, names[4], directions[values[4]]);
		break;
	}
	case 0x52:
		DEBUG_addField(FIELD_VALUE, line, HEX4_FIELD, names[0], values[0]);
		DEBUG_addField(FIELD_VALUE, line, HEX4_FIELD, names[1], values[1]);
		break;
	case 0x53: {
		const char *directions[4] = { "Host -> Local", "Local -> Host", "Local -> Local", "Transmission disabled" };
		DEBUG_addField(FIELD_VALUE, line, NUMBER_TEXT_FIELD, names[0], values[0], directions[values[0]]);
		break;
	}
	case 0x54: DEBUG_addField(FIELD_VALUE, line, "DATA=" GREEN("%08x.%08x"), data[1], data[0]); break;
	case 0x60:
	case 0x62:
		DEBUG_addField(FIELD_VALUE, line, HEX8_FIELD, names[0], values[0]);
		DEBUG_addField(FIELD_VALUE, line, HEX8_FIELD, names[1], values[1]);
		DEBUG_addField(FIELD_VALUE, line, "(ID & IDMSK)=" GREEN("0x%08x"), values[0] & values[1]);
		break;
	case 0x80:
		DEBUG_addField(FIELD_VALUE, line, NUMBER_TEXT_FIELD, names[0], values[0], values[0] ? "ON" : "OFF");
		DEBUG_addField(FIELD_VALUE, line, NUMBER_TEXT_FIELD, names[1], values[1], values[1] ? "ON" : "OFF");
		DEBUG_addField(FIELD_VALUE, line, HEX_FIELD, names[2], values[2]);
		DEBUG_addField(FIELD_VALUE, line, NUMBER_TEXT_FIELD, names[3], values[3],
			values[3] ? "ALP Register value" : "Alpha Value of Rd Circuit1");
		DEBUG_addField(FIELD_VALUE, line, NUMBER_TEXT_FIELD, names[4], values[4], "Alpha Value of Read Circuit 2");
		DEBUG_addField(FIELD_VALUE, line, NUMBER_TEXT_FIELD, names[5], values[5],
			values[5] ? "Blended with backgrnd col" : "Blended with output of Rd Circuit 2");
		DEBUG_addField(FIELD_VALUE, line, HEX2_FIELD, names[6], values[6]);
		if (values[2] != 0)
			result |= GifMessage(5030, DEBUG_FATAL, "Invalid CRTMD value (should be 0)");
		break;
	case 0x82: {
		const char *powerModes[4] = { "ON", "STAND-BY", "SUSPEND", "OFF" };
		DEBUG_addField(
			FIELD_VALUE, line, NUMBER_TEXT_FIELD, names[0], values[0], values[0] ? "INTERLACE" : "NON-INTERLACE");
		DEBUG_addField(FIELD_VALUE, line, NUMBER_TEXT_FIELD, names[1], values[1], values[1] ? "FRAME" : "FIELD");
		DEBUG_addField(FIELD_VALUE, line, NUMBER_TEXT_FIELD, names[2], values[2], powerModes[values[2]]);
		break;
	}
	case 0x87:
	case 0x89: {
		const char *format = GetPixelFormatName(values[2]);
		if (format == nil)
			format = ALARM("*UNKNOWN*");
		DEBUG_addField(FIELD_VALUE, line, "%s=" GREEN("0x%04x") " [*2048=" GREEN("0x%06x") "]", names[0], values[0],
			values[0] << 11);
		DEBUG_addField(FIELD_VALUE, line, HEX2_FIELD, names[1], values[1]);
		DEBUG_addField(FIELD_VALUE, line, HEX2_TEXT_FIELD, names[2], values[2], format);
		DEBUG_addField(FIELD_VALUE, line,
			"DBX/Y=(" GREEN("0x%04x") ", " GREEN("0x%04x") ") = (" GREEN("%d") ", " GREEN("%d") ")", values[3],
			values[4], values[3], values[4]);
		if (values[2] != 0 && values[2] != 1 && values[2] != 2 && values[2] != 0x0A &&
			!(gGsRegisters[index].m_id == 7 && values[2] == 0x12))
			result |= GifMessage(5030, DEBUG_FATAL, "Invalid dest pixel storage format");
		break;
	}
	case 0x88:
	case 0x8A:
		DEBUG_addField(FIELD_VALUE, line, "DX/Y=(" GREEN("0x%04x") ", " GREEN("0x%04x") ")", values[0], values[1]);
		DEBUG_addField(FIELD_VALUE, line, "DW/H=(" GREEN("0x%04x") ", " GREEN("0x%04x") ")", values[2], values[3]);
		DEBUG_addField(FIELD_VALUE, line, HEX4_FIELD, names[4], values[4]);
		DEBUG_addField(FIELD_VALUE, line, HEX4_FIELD, names[5], values[5]);
		break;
	case 0x8B: {
		const char *alphaModes[4] = { "Input alpha written as is", "Value from RGB->LumY written",
			"Value from RGB->LumY/2 written", "Always 0" };
		const char *colourModes[4] = { "Input alpha written as is", "Value from RGB->LumY written to RGB",
			"Value from RGB->YCbCr written", "Input Alpha written to RGB resp." };
		DEBUG_addField(FIELD_VALUE, line, HEX4_FIELD, names[0], values[0]);
		DEBUG_addField(FIELD_VALUE, line, HEX2_FIELD, names[1], values[1]);
		DEBUG_addField(FIELD_VALUE, line, NUMBER_TEXT_FIELD, names[2], values[2], values[2] ? "OUT2" : "OUT1");
		DEBUG_addField(FIELD_VALUE, line, NUMBER_TEXT_FIELD, names[3], values[3], values[3] ? "FRAME" : "FIELD");
		DEBUG_addField(FIELD_VALUE, line, NUMBER_TEXT_FIELD, names[4], values[4], alphaModes[values[4]]);
		DEBUG_addField(FIELD_VALUE, line, NUMBER_TEXT_FIELD, names[5], values[5], colourModes[values[5]]);
		DEBUG_addField(FIELD_VALUE, line, "WDX/Y=(" GREEN("0x%04x") ", " GREEN("0x%04x") ")", values[6], values[7]);
		break;
	}
	case 0x8C:
		DEBUG_addField(FIELD_VALUE, line, "SX/Y=(" GREEN("0x%04x") ", " GREEN("0x%04x") ")", values[0], values[1]);
		DEBUG_addField(FIELD_VALUE, line, "WW/H=(" GREEN("0x%04x") ", " GREEN("0x%04x") ")", values[4], values[5]);
		DEBUG_addField(FIELD_VALUE, line, HEX_FIELD, names[2], values[2]);
		DEBUG_addField(FIELD_VALUE, line, HEX_FIELD, names[3], values[3]);
		break;
	case 0x8D:
		DEBUG_addField(FIELD_VALUE, line, NUMBER_TEXT_FIELD, names[0], values[0],
			values[0] ? "Write to mem is started from next frame" : "Write to mem is completed in the current frame");
		break;
	case 0x8E:
		DEBUG_addField(FIELD_VALUE, line,
			"RGB = (" GREEN("0x%02x") ", " GREEN("0x%02x") ", " GREEN("0x%02x") ") = (" GREEN("%d") ", " GREEN(
				"%d") ", " GREEN("%d") ")",
			values[0], values[1], values[2], values[0], values[1], values[2]);
		break;
	case 0xC0:
		DEBUG_addField(FIELD_VALUE, line, NUMBER_FIELD, names[0], values[0]);
		DEBUG_addField(FIELD_VALUE, line, NUMBER_FIELD, names[1], values[1]);
		DEBUG_addField(FIELD_VALUE, line, NUMBER_FIELD, names[2], values[2]);
		DEBUG_addField(FIELD_VALUE, line, NUMBER_FIELD, names[3], values[3]);
		DEBUG_addField(FIELD_VALUE, line, NUMBER_FIELD, names[4], values[4]);
		DEBUG_addField(FIELD_VALUE, line, NUMBER_FIELD, names[5], values[5]);
		break;
	case 0xC1: {
		const char *masks[2] = { "Not masked", "Masked" };
		DEBUG_addField(FIELD_VALUE, line, TEXT_FIELD, masks[values[0]]);
		DEBUG_addField(FIELD_VALUE, line, TEXT_FIELD, masks[values[1]]);
		DEBUG_addField(FIELD_VALUE, line, TEXT_FIELD, masks[values[2]]);
		DEBUG_addField(FIELD_VALUE, line, TEXT_FIELD, masks[values[3]]);
		break;
	}
	case 0xC4:
		DEBUG_addField(
			FIELD_VALUE, line, NUMBER_TEXT_FIELD, names[0], values[0], values[0] ? "Local -> Host" : "Host->Local");
		break;
	case 0xC8:
		DEBUG_addField(FIELD_VALUE, line, HEX8_FIELD, names[0], values[0]);
		DEBUG_addField(FIELD_VALUE, line, HEX8_FIELD, names[1], values[1]);
		DEBUG_addField(FIELD_VALUE, line, "(ID & IDMSK)=" GREEN("0x%08x"), values[0] & values[1]);
		break;
	case 0xFD: DEBUG_addField(FIELD_VALUE, line, "(This field of data was skipped by the GIF)"); break;
	case 0xFE:
		DEBUG_addField(FIELD_VALUE, line, "*GIFTAG* REGS field = 0xb (" ALARM("*RESERVED*") "). Skipping this field.");
		break;
	case 0xFF: DEBUG_addField(FIELD_VALUE, line, "GS %-10s", "NOP"); break;
	default:
		printf("Logic error, this case (0x%x) in disassembleRegister() should be caught.\n", gGsRegisters[index].m_id);
		DEBUG_ERROR(1027, ("Invalid GS register\n"));
	}
	return result;
}

// Which register of the GS a register of the GIF tag writes
uint32
GetGsRegister(int32 reg, uint32 *data, int32 packed)
{
	if (reg <= 10 || reg == 12 || reg == 13) {
		if (packed && (reg == 4 || reg == 5) && data[3] & 0x8000)
			return reg + 8; // without a kick
		return reg;
	}
	if (reg == 14) {
		if (packed)
			return data[2] & 0x7F;
		return 0xFF;
	}
	if (reg == 15)
		return 0xFF;
	return 11;
}

// A register in the REGLIST format. Not in the program: the linker removed it, only its texts are still there
// (0x3AAE30); the second one is also that of the next function. Name and body are guesses
int32
DisassembleReglist(uint32 reg, uint32 *data, char *line)
{
	int32 result = 0;
	uint32 id = GetGsRegister(reg, data, false);

	if (reg == 14)
		result = GifMessage(
			709, DEBUG_FATAL, "REGLIST mode GIF tag has a A+D setting in the REGS field. Treating as a NOP.");
	else if (reg == 11)
		result = GifMessage(710, DEBUG_FATAL, "Encountered *Reserved* (0xb) in GIFTAG REGS field. Treating as a NOP.");
	return result | disassembleRegister(id, data, line);
}

// A register in the PACKED format
//! @bug The fog of XYZF2 lands in the low bits of Z, the shift by 24 is missing.
int32
DisassemblePacked(uint32 reg, uint32 *data, char *line)
{
	uint32 words[2];
	int32 result = 0;
	uint32 id = GetGsRegister(reg, data, true);

	switch (reg) {
	case 0:
	case 6:
	case 7:
	case 8:
	case 9:
	case 12:
	case 13:
	case 15: result = disassembleRegister(id, data, line); break;
	case 1: {
		int32 i;
		words[0] = 0;
		for (i = 0; i < 4; i++)
			words[0] |= ((uint8 *)data)[i * 4] << (i * 8);
		words[1] = gGifQ;
		result = disassembleRegister(id, words, line);
		break;
	}
	case 2:
		gGifQ = data[2];
		line += sprintf(line, "  STQ encountered - setting internal GIF Q to " GREEN("%f") "\n", *(float *)&data[2]);
		result = disassembleRegister(id, data, line);
		break;
	case 3:
		words[0] = (data[0] & 0xFFFF) | (data[1] & 0xFFFF) << 16;
		words[1] = 0;
		result = disassembleRegister(id, words, line);
		break;
	case 4:
	case 5:
		words[0] = (data[0] & 0xFFFF) | (data[1] & 0xFFFF) << 16;
		if (reg == 4)
			words[1] = (data[2] >> 4 & 0xFFFFFF) | (data[3] >> 4 & 0xFF);
		else
			words[1] = data[2];
		result = disassembleRegister(id, words, line);
		break;
	case 10:
		words[0] = 0;
		words[1] = (data[3] & 0xFF0) << 20;
		result = disassembleRegister(id, words, line);
		break;
	case 14: result = disassembleRegister(data[2] & 0x7F, data, line); break;
	case 11:
		result = GifMessage(710, DEBUG_FATAL, "Encountered *Reserved* (0xb) in GIFTAG REGS field. Treating as a NOP.");
		result |= disassembleRegister(id, data, line);
		break;
	}
	return result;
}

// Behind this stood the functions that write a GIFTAG and go through a whole list of the DMA controller. The linker
// removed them; their texts are still at 0x3AAF50 to 0x3AB2C8, and this table, the FLG field of a GIFTAG. Name ours
const char *gGifModes[] = { "PACKED", "REGLIST", "IMAGE  ", "Disable" }; // 0x38D020
