 
#pragma once
#include <stdint.h>

#define WR_EXPECT_TIMESTAMP   0x3E563825u
#define WR_EXPECT_SIZEOFIMAGE 0x0056B000u
#define WR_EXPECT_ENTRY_RVA   0x001687A8u
static const uint8_t WR_ENTRY_FINGERPRINT[32] = {0x55,0x8B,0xEC,0x6A,0xFF,0x68,0x78,0xE6,0x5D,0x00,0x68,0xB4,0xA3,0x56,0x00,0x64,0xA1,0x00,0x00,0x00,0x00,0x50,0x64,0x89,0x25,0x00,0x00,0x00,0x00,0x83,0xEC,0x58};

 
#define G_PLAYER               0x006035F8u   
#define G_APPSTATE             0x00948224u   
#define G_SYS_INPUT            0x00948238u   
#define G_ELAPSED              0x009482DCu   
#define G_UI_SYSTEM            0x0094DCE8u   
#define G_SYS_MP               0x00948250u   
#define G_SYS_CLIENT           0x00948264u   
#define G_SYS_RENDER           0x00948244u   
#define G_TXM_MANAGER          0x00611FD8u   
#define G_STAT                 0x0060F098u   
#define G_HWND                 0x0060F2D8u   
#define G_MSG_SYSTEM           0x008B6720u   
#define G_REND_DRV             0x009344ECu   
#define G_FONT_MANAGER         0x00956F88u   
#define G_SCREEN_DX            0x0095CC40u   
#define G_CURSOR               0x0094837Cu   
#define G_CAMERA               0x00948228u   
#define G_SYS_SOUND            0x00948230u   
#define G_SNM_MANAGER          0x00612038u   
#define G_SCENE                0x0094821Cu   
#define G_SND_LOW              0x00612018u   
#define G_SYS_LEVEL            0x0094824Cu   
#define G_SYS_CINEMA           0x00948240u   
#define G_SYS_VIS              0x0094823Cu   
#define G_DOM_ARENA            0x0095D94Cu   
#define G_DOM_SPAWN            0x0095D96Cu   
#define G_DOM_CLEAN            0x00963450u   
#define G_DOM_ACT              0x00963468u   
#define G_DOM_TPT              0x00963470u   
#define G_DOM_KILL             0x009635DCu   
#define G_SCENE_NAME           0x00948118u   
#define G_PLR_CTRL_FORW        0x00603528u   
#define G_PLR_CTRL_SIDE        0x006035F0u   
#define G_TIME_SCALE           0x005F72A0u   
#define G_ENT_CLASS_COUNT      0x00940C28u   
#define G_DOM_MSG              0x0060F030u   
#define G_DOM_SECRET           0x0060F02Cu   
#define G_AIM_INFO             0x009483ACu   
#define G_AIM_ENT              0x009483A8u   
#define G_AIM_POINT            0x0094838Cu   
#define G_ENT_CLASS_TABLE      0x00940C30u   

 
#define F_SET_TIME_SCALE       0x004FC940u   
#define F_GET_TIME_SCALE       0x004FC970u   
#define F_PLR_ACTIVATE_PWR     0x00422160u   
#define F_PLR_UPDATE_TIMERS    0x00421B50u   
#define F_PLR_PROCESS_INPUT    0x0041C960u   
#define F_NPC_START_DEATH      0x00530BE0u   
#define F_WPN_RECHARGE         0x00415250u   
#define F_RELEM_SET_TEXTW      0x00514570u   
#define F_TXM_ADD              0x004A47B0u   
#define F_ANIM_GET_POS         0x004C3C90u   
#define F_ANIM_GET_DIR         0x004C3CA0u   
#define F_ANIM_SET_DIR_XZ      0x004C3990u   
#define F_ENT_REGISTER_CLASS   0x004F56F0u   
#define F_ANIM_SET_SEQ         0x004C4E50u   
#define F_TPL_FIND_SEQ         0x004C2D30u   
#define F_APNAME_SET           0x004A09F0u   
#define F_FNM_FIND_DISC        0x004ECAD0u   
#define F_CAM_GET_ORIGIN       0x00553770u   
#define F_WPN_ORG_DIR_TIP      0x0052E5A0u   
#define F_LVL_FIND_TPL         0x00521AC0u   
#define F_SCN_CREATE_INST      0x004DDD20u   
#define F_SCN_DESTROY_INST     0x004DE390u   
#define F_ANIM_INVALIDATE      0x004C3030u   
#define F_ENT_CLASS_TPL        0x004F5F80u   
#define F_ENT_CREATE           0x004F5C80u   
#define F_ANIM_CREATE_DATA     0x004C4E10u   
#define F_MATR_LCS2WCS_VZ      0x0054B350u   
#define F_ANIM_GET_RIGHT       0x004C3CC0u   
#define F_GSL_SAVE             0x0051A740u   
#define F_GSL_LOAD             0x0051A9B0u   
#define F_SET_COLOR_FULLSCR    0x00506C70u   
#define F_ENT_FIND_NEXT        0x004F6070u   
#define F_ANIM_NAME_CLASS      0x005352B0u   
#define F_ANIM_SET_POS         0x004C3960u   
#define F_ANIM_TRANSLATE       0x004C3850u   
#define F_ANIM_ROTATE_X        0x004C37C0u   
#define F_ANIM_ROTATE_Y        0x004C37F0u   
#define F_NPC_SET_POS_ROOTED   0x00535470u   
#define F_NPC_ENEMY_ASSIGN     0x00531230u   
#define F_DMG_CTOR             0x0052F190u   
#define F_MSG_SEND             0x004BE930u   
#define F_CAM_SET_FOV          0x00551CE0u   
#define F_CAM_GET_ORIGIN       0x00553770u   
#define F_CAM_GET_LOOKAT       0x00553300u   
#define F_CAM_SHOOT_NOTIFY     0x004288F0u   
#define F_PLR_CLEAR_ZOOM       0x00422060u   
#define F_WPN_SET_RATE         0x004152F0u   
#define F_WPN_ENABLE           0x004037F0u   
#define F_FONT_GET             0x00518200u   
#define F_FONT_PRINTW          0x00518000u   
#define F_FONT_SIZEW           0x00517BD0u   
#define F_REND_QUAD            0x004DA3F0u   
#define F_REND_CFG_MTL1        0x004DAF10u   
#define F_SND_DESCR3D_CTOR     0x00426280u   
#define F_SND_LINK             0x004A1D20u   
#define F_SND_CHN_CTOR         0x004A20B0u   
#define F_SND_ADD_CHANNEL      0x004FEB30u   
#define F_OPERATOR_NEW         0x005676A0u   
#define F_CAM_SET_ASPECT       0x00551BE0u   
#define F_UI_FIND              0x005038C0u   
#define F_UIR_SET_COLOR        0x00514BB0u   
#define F_UIR_SET_TCOLOR       0x00514BF0u   
#define F_UIR_SET_TEX          0x00514C30u   
#define F_UIR_SET_ALPHA        0x00514C70u   
#define F_UH_SHOW_PAIN         0x0048B4A0u   
#define F_REND_LINE            0x004D8B50u   
#define F_CAM_XFORM_POINT      0x00553320u   
#define F_CAM_PROJ_POINT       0x00561550u   
#define F_OBJ_GET_CENTER       0x004D1800u   
#define F_SCN_SHOOT_RAY        0x004CF890u   
#define F_CAM_SET_VIEWWINDOW   0x00552040u   
#define F_UI_RESIZE            0x005049D0u   
#define F_SCN_GET_CDT_FACE     0x004CCB10u   
#define F_MP_NEXT_PLAYER       0x004FBDA0u   
#define F_SND_INVALIDATE       0x004A7D60u   
#define F_SND_PLAY3D           0x004FF420u   
#define F_FIND_DISC            0x004ECAD0u   
#define F_FIO_DISK_INIT        0x004D8190u   
#define F_FIO_DISK_TERM        0x004D8290u   
#define F_FIO_MEM_INIT         0x004D84C0u   
#define F_FIO_IS_EXIST         0x004D7A00u   

