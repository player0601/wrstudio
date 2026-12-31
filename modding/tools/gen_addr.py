#!/usr/bin/env python3
"""
gen_addr.py -- single source of truth for every address WRML touches.

Each entry is checked against db/WillRock.exe and db/WillRock.map before the
header is written. If one check fails the script exits non-zero and nothing
is generated, so a wrong address can never reach a build.

  kind "vslot"  : vtable slot. Checks the map name of the vtable and that the
                  slot currently holds `expect` (the function named in the map).
  kind "call"   : E8 rel32 call site. Checks the opcode and that it targets
                  `expect`.
  kind "func"   : function entry. Checks the map name.
  kind "global" : data address. Checks the map name.
  kind "bytes"  : raw bytes at an address (for patch sites).

Output: modding/wrml/include/wr_addr.h and modding/build/sites.json
"""
import json, struct, sys, os, hashlib
import pefile

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
EXE = os.path.join(ROOT, "db", "WillRock.exe")
SYM = os.path.join(ROOT, "db", "symbols.json")
OUT_H = os.path.join(ROOT, "modding", "wrml", "include", "wr_addr.h")
OUT_J = os.path.join(ROOT, "modding", "build", "sites.json")

pe = pefile.PE(EXE, fast_load=True)
BASE = pe.OPTIONAL_HEADER.ImageBase
SECS = [(BASE + s.VirtualAddress, s.get_data()) for s in pe.sections]

def rd(va, n):
    for lo, d in SECS:
        if lo <= va < lo + len(d):
            return d[va - lo: va - lo + n]
    raise SystemExit(f"address {va:08X} not in image")

names = {}
for s in json.load(open(SYM))["symbols"]:
    names.setdefault(s["rva"], []).append(s["demangled"] or s["decorated"])

def has_name(va, frag):
    return any(frag in n for n in names.get(va, []))

GLOBALS = [
    ("G_PLAYER",          0x006035F8, "plrPlayer",        "plrPLAYER*"),
    ("G_APPSTATE",        0x00948224, "gsAppState",       "int; 0x20000 MP client, 0x40000 in game, 0x400000 MP join pending, 0x800 demo playback, 0x400 demo record"),
    ("G_SYS_INPUT",       0x00948238, "gsSysInput",       "gsINP_SYSTEM*; +0x3C inpINPUT*, +0x40 action table"),
    ("G_ELAPSED",         0x009482DC, "gsElapsedTime",    "float, = scale * realDt, clamped to 0.1"),
    ("G_UI_SYSTEM",       0x0094DCE8, "uiSystem",         "wrUI_SYSTEM*; +0x164 saved time scale while a menu is open"),
    ("G_SYS_MP",          0x00948250, "gsSysMP",          "gsMP_SYSTEM*; +0x28 == 1 in single player"),
    ("G_SYS_CLIENT",      0x00948264, "gsSysClient",      "gsMP_CLIENT*; vtbl+0x2C SendMsg(ent,id,data,flags)"),
    ("G_SYS_RENDER",      0x00948244, "gsSysRender",      "gsRENDER_SYSTEM*"),
    ("G_TXM_MANAGER",     0x00611FD8, "txmManager",       "txmMANAGER*"),
    ("G_STAT",            0x0060F098, "wrSysStat",        "wrSTAT_SYSTEM*"),
    ("G_HWND",            0x0060F2D8, "apHMainWindow",    "HWND of the game window (_gsWndProc 004979C0)"),
    ("G_MSG_SYSTEM",      0x008B6720, "msgSystem",        "msgSYSTEM (object, not a pointer)"),
    ("G_REND_DRV",        0x009344EC, "rendDrv",          "rendDRIVER*"),
    ("G_FONT_MANAGER",    0x00956F88, "fontManager",      "uiFONT_MANAGER*: font_s, font_b, font_h"),
    ("G_SCREEN_DX",       0x0095CC40, "gssScreenDX",      "int screen width in pixels (+4 = height)"),
    ("G_CURSOR",          0x0094837C, "gscCursor",        "gscCURSOR: +0 flags (0x10 hidden), +4 index, +8/+C screen pos, +24 ARGB, +28 scale, +34 table {hotX,hotY,scale,txm*}"),
    ("G_CAMERA",          0x00948228, "gsCameraPtr",      "camCAMERA*: +0x14C horizontal FOV (default 75)"),
    ("G_SYS_SOUND",       0x00948230, "gsSysSound",       "gsSND_SYSTEM*"),
    ("G_SNM_MANAGER",     0x00612038, "snmManager",       "snmMANAGER*: sound cache, NULL if sound is off"),
    ("G_SCENE",           0x0094821C, "gsScenePtr",       "scnSCENE*"),
    ("G_SND_LOW",         0x00612018, "sndSystem",        "sndSYSTEM* (DirectShow music + DirectSound): vtable +0x48 SetMusic(sndMUSIC*, int fade), +0x4C StopMusic, +0x50 GetMusic, +0x5C SetMusicVolume(float dB)"),
    ("G_SYS_LEVEL",       0x0094824C, "gsSysLevel",       "gsLVL_SYSTEM*: FindTplName (vtable +0x24) loads templates on demand"),
    ("G_SYS_CINEMA",      0x00948240, "gsSysCinema",      "cinSYSTEM*; +0x80 bit 0 = cutscene playing (ProcessFRAME 0041B73D)"),
    ("G_SYS_VIS",         0x0094823C, "gsSysVis",         "gsVIS_SYSTEM*: a gsDOMAIN_LIST (visibility domains)"),
    ("G_DOM_ARENA",       0x0095D94C, "aiaArenaDomList",  "aiaDOMAIN_LIST_ARENA*"),
    ("G_DOM_SPAWN",       0x0095D96C, "aiSpawnDomList",   "aiDOMAIN_LIST_SPAWN*"),
    ("G_DOM_CLEAN",       0x00963450, "domClnList",       "domCLN_DOMAIN_LIST*"),
    ("G_DOM_ACT",         0x00963468, "domActList",       "domACT_DOMAIN_LIST*"),
    ("G_DOM_TPT",         0x00963470, "domTptList",       "domTPT_DOMAIN_LIST*"),
    ("G_DOM_KILL",        0x009635DC, "domKillList",      "domKILL_DOMAIN_LIST*"),
    ("G_SCENE_NAME",      0x00948118, "gsSceneFullName",  "char[]: the level file being played (__gsLoadLevel 005211A4)"),
    ("G_PLR_CTRL_FORW",   0x00603528, "_plrCtrlForw",     "_plrMOVE_CTRL; +0 float -1..1 forward control"),
    ("G_PLR_CTRL_SIDE",   0x006035F0, "_plrCtrlSide",     "_plrMOVE_CTRL; +0 float -1..1 strafe control (+ = right)"),
]
RAW_GLOBALS = [
    ("G_TIME_SCALE",      0x005F72A0, "float read by gsMsgGetElapsedTimeScale (004FC970: fld [005F72A0])"),
    ("G_ENT_CLASS_COUNT", 0x00940C28, "int: entries in the entity class table (entRegisterClass 004F56F3)"),
    ("G_DOM_MSG",         0x0060F030, "wrMSG_SYSTEM* (a gsDOMAIN_LIST), stored by wrMsgInit 0049E213"),
    ("G_DOM_SECRET",      0x0060F02C, "wrSECRET_SYSTEM* (a gsDOMAIN_LIST), stored by wrMsgInit 0049E2AB"),
    ("G_AIM_INFO",        0x009483AC, "cdtINFO*: the crosshair ray of this frame (plrPLAYER::UpdateCursor 00420940): +0 flags (2 = hit), +4 animINST* hit (+0x13C its entity), +0x10 point, +0x1C distance"),
    ("G_AIM_ENT",         0x009483A8, "entENTITY*: what the crosshair is on, NULL if nothing (UpdateCursor)"),
    ("G_AIM_POINT",       0x0094838C, "m3dV: the world point the crosshair is on (UpdateCursor 00420AB3)"),
    ("G_ENT_CLASS_TABLE", 0x00940C30, "0x90-byte records: name[0x40], +0x40 tag, +0x44 type, +0x48 Create, +0x4C template[0x40], +0x8C exact-name flag"),
]

