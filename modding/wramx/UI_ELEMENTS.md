# The game's UI elements (ui.tpl)

Every menu, window and HUD element of Will Rock is an element in
`ui.tpl`, found by **name**. Plugins use these names with `wr_hud_show`,
`wr_hud_color`, `wr_hud_text`, `wr_hud_icon`, `wr_hud_move`,
`wr_hud_screen_box`, `wr_ui_find` / `wr_ui_info`; in game, the console's
`ui_tree [element]` prints the live tree with each element's C++ class and
its box on the 4:3 design page.

The HUD lives under `hud_wnd`:

| element | what | notes |
|---|---|---|
| `health_bar` | health number + icon (bottom left) | `wrh_iconbar`; children `text`, `icon` |
| `armor_bar` | armour | WILL PAYNE shows its meter here |
| `ammo_bar` | ammo (bottom right) | Zeus' Hand shows its mana here |
| `money_bar` | gold | |
| `key_bar` | keys | hidden by the game every frame (`wr_hud_show` in `wr_hud_update`) |
| `boss_bar` | a boss's health | |
| `powerup01..03` | active powerups and their time | hidden until used |
| `underwater`, `underwater_frame` | the air meter | |
| `hud_uh_wnd` / `blood_pic` | the pain overlay (white `blood` picture, tinted) | `blood09..06` inside |
| `hud_messages` | the centre messages | |
| `hud_cross_wnd` | the crosshair's window | |
| `hud_sp_wnd`, `hud_mp_wnd`, `hud_coop_wnd`, `hud_th_wnd` | single player / deathmatch / co-op / team-hunt panels | |

The whole tree below `ui_top` (four levels deep; generated from the game's
ui.tpl -- `(type)` is the `[UI_PROP] type`, `code`/`textid` the button's
action and label):

