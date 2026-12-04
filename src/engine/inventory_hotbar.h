#ifndef SDW_ENGINE_INVENTORY_HOTBAR_H
#define SDW_ENGINE_INVENTORY_HOTBAR_H

/* The hotbar (inventory_hotbar.cpp): the quick inventory as a row of ten slots along the top of the screen, in place
 * of the item wheel when the Rewooled setting is on. */
#include "sdw_types.h"

#define HOTBAR_SLOTS 10

/* the setting: saved in CfgGame, read once at the first level load */
u8 Hotbar_Enabled();
void Hotbar_SetEnabled(u8 on);

/* the inventory's (progress_inventory.cpp), whether the hotbar is on or not, so the slots are right when it is
 * switched on mid-level: per level; a class carried for the first time; a class's last item gone */
void Hotbar_Reset();
void Hotbar_OnClassAdded(u16 classId);
void Hotbar_OnClassEmptied(u16 classId);

/* every frame from Wolf::QuickInventory while the hotbar is on: equipped is the class in hand or worn (CLASSID_NONE:
 * empty hands), allowed whether a swap may happen now, scroll the mouse wheel's notches (positive: the next slot).
 * Returns 1 when the selection was set for the caller's Wolf_SwapHeldItem */
s32 Hotbar_Update(u16 equipped, s32 allowed, s32 scroll);

/* once a frame next to Inventory_UpdateFx (the slide in and out), and drawn next to InvWheel_Render */
void Hotbar_UpdateFx();
void Hotbar_Render();

#endif