FUNCS = [
    ("F_SET_TIME_SCALE",  0x004FC940, "gsMsgSetElapsedTimeScale", "__fastcall(float) -- float on stack"),
    ("F_GET_TIME_SCALE",  0x004FC970, "gsMsgGetElapsedTimeScale", ""),
    ("F_PLR_ACTIVATE_PWR",0x00422160, "plrPLAYER::ActivatePowerup", "__thiscall(int idx)"),
    ("F_PLR_UPDATE_TIMERS",0x00421B50,"plrPLAYER::UpdateTimers", "__thiscall()"),
    ("F_PLR_PROCESS_INPUT",0x0041C960,"plrPLAYER::ProcessInput", "__thiscall()"),
    ("F_NPC_START_DEATH", 0x00530BE0, "aiNPC::StartDeath", "__thiscall(dmgDAMAGE*)"),
    ("F_WPN_RECHARGE",    0x00415250, "pwpWEAPON::Recharge", "__thiscall() refill clip from reserve"),
    ("F_RELEM_SET_TEXTW", 0x00514570, "uiRENDER_ELEM::SetTextW", "__thiscall(const u16*, int maxlen)"),
    ("F_TXM_ADD",         0x004A47B0, "txmMANAGER::Add", "__thiscall(char*, int, int mode) -> txmTEXTURE*"),
    ("F_ANIM_GET_POS",    0x004C3C90, "animINST::GetPos", "__thiscall(m3dV*)"),
    ("F_ANIM_GET_DIR",    0x004C3CA0, "animINST::GetDir", "__thiscall(m3dV*)"),
    ("F_ANIM_SET_DIR_XZ", 0x004C3990, "animINST::SetDir_XZ", "__thiscall(m3dV*)"),
    ("F_ENT_REGISTER_CLASS",0x004F56F0, "entRegisterClass", "__fastcall(char* name, int tag, int type, Create*, char* tpl, int exact)"),
    ("F_ANIM_SET_SEQ",    0x004C4E50, "animINST::SetAnimSeq", "__thiscall(int seq, float time)"),
    ("F_TPL_FIND_SEQ",    0x004C2D30, "animTPL::FindSeqName", "__thiscall(char*) -> index, -1"),
    ("F_APNAME_SET",      0x004A09F0, "apNAME::SetName", "__thiscall(char*): strncpy 0x3F"),
    ("F_FNM_FIND_DISC",   0x004ECAD0, "fnmFindDisc", "__fastcall(char* dir, char* name, char* ext) -> path or NULL"),
    ("F_CAM_GET_ORIGIN",  0x00553770, "camCAMERA::GetOrigin", "__thiscall(m3dV*)"),
    ("F_WPN_ORG_DIR_TIP", 0x0052E5A0, "wpnWEAPON::GetOrgDirTip", "__thiscall(m3dV* org, m3dV* dirZ): the weapon tip object (+0x17B)"),
    ("F_LVL_FIND_TPL",    0x00521AC0, "gsLVL_SYSTEM::FindTplName", "__thiscall(char*) -> animTPL*, loads it if needed"),
    ("F_SCN_CREATE_INST", 0x004DDD20, "scnSCENE::CreateInst", "__thiscall(animTPL*, animCREATE_DATA*, int=-1) -> animINST*"),
    ("F_SCN_DESTROY_INST",0x004DE390, "scnSCENE::DestroyInst", "__thiscall(animINST*)"),
    ("F_ANIM_INVALIDATE", 0x004C3030, "animINST::Invalidate", "__thiscall(int): 0xC4 after moving (SetDir_XZ)"),
    ("F_ENT_CLASS_TPL",   0x004F5F80, "entGetClassTplName", "__fastcall(char* cls, char* out): copies the class's template name, 0 if none"),
    ("F_ENT_CREATE",      0x004F5C80, "entCreate", "__fastcall(scnSCENE*, char* cls, char* tpl, animCREATE_DATA*, void* init, int)"),
    ("F_ANIM_CREATE_DATA",0x004C4E10, "animCREATE_DATA::animCREATE_DATA", "__thiscall()"),
    ("F_MATR_LCS2WCS_VZ", 0x0054B350, "m3dMATR::MakeLCS2WCS_VZ", "__thiscall(m3dV* pos, m3dV* dir)"),
    ("F_ANIM_GET_RIGHT",  0x004C3CC0, "animINST::GetDirRight", "__thiscall(m3dV*)"),
    ("F_GSL_SAVE",        0x0051A740, "gslSL::Save", "__thiscall(char* path, gslHDR_EX*)"),
    ("F_GSL_LOAD",        0x0051A9B0, "gslSL::Load", "__thiscall(char* path, gslHDR_EX*)"),
    ("F_SET_COLOR_FULLSCR",0x00506C70,"gsRENDER_SYSTEM::SetColorFullScr", "__thiscall(ARGB)"),
    ("F_ENT_FIND_NEXT",   0x004F6070, "entFindNext", "__fastcall(entENTITY* prev) -> next entity ('$TNE' tag at +0x20)"),
    ("F_ANIM_NAME_CLASS", 0x005352B0, "animINST::GetNameClass", "__thiscall() -> char* registry class name"),
    ("F_ANIM_SET_POS",    0x004C3960, "animINST::SetPos", "__thiscall(m3dV*)"),
    ("F_ANIM_TRANSLATE",  0x004C3850, "animINST::Translate(struct m3dV", "__thiscall(m3dV*, int mode)"),
    ("F_ANIM_ROTATE_X",   0x004C37C0, "animINST::RotateX", "__thiscall(float deg, int mode)"),
    ("F_ANIM_ROTATE_Y",   0x004C37F0, "animINST::RotateY", "__thiscall(float deg, int mode)"),
    ("F_NPC_SET_POS_ROOTED",0x00535470,"aiNPC::SetPosRooted", "__thiscall(m3dV*)"),
    ("F_NPC_ENEMY_ASSIGN",0x00531230, "aiENEMY::Assign", "__thiscall(entENTITY*) on npc+0x4BB"),
    ("F_DMG_CTOR",        0x0052F190, "dmgDAMAGE::dmgDAMAGE", "__thiscall(int type), 16-byte msgDATA"),
    ("F_MSG_SEND",        0x004BE930, "msgSYSTEM::SendMsg", "__thiscall(msgADDR* to, int id, void* data, msgADDR* from), pops 0x10"),
    ("F_CAM_SET_FOV",     0x00551CE0, "camCAMERA::SetAngleHor", "__thiscall(float degrees)"),
    ("F_CAM_GET_ORIGIN",  0x00553770, "camCAMERA::GetOrigin", "__thiscall(m3dV*)"),
    ("F_CAM_GET_LOOKAT",  0x00553300, "camCAMERA::GetLookAt", "__thiscall(m3dV*)"),
    ("F_CAM_SHOOT_NOTIFY",0x004288F0, "plrCAM_CTRL::ShootNotify", "__thiscall(int weaponType) camera kick"),
    ("F_PLR_CLEAR_ZOOM",  0x00422060, "plrPLAYER::ClearZoom", "__thiscall()"),
    ("F_WPN_SET_RATE",    0x004152F0, "pwpWEAPON::SetShootRate", "__thiscall(float shots/s), vtable slot 40"),
    ("F_WPN_ENABLE",      0x004037F0, "wpnWEAPON::Enable", "__thiscall(int), vtable slot 42"),
    ("F_FONT_GET",        0x00518200, "uiFONT_MANAGER::GetFont", "__thiscall(char*) -> uiFONT*"),
    ("F_FONT_PRINTW",     0x00518000, "uiFONT::PrintW", "__thiscall(m2dV* ret, cam*, u16*, float x, float y, ARGB, m2dV* scale, int flags), pops 0x20"),
    ("F_FONT_SIZEW",      0x00517BD0, "uiFONT::GetStringSizeW", "__thiscall(m2dV* ret, u16*, m2dV* scale, int flags), pops 0x10"),
    ("F_REND_QUAD",       0x004DA3F0, "rendDRIVER::RenderQuad", "__thiscall(cam*, x0,y0,u0,v0,x1,y1,u1,v1,z, rendCFG*), pops 0x2C"),
    ("F_REND_CFG_MTL1",   0x004DAF10, "rendCFG::InitMtl1", "__thiscall(txmTEXTURE*); +0xB8 flags, +0xBC ARGB"),
    ("F_SND_DESCR3D_CTOR",0x00426280, "sncSOUND_DESCR_3D::sncSOUND_DESCR_3D", "__thiscall(char*, int dataFlags, int flags, float vol, ulong delay, float minD, float maxD)"),
    ("F_SND_LINK",        0x004A1D20, "sncSOUND_DESCR::LinkData", "__thiscall(char* name|NULL, int dataFlags)"),
    ("F_SND_CHN_CTOR",    0x004A20B0, "sncCHANNEL::sncCHANNEL", "__thiscall()"),
    ("F_SND_ADD_CHANNEL", 0x004FEB30, "gsSND_SYSTEM::AddChannel", "__thiscall(sncCHANNEL*, entIACTIVE_OBJ*, objOBJ*): the entity owns it; entity TERM deletes it (DelChannel)"),
    ("F_OPERATOR_NEW",    0x005676A0, "operator new", "__cdecl(unsigned): the game's heap (its deletes free with it)"),
    ("F_CAM_SET_ASPECT",  0x00551BE0, "camCAMERA::SetAspectRatioHW", "__thiscall(float height/width)"),
    ("F_UI_FIND",         0x005038C0, "uiELEMENT::FindChildElement", "__thiscall(char*) -> uiELEMENT* (+0x10 next, +0x14 child, +0x18 name, +0x6C uiRENDER_INFO)"),
    ("F_UIR_SET_COLOR",   0x00514BB0, "uiRENDER_INFO::SetColor", "__thiscall(ARGB)"),
    ("F_UIR_SET_TCOLOR",  0x00514BF0, "uiRENDER_INFO::SetColorText", "__thiscall(ARGB)"),
    ("F_UIR_SET_TEX",     0x00514C30, "uiRENDER_INFO::SetTex", "__thiscall(txmTEXTURE*)"),
    ("F_UIR_SET_ALPHA",   0x00514C70, "uiRENDER_INFO::SetAlpha", "__thiscall(float)"),
    ("F_UH_SHOW_PAIN",    0x0048B4A0, "wrUIHUD_UH_WINDOW::ShowPain", "__thiscall(float seconds, int force, ARGB)"),
    ("F_REND_LINE",       0x004D8B50, "rendDRIVER::RenderLine", "__thiscall(camCAMERA*, m3dV* a, m3dV* b, ARGB): a world-space line"),
    ("F_CAM_XFORM_POINT", 0x00553320, "camCAMERA::TransformPoint", "__thiscall(m3dV* world, m3dV* out camera space)"),
    ("F_CAM_PROJ_POINT",  0x00561550, "camCAMERA::ProjPoint", "__thiscall(m3dV* cam, m2dV* out): x/z, y/z times +0x80"),
    ("F_OBJ_GET_CENTER",  0x004D1800, "objOBJ::GetCenter", "__thiscall(m3dV*)"),
    ("F_SCN_SHOOT_RAY",   0x004CF890, "scnSCENE::ShootRay", "__thiscall(m3dV* from, m3dV* dir, float dist, int flags, cdtREFINE*, cdtINFO*) -> 1 hit"),
    ("F_CAM_SET_VIEWWINDOW",0x00552040,"camCAMERA::SetViewWindow", "__thiscall(float x0, float y0, float w, float h): +0x13C.. pixels"),
    ("F_UI_RESIZE",       0x005049D0, "uiUI_SYSTEM::_Resize", "__thiscall(): UI scale +0xFC/+0x100, model scale, view window"),
    ("F_SCN_GET_CDT_FACE",0x004CCB10, "scnSCENE::GetCDTFace", "__thiscall(cdtINFO*, m3dPOLY* or NULL, m3dV* normal): the face a ray hit"),
    ("F_MP_NEXT_PLAYER",  0x004FBDA0, "gsMP_SYSTEM::GetNextPlayer", "__thiscall(entENTITY* prev) -> next player (server or client list)"),
    ("F_SND_INVALIDATE",  0x004A7D60, "snmSOUND_DATA::Invalidate", "__thiscall(): unloads the sample unless a buffer of it is playing"),
    ("F_SND_PLAY3D",      0x004FF420, "gsSND_SYSTEM::Play", "__thiscall(sncSOUND_DESCR_3D*, m3dV* pos)"),
    ("F_FIND_DISC",       0x004ECAD0, "fnmFindDisc", "__fastcall(char* dir, char* name, char* ext) -> path"),
    ("F_FIO_DISK_INIT",   0x004D8190, "fioFILE_DISK::Init", "__thiscall(char* path, int flags) 1=read 2=write"),
    ("F_FIO_DISK_TERM",   0x004D8290, "fioFILE_DISK::Term", "__thiscall()"),
    ("F_FIO_MEM_INIT",    0x004D84C0, "fioFILE_MEM::Init(char", "__thiscall(char* path, int flags)"),
    ("F_FIO_IS_EXIST",    0x004D7A00, "fioIsExist", "__fastcall(char* path)"),
]
PHYS = [
    ("GRAVITY",        0, 0x0041ECA6, 6, 30.0, "plrPLAYER::ProcessPhysics"),
    ("GRAVITY_WATER",  1, 0x0041EC8D, 6,  2.0, "plrPLAYER::ProcessPhysics"),
    ("WALK_SPEED",     2, 0x0041C971, 6,  5.0, "plrPLAYER::ProcessInput"),
    ("WALK_ACCEL",     3, 0x0041C97B, 6, 30.0, "plrPLAYER::ProcessInput"),
    ("RUN_SPEED",      4, 0x0041CA17, 6, 10.0, "plrPLAYER::ProcessInput"),
    ("RUN_ACCEL",      5, 0x0041CA21, 6, 90.0, "plrPLAYER::ProcessInput"),
    ("JUMP_SPEED",     6, 0x0041FB9D, 3, 10.0, "plrPLAYER::ControlFirstPerson"),
    ("GROUND_FRICTION",7, 0x0041E78C, -1, 200.0, "plrPLAYER::ProcessPhysics"),
    ("PITCH_MAX",      8, 0x0041F600, -1, 175.0, "plrPLAYER::ControlFirstPerson"),
    ("PITCH_MIN",      9, 0x0041F621, -1,   5.0, "plrPLAYER::ControlFirstPerson"),
]

