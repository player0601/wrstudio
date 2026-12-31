 
#pragma once
#include <stdint.h>

#define WR_EXPECT_TIMESTAMP   0x3F2811C7u
#define WR_EXPECT_SIZEOFIMAGE 0x005E9000u
#define WR_EXPECT_ENTRY_RVA   0x001810D9u
static const uint8_t WR_ENTRY_FINGERPRINT[32] = {0x55,0x8B,0xEC,0x6A,0xFF,0x68,0x60,0x9B,0x60,0x00,0x68,0xE4,0x2C,0x58,0x00,0x64,0xA1,0x00,0x00,0x00,0x00,0x50,0x64,0x89,0x25,0x00,0x00,0x00,0x00,0x83,0xEC,0x58};

 
#define G_PLAYER               0x00641BF8u   
#define G_APPSTATE             0x0098E824u   
#define G_SYS_INPUT            0x0098E838u   
#define G_ELAPSED              0x0098E9F4u   
#define G_UI_SYSTEM            0x00994568u   
#define G_SYS_MP               0x0098E850u   
#define G_SYS_CLIENT           0x0098E860u   
#define G_SYS_RENDER           0x0098E844u   
#define G_TXM_MANAGER          0x006561B8u   
#define G_STAT                 0x006500D0u   
#define G_HWND                 0x00652018u   
#define G_MSG_SYSTEM           0x008FA960u   
#define G_REND_DRV             0x00978728u   
#define G_FONT_MANAGER         0x0099D808u   
#define G_SCREEN_DX            0x009A57D0u   
#define G_CURSOR               0x0098EA94u   
#define OFS_CUR_FLAGS 0x1C
#define OFS_CUR_COLOR 0x28
#define OFS_CUR_SCALE 0x2C
#define OFS_CUR_TABLE 0x38
#define G_CAMERA               0x0098E828u   
#define G_SYS_SOUND            0x0098E830u   
#define G_SNM_MANAGER          0x00656204u   
#define G_SCENE                0x0098E81Cu   
#define G_SND_LOW              0x006561F8u   
#define G_SYS_LEVEL            0x0098E84Cu   
#define G_SYS_CINEMA           0x0098E840u   
#define G_SYS_VIS              0x0098E83Cu   
#define G_DOM_ARENA            0x009A8C90u   
#define G_DOM_SPAWN            0x009A89E8u   
#define G_DOM_CLEAN            0x009AE7A4u   
#define G_DOM_ACT              0x009AE7B8u   
#define G_DOM_TPT              0x009AE7BCu   
#define G_DOM_KILL             0x009AE924u   
#define G_SCENE_NAME           0x0098E718u   
#define G_PLR_CTRL_FORW        0x00641B1Cu   
#define G_PLR_CTRL_SIDE        0x00641BF0u   
#define G_TIME_SCALE           0x006354E8u   
#define G_ENT_CLASS_COUNT      0x00984E68u   
#define G_DOM_MSG              0x0064FFC0u   
#define G_DOM_SECRET           0x0064FFBCu   
#define G_AIM_INFO             0x0098EAC8u   
#define G_AIM_ENT              0x0098EAC4u   
#define G_AIM_POINT            0x0098EAA4u   
#define G_CFG_HANDLE           0x00974E08u   
#define G_ENT_CLASS_TABLE      0x00984E70u   
#define G_DEMO                 0x009A5C28u   
#define G_SHADOW_SYS           0x00994550u   
#define G_ELAPSED_LEVEL        0x0098EA1Cu   

 
#define F_SET_TIME_SCALE       0x00510CF0u   
#define F_GET_TIME_SCALE       0x00510D20u   
#define F_PLR_ACTIVATE_PWR     0x004257B0u   
#define F_PLR_UPDATE_TIMERS    0x004251A0u   
#define F_PLR_PROCESS_INPUT    0x0041F790u   
#define F_NPC_START_DEATH      0x0054BE00u   
#define F_WPN_RECHARGE         0x00417630u   
#define F_RELEM_SET_TEXTW      0x00529A10u   
#define F_TXM_ADD              0x004B3410u   
#define F_ANIM_GET_POS         0x004CE3F0u   
#define F_ANIM_GET_DIR         0x004CE400u   
#define F_ANIM_SET_DIR_XZ      0x004CE0F0u   
#define F_ENT_REGISTER_CLASS   0x00507D60u   
#define F_ANIM_SET_SEQ         0x004D13A0u   
#define F_TPL_FIND_SEQ         0x004CD470u   
#define F_APNAME_SET           0x004AF580u   
#define F_FNM_FIND_DISC        0x004FF0B0u   
#define F_CAM_GET_ORIGIN       0x0056BA60u   
#define F_WPN_ORG_DIR_TIP      0x00544050u   
#define F_LVL_FIND_TPL         0x00537230u   
#define F_SCN_CREATE_INST      0x004E6620u   
#define F_SCN_DESTROY_INST     0x004E6CD0u   
#define F_ANIM_INVALIDATE      0x004CD770u   
#define F_ENT_CLASS_TPL        0x005085B0u   
#define F_ENT_CREATE           0x005082B0u   
#define F_ANIM_CREATE_DATA     0x004D1360u   
#define F_MATR_LCS2WCS_VZ      0x00562870u   
#define F_ANIM_GET_RIGHT       0x004CE420u   
#define F_GSL_SAVE             0x0052FFD0u   
#define F_GSL_LOAD             0x00530260u   
#define F_SET_COLOR_FULLSCR    0x0051C0E0u   
#define F_ENT_FIND_NEXT        0x005086A0u   
#define F_ANIM_NAME_CLASS      0x004E74A0u   
#define F_ANIM_SET_POS         0x004CE0C0u   
#define F_ANIM_TRANSLATE       0x004CDFB0u   
#define F_ANIM_ROTATE_X        0x004CDF20u   
#define F_ANIM_ROTATE_Y        0x004CDF50u   
#define F_NPC_SET_POS_ROOTED   0x0054F6A0u   
#define F_NPC_ENEMY_ASSIGN     0x0054C480u   
#define F_DMG_CTOR             0x00425E00u   
#define F_MSG_SEND             0x004D03C0u   
#define F_CAM_SET_FOV          0x00569FF0u   
#define F_CAM_GET_ORIGIN       0x0056BA60u   
#define F_CAM_GET_LOOKAT       0x0056B5F0u   
#define F_CAM_MOVE_TO          0x0056A440u   
#define F_CAM_SET_INTEREST     0x0056B2C0u   
#define F_ANIM_ADVANCE         0x004D1450u   
#define F_CAM_SHOOT_NOTIFY     0x0042D9C0u   
#define F_PLR_CLEAR_ZOOM       0x004256B0u   
#define F_WPN_SET_RATE         0x004176D0u   
#define F_WPN_ENABLE           0x00403AE0u   
#define F_FONT_GET             0x0052D6C0u   
#define F_FONT_PRINTW          0x0052D4C0u   
#define F_FONT_SIZEW           0x0052D090u   
#define F_REND_QUAD            0x004EA0B0u   
#define F_REND_CFG_MTL1        0x004EABD0u   
#define F_SND_DESCR3D_CTOR     0x0042A7A0u   
#define F_SND_LINK             0x004B0980u   
#define F_SND_CHN_CTOR         0x004B0D10u   
#define F_SND_ADD_CHANNEL      0x00511910u   
#define F_OPERATOR_NEW         0x0057FF90u   
#define F_CAM_SET_ASPECT       0x00569EF0u   
#define F_UI_FIND              0x00518C70u   
#define F_UIR_SET_COLOR        0x0052A050u   
#define F_UIR_SET_TCOLOR       0x0052A090u   
#define F_UIR_SET_TEX          0x0052A0D0u   
#define F_UIR_SET_ALPHA        0x0052A110u   
#define F_UH_SHOW_PAIN         0x00496BA0u   
#define F_REND_LINE            0x004E87E0u   
#define F_CAM_XFORM_POINT      0x0056B610u   
#define F_CAM_PROJ_POINT       0x00579E70u   
#define F_OBJ_GET_CENTER       0x004DFA80u   
#define F_SCN_SHOOT_RAY        0x004DE9F0u   
#define F_CAM_SET_VIEWWINDOW   0x0056A350u   
#define F_UI_RESIZE            0x00519D90u   
#define F_SCN_GET_CDT_FACE     0x004DBB70u   
#define F_MP_NEXT_PLAYER       0x0050E750u   
#define F_SND_INVALIDATE       0x004B6A60u   
#define F_SND_PLAY3D           0x00512210u   
#define F_FIND_DISC            0x004FF0B0u   
#define F_FIO_DISK_INIT        0x004E7E20u   
#define F_FIO_DISK_TERM        0x004E7F20u   
#define F_FIO_MEM_INIT         0x004E8150u   
#define F_FIO_IS_EXIST         0x004E7690u   
#define F_CFG_READ_BOOL        0x004AF940u   
#define F_CFG_READ_STR         0x004AFA50u   
#define F_DEMO_REC_START       0x0053F1E0u   
#define F_DEMO_TERM            0x0053F0A0u   
#define F_SHD_TERM_INST        0x00517580u   
#define F_REND_POLY_COMPAT     0x004E9E70u   
#define F_SHEET_GET_STR        0x004F4430u   
#define F_DOM_INIT             0x004EFB10u   
#define F_DOM_TERM             0x004F01D0u   
#define F_DOM_BELONG           0x004F0430u   
#define F_DOM_SET_HEIGHT       0x004F0200u   
#define F_FOG_GROUND_CTOR      0x0059A1C0u   
#define F_SHADER_REGISTER      0x004D8E70u   