#define WR_VTABLE_NAME_COUNT 774
#ifdef WR_WANT_VTABLE_NAMES
typedef struct { uint32_t vt; const char *name; } wrVtName;
static const wrVtName WR_VTABLE_NAMES[] = {
    {0x005CE368u, "sncSOUND_DESCR_3D"},
    {0x005CE370u, "pwpACD_PJL"},
    {0x005CE400u, "pjlPJL<struct pwpACD_PJL_SFX>"},
    {0x005CE490u, "pwpACD_EXPLOSION"},
    {0x005CE508u, "m3dSPL_LINEAR1D"},
    {0x005CE534u, "pwpACD_SMOKE"},
    {0x005CE56Cu, "pwpACD_DROPS"},
    {0x005CE5A8u, "pwpACD_PJL_DROPS"},
    {0x005CE5DCu, "animCTRL_3D_FOLLOW"},
    {0x005CE5F0u, "pteSPOT_ANIM"},
    {0x005CE65Cu, "m3dCTRL_1D_SPL"},
    {0x005CE674u, "m3dCTRL_TIME"},
    {0x005CE68Cu, "pwpACD_EXPL_SMOKE"},
    {0x005CE6D8u, "pwpACD_EXPL_DROPS"},
    {0x005CE720u, "m3dSPL"},
    {0x005CE750u, "sncSOUND_DESCR"},
    {0x005CE758u, "pwpACIDGUN"},
    {0x005CE820u, "pwpWEAPON"},
    {0x005CE8F0u, "pwpAMG_PJL"},
    {0x005CE980u, "pjlPJL<struct pwpAMG_PJL_SFX>"},
    {0x005CEA10u, "pwpAMG_PJL_EXPL"},
    {0x005CEA88u, "sncCHANNEL_SPH"},
    {0x005CEAC0u, "sncCHANNEL_3D"},
    {0x005CEAF8u, "pwpATOMICGUN_FLAME"},
    {0x005CEB28u, "pwpAMG_PJL_FLAME"},
    {0x005CEB5Cu, "pwpAMG_PJL_EXPL_FLAME"},
    {0x005CEB90u, "pwpAMG_PJL_EXPL_SMOKE"},
    {0x005CEBC0u, "pwpATOMICGUN"},
    {0x005CEC90u, "pwpBMB_PJL"},
    {0x005CED10u, "pwpBMB_PJL_EXPL"},
    {0x005CED8Cu, "pwpBMB_PJL_EXPL_SMOKE"},
    {0x005CEDC4u, "pwpBMB_PJL_EXPL_FLAME"},
    {0x005CEE14u, "pwpBMB_PJL_EXPL_GRIT"},
    {0x005CEE44u, "m3dBOX"},
    {0x005CEE78u, "m3dVOL"},
    {0x005CEEB0u, "pwpBOMB"},
    {0x005CEF80u, "pwpBSK_BULLET"},
    {0x005CF010u, "pjlPJL<struct pwpBSK_PJL_SFX>"},
    {0x005CF0A0u, "pwpBASOOKA"},
    {0x005CF174u, "pwpBSK_EXPLOS"},
    {0x005CF1ACu, "pwpBSK_TRAIL"},
    {0x005CF1F8u, "pwpMCG_HIT"},
    {0x005CF270u, "pwpBULLET_WPN"},
    {0x005CF368u, "entCDT_REFINE_EXCL"},
    {0x005CF370u, "cdtREFINE"},
    {0x005CF378u, "plrCDT_REFINE_NPC"},
    {0x005CF384u, "pwpMCG_PARTS"},
    {0x005CF3B4u, "pwpMCG_SMOKE"},
    {0x005CF3E8u, "pwpMCG_SHELL"},
    {0x005CF41Cu, "pwpMCG_MUZZLE_SMOKE"},
    {0x005CF458u, "pwpCOLT"},
    {0x005CF558u, "pwpCROSSBOW_PJL"},
    {0x005CF5E8u, "pjlPJL<struct pwpCRB_PJL_SFX>"},
    {0x005CF678u, "pwpCRB_EXPLOSION"},
    {0x005CF6ECu, "pwpCRB_EXPL_SPARKS"},
    {0x005CF724u, "pwpCRB_EXPL_FLAME"},
    {0x005CF758u, "pwpCROSSBOW"},
    {0x005CF830u, "pwpMACHINEGUN"},
    {0x005CF950u, "pwpMEDUSA_PJL"},
    {0x005CF9E0u, "pjlPJL<struct pwpMDG_PJL_SFX>"},
    {0x005CFA70u, "pwpMEDUSA"},
    {0x005CFB40u, "m3dCTRL_COLOR_SPL"},
    {0x005CFB54u, "m3dSPL_COLOR"},
    {0x005CFB94u, "pwpMDG_SHOOT_CLOUD_EMITTER"},
    {0x005CFBC8u, "pwpMDG_SHOOT_EXPLODE_EMITTER"},
    {0x005CFC14u, "pwpMNG_SHELL"},
    {0x005CFC48u, "pwpMNG_SMOKE"},
    {0x005CFC78u, "pwpMINIGUN"},
    {0x005CFD70u, "pwpMNG_MOD_FLARE"},
    {0x005CFDA8u, "pwpSTG"},
    {0x005CFEACu, "pwpSTG_SPARKLE_1"},
    {0x005CFEDCu, "pwpSTG_SPARKLE_2"},
    {0x005CFF18u, "pwpSVL_HIT"},
    {0x005CFF90u, "pwpSHOVEL"},
    {0x005D0058u, "pwpSVL_SCORCHMARK"},
    {0x005D00C4u, "pwpSVL_PARTS"},
    {0x005D00F4u, "pwpSVL_SMOKE"},
    {0x005D0124u, "pwpSVL_SPARKS"},
    {0x005D016Cu, "objFILTER_SET_TRANSP_LAST"},
    {0x005D0178u, "pwpOPP_ACD_EXPLODE"},
    {0x005D01E4u, "pwpMDG_SHOOT_TARGET_SFX_EMITTER"},
    {0x005D0220u, "pwpOPP_ACD_EXPL_SMOKE"},
    {0x005D0258u, "pwpOPP_ACD_EXPL_SPLASH"},
    {0x005D0294u, "pwpOPP_ACD_EXPL_DROPS"},
    {0x005D02D0u, "pwpOPP_ACD_EXPL_PARTS"},
    {0x005D0304u, "pwpOPP_ACD_EXPL_BLOOD_FLY"},
    {0x005D0334u, "pwpOPP_ACD_EXPL_BLOOD_HIT"},
    {0x005D036Cu, "pwpOPP_ACD_EXPL_BLOOD_SPLASH"},
    {0x005D039Cu, "pwpOPP_BURN"},
    {0x005D03D0u, "minoREGEN_CHROME"},
    {0x005D045Cu, "rgdSHATTER_RIGID_START"},
    {0x005D0480u, "pwpOPP_SFX"},
    {0x005D04F4u, "pwpWSFX_SPLASH_PART"},
    {0x005D0524u, "pwpWSFX_SPLASH_RIPPLES"},
    {0x005D055Cu, "pwpWSFX_EXPL_PART_1"},
    {0x005D0598u, "pwpWSFX_EXPL_PART_2"},
    {0x005D05C8u, "pwpWSFX_SPLASH"},
    {0x005D0630u, "pwpWSFX_EXPL"},
    {0x005D06A8u, "plrPLAYER"},
    {0x005D07C8u, "plrPLAYER_COMMON"},
    {0x005D08F0u, "objFILTER_HIDDEN_NAME"},
    {0x005D0920u, "plrCDT_REFINE"},
    {0x005D0930u, "m3dSPHERE"},
    {0x005D0980u, "plrCDT_REFINE_BUTTON"},
    {0x005D09A8u, "plrPLAYER_MP"},
    {0x005D0AC8u, "plrPOWERUP_EMITTER"},
    {0x005D0B2Cu, "m3dSPL_BEZIER2D"},
    {0x005D0B80u, "plrBLOOD_HANDS"},
    {0x005D0BF0u, "plrWPN_CHROME"},
    {0x005D0C70u, "aisATLAS_SHATTER_RIGID_START"},
    {0x005D0CA0u, "aisATLAS"},
    {0x005D0E84u, "aisDISKBL_SHATTER_RIGID_START"},
    {0x005D0EA8u, "aisDISKBL"},
    {0x005D1088u, "aisPERSEUS"},
    {0x005D1268u, "aisSPHINX_PARTS"},
    {0x005D1298u, "aisSPHINX_SMOKE"},
    {0x005D12C8u, "aisSPHINX"},
    {0x005D14A0u, "pjlSPHINX"},
    {0x005D1538u, "pjlPJL<struct pjlSPHINX_SFX>"},
    {0x005D15D0u, "aisSHATTER_RIGID_START"},
    {0x005D15F0u, "aisSTATUE"},
    {0x005D17C8u, "aisSHATTER"},
    {0x005D17D8u, "cgmWED_3D"},
    {0x005D1800u, "cgmWED_SYS"},
    {0x005D1828u, "aisSTATUE_BREAK_PART_SFX"},
    {0x005D1890u, "aisSTATUE_PARTS"},
    {0x005D18C0u, "aisSTATUE_SMOKE"},
    {0x005D18F8u, "atlasBALL"},
    {0x005D1998u, "diskblDISK_SFX_FLAME"},
    {0x005D19C8u, "diskblDISK"},
    {0x005D1A60u, "pjlPJL<struct diskblDISK_SFX>"},
    {0x005D1B00u, "aiAMUR_GENERIC"},
    {0x005D1CD0u, "pjlAMUR_ARROW"},
    {0x005D1D70u, "pjlPJL<struct pjlARROW_GENERIC_SFX>"},
    {0x005D1E10u, "aiBIRD"},
    {0x005D1FD4u, "aiAREA"},
    {0x005D200Cu, "scnDOMAIN"},
    {0x005D2050u, "aiCENT"},
    {0x005D2220u, "aiCERBER_GENERIC"},
    {0x005D23F0u, "pjlCERBER_FIREBALL"},
    {0x005D2488u, "pjlPJL<struct pjlCERBER_FIREBALL_SFX>"},
    {0x005D2518u, "pjlCERBER_ACID"},
    {0x005D25B0u, "pjlPJL<struct pjlCERBER_ACID_SFX>"},
    {0x005D2654u, "pjlCERBER_BURN"},
    {0x005D268Cu, "pjlCERBER_ACID_EMITTER"},
    {0x005D26D0u, "aiCROC"},
    {0x005D28A0u, "pjlSTONE"},
    {0x005D2938u, "pjlPJL<struct pjlSFX_NONE>"},
    {0x005D2A00u, "aiCYCLOP"},
    {0x005D2BD8u, "aiCYCLOP_REFINE"},
    {0x005D2BE8u, "aiGEFEST_GENERIC"},
    {0x005D2DD0u, "aiGEFEST_CARBONS"},
    {0x005D2E00u, "aiGEFEST_BOWL_CARBONS"},
    {0x005D2E30u, "aiGEFEST_BOWL_GLOW"},
    {0x005D2E60u, "pjlGEFEST"},
    {0x005D2EF8u, "pjlPJL<struct pjlGEFEST_SFX>"},
    {0x005D2F90u, "pjlGEFEST_SFX_TRAIL"},
    {0x005D2FD8u, "aiGLAD_KNIFE"},
    {0x005D31A0u, "pjlKNIFE"},
    {0x005D3238u, "pjlPJL<struct pjlSFX_TRAIL>"},
    {0x005D32D8u, "aiGLAD_MACE"},
    {0x005D34A0u, "aiGLAD_MACE_APPEAR_GLOW"},
    {0x005D34D0u, "pjlMACE"},
    {0x005D3568u, "pjlPJL<struct pjlMACE_SFX>"},
    {0x005D35FCu, "pjlMACE_TRAIL"},
    {0x005D3638u, "aiMEDUSA"},
    {0x005D3808u, "pjlMEDUSA"},
    {0x005D38A0u, "pjlPJL<struct pjlMEDUSA_SFX>"},
    {0x005D3930u, "pjlMEDUSA_SFX_FIRE"},
    {0x005D3960u, "pjlMEDUSA_SFX_TRAIL"},
    {0x005D39A8u, "aiMINO"},
    {0x005D3B78u, "aiMINO_ATRIUM"},
    {0x005D3D58u, "physDRIFT_MATH"},
    {0x005D3D78u, "physMATH"},
    {0x005D3DB0u, "aiCDT_REFINE"},
    {0x005D3DC8u, "aiRAT"},
    {0x005D3F8Cu, "aiDMG_DISPATCHER_TO_SIBLING"},
    {0x005D3FA8u, "aiSATYR"},
    {0x005D4180u, "pjlARROW_TRAIL"},
    {0x005D41B0u, "pjlSATYR_ARROW"},
    {0x005D4264u, "aiSKEL_RIGID_START"},
    {0x005D4280u, "aiSKEL_SPEAR"},
    {0x005D4458u, "pjlSPEAR"},
    {0x005D44F8u, "pjlPJL<struct pjlSPEAR_SFX>"},
    {0x005D4590u, "pjlSPEAR_TRAIL"},
    {0x005D45C8u, "aiSKEL_SWORD"},
    {0x005D47B0u, "aiSKETAVR"},
    {0x005D4978u, "pjlTRIDENT"},
    {0x005D4A28u, "aiTIGER"},
    {0x005D4C10u, "aiZEVS_DEATH_SFX_STARS"},
    {0x005D4C4Cu, "aiZEVS_DEATH_SFX_LGTN"},
    {0x005D4C80u, "aiZEVS"},
    {0x005D4E50u, "pjlZEVS"},
    {0x005D4EE8u, "pjlPJL<struct pjlZEVS_SFX>"},
    {0x005D4F78u, "pjlZEVS_SFX_FIRE"},
    {0x005D4FA8u, "pjlZEVS_SFX_TRAIL"},
    {0x005D4FE0u, "birdEGG_TRAIL"},
    {0x005D5010u, "birdEGG_SPARKS_1"},
    {0x005D5040u, "birdEGG_SPARKS_1_TRAIL"},
    {0x005D5070u, "birdEGG_SPARKS_2"},
    {0x005D50A0u, "birdEGG_SPARKS_2_TRAIL"},
    {0x005D50D0u, "birdEGG"},
    {0x005D5168u, "pjlPJL<struct birdEGG_PJL_SFX>"},
    {0x005D51F8u, "birdEGG_SFX"},
    {0x005D5278u, "minoAX_TRAIL_EMITTER"},
    {0x005D52A8u, "minoAX"},
    {0x005D5340u, "pjlPJL<struct minoAX_TRAIL>"},
    {0x005D53E0u, "wrsfxALTAR"},
    {0x005D5454u, "wrsfxALTAR_LIGHTNING_2"},
    {0x005D5484u, "wrsfxALTAR_LIGHTNING_1"},
    {0x005D54B4u, "wrsfxALTAR_FIREBALL_EMITTER"},
    {0x005D54E4u, "wrsfxALTAR_EXPLOSION_EMITTER"},
    {0x005D5514u, "wrsfxALTAR_NPC_EMITTER"},
    {0x005D5548u, "wrsfxALTAR_FIREBALL"},
    {0x005D55D0u, "objFILTER_PART_SOURCE"},
    {0x005D55D8u, "wrsfxSCORCHMARK"},
    {0x005D5644u, "wrsfxAPPEAR_CLOUD"},
    {0x005D5674u, "wrsfxAPPEAR_LARGE_PART"},
    {0x005D56A4u, "wrsfxAPPEAR_SMALL_PART"},
    {0x005D56D8u, "wrsfxAPPEAR"},
    {0x005D5744u, "wrsfxATLAS_GLOBE_APPEAR_LGTN"},
    {0x005D5778u, "wrsfxATLAS_GLOBE_APPEAR_SPHERE"},
    {0x005D57ACu, "wrsfxATLAS_GLOBE_LAND_FLASH"},
    {0x005D57E0u, "wrsfxATLAS_GLOBE_APPEAR"},
    {0x005D5848u, "wrsfxATLAS_GLOBE_LAND"},
    {0x005D58B8u, "wrsfxBARREL_EXPLODE"},
    {0x005D5920u, "wrsfxBARREL_EXPLODE_FIRE_SRC"},
    {0x005D5950u, "wrsfxBARREL_EXPLODE_FIRE"},
    {0x005D5980u, "wrsfxBARREL_EXPLODE_GLOW"},
    {0x005D59B0u, "wrsfxBARREL_EXPLODE_PARTS"},
    {0x005D59ECu, "wrsfxBIRD_DEATH_EMITTER"},
    {0x005D5A20u, "wrsfxBIRD_DEATH"},
    {0x005D5A90u, "wrsfxBLOOD_SURF"},
    {0x005D5B04u, "wrsfxBLOOD_AIR"},
    {0x005D5B38u, "wrsfxBLOOD_AIR_SURF"},
    {0x005D5BA8u, "wrsfxCHUNK"},
    {0x005D5C2Cu, "wrsfxBRIDGE_CRASH_DUST"},
    {0x005D5C60u, "wrsfxBRIDGE_CRASH"},
    {0x005D5CC8u, "wrsfxBRIDGE"},
    {0x005D5D40u, "wrsfxCERBER_FIREBALL_EXPL_SPARKS"},
    {0x005D5D70u, "wrsfxCERBER_FIREBALL_EXPL_BURN"},
    {0x005D5DA4u, "wrsfxCERBER_FIREBALL_EXPL_GLOW"},
    {0x005D5DD4u, "wrsfxCERBER_ACID_EXPL_SMOKE"},
    {0x005D5E08u, "wrsfxCERBER_ACID_EXPL_GLOW"},
    {0x005D5E38u, "wrsfxCERBER_FIREBALL_EXPL"},
    {0x005D5EA0u, "wrsfxCERBER_ACID_EXPL"},
    {0x005D5F0Cu, "wrsfxCYCLOP_WALK_GRIT"},
    {0x005D5F3Cu, "wrsfxCYCLOP_WALK_CLOUD"},
    {0x005D5F78u, "wrsfxCYCLOPMINI_WALK_GRIT"},
    {0x005D5FA8u, "wrsfxCYCLOPMINI_WALK_CLOUD"},
    {0x005D5FDCu, "wrsfxCYCLOP_HIT_DUST"},
    {0x005D6010u, "wrsfxCYCLOP_HIT_GRIT"},
    {0x005D6044u, "wrsfxCYCLOPMINI_HIT_DUST"},
    {0x005D6074u, "wrsfxCYCLOPMINI_HIT_GRIT"},
    {0x005D60A4u, "wrsfxCYCLOP_DEATH_SMOKE"},
    {0x005D60DCu, "wrsfxCYCLOP_DEATH_GRIT"},
    {0x005D6110u, "wrsfxCYCLOPMINI_DEATH_SMOKE"},
    {0x005D6140u, "wrsfxCYCLOPMINI_DEATH_GRIT"},
    {0x005D6170u, "wrsfxCYCLOP_WALK"},
    {0x005D61D8u, "wrsfxCYCLOP_HIT"},
    {0x005D6240u, "wrsfxCYCLOP_DEATH"},
    {0x005D62ACu, "wrsfxDESTROY_BARREL_DMG_DISPATCHER"},
    {0x005D62B0u, "wrsfxDESTROY_FLAME_PART"},
    {0x005D62E0u, "wrsfxDESTROY_FLAME_PART_TRAIL"},
    {0x005D6310u, "wrsfxDESTROY_VASE_PARTS"},
    {0x005D6340u, "wrsfxDESTROY_VASE_SMOKE"},
    {0x005D6370u, "wrsfxDESTROY_VASE"},
    {0x005D63F8u, "wrsfxDESTROY_TRIPOD"},
    {0x005D6480u, "wrsfxDESTROY_MIRROR"},
    {0x005D6508u, "wrsfxDESTROY_BARREL"},
    {0x005D65A0u, "wrsfxDISCUS_LAND_CLOUD"},
    {0x005D65D0u, "wrsfxDISCUS_LAND_GRIT"},
    {0x005D6604u, "wrsfxDISCUS_LAND_SPARKS"},
    {0x005D6638u, "wrsfxDISCUS_LAND"},
    {0x005D66A8u, "wrsfxDUST"},
    {0x005D6714u, "wrsfxDUST_CLOUD"},
    {0x005D674Cu, "wrsfxFLAME_SPARKS"},
    {0x005D6788u, "wrsfxFLAME_SMOKE"},
    {0x005D67B8u, "wrsfxFLAME"},
    {0x005D6820u, "m3dCTRL_COLOR_NOISE"},
    {0x005D6840u, "wrsfxFLARE"},
    {0x005D68B8u, "wrsfxFOUNTAIN_TOP_EMITTER"},
    {0x005D68E8u, "wrsfxFOUNTAIN_TOP_EMITTER_C"},
    {0x005D6918u, "wrsfxFOUNTAIN_MED_EMITTER"},
    {0x005D694Cu, "wrsfxFOUNTAIN_MED_EMITTER_C"},
    {0x005D697Cu, "wrsfxFOUNTAIN_BOT_EMITTER"},
    {0x005D69ACu, "wrsfxFOUNTAIN_BOT_EMITTER_C"},
    {0x005D69DCu, "wrsfxFOUNTAIN_DROPS_EMITTER"},
    {0x005D6A10u, "wrsfxFOUNTAIN"},
    {0x005D6A84u, "wrsfxGEFEST_HIT_LGTN"},
    {0x005D6AB8u, "wrsfxGEFEST_HIT_GLOW"},
    {0x005D6AE8u, "wrsfxGEFEST_HIT_SPARKS"},
    {0x005D6B18u, "wrsfxGEFEST_EXPL_PARTS"},
    {0x005D6B48u, "wrsfxGEFEST_EXPL_SMOKE"},
    {0x005D6B78u, "wrsfxGEFEST_EXPL_GLOW"},
    {0x005D6BA8u, "wrsfxGEFEST_HIT"},
    {0x005D6C10u, "wrsfxGEFEST_EXPL"},
    {0x005D6C80u, "wrsfxGLAD_MACE_EXPL_BURN"},
    {0x005D6CB0u, "wrsfxGLAD_MACE_EXPL_GLOW"},
    {0x005D6CE0u, "wrsfxGLAD_MACE_EXPL_SPARKS"},
    {0x005D6D10u, "wrsfxGLAD_MACE_EXPL_BURN1"},
    {0x005D6D40u, "wrsfxGLAD_MACE_EXPL"},
    {0x005D6DB0u, "wrsfxITEM"},
    {0x005D6E28u, "wrsfxITEM_SPARKS"},
    {0x005D6E88u, "wrsfxLAVA_START_BURN"},
    {0x005D6EB8u, "wrsfxLAVA_START_PARTS"},
    {0x005D6EE8u, "wrsfxLAVA_TRAIL_BURN"},
    {0x005D6F18u, "wrsfxLAVA_TRAIL_PARTS"},
    {0x005D6F48u, "wrsfxLAVA_EXPL_GLOW"},
    {0x005D6F78u, "wrsfxLAVA_EXPL_BURN"},
    {0x005D6FA8u, "wrsfxLAVA_EXPL_SPARKS"},
    {0x005D6FE0u, "wrsfxLAVA_START"},
    {0x005D7048u, "wrsfxLAVA_PJL"},
    {0x005D70D8u, "pjlPJL<struct wrsfxLAVA_TRAIL>"},
    {0x005D7168u, "wrsfxLAVA_EXPL"},
    {0x005D71D0u, "wrsfxLAVA"},
    {0x005D7240u, "waterLIQUID"},
    {0x005D72B4u, "wrsfxMEDUSA_EXPL_FIRE_SRC"},
    {0x005D72E4u, "wrsfxMEDUSA_EXPL_FIRE"},
    {0x005D7318u, "wrsfxMEDUSA_EXPL_SPARKS"},
    {0x005D7348u, "wrsfxMEDUSA_DEATH_LGTN"},
    {0x005D737Cu, "wrsfxMEDUSA_DEATH_GLOW"},
    {0x005D73ACu, "wrsfxMEDUSA_DEATH_SMOKE_SRC"},
    {0x005D73DCu, "wrsfxMEDUSA_DEATH_SMOKE"},
    {0x005D740Cu, "wrsfxMEDUSA_DEATH_SPARKS"},
    {0x005D7440u, "wrsfxMEDUSA_EXPL"},
    {0x005D74B8u, "wrsfxMEDUSA_DEATH"},
    {0x005D7538u, "chdMELT"},
    {0x005D7554u, "chdDEFORM"},
    {0x005D7578u, "wrsfxMIRRORS_EMITTER"},
    {0x005D75A8u, "wrsfxMIRRORS"},
    {0x005D7618u, "wrsfxNICHE_EXPLODE"},
    {0x005D7684u, "wrsfxNICHE_EXPLODE_GRIT1"},
    {0x005D76B4u, "wrsfxNICHE_EXPLODE_GRIT2"},
    {0x005D76E8u, "wrsfxNICHE_EXPLODE_DUST"},
    {0x005D7720u, "wrsfxOPP_APPEAR"},
    {0x005D7788u, "wrsfxOPP_APPEAR_GLOW"},
    {0x005D77B8u, "wrsfxOPP_APPEAR_LGTN"},
    {0x005D77F0u, "wrsfxPERSEUS_LIGHTNING"},
    {0x005D7820u, "wrsfxPERSEUS_SPARKS"},
    {0x005D7858u, "wrsfxPERSEUS"},
    {0x005D78C4u, "wrsfxPJL_TRAIL"},
    {0x005D7900u, "wrsfxPORTAL"},
    {0x005D7968u, "wrsfxPORTAL_VIEW"},
    {0x005D79E0u, "wrsfxPORTAL_FLAME"},
    {0x005D7A10u, "wrsfxPORTAL_SPARKS"},
    {0x005D7A4Cu, "wrsfxRAT_SPARKS_EMITTER"},
    {0x005D7A7Cu, "wrsfxRAT_EXPL_BURN"},
    {0x005D7AACu, "wrsfxRAT_EXPL_SMOKE"},
    {0x005D7AE4u, "wrsfxRAT_EXPL_GLOW"},
    {0x005D7B18u, "wrsfxRAT_EXPL"},
    {0x005D7B80u, "wrsfxRAT_SPARKS"},
    {0x005D7BECu, "wrsfxSATIR_ARROW_LAND_CLOUD"},
    {0x005D7C1Cu, "wrsfxSATIR_ARROW_LAND_GRIT"},
    {0x005D7C50u, "wrsfxSATIR_ARROW_LAND"},
    {0x005D7CC4u, "wrsfxSKELETON_SPEAR_APPEAR_CYL"},
    {0x005D7CF8u, "wrsfxSKELETON_SPEAR_LAND_GRIT"},
    {0x005D7D28u, "wrsfxSKELETON_SPEAR_LAND_CLOUDS"},
    {0x005D7D60u, "wrsfxSKELETON_DEATH_SHARD"},
    {0x005D7D94u, "wrsfxSKELETON_DEATH_DUST"},
    {0x005D7DC8u, "wrsfxSKELETON_DEATH"},
    {0x005D7E30u, "wrsfxSKELETON_SPEAR_APPEAR"},
    {0x005D7E98u, "wrsfxSKELETON_SPEAR_LAND"},
    {0x005D7F04u, "wrsfxSPHINX_EXPL_SPARKS"},
    {0x005D7F34u, "wrsfxSPHINX_EXPL_SMOKE"},
    {0x005D7F68u, "wrsfxSPHINX_EXPL"},
    {0x005D7FD4u, "wrsfxTRALTAR_PLAYER_GLOW"},
    {0x005D8004u, "wrsfxTRALTAR_TRAIL_EMITTER"},
    {0x005D8038u, "wrsfxTRADING_ALTAR"},
    {0x005D80B0u, "dynDYNAMIC"},
    {0x005D8130u, "wrsfxTREASURE"},
    {0x005D81A4u, "wrsfxTREASURE_SPARKS_1"},
    {0x005D81D4u, "wrsfxTREASURE_SPARKS_2"},
    {0x005D8210u, "wrsfxWATER"},
    {0x005D8278u, "wrsfxWATER_STREAM_CLOUD_2"},
    {0x005D82ACu, "wrsfxWATER_STREAM_CLOUD_1"},
    {0x005D82DCu, "wrsfxWATER_STREAM"},
    {0x005D8310u, "wrsfxWATERFALL_FOAM"},
    {0x005D8340u, "wrsfxWATERFALL"},
    {0x005D83A8u, "objFILTER_NAME_LEN"},
    {0x005D83B4u, "wrsfxZEUS_LGTN_GLOW"},
    {0x005D83E4u, "wrsfxZEUS_LGTN_PARTS"},
    {0x005D8418u, "wrsfxZEUS_LGTN"},
    {0x005D8498u, "wrsobBLADE"},
    {0x005D8510u, "wrsobGEYSER"},
    {0x005D8578u, "wrsobGEYSER_SMOKE_IDLE"},
    {0x005D85A8u, "wrsobGEYSER_SMOKE_EXPLODE"},
    {0x005D85D8u, "wrsobGEYSER_GLOW_EXPLODE"},
    {0x005D8618u, "wrsobKATAPULT"},
    {0x005D8698u, "nchRIGID"},
    {0x005D8728u, "nchSHATTER_RIGID_START"},
    {0x005D873Cu, "nchSHATTER"},
    {0x005D874Cu, "rgdRIGID_START"},
    {0x005D8760u, "rgdSHATTER"},
    {0x005D8770u, "wrsobNICHE"},
    {0x005D87E0u, "wrsobSPIKE"},
    {0x005D886Cu, "wrsfxTRADING_ALTAR_EMITTER"},
    {0x005D88A0u, "wrsobTRA_BUTTON"},
    {0x005D8910u, "wrsobTRA_CAMERA"},
    {0x005D8988u, "wrsobTRA_ALTAR"},
    {0x005D89F8u, "wrsobTREE"},
    {0x005D8A68u, "wrUI_ANIMTEX"},
    {0x005D8AC8u, "uiELEMENT"},
    {0x005D8B28u, "uiAREA"},
    {0x005D8B88u, "wrUI_SYSTEM"},
    {0x005D8C28u, "wrUI_WOOFER"},
    {0x005D8C90u, "wrUI_BUTTON"},
    {0x005D8D10u, "wrUI_IG_BUTTON"},
    {0x005D8D90u, "wrUI_BUTTON_WEBSITE"},
    {0x005D8E10u, "wrUI_TEXT_INPUT"},
    {0x005D8E88u, "wrUI_STR_SCROLL"},
    {0x005D8EF8u, "wrUI_NUM_SCROLL"},
    {0x005D8F70u, "wrUI_SWITCH"},
    {0x005D8FE0u, "wrUI_CROSSHAIR"},
    {0x005D9050u, "wrUI_WINDOW"},
    {0x005D90B8u, "wrUI_FRAME"},
    {0x005D9118u, "wrUI_NEWGAME_WINDOW"},
    {0x005D9180u, "wrUI_LS_INFO"},
    {0x005D91E0u, "wrUI_LOAD_WINDOW"},
    {0x005D9250u, "wrUI_SAVE_WINDOW"},
    {0x005D92C0u, "wrUI_VIDEO_INFO"},
    {0x005D9330u, "wrUI_VIDEO_WINDOW"},
    {0x005D9398u, "wrUI_WINDOW_SCROLL<struct wrUI_VIDEO_RECORD, class wrUI_VIDEO_INFO>"},
    {0x005D9400u, "wrUI_CTRL_INFO"},
    {0x005D9478u, "wrUI_CTRL_WINDOW"},
    {0x005D94E0u, "wrUI_CADV_WINDOW"},
    {0x005D9548u, "wrUI_GAME_OPT_WINDOW"},
    {0x005D95B0u, "wrUI_HSCORE_WINDOW"},
    {0x005D9618u, "wrUI_CR_BACK"},
    {0x005D9698u, "wrUI_AUDIO_WND"},
    {0x005D9700u, "wrUI_IG_RESUME"},
    {0x005D9780u, "wrUI_IG_FRAME"},
    {0x005D97E0u, "wrUI_MAIN_WINDOW"},
    {0x005D9848u, "wrUI_IG_MAIN_WINDOW"},
    {0x005D98B0u, "wrUI_LOADING_WND"},
    {0x005D9910u, "wrUI_SKULL"},
    {0x005D9978u, "wrUI_SPLASH_FRM"},
    {0x005D99D8u, "wrUI_CONN_WND"},
    {0x005D9A40u, "wrUI_DRVINIT_WND"},
    {0x005D9AA8u, "wrUI_IPADDR_WND"},
    {0x005D9B10u, "wrUI_PSETUP_WND"},
    {0x005D9B78u, "wrUI_WAITBROWSER_WND"},
    {0x005D9BE0u, "wrUI_WAITSERVER_WND"},
    {0x005D9C48u, "wrUI_JOIN_INFO"},
    {0x005D9CA8u, "wrUI_JOIN_WINDOW"},
    {0x005D9D10u, "wrUI_WAITJOIN_WND"},
    {0x005D9D78u, "wrUI_SI_INFO_WND"},
    {0x005D9DE0u, "wrUI_SI_PLAYER_INFO"},
    {0x005D9E40u, "wrUI_SI_PLAYER_WND"},
    {0x005D9EA8u, "wrUI_ADVSERV_INFO"},
    {0x005D9F18u, "wrUI_ADVSERV_WINDOW"},
    {0x005D9F80u, "wrUI_WINDOW_SCROLL<struct wrUI_ADVSERV_RECORD, class wrUI_ADVSERV_INFO>"},
    {0x005D9FF8u, "wrUI_COMICS"},
    {0x005DA058u, "wrUI_COMICS_FRAME"},
    {0x005DA0B8u, "fioFILE"},
    {0x005DA0D4u, "fioFILE_DISK"},
    {0x005DA0F8u, "wrUI_CR_FRAME"},
    {0x005DA178u, "wrUIHUD_ICONBAR"},
    {0x005DA1E0u, "wrUIHUD_MP_WINDOW"},
    {0x005DA240u, "wrUIHUD_COOP_WINDOW"},
    {0x005DA2A0u, "wrUIHUD_TH_WINDOW"},
    {0x005DA300u, "wrUIHUD_SP_WINDOW"},
    {0x005DA360u, "wrUIHUD_UH_WINDOW"},
    {0x005DA3C0u, "wrUIHUD_WINDOW"},
    {0x005DA440u, "wrUIHUD_ZOOM"},
    {0x005DA4A0u, "wrUIHUD_SLIDER"},
    {0x005DA508u, "wrUIHUD_MSG"},
    {0x005DA568u, "wrUIHUD_DBGMSG"},
    {0x005DA5E0u, "wrUI_MP_WND"},
    {0x005DA670u, "wrUI_SCROLL_BAR"},
    {0x005DA6E0u, "wrUI_MSGBOX_WINDOW"},
    {0x005DA750u, "dntSYSTEM"},
    {0x005DA7A8u, "gsWIN_APP_SYSTEM"},
    {0x005DA7F4u, "wrGO_SYSTEM"},
    {0x005DA830u, "entIACTIVE_OBJ"},
    {0x005DA878u, "wrINP_CTX_UI"},
    {0x005DA8B8u, "wrINP_CTX_GAME_DEFAULTS"},
    {0x005DA8F8u, "wrINP_CTX_GAME"},
    {0x005DA938u, "gsiCONTEXT"},
    {0x005DA984u, "wrITEM_SPARKS"},
    {0x005DA9B8u, "wrITEM"},
    {0x005DAA58u, "itemITEM"},
    {0x005DAB0Cu, "wrGPF_FILTER"},
    {0x005DAB14u, "wrCUTSCENE"},
    {0x005DAB30u, "wrSTAT_SYSTEM"},
    {0x005DAB70u, "wrSHADOW_SYSTEM"},
    {0x005DAB80u, "gsVIS_SYSTEM"},
    {0x005DAC18u, "wrSND_SYSTEM"},
    {0x005DAC28u, "uiFONT_MANAGER"},
    {0x005DAC40u, "wrINP_SYSTEM"},
    {0x005DAC70u, "wrRENDER_SYSTEM"},
    {0x005DACC0u, "wrLVL_SYSTEM"},
    {0x005DAD08u, "wrAPP_SYSTEM"},
    {0x005DAD38u, "gsRENDER_SYSTEM"},
    {0x005DAD84u, "wrWND_MENU"},
    {0x005DAD9Cu, "gssWND_RENDER"},
    {0x005DADB4u, "gssAREA_DELIMITER"},
    {0x005DAE38u, "lstLIST_SIMPLE"},
    {0x005DAE58u, "wrSECRET_SYSTEM"},
    {0x005DAED0u, "wrMSG_SYSTEM"},
    {0x005DB0C4u, "sncCHANNEL"},
    {0x005DB0FCu, "sncCHANNEL_LIST"},
    {0x005DB114u, "txmTEXTURE"},
    {0x005DB150u, "txmTEXTURE_LAY"},
    {0x005DB190u, "txmMANAGER"},
    {0x005DB1B8u, "vidDRIVER"},
    {0x005DB248u, "_sndSYSTEM"},
    {0x005DB2A8u, "sndSYSTEM"},
    {0x005DB310u, "inpINPUT"},
    {0x005DB388u, "netDRV"},
    {0x005DB438u, "_sndBUFFER"},
    {0x005DB4A8u, "sndBUFFER"},
    {0x005DB518u, "_sndSTR_BUFFER"},
    {0x005DB598u, "d3dDRIVER"},
    {0x005DB620u, "txmD3D_MANAGER"},
    {0x005DB654u, "d3dCFG_PREP"},
    {0x005DB688u, "txmD3D_TEX"},
    {0x005DB6C0u, "txmD3D_TEX_LAY"},
    {0x005DB708u, "d3dREND_DRIVER"},
    {0x005DB7D4u, "d3dOBJ_UD_PREP_CFG"},
    {0x005DB7E0u, "objUSR_DATA"},
    {0x005DB7ECu, "rendCFG_PREP"},
    {0x005DB844u, "animSYSTEM"},
    {0x005DB87Cu, "animSYSTEM_GROUP"},
    {0x005DB8BCu, "objFILTER_FUNC"},
    {0x005DB8C0u, "objFILTER_NAME"},
    {0x005DB8C4u, "objFILTER_ID"},
    {0x005DB8C8u, "objFILTER_ANIM_NMB"},
    {0x005DB8D0u, "msgTIME_QUEUE"},
    {0x005DB8F0u, "msgADDR_LIST"},
    {0x005DB910u, "msgDATA_PACK"},
    {0x005DB918u, "msgADDR"},
    {0x005DB928u, "lstLIST"},
    {0x005DB950u, "partEMITTER_PHYS"},
    {0x005DB980u, "partEMITTER_PHYS_FLY"},
    {0x005DB9B8u, "cdtCOLL_INST"},
    {0x005DBA28u, "cdtCOLL_OBJ"},
    {0x005DBAA8u, "pteSPOT"},
    {0x005DBB30u, "m3dCTRL_1D_NOISE"},
    {0x005DBB4Cu, "pteMANAGER"},
    {0x005DBB50u, "pteSHADER"},
    {0x005DBBC0u, "abvOBB_UPD"},
    {0x005DBBD8u, "m3dOBB"},
    {0x005DBC0Cu, "abvSPHERE_UPD"},
    {0x005DBC24u, "m3dPRISM"},
    {0x005DBC58u, "abvPRISM_UPD"},
    {0x005DBC70u, "abvBOX_UPD"},
    {0x005DBC88u, "abvBVOL"},
    {0x005DBC8Cu, "abvVOL_UPD"},
    {0x005DBCB0u, "objMOD_TEX"},
    {0x005DBCCCu, "objMOD_TEX_SCROLL"},
    {0x005DBCE8u, "objMOD_TEX_FRAME_ANIM"},
    {0x005DBD04u, "objMOD_TEX_SEQ_ANIM"},
    {0x005DBD20u, "objMOD_BLINK_TRANSP"},
    {0x005DBD3Cu, "objMOD_NOISE_DEFORM_UV"},
    {0x005DBD70u, "objMODIFIER"},
    {0x005DBD94u, "objMOD_BILLBOARD"},
    {0x005DBDD0u, "pteEMAP"},
    {0x005DBE40u, "pteEMAP_CHROME"},
    {0x005DBEB0u, "pteEMAP_SPECULAR"},
    {0x005DBF20u, "pteEMAP_SPHERE"},
    {0x005DBF90u, "pteEMAP_ENVIR"},
    {0x005DC000u, "pteEMAP_PANEL"},
    {0x005DC070u, "pteEMAP_REFLECT"},
    {0x005DC0E0u, "pteEMAP_REFRACT"},
    {0x005DC170u, "pteTEX2"},
    {0x005DC1F0u, "rendDRIVER"},
    {0x005DC2A0u, "rnsBUF_TRANSP_TYPE"},
    {0x005DC2A4u, "rnsSIGNATURE"},
    {0x005DC2ECu, "cdtCOLL_ANIM_SCN"},
    {0x005DC2F8u, "cdtCOLL_ANIM"},
    {0x005DC304u, "lstNODE_CACHE<class cdtCOLL_ANIM_NODE>"},
    {0x005DC314u, "objSET"},
    {0x005DC318u, "objLOD"},
    {0x005DC334u, "animLOD_SEL"},
    {0x005DC364u, "objMOD_GEOM"},
    {0x005DC380u, "objMOD_SKIN"},
    {0x005DC39Cu, "cgmSEARCH"},
    {0x005DC3B0u, "cgmSEARCH_VLIST"},
    {0x005DC3C4u, "cgmSEARCH_INT_LIST"},
    {0x005DC3D8u, "objMOD_NOISE_DEFORM"},
    {0x005DC43Cu, "cdtCOLL"},
    {0x005DC488u, "entENTITY"},
    {0x005DC4F8u, "physPHYS"},
    {0x005DC578u, "physCDT_REFINE"},
    {0x005DC594u, "gsAPP_SYSTEM"},
    {0x005DC5CCu, "gsMSG_MP_PTR_PACK"},
    {0x005DC5D4u, "gsMSG_MP_NOTIFY_EV_SYNC"},
    {0x005DC5DCu, "gsMSG_MP_UPD_POS_PACK"},
    {0x005DC5E4u, "gsMP_SYSTEM"},
    {0x005DC600u, "gsMP_CLIENT_FILTER_CLIENT2"},
    {0x005DC604u, "gsMP_CLIENT_FILTER_SNAPSHOT"},
    {0x005DC610u, "gsMP_SERVER"},
    {0x005DC640u, "gsMP_COMM"},
    {0x005DC654u, "gsSND_SYSTEM"},
    {0x005DC664u, "gsCHANNEL_LIST"},
    {0x005DC680u, "gsDOMAIN_LIST_MUS"},
    {0x005DC700u, "gsDOMAIN_LIST_SND"},
    {0x005DC774u, "gsSOUND_DESCR"},
    {0x005DC88Cu, "pshSHADOW_SYSTEM"},
    {0x005DC898u, "pshOBJ_USR_DATA"},
    {0x005DC8A8u, "uiFRAME_GROUP"},
    {0x005DC908u, "uiUI_SYSTEM"},
    {0x005DC9B0u, "uiWINDOW"},
    {0x005DCA10u, "uiFRAME"},
    {0x005DCA7Cu, "gsRENDER_EMITTER_VIS"},
    {0x005DCAA8u, "mrrMIRROR_SYSTEM"},
    {0x005DCAC0u, "shtSHATTER"},
    {0x005DCAD0u, "shtQUALIFY_PLANE"},
    {0x005DCAE4u, "cgmQUERY_BOUNDARY"},
    {0x005DCAF8u, "shtVIS"},
    {0x005DCB68u, "rgdCDT_QUERY"},
    {0x005DCB80u, "rgdRIGID"},
    {0x005DCC28u, "rgdRIGID_EXPLOS"},
    {0x005DCD20u, "gsDOMAIN_LIST"},
    {0x005DCDB0u, "gsINP_SYSTEM"},
    {0x005DCDE0u, "gsiCONTEXT_CINEMATIC"},
    {0x005DCE28u, "uiTEXT_INPUT"},
    {0x005DCEA4u, "gsMP_NETWORK"},
    {0x005DCEBCu, "fioFILE_MEM"},
    {0x005DCEF0u, "gspPLAY_SYSTEM"},
    {0x005DCF04u, "gssREND_SYSTEM"},
    {0x005DCF14u, "gssINP_SYSTEM"},
    {0x005DCF24u, "gssWND"},
    {0x005DCF3Cu, "gssAREA"},
    {0x005DCF4Cu, "objFILTER_FIND_CDT_OBJ"},
    {0x005DCF58u, "gsLVL_SYSTEM"},
    {0x005DCFA0u, "cdtCOLL_SCN"},
    {0x005DD014u, "gsMP_CLIENT"},
    {0x005DD050u, "gsCFG_SYSTEM"},
    {0x005DD068u, "gsDEMO_CLIENT"},
    {0x005DD0ACu, "gsDEMO_SERVER"},
    {0x005DD0E4u, "gsMP_CONNECTION"},
    {0x005DD0F0u, "cgmWED"},
    {0x005DD148u, "wpnWEAPON"},
    {0x005DD1F8u, "dmgWEAPON_PACK"},
    {0x005DD200u, "entCDT_REFINE_INCL"},
    {0x005DD210u, "plgsACTION"},
    {0x005DD2C8u, "pteEMAP_REFLECT_WATER"},
    {0x005DD338u, "waterWATER"},
    {0x005DD3A8u, "waterLAVA"},
    {0x005DD440u, "aiINIT_DATA_PACK"},
    {0x005DD448u, "aiNPC"},
    {0x005DD5D0u, "aiPLANNER"},
    {0x005DD600u, "aiaDOMAIN_LIST_ARENA"},
    {0x005DD6F8u, "aiDOMAIN_LIST_SPAWN"},
    {0x005DD864u, "dstrSHATTER_RIGID_START"},
    {0x005DD884u, "dstrSHATTER"},
    {0x005DD898u, "dstrDESTROY"},
    {0x005DD928u, "flrFLARE"},
    {0x005DD9A0u, "bttnBUTTON"},
    {0x005DDA28u, "blkLIGTH"},
    {0x005DDA98u, "pteCAUSTICS"},
    {0x005DDB08u, "aiwWAVE"},
    {0x005DDB48u, "cinSYSTEM"},
    {0x005DDB60u, "cinACN_FADE"},
    {0x005DDB68u, "cinACN_CAMERA_CUT"},
    {0x005DDB70u, "cinACN_MUSIC"},
    {0x005DDB78u, "cinACN_SOUND"},
    {0x005DDB80u, "cinACN_CONTRAINT"},
    {0x005DDB88u, "cinACN_COMMAND"},
    {0x005DDB90u, "cinACTION"},
    {0x005DDB98u, "cinACN_ANIMATE"},
    {0x005DDBA0u, "cinACN_DESTROY_ENT"},
    {0x005DDBA8u, "cinACN_CREATE_ENT"},
    {0x005DDBB0u, "cinDATA_ENTITY"},
    {0x005DDC20u, "trmpTRAMPOLINE"},
    {0x005DDC90u, "doorDOOR"},
    {0x005DDD10u, "domKILL_DOMAIN_LIST"},
    {0x005DDD88u, "domCLN_DOMAIN_LIST"},
    {0x005DDE00u, "domACT_DOMAIN_LIST"},
    {0x005DDE78u, "domTPT_DOMAIN_LIST"},
    {0x005DE0E0u, "peffPART_EFF"},
    {0x005DE148u, "peffPART_EFF_SPARK"},
    {0x005DE1B4u, "peffFLAME"},
    {0x005DE1E8u, "peffSMOKE"},
    {0x005DE21Cu, "peffSMOKE_ANIM"},
    {0x005DE24Cu, "peffGAS"},
    {0x005DE284u, "peffSPARKLE"},
    {0x005DE2B8u, "rplEFFECT"},
    {0x005DE320u, "rplRIPPLE"},
    {0x005DE38Cu, "rplSTEAM"},
    {0x005DE3C8u, "rwlLIGHT"},
    {0x005DE464u, "m3dSPL_QUAT"},
    {0x005DE490u, "m3dSPL_LAGRANGE"},
    {0x005DE4BCu, "m3dSPL_BEZIER3D"},
    {0x005DE4E8u, "m3dSPL_HERMIT"},
    {0x005DE514u, "m3dSPL_LINEAR3D"},
    {0x005DE540u, "m3dSPL_LINEAR2D"},
    {0x005DE5F4u, "cgmQUERY"},
    {0x005DE60Cu, "m3dNOISE_GRAD"},
    {0x005DE618u, "m3dNOISE"},
    {0x005DF068u, "_inpINPUT"},
    {0x005DF0F0u, "netDRV_DPUBI"},
    {0x005DF210u, "netUBI_SERVERREG"},
    {0x005DF598u, "pteFOG_GROUND"},
    {0x005DF600u, "fntMANAGER"},
    {0x005DF63Cu, "CRegisterServer"},
    {0x005DF680u, "clPointerList<class clData *>"},
    {0x005DF6D8u, "clData"},
    {0x005DF704u, "clDataBin"},
    {0x005DF760u, "clParentGroups"},
    {0x005DF784u, "clPointerList<class clParentGroup *>"},
    {0x005DF7B0u, "clPointerMap<void *, class CHttpDownload *>"},
    {0x005DF7D0u, "clTCPClient"},
    {0x005DF7E0u, "CHttpRequest"},
    {0x005DF7F0u, "clExtalloc_Override_Baseclass"},
    {0x005DF800u, "CHttpDownload"},
    {0x005DF818u, "_STL::out_of_range"},
    {0x005DF824u, "_STL::logic_error"},
    {0x005DF830u, "_STL::__Named_exception"},
    {0x005DF83Cu, "_STL::length_error"},
    {0x005E32D4u, "type_info"},
    {0x005E32FCu, "exception"},
    {0x005E3394u, "clTCPProtocol"},
    {0x005E33A4u, "clFifo"},
    {0x005E33C8u, "clPointerList<class clMemoryElement *>"},
    {0x005E33ECu, "clDataRef"},
    {0x005E3410u, "clDataStrRef"},
    {0x005E3434u, "clDataLong"},
    {0x005E3458u, "clDataStr"},
    {0x005E348Cu, "clDataSerialize"},
    {0x005E3494u, "clSRPGSConnect"},
    {0x005E34B0u, "clSRPGSClient"},
    {0x005E34C4u, "clSRPClient"},
    {0x005E34F0u, "clConnectElem"},
    {0x005E3504u, "clPointerList<class clGameMessage *>"},
    {0x005E3530u, "clPointerList<class clSendElement *>"},
    {0x005E354Cu, "clPointerList<class clRcvElement *>"},
    {0x005E3570u, "clRcvMsgQueue"},
    {0x005E3594u, "clGSMessage"},
    {0x005E35BCu, "clMessage"},
    {0x005E35DCu, "clGameMessage"},
    {0x005E3604u, "clGSEncryptMessage"},
    {0x005E363Cu, "clSendMsgQueue"},
    {0x005E37E4u, "clLobbyCallbacks"},
    {0x005E3894u, "clSessionCallbacks"},
    {0x005E3900u, "clFriendsCallbacks"},
    {0x005E393Cu, "CProxyHandler"},
    {0x005E395Cu, "clPointerMap<int, class clGameResult *>"},
    {0x005E399Cu, "clMatchResults"},
    {0x005E39B4u, "clProxyHandler"},
    {0x005E39CCu, "clPointerMap<class _STL::basic_string<char, class _STL::char_traits<char>, class ExtAlloc::Allocator<char>>, class clPlayerResult *>"},
    {0x005E39ECu, "clPlayerResults"},
    {0x005E3B2Cu, "CMsgQueue"},
    {0x005E3B54u, "clPointerList<class CConnection *>"},
    {0x005E3B70u, "clPointerList<class CCurMessage *>"},
    {0x005E3B8Cu, "CConnectionList"},
    {0x005E3BC8u, "clPointerMap<class _STL::basic_string<char, class _STL::char_traits<char>, class ExtAlloc::Allocator<char>>, class clResult *>"},
    {0x005E3CE0u, "CLobbySrvConnectionList"},
    {0x005E3D58u, "__non_rtti_object"},
    {0x005E3D64u, "bad_typeid"},
    {0x005E3D90u, "bad_cast"},
    {0x005E3D9Cu, "clPointerMap<void *, class PRNGAlgorithm *>"},
    {0x005E3DBCu, "clPointerMap<void *, class CryptoAlgorithm *>"},
    {0x005E3DDCu, "clPointerMap<void *, class PKCAlgorithm *>"},
    {0x005E3DFCu, "HashModule_SHA1"},
    {0x005E3E2Cu, "HashModule_MD5"},
    {0x005E3E5Cu, "PRNGModule_MGF1"},
    {0x005E3E7Cu, "CipherModule_Blowfish"},
    {0x005E3E9Cu, "CGSXor"},
    {0x005E3EACu, "CipherModule_GSXor"},
    {0x005E3ECCu, "PKCModule_RSA"},
    {0x005E3F00u, "SecureHashAlgorithm1"},
    {0x005E3F10u, "MD5"},
    {0x005E3F20u, "CBlowFish"},
    {0x005E3F38u, "RSA"},
    {0x005E3F40u, "clSRProtocol"},
    {0x005E3F7Cu, "clSRPSegment"},
    {0x005E3F84u, "clSegment"},
    {0x005E3F9Cu, "clBasicProtocol"},
    {0x005E3FC8u, "clPointerDeque<class clSegment *>"},
    {0x005E405Cu, "clProxyConnection"},
    {0x005E4080u, "clPointerList<class clProxyMessage *>"},
};
#define VS_PLR_SET_CUR_WPN     63   
#define VS_PLR_PICK_WEAPON     52   
#endif

 
#define VT_PLAYER              0x005D06A8u
#define VT_HUD_WINDOW          0x005DA3C0u
#define VT_UI_SYSTEM           0x005D8B88u
#define VT_APP_SYSTEM          0x005DAD08u    
#define VT_SND_LOW             0x005DB248u    
#define VT_DOM_VIS             0x005DAB80u    
#define VT_DOM_SND             0x005DC700u    
#define VT_DOM_MUS             0x005DC680u    
#define VT_DOM_MSG             0x005DAED0u    
#define VT_DOM_SECRET          0x005DAE58u    
#define VT_DOM_ACT             0x005DDE00u    
#define VT_DOM_AI              0x005DD6F8u    
#define VT_DOM_ARENA           0x005DD600u    
#define VT_DOM_CLEAN           0x005DDD88u    
#define VT_DOM_KILL            0x005DDD10u    
#define VT_DOM_TPT             0x005DDE78u    
#define VT_SND_BUFFER          0x005DB438u    
#define VT_D3D_REND            0x005DB708u    
#define SITE_CLEAR_FLAGS       0x0050652Fu    
#define RA_POLY_COMPAT_LO      0x004D99B0u    
#define RA_POLY_COMPAT_HI      0x004DA3F0u
#define VT_REFINE_EXCL         0x005CF368u    
#define VT_SND_STR_BUFFER      0x005DB518u    
#define SITE_PAIN_SHIELD       0x0041BDD8u    
#define SITE_PAIN_NORMAL       0x0041BDEBu    
#define SITE_PAIN_FLASH_TIME   0x0041BE15u    
#define SITE_PAIN_FLASH_COLOR  0x0041BE1Cu    
#define SITE_SND_BUF_CAPS      0x004A994Du    
#define VT_SND_CHN_SPH         0x005CEA88u    
#define VT_SND_CHN_3D          0x005CEAC0u    
#define VT_SND_CHN             0x005DB0C4u    
#define VT_PHYS_MATH           0x005D3D78u    
#define VT_PHYS_DRIFT_MATH     0x005D3D58u    
#define VT_PLAYER_MP           0x005D09A8u    
#define VS_REND_DRAWPOLY        16    
#define VS_PLR_FRAME            34    
#define VS_PLR_CDT_FIREABLE     49    
#define VS_PLR_PICK_HEALTH      54    
#define VS_PLR_PICK_ARMOR       55    
#define VS_PLR_PICK_POWERUP     56    
#define VS_PLR_SET_DEFAULTS     62    
#define VS_HUD_UPDATE           17    
#define VS_PLR_INIT_LEVEL       33    
#define VS_UI_RENDER             2    
#define VS_APP_INIT_SUBSYS       2    
#define VS_SND_SET_MUSIC        18    
#define VS_CHN_PLAY              1    
#define VS_CHN_ISPLAY            2    
#define VS_CHN_STOP              3    
#define VS_SBUF_PLAY            12    
#define VS_SSBUF_PLAY           12    
#define VS_CHN3D_PLAY            1    
#define VS_CHN_ADVANCE           9    
#define VS_CHN3D_ADVANCE         9    
#define VS_CHNB_ADVANCE          9    
#define VS_PHYS_PROCESS          6    
#define VS_PHYSD_PROCESS         6    
#define VS_PLRMP_FRAME          34    
#define VS_WPN_FRAME            35    
#define VS_WPN_SHOOT            38    
#define VS_WPN_SHOOTFN          27    