PROJ = [
    ("BASOOKA",  6, 0x005CF16C, 50.0,  [0x408505, 0x408529, 0x408546, 0x408552, 0x40855F, 0x40856C], "pwpBASOOKA::ProcessSHOOT"),
    ("ACIDGUN",  5, 0x005CE4FC, 128.0, [0x401A24, 0x401A50, 0x401A6D], "pwpACIDGUN::ProcessSHOOT"),
    ("CROSSBOW", 4, 0x005CF6E0, 297.6, [0x40D0F2, 0x40D11E, 0x40D13B], "pwpCROSSBOW::ProcessSHOOT"),
]

DETOURS = [
    ("DT_FIO_DISK_INIT",  0x004D8190, "83ec345355", 5, 0),
    ("DT_FIO_MEM_INIT",   0x004D84C0, "83ec245355", 5, 0),
    ("DT_FIO_IS_EXIST",   0x004D7A00, "6a0051e8f8170900", 8, 1 << 3),
    ("DT_INP_GET_INPUT",  0x004A6B10, "538bd95556", 5, 0),
    ("DT_MSG_SEND",       0x004BE930, "518b442408", 5, 0),
    ("DT_SND_PLAY",       0x004A2390, "568bf185f6", 5, 0),
    ("DT_UI_ACTION",      0x00503CE0, "8b44240453", 5, 0),
]