#define WR_VTABLE_NAME_COUNT 334
#ifdef WR_WANT_VTABLE_NAMES
typedef struct { uint32_t vt; const char *name; } wrVtName;
static const wrVtName WR_VTABLE_NAMES[] = {
    {0x005F9008u, "sncSOUND_DESCR_3D"},
    {0x005F91C0u, "m3dSPL_LINEAR1D"},
    {0x005F91ECu, "pwpACD_SMOKE"},
    {0x005F9224u, "pwpACD_DROPS"},
    {0x005F9290u, "animCTRL_3D_FOLLOW"},
    {0x005F92A4u, "m3dCTRL_TIME"},
    {0x005F92B0u, "pteSPOT_ANIM"},
    {0x005F931Cu, "sncCHANNEL_SPH"},
    {0x005F9354u, "sncCHANNEL_3D"},
    {0x005F938Cu, "m3dCTRL_1D_SPL"},
    {0x005F9444u, "m3dSPL"},
    {0x005F9478u, "m3dVOL"},
    {0x005F94ACu, "sncSOUND_DESCR"},
    {0x005F9810u, "pwpATOMICGUN_FLAME"},
    {0x005F9840u, "pwpAMG_PJL_FLAME"},
    {0x005F9874u, "pwpAMG_PJL_EXPL_FLAME"},
    {0x005F98A8u, "pwpAMG_PJL_EXPL_SMOKE"},
    {0x005F9B68u, "m3dBOX"},
    {0x005FA0E0u, "cdtREFINE"},
    {0x005FA498u, "pwpCRB_EXPL_SPARKS"},
    {0x005FA4D0u, "pwpCRB_EXPL_FLAME"},
    {0x005FA928u, "m3dCTRL_COLOR_SPL"},
    {0x005FA93Cu, "m3dSPL_COLOR"},
    {0x005FACC0u, "pwpSTG_SPARKLE_1"},
    {0x005FACF0u, "pwpSTG_SPARKLE_2"},
    {0x005FAE70u, "pwpSVL_SCORCHMARK"},
    {0x005FAF94u, "objFILTER_SET_TRANSP_LAST"},
    {0x005FB1C0u, "pwpOPP_ACD_EXPL_BLOOD_SPLASH"},
    {0x005FB4F8u, "plrPLAYER"},
    {0x005FB630u, "objFILTER_HIDDEN_NAME"},
    {0x005FB674u, "entCDT_REFINE_INCL"},
    {0x005FB68Cu, "m3dSPHERE"},
    {0x005FB838u, "plrPOWERUP_EMITTER"},
    {0x005FB8A0u, "m3dSPL_BEZIER2D"},
    {0x005FB8F0u, "plrBLOOD_HANDS"},
    {0x005FC634u, "cgmWED_3D"},
    {0x005FC65Cu, "cgmWED_SYS"},
    {0x005FC6ECu, "aisSTATUE_PARTS"},
    {0x005FC71Cu, "aisSTATUE_SMOKE"},
    {0x005FC7F4u, "diskblDISK_SFX_FLAME"},
    {0x005FCEF0u, "aiAREA"},
    {0x005FCF28u, "scnDOMAIN"},
    {0x005FDC6Cu, "aiDMG_DISPATCHER_TO_SIBLING"},
    {0x005FDEC4u, "aiGEFEST_CARBONS"},
    {0x005FDEF4u, "aiGEFEST_BOWL_CARBONS"},
    {0x005FDF24u, "aiGEFEST_BOWL_GLOW"},
    {0x005FE64Cu, "aiGLAD_MACE_APPEAR_GLOW"},
    {0x00600890u, "wrsfxALTAR_LIGHTNING_2"},
    {0x006008C0u, "wrsfxALTAR_LIGHTNING_1"},
    {0x00600A04u, "objFILTER_PART_SOURCE"},
    {0x00600B78u, "wrsfxATLAS_GLOBE_APPEAR_LGTN"},
    {0x00600BACu, "wrsfxATLAS_GLOBE_APPEAR_SPHERE"},
    {0x00600D44u, "wrsfxBARREL_EXPLODE_FIRE_SRC"},
    {0x00600D74u, "wrsfxBARREL_EXPLODE_FIRE"},
    {0x00600DA4u, "wrsfxBARREL_EXPLODE_GLOW"},
    {0x00600DD4u, "wrsfxBARREL_EXPLODE_PARTS"},
    {0x00600EB8u, "wrsfxBLOOD_SURF"},
    {0x00600F60u, "wrsfxBLOOD_AIR_SURF"},
    {0x00601050u, "wrsfxBRIDGE_CRASH_DUST"},
    {0x006014C0u, "wrsfxCYCLOP_DEATH_SMOKE"},
    {0x006014F8u, "wrsfxCYCLOP_DEATH_GRIT"},
    {0x0060152Cu, "wrsfxCYCLOPMINI_DEATH_SMOKE"},
    {0x0060155Cu, "wrsfxCYCLOPMINI_DEATH_GRIT"},
    {0x006019C0u, "wrsfxDISCUS_LAND_CLOUD"},
    {0x006019F0u, "wrsfxDISCUS_LAND_GRIT"},
    {0x00601A24u, "wrsfxDISCUS_LAND_SPARKS"},
    {0x00601B68u, "wrsfxFLAME_SPARKS"},
    {0x00601BA4u, "wrsfxFLAME_SMOKE"},
    {0x00601C3Cu, "m3dCTRL_COLOR_NOISE"},
    {0x00601F24u, "wrsfxGEFEST_EXPL_PARTS"},
    {0x00601F54u, "wrsfxGEFEST_EXPL_SMOKE"},
    {0x00601F84u, "wrsfxGEFEST_EXPL_GLOW"},
    {0x00602234u, "wrsfxITEM_SPARKS"},
    {0x00602358u, "wrsfxLAVA_EXPL_GLOW"},
    {0x00602388u, "wrsfxLAVA_EXPL_BURN"},
    {0x006023B8u, "wrsfxLAVA_EXPL_SPARKS"},
    {0x006026D8u, "wrsfxMEDUSA_EXPL_FIRE_SRC"},
    {0x00602708u, "wrsfxMEDUSA_EXPL_FIRE"},
    {0x0060273Cu, "wrsfxMEDUSA_EXPL_SPARKS"},
    {0x0060294Cu, "chdMELT"},
    {0x00602968u, "chdDEFORM"},
    {0x00602A90u, "wrsfxNICHE_EXPLODE_GRIT1"},
    {0x00602AC0u, "wrsfxNICHE_EXPLODE_GRIT2"},
    {0x00602AF4u, "wrsfxNICHE_EXPLODE_DUST"},
    {0x00602BF4u, "wrsfxPERSEUS_LIGHTNING"},
    {0x00602C24u, "wrsfxPERSEUS_SPARKS"},
    {0x00602E58u, "wrsfxRAT_SPARKS_EMITTER"},
    {0x006030C4u, "wrsfxSKELETON_SPEAR_APPEAR_CYL"},
    {0x006030F8u, "wrsfxSKELETON_SPEAR_LAND_GRIT"},
    {0x00603128u, "wrsfxSKELETON_SPEAR_LAND_CLOUDS"},
    {0x00603160u, "wrsfxSKELETON_DEATH_SHARD"},
    {0x00603194u, "wrsfxSKELETON_DEATH_DUST"},
    {0x006033C8u, "wrsfxTRALTAR_PLAYER_GLOW"},
    {0x006033F8u, "wrsfxTRALTAR_TRAIL_EMITTER"},
    {0x0060377Cu, "objFILTER_NAME_LEN"},
    {0x00603790u, "wrsfxZEUS_LGTN_GLOW"},
    {0x006037C0u, "wrsfxZEUS_LGTN_PARTS"},
    {0x00603944u, "wrsobGEYSER_SMOKE_IDLE"},
    {0x00603974u, "wrsobGEYSER_SMOKE_EXPLODE"},
    {0x006039A4u, "wrsobGEYSER_GLOW_EXPLODE"},
    {0x00603C28u, "wrsfxTRADING_ALTAR_EMITTER"},
    {0x00603E68u, "uiELEMENT"},
    {0x00603EC8u, "uiAREA"},
    {0x00603F28u, "wrUI_SYSTEM"},
    {0x00604038u, "wrUI_BUTTON"},
    {0x006040B8u, "wrUI_IG_BUTTON"},
    {0x00604320u, "wrUI_SWITCH"},
    {0x00604660u, "wrUI_LOAD_WINDOW"},
    {0x00604818u, "wrUI_WINDOW_SCROLL<struct wrUI_VIDEO_RECORD, class wrUI_VIDEO_INFO>"},
    {0x00604F98u, "wrUI_PSETUP_WND"},
    {0x00605480u, "wrUI_COMICS"},
    {0x00605548u, "fioFILE"},
    {0x00605564u, "fioFILE_DISK"},
    {0x00605AF8u, "wrUI_MP_WND"},
    {0x00605B90u, "wrUI_SCROLL_BAR"},
    {0x00605C00u, "wrUI_MSGBOX_WINDOW"},
    {0x00605C70u, "dntSYSTEM"},
    {0x00605CC8u, "gsWIN_APP_SYSTEM"},
    {0x00605D58u, "entIACTIVE_OBJ"},
    {0x00606260u, "gsRENDER_SYSTEM"},
    {0x006062ACu, "wrWND_MENU"},
    {0x006062C4u, "gssWND_RENDER"},
    {0x006062DCu, "gssAREA_DELIMITER"},
    {0x00606364u, "lstLIST_SIMPLE"},
    {0x00606380u, "wrSECRET_SYSTEM"},
    {0x006063F8u, "wrMSG_SYSTEM"},
    {0x00606600u, "sncCHANNEL"},
    {0x0060663Cu, "sncCHANNEL_LIST"},
    {0x00606654u, "txmTEXTURE"},
    {0x00606690u, "txmTEXTURE_LAY"},
    {0x006066D0u, "txmMANAGER"},
    {0x006066F8u, "vidDRIVER"},
    {0x00606848u, "inpINPUT"},
    {0x00606A30u, "d3dDRIVER"},
    {0x00606AB8u, "txmD3D_MANAGER"},
    {0x00606AF0u, "d3dCFG_PREP"},
    {0x00606B20u, "txmD3D_TEX"},
    {0x00606B58u, "txmD3D_TEX_LAY"},
    {0x00606BA0u, "d3dREND_DRIVER"},
    {0x00606C6Cu, "d3dOBJ_UD_PREP_CFG"},
    {0x00606C78u, "objUSR_DATA"},
    {0x00606C84u, "rendCFG_PREP"},
    {0x00606CE4u, "animSYSTEM"},
    {0x00606D1Cu, "animSYSTEM_GROUP"},
    {0x00606D5Cu, "objFILTER_FUNC"},
    {0x00606D60u, "objFILTER_NAME"},
    {0x00606D64u, "objFILTER_ID"},
    {0x00606D68u, "objFILTER_ANIM_NMB"},
    {0x00606D70u, "cdtCOLL_INST"},
    {0x00606DE0u, "cdtCOLL_OBJ"},
    {0x00606E98u, "msgADDR"},
    {0x00606EA8u, "lstLIST"},
    {0x00606ED0u, "partEMITTER_PHYS"},
    {0x00606F40u, "pteSPOT"},
    {0x00606FC8u, "m3dCTRL_1D_NOISE"},
    {0x00606FE4u, "pteMANAGER"},
    {0x00606FE8u, "pteSHADER"},
    {0x00607068u, "objMOD_TEX"},
    {0x00607084u, "objMOD_TEX_SCROLL"},
    {0x006070A0u, "objMOD_TEX_FRAME_ANIM"},
    {0x006070BCu, "objMOD_TEX_SEQ_ANIM"},
    {0x006070D8u, "objMOD_BLINK_TRANSP"},
    {0x006070F4u, "objMOD_NOISE_DEFORM_UV"},
    {0x00607110u, "m3dPRISM"},
    {0x0060715Cu, "objMODIFIER"},
    {0x00607180u, "objMOD_BILLBOARD"},
    {0x006071C0u, "pteEMAP"},
    {0x00607230u, "pteEMAP_CHROME"},
    {0x006072A0u, "pteEMAP_SPECULAR"},
    {0x00607460u, "pteEMAP_REFLECT"},
    {0x00607560u, "pteTEX2"},
    {0x006075D0u, "cdtCOLL_ANIM_SCN"},
    {0x006075DCu, "cdtCOLL_ANIM"},
    {0x006075E8u, "lstNODE_CACHE<class cdtCOLL_ANIM_NODE>"},
    {0x00607608u, "rendDRIVER"},
    {0x006076B8u, "rnsBUF_TRANSP_TYPE"},
    {0x006076BCu, "rnsSIGNATURE"},
    {0x00607704u, "objMOD_SKIN"},
    {0x00607720u, "cgmSEARCH"},
    {0x0060776Cu, "abvOBB_UPD"},
    {0x00607784u, "m3dOBB"},
    {0x006077B8u, "abvSPHERE_UPD"},
    {0x006077D0u, "abvPRISM_UPD"},
    {0x006077E8u, "abvBOX_UPD"},
    {0x00607800u, "abvVOL_UPD"},
    {0x0060781Cu, "objSET"},
    {0x00607820u, "objLOD"},
    {0x0060783Cu, "animLOD_SEL"},
    {0x0060786Cu, "objMOD_GEOM"},
    {0x00607888u, "objMOD_NOISE_DEFORM"},
    {0x006078ECu, "cdtCOLL"},
    {0x00607A44u, "gsAPP_SYSTEM"},
    {0x00607A94u, "gsMP_SYSTEM"},
    {0x00607AB4u, "gsMP_SERVER"},
    {0x00607AE4u, "gsMP_COMM"},
    {0x00607AF4u, "gsMP_CLIENT_FILTER_CLIENT2"},
    {0x00607B00u, "gsSND_SYSTEM"},
    {0x00607C20u, "gsSOUND_DESCR"},
    {0x00607D54u, "pshSHADOW_SYSTEM"},
    {0x00607D60u, "pshOBJ_USR_DATA"},
    {0x00607DD0u, "uiUI_SYSTEM"},
    {0x00607F70u, "mrrMIRROR_SYSTEM"},
    {0x00607F88u, "shtSHATTER"},
    {0x00607FACu, "cgmQUERY_BOUNDARY"},
    {0x006081E0u, "gsDOMAIN_LIST"},
    {0x00608274u, "gsINP_SYSTEM"},
    {0x006082A0u, "gsiCONTEXT_CINEMATIC"},
    {0x0060837Cu, "gsMP_NETWORK"},
    {0x00608394u, "fioFILE_MEM"},
    {0x006083C8u, "gspPLAY_SYSTEM"},
    {0x006083DCu, "gssREND_SYSTEM"},
    {0x006083ECu, "gssINP_SYSTEM"},
    {0x006083FCu, "gssWND"},
    {0x00608414u, "gssAREA"},
    {0x00608424u, "objFILTER_FIND_CDT_OBJ"},
    {0x00608430u, "gsLVL_SYSTEM"},
    {0x00608478u, "cdtCOLL_SCN"},
    {0x006084ECu, "gsMP_CLIENT"},
    {0x00608528u, "gsCFG_SYSTEM"},
    {0x006085BCu, "gsMP_CONNECTION"},
    {0x006085C8u, "cgmWED"},
    {0x006086D0u, "cinSYSTEM"},
    {0x006086E8u, "cinACN_FADE"},
    {0x006086F0u, "cinACN_CAMERA_CUT"},
    {0x006086F8u, "cinACN_MUSIC"},
    {0x00608700u, "cinACN_SOUND"},
    {0x00608708u, "cinACN_CONTRAINT"},
    {0x00608710u, "cinACN_COMMAND"},
    {0x00608718u, "cinACTION"},
    {0x00608720u, "cinACN_ANIMATE"},
    {0x00608728u, "cinACN_DESTROY_ENT"},
    {0x00608730u, "cinACN_CREATE_ENT"},
    {0x00608A08u, "aiDOMAIN_LIST_SPAWN"},
    {0x00608B80u, "pteEMAP_REFLECT_WATER"},
    {0x00608D18u, "aiaDOMAIN_LIST_ARENA"},
    {0x006090A0u, "aiwWAVE"},
    {0x006090E8u, "pteCAUSTICS"},
    {0x006091D8u, "domKILL_DOMAIN_LIST"},
    {0x00609250u, "domCLN_DOMAIN_LIST"},
    {0x006092C8u, "domACT_DOMAIN_LIST"},
    {0x00609340u, "domTPT_DOMAIN_LIST"},
    {0x006096F0u, "peffSMOKE_ANIM"},
    {0x00609790u, "rplEFFECT"},
    {0x006097F8u, "rplRIPPLE"},
    {0x00609864u, "rplSTEAM"},
    {0x00609940u, "m3dSPL_QUAT"},
    {0x0060996Cu, "m3dSPL_LAGRANGE"},
    {0x00609998u, "m3dSPL_BEZIER3D"},
    {0x006099C4u, "m3dSPL_HERMIT"},
    {0x006099F0u, "m3dSPL_LINEAR3D"},
    {0x00609A1Cu, "m3dSPL_LINEAR2D"},
    {0x00609AF8u, "m3dNOISE_GRAD"},
    {0x00609B04u, "m3dNOISE"},
    {0x0060A5E0u, "netDRV"},
    {0x0060A698u, "netDRV_DPUBI"},
    {0x0060A7D8u, "netUBI_SERVERREG"},
    {0x0060AB60u, "pteFOG_GROUND"},
    {0x0060ABC8u, "fntMANAGER"},
    {0x0060AC04u, "CRegisterServer"},
    {0x0060AC48u, "clPointerList<class clData *>"},
    {0x0060ACA0u, "clData"},
    {0x0060ACCCu, "clDataBin"},
    {0x0060AD28u, "clParentGroups"},
    {0x0060AD4Cu, "clPointerList<class clParentGroup *>"},
    {0x0060AD78u, "clPointerMap<void *, class CHttpDownload *>"},
    {0x0060AD98u, "clTCPClient"},
    {0x0060ADA8u, "CHttpRequest"},
    {0x0060ADB8u, "clExtalloc_Override_Baseclass"},
    {0x0060ADC8u, "CHttpDownload"},
    {0x0060ADE0u, "_STL::out_of_range"},
    {0x0060ADECu, "_STL::logic_error"},
    {0x0060ADF8u, "_STL::__Named_exception"},
    {0x0060AE04u, "_STL::length_error"},
    {0x006218E0u, "type_info"},
    {0x0062190Cu, "exception"},
    {0x006219A4u, "clTCPProtocol"},
    {0x006219B4u, "clFifo"},
    {0x006219D8u, "clPointerList<class clMemoryElement *>"},
    {0x006219FCu, "clDataRef"},
    {0x00621A20u, "clDataStrRef"},
    {0x00621A44u, "clDataLong"},
    {0x00621A68u, "clDataStr"},
    {0x00621A9Cu, "clDataSerialize"},
    {0x00621AA4u, "clConnectElem"},
    {0x00621AB8u, "clPointerList<class clGameMessage *>"},
    {0x00621AE4u, "clPointerList<class clSendElement *>"},
    {0x00621B00u, "clPointerList<class clRcvElement *>"},
    {0x00621B1Cu, "clSRPGSConnect"},
    {0x00621B38u, "clSRPGSClient"},
    {0x00621B4Cu, "clSRPClient"},
    {0x00621B78u, "clGSMessage"},
    {0x00621BA0u, "clMessage"},
    {0x00621BC0u, "clGameMessage"},
    {0x00621BE8u, "clGSEncryptMessage"},
    {0x00621C20u, "clRcvMsgQueue"},
    {0x00621C4Cu, "clSendMsgQueue"},
    {0x00621DF4u, "clLobbyCallbacks"},
    {0x00621EA4u, "clSessionCallbacks"},
    {0x00621F10u, "clFriendsCallbacks"},
    {0x00621F4Cu, "CProxyHandler"},
    {0x00621F6Cu, "clPointerMap<int, class clGameResult *>"},
    {0x00621FACu, "clMatchResults"},
    {0x00621FC4u, "clProxyHandler"},
    {0x00621FDCu, "clPointerMap<class _STL::basic_string<char, class _STL::char_traits<char>, class ExtAlloc::Allocator<char>>, class clPlayerResult *>"},
    {0x00621FFCu, "clPlayerResults"},
    {0x0062213Cu, "CMsgQueue"},
    {0x00622164u, "clPointerList<class CConnection *>"},
    {0x00622180u, "clPointerList<class CCurMessage *>"},
    {0x0062219Cu, "CConnectionList"},
    {0x006221D8u, "clPointerMap<class _STL::basic_string<char, class _STL::char_traits<char>, class ExtAlloc::Allocator<char>>, class clResult *>"},
    {0x006222F0u, "CLobbySrvConnectionList"},
    {0x00622368u, "__non_rtti_object"},
    {0x006223A0u, "bad_cast"},
    {0x006223ACu, "clPointerMap<void *, class PRNGAlgorithm *>"},
    {0x006223CCu, "clPointerMap<void *, class CryptoAlgorithm *>"},
    {0x006223ECu, "clPointerMap<void *, class PKCAlgorithm *>"},
    {0x0062240Cu, "HashModule_SHA1"},
    {0x0062243Cu, "HashModule_MD5"},
    {0x0062246Cu, "PRNGModule_MGF1"},
    {0x0062248Cu, "CipherModule_Blowfish"},
    {0x006224ACu, "CGSXor"},
    {0x006224BCu, "CipherModule_GSXor"},
    {0x006224DCu, "PKCModule_RSA"},
    {0x00622510u, "SecureHashAlgorithm1"},
    {0x00622520u, "MD5"},
    {0x00622530u, "CBlowFish"},
    {0x00622548u, "RSA"},
    {0x00622558u, "clSRProtocol"},
    {0x00622594u, "clSRPSegment"},
    {0x0062259Cu, "clSegment"},
    {0x006225B4u, "clBasicProtocol"},
    {0x006225D8u, "clPointerDeque<class clSegment *>"},
    {0x0062266Cu, "clProxyConnection"},
    {0x00622690u, "clPointerList<class clProxyMessage *>"},
};
#endif

 
#define VT_PLAYER              0x005FB4F8u
#define VT_HUD_WINDOW          0x006058D0u
#define VT_UI_SYSTEM           0x00603F28u
#define VT_APP_SYSTEM          0x00606230u    
#define VT_SND_LOW             0x00606788u    
#define VT_DOM_VIS             0x006060A8u    
#define VT_DOM_SND             0x00607BA8u    
#define VT_DOM_MUS             0x00607B28u    
#define VT_DOM_MSG             0x006063F8u    
#define VT_DOM_SECRET          0x00606380u    
#define VT_DOM_ACT             0x006092C8u    
#define VT_DOM_AI              0x00608A08u    
#define VT_DOM_ARENA           0x00608D18u    
#define VT_DOM_CLEAN           0x00609250u    
#define VT_DOM_KILL            0x006091D8u    
#define VT_DOM_TPT             0x00609340u    
#define VT_SND_BUFFER          0x006068D0u    
#define VT_D3D_REND            0x00606BA0u    
#define SITE_CLEAR_FLAGS       0x0051B91Fu    
#define RA_POLY_COMPAT_LO      0x004E9670u    
#define RA_POLY_COMPAT_HI      0x004EA0B0u
#define VT_REFINE_EXCL         0x005FA0D4u    
#define VT_SND_STR_BUFFER      0x006069B0u    
#define SITE_PAIN_SHIELD       0x0041EA75u    
#define SITE_PAIN_NORMAL       0x0041EA88u    
#define SITE_PAIN_FLASH_TIME   0x0041EAB2u    
#define SITE_PAIN_FLASH_COLOR  0x0041EAB9u    
#define SITE_SND_BUF_CAPS      0x004B96B0u    
#define VT_SND_CHN_SPH         0x005F931Cu    
#define VT_SND_CHN_3D          0x005F9354u    
#define VT_SND_CHN             0x00606600u    
#define VT_PHYS_MATH           0x005FEFD4u    
#define VT_PHYS_DRIFT_MATH     0x005FEFB4u    
#define VT_PLAYER_MP           0x005FB708u    
#define VS_REND_DRAWPOLY        16    
#define VS_REND_DRAWPOLY_FN    0x004BBFC0u
#define VS_PLR_FRAME            33    
#define VS_PLR_FRAME_FN        0x0041E0C0u
#define VS_PLR_CDT_FIREABLE     50    
#define VS_PLR_CDT_FIREABLE_FN 0x0041E730u
#define VS_PLR_PICK_HEALTH      57    
#define VS_PLR_PICK_HEALTH_FN  0x00425430u
#define VS_PLR_PICK_ARMOR       58    
#define VS_PLR_PICK_ARMOR_FN   0x00425490u
#define VS_PLR_PICK_POWERUP     59    
#define VS_PLR_PICK_POWERUP_FN 0x004255B0u
#define VS_PLR_SET_DEFAULTS     65    
#define VS_PLR_SET_DEFAULTS_FN 0x0041F0E0u
#define VS_HUD_UPDATE           17    
#define VS_HUD_UPDATE_FN       0x00497570u
#define VS_PLR_INIT_LEVEL       32    
#define VS_PLR_INIT_LEVEL_FN   0x0041D880u
#define VS_UI_RENDER             2    
#define VS_UI_RENDER_FN        0x0051A620u
#define VS_APP_INIT_SUBSYS       2    
#define VS_APP_INIT_SUBSYS_FN  0x004AA6A0u
#define VS_SND_SET_MUSIC        16    
#define VS_SND_SET_MUSIC_FN    0x004B5AA0u
#define VS_CHN_PLAY              1    
#define VS_CHN_PLAY_FN         0x004B0FA0u
#define VS_CHN_ISPLAY            2    
#define VS_CHN_ISPLAY_FN       0x004B11A0u
#define VS_CHN_STOP              3    
#define VS_CHN_STOP_FN         0x004B1140u
#define VS_SBUF_PLAY            11    
#define VS_SBUF_PLAY_FN        0x004B9E40u
#define VS_SSBUF_PLAY           11    
#define VS_SSBUF_PLAY_FN       0x004B9E40u
#define VS_CHN3D_PLAY            1    
#define VS_CHN3D_PLAY_FN       0x004B0FA0u
#define VS_CHN_ADVANCE           9    
#define VS_CHN_ADVANCE_FN      0x004B1420u
#define VS_CHN3D_ADVANCE         9    
#define VS_CHN3D_ADVANCE_FN    0x004B1420u
#define VS_CHNB_ADVANCE          9    
#define VS_CHNB_ADVANCE_FN     0x004B1420u
#define VS_PHYS_PROCESS          6    
#define VS_PHYS_PROCESS_FN     0x005095A0u
#define VS_PHYSD_PROCESS         6    
#define VS_PHYSD_PROCESS_FN    0x005095A0u
#define VS_PLRMP_FRAME          33    
#define VS_PLRMP_FRAME_FN      0x0042AF30u
#define VS_DOMSND_UPDATE        16    
#define VS_DOMSND_UPDATE_FN    0x00512500u
#define VS_DOMSND_ENTER         17    
#define VS_DOMSND_ENTER_FN     0x00512480u
#define VS_SBUF_DUPLICATE       16    
#define VS_SBUF_DUPLICATE_FN   0x004B9890u
#define VS_SSBUF_DUPLICATE      16    
#define VS_SSBUF_DUPLICATE_FN  0x004B9890u
#define VS_SBUF_SETVOL           6    
#define VS_SBUF_SETVOL_FN      0x004B9C30u
#define VS_SSBUF_SETVOL          6    
#define VS_SSBUF_SETVOL_FN     0x004B9C30u
#define VS_SND_SET_PRIMARY       8    
#define VS_SND_SET_PRIMARY_FN  0x004B5490u
#define VS_SND_GET_VOLUME       10    
#define VS_SND_GET_VOLUME_FN   0x00000000u
#define VS_SND_SET_MUSVOL       21    
#define VS_SND_SET_MUSVOL_FN   0x004B5F20u
#define VT_FIO_DISK            0x00605564u    
#define VT_SCN_DOMAIN          0x005FCF28u    
#define VT_M3D_BOX             0x005F9B68u    
#define VT_FOG_GROUND          0x0060AB60u    
#define VT_DOM_SND_ENT         0x00607C58u    
#define WR_RDATA_LO            0x005F9000u    
#define WR_RDATA_HI            0x00629DBEu
#define WR_IMAGE_END           0x009E9000u
#define VS_WPN_FRAME            34    
#define VS_WPN_SHOOT            38    
#define VS_WPN_SHOOTFN          26    