typedef struct { const char *cls; uint32_t vtbl; uint32_t frame; uint32_t shoot; uint32_t shootfn; } wrWeaponVT;
static const wrWeaponVT WR_WEAPON_VTABLES[] = {
    { "pwpSHOVEL", 0x005CFF90u, 0x00413BD0u, 0x00414110u, 0x00413C10u },
    { "pwpCOLT", 0x005CF458u, 0x0040BA80u, 0x0040A280u, 0x00409EB0u },
    { "pwpSTG", 0x005CFDA8u, 0x00412DA0u, 0x0040A280u, 0x00409EB0u },
    { "pwpMACHINEGUN", 0x005CF830u, 0x0040E710u, 0x0040A280u, 0x00409EB0u },
    { "pwpMINIGUN", 0x005CFC78u, 0x00412670u, 0x0040A280u, 0x00409EB0u },
    { "pwpCROSSBOW", 0x005CF758u, 0x0040CDE0u, 0x0040CF40u, 0x0040C910u },
    { "pwpACIDGUN", 0x005CE758u, 0x004017B0u, 0x00401950u, 0x004016A0u },
    { "pwpATOMICGUN", 0x005CEBC0u, 0x00404530u, 0x00404820u, 0x00404110u },
    { "pwpBASOOKA", 0x005CF0A0u, 0x00408240u, 0x00408420u, 0x00408330u },
    { "pwpMEDUSA", 0x005CFA70u, 0x0040F050u, 0x0040F180u, 0x0040F090u },
    { "pwpBOMB", 0x005CEEB0u, 0x004067D0u, 0x004067E0u, 0x004069D0u },
};
#define WR_WEAPON_VTABLE_COUNT 11

 
#define CS_PROCESS_INPUT       0x0041B748u   
#define CS_UPDATE_TIMERS       0x0041B94Bu   
#define CS_PWR_KEY_0           0x0041D385u   
#define CS_PWR_KEY_1           0x0041D3F2u   
#define CS_PWR_KEY_2           0x0041D445u   
#define CS_PWR_RESTORE         0x0041C157u   
#define CS_NPC_DEATH           0x0044AC99u   
#define CS_GSL_SAVE            0x0051A6D7u   
#define CS_GSL_LOAD            0x0051A6E7u   
#define CS_SHOOT_NOTIFY        0x0041B7D6u   
#define CS_SND_FIND_DISC       0x004A8255u   
#define CS_MUS_FIND_DISC       0x004AAEFEu   
#define CS_ZOOM_NOTIFY_1       0x0041D08Fu   
#define CS_ZOOM_NOTIFY_2       0x0041D171u   
#define CS_UI_UCOORD           0x004816C9u   
#define CS_UI_RESIZE_1         0x00504AB4u   
#define CS_UI_RESIZE_2         0x00504D2Cu   
#define CS_FOV_ZOOM            0x004288C1u   
#define CS_FOV_UNZOOM          0x004288E2u   
#define CS_FOV_UPDATE          0x00428CFEu   
#define CS_FOV_WINDOW          0x00528482u   
#define CS_FOV_CINEMA          0x00541BE3u   
#define CS_ASPECT_WINDOW       0x00528470u   
#define CS_WINMAIN             0x00568883u   
#define CS_PROCESS_INPUT_TARGET       0x0041C960u
#define CS_UPDATE_TIMERS_TARGET       0x00421B50u
#define CS_PWR_KEY_0_TARGET           0x00422160u
#define CS_PWR_KEY_1_TARGET           0x00422160u
#define CS_PWR_KEY_2_TARGET           0x00422160u
#define CS_PWR_RESTORE_TARGET         0x00422160u
#define CS_NPC_DEATH_TARGET           0x00530BE0u
#define CS_GSL_SAVE_TARGET            0x0051A740u
#define CS_GSL_LOAD_TARGET            0x0051A9B0u
#define CS_SHOOT_NOTIFY_TARGET        0x004288F0u
#define CS_SND_FIND_DISC_TARGET       0x004ECAD0u
#define CS_MUS_FIND_DISC_TARGET       0x004ECAD0u
#define CS_ZOOM_NOTIFY_1_TARGET       0x00428870u
#define CS_ZOOM_NOTIFY_2_TARGET       0x00428870u
#define CS_UI_UCOORD_TARGET           0x00505FE0u
#define CS_UI_RESIZE_1_TARGET         0x005049D0u
#define CS_UI_RESIZE_2_TARGET         0x005049D0u
#define CS_FOV_ZOOM_TARGET            0x00551CE0u
#define CS_FOV_UNZOOM_TARGET          0x00551CE0u
#define CS_FOV_UPDATE_TARGET          0x00551CE0u
#define CS_FOV_WINDOW_TARGET          0x00551CE0u
#define CS_FOV_CINEMA_TARGET          0x00551CE0u
#define CS_ASPECT_WINDOW_TARGET       0x00551BE0u
#define CS_WINMAIN_TARGET             0x0049BDC0u

 
#define DT_FIO_DISK_INIT       0x004D8190u
#define DT_FIO_DISK_INIT_STEAL 5
#define DT_FIO_DISK_INIT_RELOC 0x00000000u
static const uint8_t DT_FIO_DISK_INIT_BYTES[5] = {0x83, 0xEC, 0x34, 0x53, 0x55};
#define DT_FIO_MEM_INIT        0x004D84C0u
#define DT_FIO_MEM_INIT_STEAL  5
#define DT_FIO_MEM_INIT_RELOC  0x00000000u
static const uint8_t DT_FIO_MEM_INIT_BYTES[5] = {0x83, 0xEC, 0x24, 0x53, 0x55};
#define DT_FIO_IS_EXIST        0x004D7A00u
#define DT_FIO_IS_EXIST_STEAL  8
#define DT_FIO_IS_EXIST_RELOC  0x00000008u
static const uint8_t DT_FIO_IS_EXIST_BYTES[8] = {0x6A, 0x00, 0x51, 0xE8, 0xF8, 0x17, 0x09, 0x00};
#define DT_INP_GET_INPUT       0x004A6B10u
#define DT_INP_GET_INPUT_STEAL 5
#define DT_INP_GET_INPUT_RELOC 0x00000000u
static const uint8_t DT_INP_GET_INPUT_BYTES[5] = {0x53, 0x8B, 0xD9, 0x55, 0x56};
#define DT_MSG_SEND            0x004BE930u
#define DT_MSG_SEND_STEAL      5
#define DT_MSG_SEND_RELOC      0x00000000u
static const uint8_t DT_MSG_SEND_BYTES[5] = {0x51, 0x8B, 0x44, 0x24, 0x08};
#define DT_SND_PLAY            0x004A2390u
#define DT_SND_PLAY_STEAL      5
#define DT_SND_PLAY_RELOC      0x00000000u
static const uint8_t DT_SND_PLAY_BYTES[5] = {0x56, 0x8B, 0xF1, 0x85, 0xF6};
#define DT_UI_ACTION           0x00503CE0u
#define DT_UI_ACTION_STEAL     5
#define DT_UI_ACTION_RELOC     0x00000000u
static const uint8_t DT_UI_ACTION_BYTES[5] = {0x8B, 0x44, 0x24, 0x04, 0x53};

 
 