VT_PLAYER = 0x005D06A8
VT_HUD    = 0x005DA3C0
VT_UI     = 0x005D8B88
VT_APP    = 0x005DAD08
VT_SND    = 0x005DB248
VT_CHN    = 0x005CEA88
VT_CHN3D  = 0x005CEAC0
VT_SBUF   = 0x005DB438
VT_SSBUF  = 0x005DB518
VT_D3DREND = 0x005DB708
VT_CHNBASE = 0x005DB0C4
VT_PHYSM  = 0x005D3D78
VT_PHYSDM = 0x005D3D58
VT_PLRMP  = 0x005D09A8
VSLOTS = [
    ("VS_REND_DRAWPOLY",  VT_D3DREND,16, 0x004AC730, "d3dREND_DRIVER::DrawPoly"),
    ("VS_PLR_FRAME",      VT_PLAYER, 34, 0x0041B550, "plrPLAYER::ProcessFRAME"),
    ("VS_PLR_CDT_FIREABLE",VT_PLAYER,49, 0x0041BA90, "plrPLAYER::ProcessCDT_FIREABLE"),
    ("VS_PLR_PICK_HEALTH",VT_PLAYER, 54, 0x00421D90, "plrPLAYER::PickHealth"),
    ("VS_PLR_PICK_ARMOR", VT_PLAYER, 55, 0x00421E00, "plrPLAYER::PickArmor"),
    ("VS_PLR_PICK_POWERUP",VT_PLAYER,56, 0x00421F50, "plrPLAYER::PickPowerup"),
    ("VS_PLR_SET_DEFAULTS",VT_PLAYER,62, 0x0041C330, "plrPLAYER::SetDefaultValues"),
    ("VS_HUD_UPDATE",     VT_HUD,    17, 0x0048BA40, "wrUIHUD_WINDOW::ProcessUpdate"),
    ("VS_PLR_INIT_LEVEL", VT_PLAYER, 33, 0x0041ADE0, "plrPLAYER::ProcessINIT_LEVEL"),
    ("VS_UI_RENDER",      VT_UI,      2, 0x00505260, "uiUI_SYSTEM::Render"),
    ("VS_APP_INIT_SUBSYS",VT_APP,     2, 0x0049C400, "wrAPP_SYSTEM::InitSubsys"),
    ("VS_SND_SET_MUSIC",  VT_SND,    18, 0x004AAD30, "_sndSYSTEM::SetMusic"),
    ("VS_CHN_PLAY",       VT_CHN,     1, 0x004A2390, "sncCHANNEL::Play"),
    ("VS_CHN_ISPLAY",     VT_CHN,     2, 0x004A2590, "sncCHANNEL::IsPlay"),
    ("VS_CHN_STOP",       VT_CHN,     3, 0x004A2530, "sncCHANNEL::Stop"),
    ("VS_SBUF_PLAY",      VT_SBUF,   12, 0x004A9FA0, "_sndBUFFER::Play"),
    ("VS_SSBUF_PLAY",     VT_SSBUF,  12, 0x004A9FA0, "_sndBUFFER::Play"),
    ("VS_CHN3D_PLAY",     VT_CHN3D,   1, 0x004A2390, "sncCHANNEL::Play"),
    ("VS_CHN_ADVANCE",    VT_CHN,     9, 0x004A2800, "sncCHANNEL::AdvanceTime"),
    ("VS_CHN3D_ADVANCE",  VT_CHN3D,   9, 0x004A2800, "sncCHANNEL::AdvanceTime"),
    ("VS_CHNB_ADVANCE",   VT_CHNBASE, 9, 0x004A2800, "sncCHANNEL::AdvanceTime"),
    ("VS_PHYS_PROCESS",   VT_PHYSM,   6, 0x004F6F20, "physMATH::ProcessPhysics"),
    ("VS_PHYSD_PROCESS",  VT_PHYSDM,  6, 0x004F6F20, "physMATH::ProcessPhysics"),
    ("VS_PLRMP_FRAME",    VT_PLRMP,  34, 0x004268F0, "plrPLAYER_MP::ProcessFRAME"),
]
DOMAIN_VTABLES = [
    ("VT_DOM_VIS",    0x005DAB80, "gsVIS_SYSTEM::`vftable'"),
    ("VT_DOM_SND",    0x005DC700, "gsDOMAIN_LIST_SND::`vftable'"),
    ("VT_DOM_MUS",    0x005DC680, "gsDOMAIN_LIST_MUS::`vftable'"),
    ("VT_DOM_MSG",    0x005DAED0, "wrMSG_SYSTEM::`vftable'"),
    ("VT_DOM_SECRET", 0x005DAE58, "wrSECRET_SYSTEM::`vftable'"),
    ("VT_DOM_ACT",    0x005DDE00, "domACT_DOMAIN_LIST::`vftable'"),
    ("VT_DOM_AI",     0x005DD6F8, "aiDOMAIN_LIST_SPAWN::`vftable'"),
    ("VT_DOM_ARENA",  0x005DD600, "aiaDOMAIN_LIST_ARENA::`vftable'"),
    ("VT_DOM_CLEAN",  0x005DDD88, "domCLN_DOMAIN_LIST::`vftable'"),
    ("VT_DOM_KILL",   0x005DDD10, "domKILL_DOMAIN_LIST::`vftable'"),
    ("VT_DOM_TPT",    0x005DDE78, "domTPT_DOMAIN_LIST::`vftable'"),
]
WEAPON_VTABLES = [
    ("pwpSHOVEL",     0x005CFF90, 0x00413BD0),
    ("pwpCOLT",       0x005CF458, 0x0040BA80),
    ("pwpSTG",        0x005CFDA8, 0x00412DA0),
    ("pwpMACHINEGUN", 0x005CF830, 0x0040E710),
    ("pwpMINIGUN",    0x005CFC78, 0x00412670),
    ("pwpCROSSBOW",   0x005CF758, 0x0040CDE0),
    ("pwpACIDGUN",    0x005CE758, 0x004017B0),
    ("pwpATOMICGUN",  0x005CEBC0, 0x00404530),
    ("pwpBASOOKA",    0x005CF0A0, 0x00408240),
    ("pwpMEDUSA",     0x005CFA70, 0x0040F050),
    ("pwpBOMB",       0x005CEEB0, 0x004067D0),
]
WEAPON_FRAME_SLOT = 35
WEAPON_SHOOT_SLOT = 38
WEAPON_SHOOTFN_SLOT = 27