typedef struct { const char *cls; uint32_t vtbl; uint32_t frame; uint32_t shoot; uint32_t shootfn; } wrWeaponVT;
static const wrWeaponVT WR_WEAPON_VTABLES[] = {
    { "pwpSHOVEL", 0x005FADA0u, 0x00415560u, 0x0040AC20u, 0x004155A0u },
    { "pwpCOLT", 0x005FA1D0u, 0x0040C940u, 0x0040AC20u, 0x0040A8B0u },
    { "pwpSTG", 0x005FABB0u, 0x004146E0u, 0x0040AC20u, 0x0040A8B0u },
    { "pwpMACHINEGUN", 0x005FA5E0u, 0x0040FD70u, 0x0040AC20u, 0x0040A8B0u },
    { "pwpMINIGUN", 0x005FAA70u, 0x00413F40u, 0x0040AC20u, 0x0040A8B0u },
    { "pwpCROSSBOW", 0x005FA500u, 0x0040DEF0u, 0x0040D9C0u, 0x0040D7E0u },
    { "pwpACIDGUN", 0x005F94B0u, 0x004019B0u, 0x004017D0u, 0x004016D0u },
    { "pwpATOMICGUN", 0x005F98E0u, 0x00404A90u, 0x00404550u, 0x00404440u },
    { "pwpBASOOKA", 0x005F9DC0u, 0x00408780u, 0x00408950u, 0x00408870u },
    { "pwpMEDUSA", 0x005FA850u, 0x004106B0u, 0x004107D0u, 0x004106F0u },
    { "pwpBOMB", 0x005F9BA0u, 0x00406D10u, 0x00406D20u, 0x00406F10u },
};
#define WR_WEAPON_VTABLE_COUNT 11

 
#define CS_PROCESS_INPUT       0x0041E31Eu   
#define CS_UPDATE_TIMERS       0x0041E5BAu   
#define CS_PWR_KEY_0           0x004201C3u   
#define CS_PWR_KEY_1           0x00420216u   
#define CS_PWR_KEY_2           0x00420269u   
#define CS_PWR_RESTORE         0x0041EE88u   
#define CS_NPC_DEATH           0x00453279u   
#define CS_GSL_SAVE            0x0052FF67u   
#define CS_GSL_LOAD            0x0052FF77u   
#define CS_SHOOT_NOTIFY        0x0041E3AAu   
#define CS_SND_FIND_DISC       0x004B6905u   
#define CS_MUS_FIND_DISC       0x004B5C75u   
#define CS_ZOOM_NOTIFY_1       0x0041FEECu   
#define CS_ZOOM_NOTIFY_2       0x0041FFCFu   
#define CS_UI_UCOORD           0x0048C419u   
#define CS_UI_RESIZE_1         0x00519E74u   
#define CS_UI_RESIZE_2         0x0051A0DAu   
#define CS_UI_RECT_RENDER      0x005296D3u   
#define CS_FOV_ZOOM            0x0042D991u   
#define CS_FOV_UNZOOM          0x0042D9B2u   
#define CS_FOV_UPDATE          0x0042DDD6u   
#define CS_FOV_WINDOW          0x0053E0D2u   
#define CS_FOV_CINEMA          0x0054485Bu   
#define CS_ASPECT_WINDOW       0x0053E0C0u   
#define CS_CAM_CTRL_UPDATE     0x00422416u   
#define CS_WINMAIN             0x005811B4u   
#define CS_PROCESS_INPUT_TARGET       0x0041F790u
#define CS_UPDATE_TIMERS_TARGET       0x004251A0u
#define CS_PWR_KEY_0_TARGET           0x004257B0u
#define CS_PWR_KEY_1_TARGET           0x004257B0u
#define CS_PWR_KEY_2_TARGET           0x004257B0u
#define CS_PWR_RESTORE_TARGET         0x004257B0u
#define CS_NPC_DEATH_TARGET           0x0054BE00u
#define CS_GSL_SAVE_TARGET            0x0052FFD0u
#define CS_GSL_LOAD_TARGET            0x00530260u
#define CS_SHOOT_NOTIFY_TARGET        0x0042D9C0u
#define CS_SND_FIND_DISC_TARGET       0x004FF0B0u
#define CS_MUS_FIND_DISC_TARGET       0x004FF0B0u
#define CS_ZOOM_NOTIFY_1_TARGET       0x0042D940u
#define CS_ZOOM_NOTIFY_2_TARGET       0x0042D940u
#define CS_UI_UCOORD_TARGET           0x0051B3C0u
#define CS_UI_RESIZE_1_TARGET         0x00519D90u
#define CS_UI_RESIZE_2_TARGET         0x00519D90u
#define CS_UI_RECT_RENDER_TARGET      0x00528D50u
#define CS_FOV_ZOOM_TARGET            0x00569FF0u
#define CS_FOV_UNZOOM_TARGET          0x00569FF0u
#define CS_FOV_UPDATE_TARGET          0x00569FF0u
#define CS_FOV_WINDOW_TARGET          0x00569FF0u
#define CS_FOV_CINEMA_TARGET          0x00569FF0u
#define CS_ASPECT_WINDOW_TARGET       0x00569EF0u
#define CS_CAM_CTRL_UPDATE_TARGET     0x0042DB40u
#define CS_WINMAIN_TARGET             0x004AA010u

 
#define DT_FIO_DISK_INIT       0x004E7E20u
#define DT_FIO_DISK_INIT_STEAL 5
#define DT_FIO_DISK_INIT_RELOC 0x00000000u
static const uint8_t DT_FIO_DISK_INIT_BYTES[5] = {0x83, 0xEC, 0x34, 0x53, 0x55};
#define DT_FIO_MEM_INIT        0x004E8150u
#define DT_FIO_MEM_INIT_STEAL  5
#define DT_FIO_MEM_INIT_RELOC  0x00000000u
static const uint8_t DT_FIO_MEM_INIT_BYTES[5] = {0x83, 0xEC, 0x24, 0x53, 0x55};
#define DT_FIO_IS_EXIST        0x004E7690u
#define DT_FIO_IS_EXIST_STEAL  8
#define DT_FIO_IS_EXIST_RELOC  0x00000008u
static const uint8_t DT_FIO_IS_EXIST_BYTES[8] = {0x6A, 0x00, 0x51, 0xE8, 0x99, 0xA4, 0x09, 0x00};
#define DT_INP_GET_INPUT       0x004B67F0u
#define DT_INP_GET_INPUT_STEAL 5
#define DT_INP_GET_INPUT_RELOC 0x00000000u
static const uint8_t DT_INP_GET_INPUT_BYTES[5] = {0x53, 0x8B, 0xD9, 0x55, 0x56};
#define DT_MSG_SEND            0x004D03C0u
#define DT_MSG_SEND_STEAL      5
#define DT_MSG_SEND_RELOC      0x00000000u
static const uint8_t DT_MSG_SEND_BYTES[5] = {0x51, 0x8B, 0x44, 0x24, 0x08};
#define DT_SND_PLAY            0x004B0FA0u
#define DT_SND_PLAY_STEAL      5
#define DT_SND_PLAY_RELOC      0x00000000u
static const uint8_t DT_SND_PLAY_BYTES[5] = {0x56, 0x8B, 0xF1, 0x85, 0xF6};
#define DT_UI_ACTION           0x005190A0u
#define DT_UI_ACTION_STEAL     5
#define DT_UI_ACTION_RELOC     0x00000000u
static const uint8_t DT_UI_ACTION_BYTES[5] = {0x8B, 0x44, 0x24, 0x04, 0x53};
#define DT_TXM_MGR_LOAD        0x004B36D0u
#define DT_TXM_MGR_LOAD_STEAL  6
#define DT_TXM_MGR_LOAD_RELOC  0x00000000u
static const uint8_t DT_TXM_MGR_LOAD_BYTES[6] = {0x81, 0xEC, 0x04, 0x01, 0x00, 0x00};

 
 