typedef struct { const char *name; uint32_t addr; float value; uint32_t operand; } wrPhys;
static const wrPhys WR_PHYS[] = {
    { "gravity", 0x0041ECACu, 30.0f, 0 },    
    { "gravity_water", 0x0041EC93u, 2.0f, 0 },    
    { "walk_speed", 0x0041C977u, 5.0f, 0 },    
    { "walk_accel", 0x0041C981u, 30.0f, 0 },    
    { "run_speed", 0x0041CA1Du, 10.0f, 0 },    
    { "run_accel", 0x0041CA27u, 90.0f, 0 },    
    { "jump_speed", 0x0041FBA0u, 10.0f, 0 },    
    { "ground_friction", 0x0041E78Eu, 200.0f, 0x005D0908u },    
    { "pitch_max", 0x0041F602u, 175.0f, 0x005D0968u },    
    { "pitch_min", 0x0041F623u, 5.0f, 0x005CE5D8u },    
};
#define WR_PHYS_COUNT 10

 
typedef struct { int weapon; uint32_t constant; float speed; int count; uint32_t operand[6]; } wrProjSpeed;
static const wrProjSpeed WR_PROJ_SPEED[] = {
    { 6, 0x005CF16Cu, 50.0f, 6, { 0x00408507u, 0x0040852Bu, 0x00408548u, 0x00408554u, 0x00408561u, 0x0040856Eu } },    
    { 5, 0x005CE4FCu, 128.0f, 3, { 0x00401A26u, 0x00401A52u, 0x00401A6Fu } },    
    { 4, 0x005CF6E0u, 297.6f, 3, { 0x0040D0F4u, 0x0040D120u, 0x0040D13Du } },    
};
#define WR_PROJ_SPEED_COUNT 3

 
#define OFS_ENT_ID             0x008C   
#define OFS_ENT_ANIM           0x00BC   
#define OFS_HEALTH             0x00CC   
#define OFS_PLR_WEAPONS        0x023F   
#define OFS_PLR_CUR_WPN        0x0243   
#define OFS_PLR_MOVEFLAGS      0x029B   
#define OFS_PLR_ARMOR          0x02A7   
#define OFS_PLR_MONEY          0x02AB   
#define OFS_PLR_POWERUPS       0x02C7   
#define OFS_PLR_MAXSPEED       0x02E7   
#define OFS_PLR_ACCEL          0x02EB   
#define OFS_PLR_VEL            0x02F7   
#define OFS_PLR_GRAVITY        0x0303   
#define OFS_PLR_FLOOR_HEIGHT   0x032B   
#define OFS_PLR_CTRLVEL        0x0353   
#define OFS_NPC_AIFLAGS        0x044B   
#define OFS_WPN_AMMO           0x017F   
#define OFS_WPN_CLIPSIZE       0x018B   
#define OFS_WPN_CLIP           0x018F   
#define OFS_WPN_COOLDOWN       0x015F   
#define OFS_DMG_TYPE           0x0004   
#define OFS_DMG_AMOUNT         0x0008   
#define OFS_DMG_SRC            0x000C   
#define OFS_HUD_ARMOR_BAR      0x0074   
#define OFS_HUD_KEY_BAR        0x006C   
#define OFS_HUD_ARMOR_CACHE    0x00F0   
#define OFS_HUD_HEALTH_TEX     0x009C   
#define OFS_HUD_KEY_TEX        0x0098   
#define OFS_UIEL_FLAGS         0x0004   
#define OFS_UIEL_RENDER        0x0118   
#define OFS_UIEL_PULSE         0x0128   
#define OFS_RELEM_FLAGS        0x0040   
#define OFS_RELEM_COLOR        0x00A8   
#define OFS_RELEM_TEX          0x00F4   
#define OFS_INP_KBSTATE        0x188C   
#define OFS_UI_SAVED_SCALE     0x0164   
#define OFS_UI_CAMERA          0x0110   
#define OFS_UI_SCALE           0x00FC   
#define OFS_CAM_FOV            0x014C   
#define OFS_CAM_Z              0x0080   
#define OFS_ENT_TAG            0x0014   
#define OFS_ENT_MAXHEALTH      0x00D0   
#define OFS_ENT_FLAGS_C        0x000C   
#define OFS_NPC_ENEMY          0x04BB   
#define OFS_NPC_ANIMRATE       0x0513   
#define OFS_NPC_MAXSPEED       0x0153   
#define OFS_NPC_DECIDE_TMR     0x0483   
#define OFS_PLR_PITCH          0x024B   
#define OFS_PLR_CAMCTRL        0x0373   
#define OFS_PLR_NEXT_WPN       0x0247   
#define OFS_WPN_FLAGS          0x014F   
#define OFS_WPN_RATE           0x0153   
#define OFS_WPN_MAXAMMO        0x0157   
#define OFS_WPN_DAMAGE         0x015B   
#define OFS_WPN_TYPE           0x0094   
#define OFS_WPN_FLAGS2         0x0193   
#define OFS_INP_KEYS           0x000C   

 
#define C_POWERUP_SLOWMO       0.25f   
#define C_POWERUP_TIME         30.0f   
#define C_MSG_PLR_NOTIFY       0x40C   
#define C_ACT_FORWARD          1   
#define C_ACT_BACK             2   
#define C_ACT_LEFT             9   
#define C_ACT_RIGHT            10   
#define C_ACT_CROUCH           15   
#define C_ACT_JUMP             14   
#define C_ACT_ZOOM             18   
#define C_ACT_RELOAD           35   
#define C_JUMP_SPEED           10.0f   
#define C_ACT_USE              16   
#define C_ACT_POWERUP0         32   
#define C_ACT_POWERUP1         33   
#define C_ACT_POWERUP2         34   
#define C_ACT_FIRE             36   