CALLS = [
    ("CS_PROCESS_INPUT",   0x0041B748, 0x0041C960, "plrPLAYER::ProcessFRAME -> ProcessInput"),
    ("CS_UPDATE_TIMERS",   0x0041B94B, 0x00421B50, "plrPLAYER::ProcessFRAME -> UpdateTimers"),
    ("CS_PWR_KEY_0",       0x0041D385, 0x00422160, "ProcessInput: powerup key 0 (Quad Damage)"),
    ("CS_PWR_KEY_1",       0x0041D3F2, 0x00422160, "ProcessInput: powerup key 1 (Unholy Armor)"),
    ("CS_PWR_KEY_2",       0x0041D445, 0x00422160, "ProcessInput: powerup key 2 (Hourglass / slow time)"),
    ("CS_PWR_RESTORE",     0x0041C157, 0x00422160, "ProcessMP_NOTIFY: re-activate state-2 powerups after load"),
    ("CS_NPC_DEATH",       0x0044AC99, 0x00530BE0, "aiNPC_WR::StartDeath -> aiNPC::StartDeath"),
    ("CS_GSL_SAVE",        0x0051A6D7, 0x0051A740, "gslSave wrapper -> gslSL::Save"),
    ("CS_GSL_LOAD",        0x0051A6E7, 0x0051A9B0, "gslLoad wrapper -> gslSL::Load"),
    ("CS_SHOOT_NOTIFY",    0x0041B7D6, 0x004288F0, "ProcessFRAME: after a successful Shoot -> camera kick"),
    ("CS_SND_FIND_DISC",   0x004A8255, 0x004ECAD0, "snmMANAGER::Add -> fnmFindDisc (sound name -> .wav path)"),
    ("CS_MUS_FIND_DISC",   0x004AAEFE, 0x004ECAD0, "_sndSYSTEM::SetMusic -> fnmFindDisc (music name -> file)"),
    ("CS_ZOOM_NOTIFY_1",   0x0041D08F, 0x00428870, "plrPLAYER::ProcessInput -> plrCAM_CTRL::ZoomNotify (saves the camera's FOV)"),
    ("CS_ZOOM_NOTIFY_2",   0x0041D171, 0x00428870, "plrPLAYER::ProcessInput -> plrCAM_CTRL::ZoomNotify"),
    ("CS_UI_UCOORD",       0x004816C9, 0x00505FE0, "wrUI_SYSTEM::Update -> uiUCoord2SCoord (mouse -> UI design coords)"),
    ("CS_UI_RESIZE_1",     0x00504AB4, 0x005049D0, "uiUI_SYSTEM::Resize(w,h) -> Resize()"),
    ("CS_UI_RESIZE_2",     0x00504D2C, 0x005049D0, "uiUI_SYSTEM::Init -> Resize()"),
    ("CS_FOV_ZOOM",        0x004288C1, 0x00551CE0, "plrCAM_CTRL::ZoomNotify -> camCAMERA::SetAngleHor"),
    ("CS_FOV_UNZOOM",      0x004288E2, 0x00551CE0, "plrCAM_CTRL::ZoomClear -> camCAMERA::SetAngleHor"),
    ("CS_FOV_UPDATE",      0x00428CFE, 0x00551CE0, "plrCAM_CTRL::Update -> camCAMERA::SetAngleHor (zoom blend)"),
    ("CS_FOV_WINDOW",      0x00528482, 0x00551CE0, "gssWND_RENDER::ProcessAct -> SetAngleHor(75)"),
    ("CS_FOV_CINEMA",      0x00541BE3, 0x00551CE0, "cinSYSTEM::ProcessFRAME -> SetAngleHor (cutscene camera)"),
    ("CS_ASPECT_WINDOW",   0x00528470, 0x00551BE0, "gssWND_RENDER::ProcessAct -> SetAspectRatioHW(0.75)"),
    ("CS_WINMAIN",         0x00568883, 0x0049BDC0, "WinMainCRTStartup -> WinMain (self-test only)"),
]

FIELDS = [
    ("OFS_ENT_ID",         0x08C, "entIACTIVE_OBJ: network/entity id (dmgDAMAGE::srcId compares to it)"),
    ("OFS_ENT_ANIM",       0x0BC, "entENTITY: animINST*"),
    ("OFS_HEALTH",         0x0CC, "float health (player and NPC)"),
    ("OFS_PLR_WEAPONS",    0x23F, "pwpWEAPON** array of 11"),
    ("OFS_PLR_CUR_WPN",    0x243, "int current weapon index"),
    ("OFS_PLR_MOVEFLAGS",  0x29B, "uint; 2 = dead, 4 = god, 0x800 underwater, 0x400 no gravity, 0x400000 frozen"),
    ("OFS_PLR_ARMOR",      0x2A7, "float armor"),
    ("OFS_PLR_MONEY",      0x2AB, "float money (buys powerups in SP)"),
    ("OFS_PLR_POWERUPS",   0x2C7, "{int state; float timer;}[3]; state 0 none, 1 owned, 2 active"),
    ("OFS_PLR_MAXSPEED",   0x2E7, "float, 5 walk / 10 run (written every ProcessInput)"),
    ("OFS_PLR_ACCEL",      0x2EB, "float, 30 walk / 90 run"),
    ("OFS_PLR_VEL",        0x2F7, "m3dV physics velocity (gravity, knockback, impulses)"),
    ("OFS_PLR_GRAVITY",    0x303, "float"),
    ("OFS_PLR_FLOOR_HEIGHT", 0x32B, "float pos.y - floor y (+0x31F), written by ProcessPhysics while a floor is below (0041E434); jump needs < 0.2"),
    ("OFS_PLR_CTRLVEL",    0x353, "m3dV control velocity, rewritten each frame by ControlFirstPerson"),
    ("OFS_NPC_AIFLAGS",    0x44B, "aiNPC uint; 0x200000 = dead"),
    ("OFS_WPN_AMMO",       0x17F, "float total ammo (clip included)"),
    ("OFS_WPN_CLIPSIZE",   0x18B, "int clip capacity"),
    ("OFS_WPN_CLIP",       0x18F, "int rounds in clip, -1 = weapon without clip"),
    ("OFS_WPN_COOLDOWN",   0x15F, "float, decremented by gsElapsedTime in wpnWEAPON::ProcessFRAME"),
    ("OFS_DMG_TYPE",       0x004, "dmgDAMAGE int type"),
    ("OFS_DMG_AMOUNT",     0x008, "dmgDAMAGE float amount"),
    ("OFS_DMG_SRC",        0x00C, "dmgDAMAGE ulong source entity id"),
    ("OFS_HUD_ARMOR_BAR",  0x074, "wrUIHUD_WINDOW: uiELEMENT* armor_bar"),
    ("OFS_HUD_KEY_BAR",    0x06C, "wrUIHUD_WINDOW: uiELEMENT* key_bar (hidden by the game every frame)"),
    ("OFS_HUD_ARMOR_CACHE",0x0F0, "wrUIHUD_WINDOW: int last armor value drawn"),
    ("OFS_HUD_HEALTH_TEX", 0x09C, "wrUIHUD_WINDOW: txmTEXTURE* helf_4x4 (0048B67A)"),
    ("OFS_HUD_KEY_TEX",    0x098, "wrUIHUD_WINDOW: txmTEXTURE* key_4x4 (0048B660)"),
    ("OFS_UIEL_FLAGS",     0x004, "uiELEMENT flags; 0x2000 = hidden"),
    ("OFS_UIEL_RENDER",    0x118, "uiELEMENT: uiRENDER_ELEM*"),
    ("OFS_UIEL_PULSE",     0x128, "uiELEMENT: int pulse counter (set to 1 to flash)"),
    ("OFS_RELEM_FLAGS",    0x040, "uiRENDER_ELEM flags; 8 = no text"),
    ("OFS_RELEM_COLOR",    0x0A8, "uiRENDER_ELEM text ARGB"),
    ("OFS_RELEM_TEX",      0x0F4, "uiRENDER_ELEM icon txmTEXTURE*"),
    ("OFS_INP_KBSTATE",    0x188C, "_inpINPUT: 256-byte DIK state from GetDeviceState"),
    ("OFS_UI_SAVED_SCALE", 0x164, "wrUI_SYSTEM: time scale saved by Activate, 0 when no menu"),
    ("OFS_UI_CAMERA",      0x110, "uiUI_SYSTEM: camCAMERA* for UI rendering"),
    ("OFS_UI_SCALE",       0x0FC, "uiUI_SYSTEM: float[2] virtual->pixel scale"),
    ("OFS_CAM_FOV",        0x14C, "camCAMERA: horizontal FOV degrees"),
    ("OFS_CAM_Z",          0x080, "camCAMERA: z giving rhw 1 for screen quads"),
    ("OFS_ENT_TAG",        0x014, "entity type tag: '$NPC' 0x244E5043, 'PLYR' 0x504C5952, '$ITM' 0x2449544D"),
    ("OFS_ENT_MAXHEALTH",  0x0D0, "float max health"),
    ("OFS_ENT_FLAGS_C",    0x00C, "bit 4 = being destroyed"),
    ("OFS_NPC_ENEMY",      0x4BB, "aiENEMY sub-object: +0 player*, +8 target entENTITY*"),
    ("OFS_NPC_ANIMRATE",   0x513, "float animation/move rate multiplier (1.0)"),
    ("OFS_NPC_MAXSPEED",   0x153, "float move speed clamp (rewritten by SetMovementSpeed each frame)"),
    ("OFS_NPC_DECIDE_TMR", 0x483, "int countdown to re-choose an enemy"),
    ("OFS_PLR_PITCH",      0x24B, "float view pitch, 90 = level, clamp 5..175"),
    ("OFS_PLR_CAMCTRL",    0x373, "plrCAM_CTRL*: +0 zoom state, +4/+8 FOVs, +10 kick offset m3dV, +1C time, +20 duration"),
    ("OFS_PLR_NEXT_WPN",   0x247, "int weapon to switch to"),
    ("OFS_WPN_FLAGS",      0x14F, "bit0 owned, bit1 ready (cooldown done), bit2 infinite ammo"),
    ("OFS_WPN_RATE",       0x153, "float shots per second"),
    ("OFS_WPN_MAXAMMO",    0x157, "float"),
    ("OFS_WPN_DAMAGE",     0x15B, "float damage per hit (x4 with Quad Damage)"),
    ("OFS_WPN_TYPE",       0x094, "int weapon index 0..10"),
    ("OFS_WPN_FLAGS2",     0x193, "bit1 animation-gated fire, bit3 zoomed"),
    ("OFS_INP_KEYS",       0x00C, "_inpINPUT: float[0x154] key/button values"),
]