```
comics_frame  (wr_frm_comics)
  comics_wnd
    comics  (wr_comics)
      big_frame
      btext_1_01  textid=!!!
      btext_1_02  textid=!!!
      btext_1_03  textid=!!!
      btext_1_04  textid=!!!
      btext_2_01  textid=!!!
      btext_2_02  textid=!!!
      btext_2_03  textid=!!!
      btext_2_04  textid=!!!
      frame_full_2
      frame_3v1_3
      frame_3v1_1
      frame_3v1_2
      frame_2v2_1
      frame_2v1_2
      frame_2v1_1
      frame_full_1
      frame_2v2_2
loading_frame
  loading_wnd  (wr_loading_wnd)
    background
    loading_cp
    loading_mission
    loading_level
setup_player  (wr_frm)
  setup_pl_wnd  (wr_psetup_wnd)
    connection_type  (wr_txt_scrl)  code=CONN
      connection_type_text
    accept02  (wr_btn)  code=NEXT
    player_password  (wr_txt_inp)  textid=WILLROCK
      player_password_text
    player_skin  (wr_txt_scrl)  code=SKIN
      player_name01
    player_name  (wr_txt_inp)  textid=WILLROCK
      player_name_text
    char_pct
    head_setup_pl
    bord16
ip_addr  (wr_frm)
  adv_server_wnd02  (wr_ipaddr_wnd)
    create01  (wr_btn)  code=NEXT
    ip_addr_edit  (wr_txt_inp)
      head_adv_server03
    head_adv_server02
    bord38
create_server  (wr_frm)
  adv_server_wnd  (wr_advserv_wnd)
    video_switch26  (wr_asinfo)
    video_switch25  (wr_asinfo)
    video_switch24  (wr_asinfo)
    line04_serv
    create  (wr_btn)  code=CREA
    server_name  (wr_txt_inp)
    head_adv_server01
    head_adv_server
    bord37
    bord36
    video_switch23  (wr_asinfo)
    video_switch22  (wr_asinfo)  textid=OFF
    video_switch21  (wr_asinfo)  textid=OFF
    video_switch20  (wr_asinfo)  textid=OFF
    video_switch19  (wr_asinfo)  textid=CUSTOM
    video_switch18  (wr_asinfo)  textid=800X600
    video_switch17  (wr_asinfo)
save_frame  (wr_frm)
  save_wnd  (wr_wnd_save)
    line04_save
    id40  (wr_lrec)  textid= 
    new_save  (wr_txt_inp)  textid= 
    delete  (wr_btn)  textid=UI_BTN_DELETE code=DEL
    id39  (wr_lrec)  textid= 
    id38  (wr_lrec)  textid= 
    id37  (wr_lrec)  textid= 
    save  (wr_btn)  textid=UI_BTN_SAVE code=SAVE
    id36  (wr_lrec)  textid= 
    id35  (wr_lrec)  textid= 
    id34  (wr_lrec)  textid= 
    id33  (wr_lrec)  textid= 
    id32  (wr_lrec)  textid= 
    id31  (wr_lrec)  textid= 
    id30  (wr_lrec)  textid= 
    id29  (wr_lrec)  textid= 
    head_save  textid=UI_SAVE_CAP
    bord35
    bord34
    id27  (wr_lrec)  textid= 
mp_wait_join  (wr_frm)
  mp_wait_join_wn  (wr_mp_wait_join_wnd)
    header
    cancel03  (wr_btn)  code=BACK
    bord33
    status_str
mp_wait_browser  (wr_frm)
  mp_wait_browser_wnd  (wr_mp_wait_browser_wnd)
    header
    cancel02  (wr_btn)  code=BACK
    bord32
    status_str
mp_wait_server  (wr_frm)
  mp_wait_server_wnd  (wr_mp_wait_server_wnd)
    header
    cancel01  (wr_btn)  code=BACK
    bord31
    status_str
mp_wait_drvinit  (wr_frm)
  mp_wait_drvinit_wnd  (wr_mp_drvinit_wnd)
    header
    cancel  (wr_btn)  code=BACK
    bord30
    status_str
connection  (wr_frm)
  connection_wnd  (wr_conn_wnd)
    conn_btn05  (wr_btn)  code=UBIC
    conn_btn04  (wr_btn)  code=UBIS
    conn_btn03  (wr_btn)  code=IPC
    conn_btn02  (wr_btn)  code=LANC
    conn_btn01  (wr_btn)  code=LANS
    bord29
    head
splash_frame  (wr_frm_splash)
  splash_wnd
    splash
      splash01  textid=UI_SPLASH_1
      splash02  textid=UI_SPLASH_2
hud_cross
  hud_cross_wnd
    zoom_level  (wrh_scope_zoom)
    cross01
    Object01
    Object02
hud
  hud_coop_wnd  (wr_hud_coop_wnd)
    hud_mp_wnd_back04
      cap_stat
      hud_mp_wnd_back05
    plrline13
      cap_deaths49
    plrline16
      cap_deaths52
    plrline15
      cap_deaths51
    plrline14
      cap_deaths50
    plrline09
      cap_deaths45
    plrline12
      cap_deaths48
    plrline11
      cap_deaths47
    plrline10
      cap_deaths46
    plrline05
      cap_deaths41
    plrline08
      cap_deaths44
    plrline07
      cap_deaths43
    plrline06
      cap_deaths42
    plrline04
      cap_deaths40
    plrline03
      cap_deaths39
    plrline02
      cap_deaths38
    plrline01
      cap_deaths37
  hud_wnd  (wr_hud_wnd)
    underwater  (wr_slider)
      underwater_frame
    powerup03  (wrh_iconbar)
    powerup02  (wrh_iconbar)
    powerup01  (wrh_iconbar)
    boss_bar  (wrh_iconbar)
    key_bar  (wrh_iconbar)
    ammo_bar  (wrh_iconbar)
    money_bar  (wrh_iconbar)
    armor_bar  (wrh_iconbar)
    health_bar  (wrh_iconbar)
  hud_mp_wnd  (wr_hud_mp_wnd)
    hud_mp_wnd_back
      hud_mp_wnd_back01
    plr16
      cap_deaths16
      cap_kills38
    plr15
      cap_deaths15
      cap_kills37
    plr14
      cap_deaths14
      cap_kills36
    plr13
      cap_deaths13
      cap_kills35
    plr12
      cap_deaths12
      cap_kills34
    plr11
      cap_deaths11
      cap_kills33
    plr10
      cap_deaths10
      cap_kills32
    plr09
      cap_deaths09
      cap_kills31
    plr08
      cap_deaths08
      cap_kills30
    plr07
      cap_deaths07
      cap_kills29
    plr06
      cap_deaths06
      cap_kills28
    plr05
      cap_deaths05
      cap_kills27
    plr04
      cap_deaths04
      cap_kills26
    plr03
      cap_deaths03
      cap_kills25
    plr02
      cap_deaths02
      cap_kills24
    plr01
      cap_deaths01
      cap_kills01
    cap_player
      cap_kills
      cap_deaths
  hud_sp_wnd  (wr_hud_sp_wnd)
    hud_sp_wnd_back
    sp_accuracy
      cap_kills23
    sp_fav_wheapon
      cap_kills22
    sp_money
      cap_kills21
    sp_secrets
      cap_kills20
    sp_kills
      cap_kills19
    sp_time
      cap_kills18
    cap_stat
  hud_th_wnd  (wr_hud_th_wnd)
    hud_mp_wnd_back02
      hud_mp_wnd_back03
    total
    plr17
      cap_kills97
      cap_deaths34
      cap_kills96
    plr16
      cap_kills95
      cap_deaths33
      cap_kills94
    plr15
      cap_kills93
      cap_deaths32
      cap_kills92
    plr14
      cap_kills91
      cap_deaths31
      cap_kills90
    plr13
      cap_kills89
      cap_deaths30
      cap_kills88
    plr12
      cap_kills87
      cap_deaths29
      cap_kills86
    plr11
      cap_kills85
      cap_deaths28
      cap_kills84
    plr10
      cap_kills83
      cap_deaths27
      cap_kills82
    plr09
      cap_kills81
      cap_deaths26
      cap_kills80
    plr08
      cap_kills79
      cap_deaths25
      cap_kills78
    plr07
      cap_kills77
      cap_deaths24
      cap_kills76
    plr06
      cap_kills75
      cap_deaths23
      cap_kills74
    plr05
      cap_kills73
      cap_deaths22
      cap_kills72
    plr04
      cap_kills71
      cap_deaths21
      cap_kills70
    plr03
      cap_kills69
      cap_deaths20
      cap_kills68
    plr02
      cap_kills67
      cap_deaths19
      cap_kills66
    plr01
      cap_kills65
      cap_deaths18
      cap_kills40
    cap_player
      cap_kills56
      cap_kills39
      cap_deaths17
  hud_uh_wnd  (wr_hud_uh_wnd)
    blood_pic
      blood09
      blood08
      blood07
      blood06
    hud_messages  (wrh_msg)
      con_msg09
      con_msg08
      con_msg07
      con_msg06
      con_msg05
      con_msg04
      con_msg03
      con_msg02
      con_msg01
      con_msg00
      message04
      message03
      message00
      message02
      message01
    dbg_messages  (wrh_dbg_msg)
      dbg_msg16
      dbg_msg15
      dbg_msg14
      dbg_msg13
      dbg_msg12
      dbg_msg11
      dbg_msg10
      dbg_msg09
      dbg_msg00
      dbg_msg07
      dbg_msg06
      dbg_msg05
      dbg_msg04
      dbg_msg03
      dbg_msg02
      dbg_msg01
      dbg_msg08
game_options  (wr_frm)
  game_options_wnd  (wr_game_opt_wnd)
    subtitles  (wr_switch)  textid=OFF
    bord28
    head  textid=UI_GAME_OPT_CAP
    accept  (wr_igbtn)  textid=UI_BTN_ACCEPT code=ACC
    hide_hud  (wr_switch)  textid=OFF
    autoweapon  (wr_txt_scrl)  textid=ONLY IF STRONGER
    crosshair  (wr_crosshair)  textid=X
new_game  (wr_frm)
  new_game_wnd  (wr_newgame_wnd)
    normal  (wr_btn)  code=NORM
    easy  (wr_btn)  code=EASY
    hard  (wr_btn)  code=HARD
    head_splayer01
    bord27
msgbox  (wr_frm)
  msgbox_wnd  (wr_msgbox_wnd)
    msgbox_btn00  (wr_btn)  code=0
    msgbox_btn02  (wr_btn)  code=2
    msgbox_btn01  (wr_btn)  code=1
    msgbox_line03  textid=a
    msgbox_line02  textid=a
    msgbox_line01  textid=a
    msgbox_line00
    bord26
    msgbox_head
load_frame  (wr_frm)
  load_wnd  (wr_wnd_load)
    id42  (wr_lrec)  textid= 
    id26  (wr_lrec)  textid= 
    LOAD  (wr_btn)  textid=UI_BTN_LOAD code=LOAD
    delete  (wr_btn)  textid=UI_BTN_DELETE code=DEL
    id25  (wr_lrec)  textid= 
    id24  (wr_lrec)  textid= 
    id23  (wr_lrec)  textid= 
    id22  (wr_lrec)  textid= 
    id21  (wr_lrec)  textid= 
    id20  (wr_lrec)  textid= 
    id19  (wr_lrec)  textid= 
    id18  (wr_lrec)  textid= 
    id17  (wr_lrec)  textid= 
    id16  (wr_lrec)  textid= 
    id15  (wr_lrec)  textid= 
    id14  (wr_lrec)  textid= 
    ing_head_load  textid=UI_LOAD_CAP
    bord25
    bord24
    id05  (wr_lrec)  textid= 
ig_main  (wr_igframe)
  ig_main_wnd  (wr_igmain_wnd)
    ig_save  (wr_btn)
    options  (wr_btn)
    resume  (wr_igresume)
    quit  (wr_btn)  code=QUIT
    ig_load  (wr_btn)
    controls  (wr_btn)
server_info  (wr_frm)
  server_info_ip_wnd  (wr_sipwnd)
    str03  (wr_sipinfo)
      time
      kills
      name
    str02  (wr_sipinfo)
      time  textid=NO.
      kills  textid=NO.
      name  textid=NO.
    str01  (wr_sipinfo)  textid=NO.
      time  textid=NO.
      kills  textid=NO.
      name  textid=NO.
  server_info_wnd  (wr_siwnd)
    line03
    head_time  textid=TIME
    head_number  textid=NO.
    head_name  textid=PLAYER NAME
    head_kills  textid=KILLS
    bord23
    bord22
    head_server_info  textid=UI_SERVER_INFO_CAP
    bord21
    ping  textid=NO.
      ping_time  textid=PING TIME:
    ip  textid=NO.
      ip_adress  textid=IP ADRESS:
    name  textid=NO.
      host_name  textid=HOST NAME:
advanced  (wr_frm)
  advanced_wnd  (wr_cadv_wnd)
    keyboard  (wr_btn)  code=ACC
    bord14
    bord13
    head_advanced
    accept  (wr_igbtn)  code=ACC
    mouse_sens  (wr_scr_bar)
      sld_area
      msentiv_header
    inv_mouse  (wr_switch)  textid=OFF
credits  (wr_cfrm)
  credits_active_wnd  (wr_wnd)
    string11
    string10
    string09
    string08
    string07
    string06
    string05
    string04
    string03
    string02
    string01
  credits_static_wnd
    head_credits  textid=UI_CREDITS_CAP
    bord20
join  (wr_frm)
  join_wnd1  (wr_join_wnd)
    id50  (wr_jinfo)  textid= 
      location  textid= 
      mode  textid= 
      players  textid= 
    id49  (wr_jinfo)  textid= 
      location  textid= 
      mode  textid= 
      players  textid= 
    id48  (wr_jinfo)  textid= 
      location  textid= 
      mode  textid= 
      players  textid= 
    id47  (wr_jinfo)  textid= 
      location  textid= 
      mode  textid= 
      players  textid= 
    id46  (wr_jinfo)  textid= 
      location  textid= 
      mode  textid= 
      players  textid= 
    id45  (wr_jinfo)  textid= 
      location  textid= 
      mode  textid= 
      players  textid= 
    id44  (wr_jinfo)  textid= 
      location  textid= 
      mode  textid= 
      players  textid= 
    id43  (wr_jinfo)  textid= 
      location  textid= 
      mode  textid= 
      players  textid= 
    version
    head_game_mode04
    head_game_mode03
    JoinBtn  (wr_btn)  textid=UI_BTN_JOIN code=JOIN
    refresh  (wr_btn)  textid=UI_BTN_REFRESH code=REFR
    head_game_mode01
    head_max_players01
    head_server_name01
    line02
    head_game_mode
    head_join  textid=UI_JOIN_GAME_CAP
    head_server_name
    head_max_players
    bord19
    bord18
    id01  (wr_jinfo)  textid= 
      location  textid= 
      mode  textid= 
      players  textid= 
hscores  (wr_frm)
  hscores_wnd  (wr_hswnd)
    head_time
    head_points
    head_number  textid=N
    head_name  textid=NAME
    head_killed  textid=KILLED
    head_difficulty  textid=DIFFICULTY
    line01
    head_hscores  textid=UI_HIGHSCORES_CAP
    bord15
    number06
      points
      killed
      time
      difficulty
      name
    number05
      points
      killed  textid=558
      time  textid=02.33
      difficulty  textid=HARD
      name
    number04  textid=1
      points
      killed  textid=558
      time  textid=02.33
      difficulty  textid=HARD
      name  textid=PLAYER3
    number03  textid=1
      points
      killed  textid=558
      time  textid=02.33
      difficulty  textid=HARD
      name  textid=PLAYER3
    number02  textid=1
      points
      killed  textid=558
      time  textid=02.33
      difficulty  textid=HARD
      name  textid=PLAYER3
    number01  textid=1
      points
      killed  textid=558
      time  textid=02.33
      difficulty  textid=HARD
      name  textid=PLAYER3
controls  (wr_frm)
  controls_wnd  (wr_cwnd)
    accept01  (wr_igbtn)  textid=UI_BTN_ACCEPT code=ACC
    advanced  (wr_btn)  textid=UI_BTN_DEFAULT code=DEF
    head_controls  textid=UI_CONTROLS_CAP
    bord12
    bord11
    video_switch16  (wr_cinfo)
    video_switch15  (wr_cinfo)  textid=OFF
    video_switch08  (wr_cinfo)  textid=OFF
    video_switch09  (wr_cinfo)
    video_switch10  (wr_cinfo)  textid=800X600
    video_switch11  (wr_cinfo)  textid=CUSTOM
    video_switch12  (wr_cinfo)  textid=OFF
    video_switch13  (wr_cinfo)  textid=OFF
    video_switch14  (wr_cinfo)  textid=OFF
video_options  (wr_frm)
  video_opt_wnd  (wr_vwnd)
    default  (wr_btn)  textid=UI_BTN_DEFAULT code=DEF
    video_switch28  (wr_vinfo)
    video_switch27  (wr_vinfo)
    accept  (wr_igbtn)  code=ACC
    head_video_opt
    bord10
    bord09
    video_switch07  (wr_vinfo)
    video_switch06  (wr_vinfo)  textid=OFF
    video_switch05  (wr_vinfo)  textid=OFF
    video_switch04  (wr_vinfo)  textid=OFF
    video_switch03  (wr_vinfo)  textid=CUSTOM
    video_switch02  (wr_vinfo)  textid=800X600
    video_switch01  (wr_vinfo)
multiplayer  (wr_frm)
  mplayer_wnd
    psetup_btn  (wr_btn)  textid=PLAYER SETUP
    join_game_btn  (wr_btn)  textid=JOIN GAME
    creat_server_btn  (wr_btn)  textid=CREATE SERVER
    bord05
    head_mplayer  textid=UI_MPLAYER_CAP
audio_options  (wr_frm)
  audio_opt_wnd  (wr_awnd)
    reverse_stereo  (wr_switch)  textid=OFF
    bord08
    bord07
    head_audio_opt  textid=UI_AUDIO_OPT_CAP
    bord06
    accept  (wr_igbtn)  textid=UI_BTN_ACCEPT code=ACC
    sfx_volume  (wr_scr_bar)  code=SND
      sld_area
      sfx_header
    music_volume  (wr_scr_bar)  code=MUS
      sld_area
      music_header
options  (wr_frm)
  opt_wnd
    game_btn  (wr_btn)
    video_btn  (wr_btn)
    audio_btn  (wr_btn)
    bord04
    head_options  textid=UI_OPTIONS_CAP
load  (wr_frm)
single_player  (wr_frm)
  single_player_wnd  (wr_wnd)
    new_game  (wr_btn)
    load_game  (wr_btn)
    head_splayer
    bord1
main  (wr_frm)
  main_wnd  (wr_main_wnd)
    quit  (wr_btn)  code=QUIT
    splayer  (wr_btn)
    options  (wr_btn)
    mplayer_btn  (wr_btn)
    credits  (wr_btn)
    controls  (wr_btn)
```