typedef struct { const char *name; uint32_t addr; float value; uint32_t operand; } wrPhys;
static const wrPhys WR_PHYS[] = {
    { "gravity", 0x00421FEBu, 30.0f, 0 },    
    { "gravity_water", 0x00421FC6u, 2.0f, 0 },    
    { "walk_speed", 0x0041F7A4u, 5.0f, 0 },    
    { "walk_accel", 0x0041F7AEu, 30.0f, 0 },    
    { "run_speed", 0x0041F84Au, 10.0f, 0 },    
    { "run_accel", 0x0041F854u, 90.0f, 0 },    
    { "jump_speed", 0x00422FEAu, 10.0f, 0 },    
    { "ground_friction", 0x00421AD1u, 200.0f, 0x005FB64Cu },    
    { "pitch_max", 0x00422A47u, 175.0f, 0x005FB6C8u },    
    { "pitch_min", 0x00422A68u, 5.0f, 0x005F980Cu },    
};
#define WR_PHYS_COUNT 10

 
typedef struct { int weapon; uint32_t constant; float speed; int count; uint32_t operand[6]; } wrProjSpeed;
static const wrProjSpeed WR_PROJ_SPEED[] = {
    { 6, 0x005F9E94u, 50.0f, 6, { 0x00408A3Au, 0x00408A5Eu, 0x00408A7Bu, 0x00408A87u, 0x00408A94u, 0x00408AA1u } },    
    { 5, 0x005F91B4u, 128.0f, 3, { 0x004018BAu, 0x004018DEu, 0x004018FBu } },    
    { 4, 0x005FA48Cu, 297.6f, 3, { 0x0040DB87u, 0x0040DBABu, 0x0040DBC8u } },    
};
#define WR_PROJ_SPEED_COUNT 3

 
#define OFS_ENT_ID             0x0088   
#define OFS_ENT_ANIM           0x00C0   
#define OFS_HEALTH             0x00D0   
#define OFS_PLR_WEAPONS        0x01AF   
#define OFS_PLR_CUR_WPN        0x01B3   
#define OFS_PLR_MOVEFLAGS      0x01F3   
#define OFS_PLR_ARMOR          0x0203   
#define OFS_PLR_MONEY          0x0207   
#define OFS_PLR_POWERUPS       0x0223   
#define OFS_PLR_MAXSPEED       0x0267   
#define OFS_PLR_ACCEL          0x026B   
#define OFS_PLR_VEL            0x0277   
#define OFS_PLR_GRAVITY        0x0283   
#define OFS_PLR_FLOOR_HEIGHT   0x028B   
#define OFS_PLR_CTRLVEL        0x02B7   
#define OFS_NPC_AIFLAGS        0x046F   
#define OFS_WPN_AMMO           0x019B   
#define OFS_WPN_CLIPSIZE       0x01A7   
#define OFS_WPN_CLIP           0x01AB   
#define OFS_WPN_COOLDOWN       0x017B   
#define OFS_DMG_TYPE           0x0004   
#define OFS_DMG_AMOUNT         0x0006   
#define OFS_DMG_SRC            0x000A   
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
#define OFS_ENT_MAXHEALTH      0x00D4   
#define OFS_ENT_FLAGS_C        0x000C   
#define OFS_NPC_ENEMY          0x04DF   
#define OFS_NPC_ANIMRATE       0x053B   
#define OFS_NPC_MAXSPEED       0x016F   
#define OFS_NPC_DECIDE_TMR     0x04A7   
#define OFS_PLR_PITCH          0x01BB   
#define OFS_PLR_CAMCTRL        0x02D7   
#define OFS_PLR_NEXT_WPN       0x01B7   
#define OFS_WPN_FLAGS          0x016B   
#define OFS_WPN_RATE           0x016F   
#define OFS_WPN_MAXAMMO        0x0173   
#define OFS_WPN_DAMAGE         0x0177   
#define OFS_WPN_TYPE           0x0098   
#define OFS_WPN_FLAGS2         0x01AF   
#define OFS_INP_KEYS           0x000C   

 
#define WR_RETAIL              1   
#define VS_UI_SHOW_MSG         9   
#define OFS_PLR_BODY           0x2DB   
#define OFS_WPN_TIP            0x197   
#define VS_PLR_SET_CUR_WPN     66   
#define VS_PLR_PICK_WEAPON     55   
#define VS_NPC_START_DEATH     34   
#define OFS_WPN_RATE2          0x1BF   
#define MSG_DAMAGE             0x4C6   
#define DMG_SIZE               0xE   
#define DMG_TYPE_BYTE          1   
#define DMG_TYPE_SHIFT         1   
#define DMG_KILL_TYPE          0   
#define DMG_KILL_SUBTYPE       2   
#define PJL_INIT_SIZE          0x55   
#define PJL_INIT_44            1   
#define OFS_CURSOR_ARGB        0x28   
#define OFS_CURSOR_SCALE       0x2C   
#define OFS_CURSOR_TABLE       0x38   
#define CURSOR_HIDE_OFS        0x1C   
#define CURSOR_HIDE_BIT        0x10   
#define CLEAR_FLAGS_ORIG       3   
#define REFINE_SKIP_IDX        3   
#define CS_FOV_CINEMA_END      0x00544D2D   
#define OFS_DOM_LEVEL_OBJ      0xCC   
#define OFS_DOMLIST_COUNT      0xA0   
#define OFS_DOMLIST_ARRAY      0xA4   
#define OFS_DOM_SCN            0x98   
#define OFS_DOM_FLAGS          0xD4   
#define OFS_SND_MUSIC_DIR      0x10   
#define OFS_SND_MEDIASEEKING   0x168A   
#define VS_SND_STOP_MUSIC      17   
#define VS_SND_GET_MUSIC       18   
#define OFS_SBUF_RATE          0x34   
#define OFS_SNM_TABLE          0x150   
#define OFS_SNMD_LENGTH        0x1E8   
#define SNMD_BUF_SLOTS         10   
#define SNMD_BUF_STRIDE        16   
#define SND_BUF_CAPS_OPC       0x0D   
#define SND_BUF_CAPS_ORIG      0x40000   
#define SND_BUF_CAPS_PITCHED   0x40020   

 
#define C_POWERUP_SLOWMO       0.25f   
#define C_POWERUP_TIME         30.0f   
#define C_MSG_PLR_NOTIFY       0x40E   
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