CONSTS = [
    ("C_POWERUP_SLOWMO",  "0.25f", "ActivatePowerup 004221C9: push 0x3E800000"),
    ("C_POWERUP_TIME",    "30.0f", "ActivatePowerup 004221B7: mov [..+0x2CB], 0x41F00000"),
    ("C_MSG_PLR_NOTIFY",  "0x40C", "message id used for powerup on/off notifications"),
    ("C_ACT_FORWARD",     "1",  "gsINP action ids (ControlFirstPerson)"),
    ("C_ACT_BACK",        "2",  ""),
    ("C_ACT_LEFT",        "9",  ""),
    ("C_ACT_RIGHT",       "10", ""),
    ("C_ACT_CROUCH",      "15", "ProcessInput 0xF sets move flag 0x200 (crouch)"),
    ("C_ACT_JUMP",        "14", "ControlFirstPerson 0xE: ApplySpeed(0,10,0) at 0041FB9D"),
    ("C_ACT_ZOOM",        "18", "0x12 crossbow zoom / alt"),
    ("C_ACT_RELOAD",      "35", "0x23 manual reload"),
    ("C_JUMP_SPEED",      "10.0f", "0041FB9D mov [ebp-0x20], 0x41200000"),
    ("C_ACT_USE",         "16", ""),
    ("C_ACT_POWERUP0",    "32", ""),
    ("C_ACT_POWERUP1",    "33", ""),
    ("C_ACT_POWERUP2",    "34", ""),
    ("C_ACT_FIRE",        "36", ""),
]

EXPECTED_TIMESTAMP = 0x3E563825
EXPECTED_SIZEOFIMAGE = 0x0056B000
EXPECTED_ENTRY = 0x001687A8

errors = []
sites = []

def fail(msg):
    errors.append(msg)

for cname, va, frag, note in GLOBALS:
    if not has_name(va, frag):
        fail(f"{cname}: {va:08X} is not '{frag}' in the map ({names.get(va)})")

for cname, va, frag, note in FUNCS:
    if not has_name(va, frag):
        fail(f"{cname}: {va:08X} is not '{frag}' ({names.get(va)})")

for cname, va, frag in DOMAIN_VTABLES:
    if not has_name(va, frag):
        fail(f"{cname}: {va:08X} is not '{frag}'")

for a, b in ((0x0041BDD7, "68c8500080"), (0x0041BDEA, "680000ffff"), (0x0041BE14, "68cdcc4c3e"), (0x0041BE1B, "681414ff28")):
    if rd(a, 5) != bytes.fromhex(b):
        fail(f"pain colours: {a:08X} is not push {b[2:]}")

if rd(0x00420940, 6) != bytes.fromhex("8b0dac839400") or rd(0x00420AB3, 6) != bytes.fromhex("89158c839400"):
    fail("G_AIM_INFO/G_AIM_POINT: plrPLAYER::UpdateCursor changed")
if not has_name(0x005CF368, "entCDT_REFINE_EXCL::`vftable'"):
    fail("VT_REFINE_EXCL: 005CF368 is not entCDT_REFINE_EXCL::`vftable'")

if rd(0x0050652D, 3) != bytes.fromhex("83c902"):
    fail("SITE_CLEAR_FLAGS: gsRENDER_SYSTEM::SwapBuffers no longer does or ecx, 2")
if not has_name(0x004DA3F0, "rendDRIVER::RenderQuad") or not has_name(0x004D99B0, "rendDRIVER::_RenderPolyCompat") or not has_name(0x004DA1B0, "rendDRIVER::RenderPolyCompat"):
    fail("RA_POLY_COMPAT: the 2D render functions moved")

if rd(0x004A994C, 5) != bytes.fromhex("b892000200"):
    fail("SITE_SND_BUF_CAPS: _sndBUFFER::CreateObj no longer loads 0x20092")

if rd(0x0049E213, 6) != bytes.fromhex("893530f06000"):
    fail("G_DOM_MSG: wrMsgInit no longer stores the message list at 0060F030")
if rd(0x0049E2AB, 6) != bytes.fromhex("89352cf06000"):
    fail("G_DOM_SECRET: wrMsgInit no longer stores the secret list at 0060F02C")
if rd(0x004FE226, 3) != bytes.fromhex("894528") or rd(0x004FE2ED, 3) != bytes.fromhex("89752c"):
    fail("gsSND_SYSTEM::Init: domain lists moved from +0x28/+0x2C")

if rd(0x004FC970, 6) != bytes.fromhex("d905a0725f00"):
    fail("G_TIME_SCALE: gsMsgGetElapsedTimeScale no longer reads 005F72A0")

for cname, vt, slot, exp, frag in VSLOTS:
    cur = struct.unpack("<I", rd(vt + slot * 4, 4))[0]
    if cur != exp:
        fail(f"{cname}: vtable {vt:08X}[{slot}] holds {cur:08X}, expected {exp:08X}")
    if not has_name(exp, frag):
        fail(f"{cname}: {exp:08X} is not '{frag}'")
    sites.append({"name": cname, "kind": "vslot", "addr": vt + slot * 4,
                  "expect": exp, "note": frag})

