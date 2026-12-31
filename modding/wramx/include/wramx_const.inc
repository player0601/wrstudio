/* ==========================================================================
 *  wramx_const.inc -- constants for WRAMX plugins
 * ========================================================================== */
#if defined _wramx_const_included
  #endinput
#endif
#define _wramx_const_included

#define WRAMX_VERSION "1.0"

/* array size minus the terminator, as in AMX Mod X */
#define charsmax(%1) (sizeof(%1)-1)

/* forward return values */
const PLUGIN_CONTINUE     = 0;   /* let the game (and other plugins) carry on */
const PLUGIN_HANDLED      = 1;   /* stop: block the action / consume the item */
const PLUGIN_HANDLED_MAIN = 2;   /* pickups: block and leave the item where it is */

/* client_print() */
const print_notify  = 1;
const print_console = 2;
const print_chat    = 3;
const print_center  = 4;

/* register_cvar() flags */
const FCVAR_NONE    = 0;
const FCVAR_ARCHIVE = 1;         /* written by wr_cvars_save */

/* newmenus */
const MENU_EXIT = -3;
const MENU_BACK = -2;
const MENU_MORE = -1;
const MPROP_PERPAGE  = 1;
const MPROP_BACKNAME = 2;
const MPROP_NEXTNAME = 3;
const MPROP_EXITNAME = 4;
const MPROP_TITLE    = 5;
const MPROP_EXIT     = 6;
const MEXIT_ALL      = 1;
const MEXIT_NEVER    = -1;

/* weapons: index into the player's weapon array (plrPLAYER+0x23F) */
const WR_WPN_SHOVEL     = 0;
const WR_WPN_COLT       = 1;
const WR_WPN_SHOTGUN    = 2;
const WR_WPN_MACHINEGUN = 3;
const WR_WPN_CROSSBOW   = 4;
const WR_WPN_ACIDGUN    = 5;
const WR_WPN_BAZOOKA    = 6;
const WR_WPN_MEDUSA     = 7;
const WR_WPN_MINIGUN    = 8;
const WR_WPN_BOMB       = 9;
const WR_WPN_ATOMICGUN  = 10;

/* wr_get/set_weapon_prop() */
const WPROP_FIRERATE = 0;        /* shots per second (animation-gated weapons are limited by their animation) */
const WPROP_DAMAGE   = 1;        /* damage per hit, x4 with Quad Damage */
const WPROP_MAXAMMO  = 2;
const WPROP_COOLDOWN = 3;        /* seconds until the next shot is allowed */

/* game actions (the player's key bindings): wr_action_down / wr_action_pressed */
const WR_ACT_FORWARD = 1;
const WR_ACT_BACK    = 2;
const WR_ACT_LEFT    = 9;
const WR_ACT_RIGHT   = 10;
const WR_ACT_JUMP    = 14;
const WR_ACT_CROUCH  = 15;
const WR_ACT_USE     = 16;
const WR_ACT_ZOOM    = 18;       /* alternate / crossbow zoom */
const WR_ACT_POWERUP1 = 32;
const WR_ACT_POWERUP2 = 33;
const WR_ACT_POWERUP3 = 34;
const WR_ACT_FIRE    = 36;
const WR_ACT_RELOAD  = 35;

/* powerups */
const WR_POWERUP_QUAD      = 0;
const WR_POWERUP_ARMOR     = 1;
const WR_POWERUP_HOURGLASS = 2;
const WR_POWERUP_NONE   = 0;     /* states */
const WR_POWERUP_OWNED  = 1;
const WR_POWERUP_ACTIVE = 2;

/* player flags (wr_get_player_flags) */
const WR_FL_DEAD       = 0x2;
const WR_FL_GOD        = 0x4;
const WR_FL_JUMPING    = 0x100;
const WR_FL_CROUCHING  = 0x200;
const WR_FL_NOGRAVITY  = 0x400;
const WR_FL_UNDERWATER = 0x800;
const WR_FL_ZOOMED     = 0x20000000;

/* entity type tags (wr_ent_tag) */
const WR_TAG_NPC     = 0x244E5043;  /* '$NPC' */
const WR_TAG_PLAYER  = 0x504C5952;  /* 'PLYR' */
const WR_TAG_ITEM    = 0x2449544D;  /* '$ITM' */
const WR_TAG_DESTROY = 0x24445354;  /* '$DST' */
const WR_TAG_EFFECT  = 0x24534658;  /* '$SFX' */

/* damage types */
const WR_DMG_WEAPON    = 0;
const WR_DMG_GENERAL   = 1;
const WR_DMG_EXPLOSION = 2;
const WR_DMG_REDUCED   = 3;      /* x0.3 on NPCs */
const WR_DMG_KILL      = 4;      /* ignores armour */

/* text */
const WR_ALIGN_LEFT   = 0;
const WR_ALIGN_CENTER = 1;
const WR_ALIGN_RIGHT  = 2;
const WR_FONT_SMALL = 0;
const WR_FONT_BIG   = 1;
const WR_FONT_HUGE  = 2;

/* colours, 0xAARRGGBB */
const WR_WHITE  = 0xFFFFFFFF;
const WR_YELLOW = 0xFFFFD040;
const WR_RED    = 0xFFFF4040;
const WR_GREEN  = 0xFF60FF60;
const WR_GREY   = 0xFF909090;

/* wr_set_physics / wr_get_physics: the player's movement literals [default] */
const WR_PHYS_GRAVITY       = 0;   /* [30]  normal gravity                          */
const WR_PHYS_GRAVITY_WATER = 1;   /* [2]   gravity under water                     */
const WR_PHYS_WALK_SPEED    = 2;   /* [5]   walking top speed                       */
const WR_PHYS_WALK_ACCEL    = 3;   /* [30]                                          */
const WR_PHYS_RUN_SPEED     = 4;   /* [10]  running top speed (AlwaysRun is the default) */
const WR_PHYS_RUN_ACCEL     = 5;   /* [90]                                          */
const WR_PHYS_JUMP_SPEED    = 6;   /* [10]  the game's own jump                     */
const WR_PHYS_GROUND_FRICTION = 7; /* [200] on the ground, the physics velocity (knockback,
                                      wr_set_velocity) loses this much speed per second */
const WR_PHYS_PITCH_MAX     = 8;   /* [175] view pitch limits, 90 = looking level:  */
const WR_PHYS_PITCH_MIN     = 9;   /* [5]   0..180 = straight up/down              */

/* wr_ent_sound modes */
const WR_SND_ONCE = 0;
const WR_SND_KEEP = 1;
const WR_SND_LOOP = 2;

/* wr_engine_stat */
const WR_STAT_ENTITIES       = 0;
const WR_STAT_SOUND_CHANNELS = 1;
const WR_STAT_MODELS         = 2;
const WR_STAT_CLASSES        = 3;
const WR_STAT_FPS            = 4;
const WR_STAT_FRAME_MS       = 5;
const WR_STAT_DOMAINS        = 6;

/* wr_dom_info result bits */
const WR_DOM_EXISTS = 1;
const WR_DOM_INSIDE = 2;
