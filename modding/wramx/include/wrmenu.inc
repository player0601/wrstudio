/* ==========================================================================
 *  wrmenu.inc -- menus, like AMX Mod X "newmenus".
 *
 *      new menu = menu_create("^yKill menu", "menu_handler");
 *      menu_additem(menu, "Kill all minotaurs", "mino");
 *      menu_display(0, menu);
 *
 *      public menu_handler(id, menu, item) {
 *          if (item == MENU_EXIT) return PLUGIN_HANDLED;
 *          ...
 *      }
 *
 *  Keys: 1-7 items, 8 back, 9 more, 0 exit. The number keys don't switch
 *  weapons while a menu is open. Colours in text: ^w white ^y yellow ^r red
 *  ^d grey ^g green.
 * ========================================================================== */
#if defined _wrmenu_included
  #endinput
#endif
#define _wrmenu_included

/** Creates a menu; handler is called as handler(id, menu, item). @return menu id */
native menu_create(const title[], const handler[]);
native menu_additem(menu, const name[], const info[] = "", paccess = 0, callback = -1);
/** Shows the menu (one at a time). */
native menu_display(id, menu, page = 0);
/** Closes whatever menu is showing. */
native menu_cancel(id);
native menu_destroy(menu);
native menu_items(menu);
native menu_pages(menu);
native menu_item_getinfo(menu, item, &access, info[], infolen, name[] = "", namelen = 0, &callback = 0);
native menu_item_setname(menu, item, const name[]);
/** MPROP_PERPAGE, MPROP_BACKNAME, MPROP_NEXTNAME, MPROP_EXITNAME, MPROP_TITLE, MPROP_EXIT */
native menu_setprop(menu, prop, any:...);
/** Is a menu showing? */
native player_menu_info(id, &menu, &newmenu, &menupage = 0);