WEAPON_SHOOT_FNS = {}
WEAPON_SHOOTFN_FNS = {}
for cls, vt, exp in WEAPON_VTABLES:
    cur = struct.unpack("<I", rd(vt + WEAPON_FRAME_SLOT * 4, 4))[0]
    if cur != exp:
        fail(f"{cls}: vtable slot {WEAPON_FRAME_SLOT} holds {cur:08X}, expected {exp:08X}")
    if not has_name(vt, cls):
        fail(f"{cls}: {vt:08X} is not its vftable")
    if not has_name(exp, "ProcessFRAME"):
        fail(f"{cls}: {exp:08X} is not a ProcessFRAME")
    sites.append({"name": f"VS_WPN_FRAME_{cls}", "kind": "vslot",
                  "addr": vt + WEAPON_FRAME_SLOT * 4, "expect": exp, "note": cls})
    sh = struct.unpack("<I", rd(vt + WEAPON_SHOOT_SLOT * 4, 4))[0]
    if not has_name(sh, "ProcessSHOOT"):
        fail(f"{cls}: vtable slot {WEAPON_SHOOT_SLOT} ({sh:08X}) is not a ProcessSHOOT")
    WEAPON_SHOOT_FNS[cls] = sh
    sf = struct.unpack("<I", rd(vt + WEAPON_SHOOTFN_SLOT * 4, 4))[0]
    if not has_name(sf, "::Shoot"):
        fail(f"{cls}: vtable slot {WEAPON_SHOOTFN_SLOT} ({sf:08X}) is not a Shoot")
    WEAPON_SHOOTFN_FNS[cls] = sf
    sites.append({"name": f"VS_WPN_SHOOTFN_{cls}", "kind": "vslot",
                  "addr": vt + WEAPON_SHOOTFN_SLOT * 4, "expect": sf, "note": cls})
    sites.append({"name": f"VS_WPN_SHOOT_{cls}", "kind": "vslot",
                  "addr": vt + WEAPON_SHOOT_SLOT * 4, "expect": sh, "note": cls})

for cname, site, tgt, note in CALLS:
    b = rd(site, 5)
    if b[0] != 0xE8:
        fail(f"{cname}: {site:08X} is not a call (byte {b[0]:02X})")
        continue
    dest = (site + 5 + struct.unpack("<i", b[1:])[0]) & 0xFFFFFFFF
    if dest != tgt:
        fail(f"{cname}: {site:08X} calls {dest:08X}, expected {tgt:08X}")
    sites.append({"name": cname, "kind": "call", "addr": site, "expect": tgt,
                  "bytes": b.hex(), "note": note})

for cname, va, hx, steal, mask in DETOURS:
    if rd(va, steal).hex() != hx:
        fail(f"{cname}: bytes at {va:08X} are {rd(va, steal).hex()}, expected {hx}")
    sites.append({"name": cname, "kind": "detour", "addr": va, "bytes": hx, "steal": steal, "relmask": mask})

import bisect as _b
_fstarts = sorted(names)
for tag, idx, const, val, sites_, fnname in PROJ:
    got = struct.unpack("<f", rd(const, 4))[0]
    if abs(got - val) > 1e-3:
        fail(f"PROJ {tag}: constant at {const:08X} is {got}, expected {val}")
    for a in sites_:
        if rd(a, 6) != b"\xd8\x0d" + struct.pack("<I", const):
            fail(f"PROJ {tag}: {a:08X} is not fmul [{const:08X}]")
        f = _fstarts[_b.bisect_right(_fstarts, a) - 1]
        if not has_name(f, fnname):
            fail(f"PROJ {tag}: {a:08X} is not inside {fnname}")
        sites.append({"name": f"PROJ_{tag}", "kind": "operand", "addr": a + 2, "expect": const})

PHYS_OPERAND = {}
for tag, idx, ins, immofs, val, fnname in PHYS:
    if immofs < 0:
        b = rd(ins, 6)
        if b[:2] not in (b"\xd8\x0d", b"\xd8\x15", b"\xd8\x1d"):
            fail(f"PHYS {tag}: {ins:08X} is not fmul/fcom/fcomp dword ptr [const]")
        const = struct.unpack("<I", b[2:6])[0]
        got = struct.unpack("<f", rd(const, 4))[0]
        if abs(got - val) > 1e-4:
            fail(f"PHYS {tag}: constant at {const:08X} is {got}, expected {val}")
        f = _fstarts[_b.bisect_right(_fstarts, ins) - 1]
        if not has_name(f, fnname):
            fail(f"PHYS {tag}: {ins:08X} is not inside {fnname}")
        sites.append({"name": f"PHYS_{tag}", "kind": "operand", "addr": ins + 2, "expect": const})
        PHYS_OPERAND[tag] = const
        continue
    b = rd(ins, immofs + 4)
    if b[0] != 0xC7:
        fail(f"PHYS {tag}: {ins:08X} is not mov [mem], imm32")
    got = struct.unpack("<f", b[immofs:immofs + 4])[0]
    if abs(got - val) > 1e-4:
        fail(f"PHYS {tag}: immediate at {ins + immofs:08X} is {got}, expected {val}")
    f = _fstarts[_b.bisect_right(_fstarts, ins) - 1]
    if not has_name(f, fnname):
        fail(f"PHYS {tag}: {ins:08X} is not inside {fnname}")
    sites.append({"name": f"PHYS_{tag}", "kind": "immediate", "addr": ins + immofs,
                  "expect": struct.unpack("<I", b[immofs:immofs + 4])[0]})

if pe.FILE_HEADER.TimeDateStamp != EXPECTED_TIMESTAMP:
    fail("PE timestamp changed")
if pe.OPTIONAL_HEADER.SizeOfImage != EXPECTED_SIZEOFIMAGE:
    fail("SizeOfImage changed")
if pe.OPTIONAL_HEADER.DATA_DIRECTORY[5].Size != 0:
    fail("image has relocations -- fixed addresses would be unsafe")

if errors:
    print("gen_addr: FAILED")
    for e in errors:
        print("  ", e)
    sys.exit(1)

entry_bytes = rd(BASE + EXPECTED_ENTRY, 32)
sha1 = hashlib.sha1(open(EXE, "rb").read()).hexdigest()

L = []
w = L.append
w("/* ======================================================================")
w("   wr_addr.h -- GENERATED by modding/tools/gen_addr.py. Do not edit.")
w("")
w(f"   Target: WillRock.exe  sha1 {sha1}")
w(f"           TimeDateStamp {EXPECTED_TIMESTAMP:08X}, SizeOfImage {EXPECTED_SIZEOFIMAGE:08X},")
w("           no relocations -> every address below is fixed.")
w("   Every entry was checked against the exe and the .map when generated.")
w("   ====================================================================== */")
w("#pragma once")
w("#include <stdint.h>")
w("")
w(f"#define WR_EXPECT_TIMESTAMP   0x{EXPECTED_TIMESTAMP:08X}u")
w(f"#define WR_EXPECT_SIZEOFIMAGE 0x{EXPECTED_SIZEOFIMAGE:08X}u")
w(f"#define WR_EXPECT_ENTRY_RVA   0x{EXPECTED_ENTRY:08X}u")
w("static const uint8_t WR_ENTRY_FINGERPRINT[32] = {" +
  ",".join(f"0x{x:02X}" for x in entry_bytes) + "};")
w("")
w("/* ---- globals ---- */")
for cname, va, frag, note in GLOBALS:
    w(f"#define {cname:<22} 0x{va:08X}u  /* {frag}: {note} */")
for cname, va, note in RAW_GLOBALS:
    w(f"#define {cname:<22} 0x{va:08X}u  /* {note} */")
w("")
w("/* ---- functions ---- */")
for cname, va, frag, note in FUNCS:
    w(f"#define {cname:<22} 0x{va:08X}u  /* {frag} {note} */")
w("")
_vtn = sorted({(e["rva"], (e["demangled"] or "")[6:-len("::`vftable'")])
               for e in json.load(open(SYM))["symbols"]
               if (e.get("demangled") or "").startswith("const ") and (e.get("demangled") or "").endswith("::`vftable'")})
w(f"#define WR_VTABLE_NAME_COUNT {len(_vtn)}")
w("#ifdef WR_WANT_VTABLE_NAMES")
w("typedef struct { uint32_t vt; const char *name; } wrVtName;")
w("static const wrVtName WR_VTABLE_NAMES[] = {")
for va, nm in _vtn:
    nm = nm.replace("\\", "").replace('"', "")
    w(f'    {{0x{va:08X}u, "{nm}"}},')
w("};")
w("#endif")
w("")
w("/* ---- vtables / slots ---- */")
w(f"#define VT_PLAYER              0x{VT_PLAYER:08X}u")
w(f"#define VT_HUD_WINDOW          0x{VT_HUD:08X}u")
w(f"#define VT_UI_SYSTEM           0x{VT_UI:08X}u")
w(f"#define VT_APP_SYSTEM          0x{VT_APP:08X}u   /* wrAPP_SYSTEM */")
w(f"#define VT_SND_LOW             0x{VT_SND:08X}u   /* _sndSYSTEM */")
for cname, va, frag in DOMAIN_VTABLES:
    w(f"#define {cname:<22} 0x{va:08X}u   /* {frag} */")
w(f"#define VT_SND_BUFFER          0x{VT_SBUF:08X}u   /* _sndBUFFER */")
w(f"#define VT_D3D_REND            0x{VT_D3DREND:08X}u   /* d3dREND_DRIVER */")
w("#define SITE_CLEAR_FLAGS       0x0050652Fu   /* imm8 of or ecx, 2 in gsRENDER_SYSTEM::SwapBuffers: the next frame's clear (2 = z only, 3 = + colour) */")
w("#define RA_POLY_COMPAT_LO      0x004D99B0u   /* rendDRIVER::RenderPolyCompat (both) .. RenderQuad: the 2D callers of DrawPoly */")
w("#define RA_POLY_COMPAT_HI      0x004DA3F0u")
w("#define VT_REFINE_EXCL         0x005CF368u   /* entCDT_REFINE_EXCL: {vtbl, flags, animINST* skipped, apSTATE excluded states} */")
w(f"#define VT_SND_STR_BUFFER      0x{VT_SSBUF:08X}u   /* _sndSTR_BUFFER */")
w("#define SITE_PAIN_SHIELD       0x0041BDD8u   /* push ARGB 0x800050C8: pain overlay with the Unholy Shield on */")
w("#define SITE_PAIN_NORMAL       0x0041BDEBu   /* push ARGB 0xFFFF0000: pain overlay */")
w("#define SITE_PAIN_FLASH_TIME   0x0041BE15u   /* push float 0.2: full-screen damage flash, seconds */")
w("#define SITE_PAIN_FLASH_COLOR  0x0041BE1Cu   /* push ARGB 0x28FF1414: the flash */")
w("#define SITE_SND_BUF_CAPS      0x004A994Du   /* imm32 of mov eax, DSBCAPS in _sndBUFFER::CreateObj (was 0x20092) */")
w(f"#define VT_SND_CHN_SPH         0x{VT_CHN:08X}u   /* sncCHANNEL_SPH */")
w(f"#define VT_SND_CHN_3D          0x{VT_CHN3D:08X}u   /* sncCHANNEL_3D */")
w(f"#define VT_SND_CHN             0x{VT_CHNBASE:08X}u   /* sncCHANNEL */")
w(f"#define VT_PHYS_MATH           0x{VT_PHYSM:08X}u   /* physMATH (projectiles, chunks, debris) */")
w(f"#define VT_PHYS_DRIFT_MATH     0x{VT_PHYSDM:08X}u   /* physDRIFT_MATH */")
w(f"#define VT_PLAYER_MP           0x{VT_PLRMP:08X}u   /* plrPLAYER_MP: the SP player's body (\"player_mp\", plrPLAYER +0x377) */")
for cname, vt, slot, exp, frag in VSLOTS:
    w(f"#define {cname:<22} {slot:>3}   /* {frag} = 0x{exp:08X} */")
w(f"#define VS_WPN_FRAME           {WEAPON_FRAME_SLOT:>3}   /* pwp*::ProcessFRAME */")
w(f"#define VS_WPN_SHOOT           {WEAPON_SHOOT_SLOT:>3}   /* pwp*::ProcessSHOOT(shot msg) */")
w(f"#define VS_WPN_SHOOTFN         {WEAPON_SHOOTFN_SLOT:>3}   /* pwp*::Shoot(target, aimPoint) */")
w("")
w("typedef struct { const char *cls; uint32_t vtbl; uint32_t frame; uint32_t shoot; uint32_t shootfn; } wrWeaponVT;")
w("static const wrWeaponVT WR_WEAPON_VTABLES[] = {")
for cls, vt, exp in WEAPON_VTABLES:
    w(f"    {{ \"{cls}\", 0x{vt:08X}u, 0x{exp:08X}u, 0x{WEAPON_SHOOT_FNS[cls]:08X}u, 0x{WEAPON_SHOOTFN_FNS[cls]:08X}u }},")
w("};")
w(f"#define WR_WEAPON_VTABLE_COUNT {len(WEAPON_VTABLES)}")
w("")
w("/* ---- call sites (E8 rel32) ---- */")
for cname, site, tgt, note in CALLS:
    w(f"#define {cname:<22} 0x{site:08X}u  /* -> 0x{tgt:08X} {note} */")
for cname, site, tgt, note in CALLS:
    w(f"#define {cname + '_TARGET':<29} 0x{tgt:08X}u")
w("")
w("/* ---- inline detour sites (tools/hookgen.py) ---- */")
for cname, va, hx, steal, mask in DETOURS:
    w(f"#define {cname:<22} 0x{va:08X}u")
    w(f"#define {cname + '_STEAL':<22} {steal}")
    w(f"#define {cname + '_RELOC':<22} 0x{mask:08X}u")
    w(f"static const uint8_t {cname}_BYTES[{steal}] = {{" + ", ".join("0x" + hx[i:i+2].upper() for i in range(0, len(hx), 2)) + "};")
w("")
w("/* ---- player physics literals (float immediates, patched in place) ---- */")
w("/* operand != 0: addr is the 4-byte address operand of an fmul [const]; the")
w("   patch points it at a float of ours instead of rewriting an immediate */")
w("typedef struct { const char *name; uint32_t addr; float value; uint32_t operand; } wrPhys;")
w("static const wrPhys WR_PHYS[] = {")
for tag, idx, ins, immofs, val, fnname in PHYS:
    if immofs < 0:
        w(f"    {{ \"{tag.lower()}\", 0x{ins + 2:08X}u, {val}f, 0x{PHYS_OPERAND[tag]:08X}u }},   /* {idx}: {fnname} */")
    else:
        w(f"    {{ \"{tag.lower()}\", 0x{ins + immofs:08X}u, {val}f, 0 }},   /* {idx}: {fnname} */")
w("};")
w(f"#define WR_PHYS_COUNT {len(PHYS)}")
w("")
w("/* ---- projectile speed operands (fmul [const] in ProcessSHOOT) ---- */")
w("typedef struct { int weapon; uint32_t constant; float speed; int count; uint32_t operand[6]; } wrProjSpeed;")
w("static const wrProjSpeed WR_PROJ_SPEED[] = {")
for tag, idx, const, val, sites_, fnname in PROJ:
    ops = ", ".join(f"0x{a+2:08X}u" for a in sites_)
    w(f"    {{ {idx}, 0x{const:08X}u, {val}f, {len(sites_)}, {{ {ops} }} }},   /* {tag} */")
w("};")
w(f"#define WR_PROJ_SPEED_COUNT {len(PROJ)}")
w("")
w("/* ---- field offsets ---- */")
for cname, ofs, note in FIELDS:
    w(f"#define {cname:<22} 0x{ofs:04X}  /* {note} */")
w("")
w("/* ---- constants read from the code ---- */")
for cname, val, note in CONSTS:
    w(f"#define {cname:<22} {val}  /* {note} */")
w("")

os.makedirs(os.path.dirname(OUT_H), exist_ok=True)
os.makedirs(os.path.dirname(OUT_J), exist_ok=True)
open(OUT_H, "w").write("\n".join(L))
json.dump({"exe_sha1": sha1, "sites": sites}, open(OUT_J, "w"), indent=1)
print(f"gen_addr: OK -- {len(GLOBALS)+len(RAW_GLOBALS)} globals, {len(FUNCS)} functions, "
      f"{len(sites)} patch sites verified; wrote {os.path.relpath(OUT_H, ROOT)}")
