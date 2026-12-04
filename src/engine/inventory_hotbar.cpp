/*
 * The hotbar (inventory_hotbar.h): the quick inventory as ten slots in a row, Minecraft-style, in place of the item
 * wheel when the Rewooled setting "Item Hotbar" is on.
 *
 * Slots are sticky: a class carried for the first time takes the first free slot and keeps it until its last item is
 * gone, so a number always means the same item while it is carried (the wheel's order, by class id, would shift the
 * numbers with every new pickup). The slots are kept with the hotbar off too, so switching it on mid-level shows them.
 * A class picked up while all ten are taken has no slot (the map's Use still reaches it).
 *
 * Choosing: a slot's key equips its item at once, or puts it away when it is the one in hand. The d-pad (and the mouse
 * wheel) move a cursor along the carried slots, with empty hands between the last and the first as on the wheel, and
 * the item under it is equipped once the cursor rests (HOTBAR_COMMIT_MS), so stepping past items does not take each
 * one out. A choice made while a swap cannot happen (the previous item still flying) waits up to HOTBAR_PENDING_MS.
 * Either way the swap itself is the wheel's: the selection is set and Wolf_SwapHeldItem does the rest.
 *
 * The bar shows only the slots with an item, centred, and slides in from the top (where the wheel was) on a pickup, a
 * choice or a flying item, and out again after HOTBAR_SHOW_MS.
 */
#include "sdw_types.h"
#include "sdw_enums.h"
#include "scenaric_props.h"

#include "inventory_hotbar.h"
#include "progress_inventory.h"
#include "screen.h"
#include "text.h"
#include "input/input_actions.h"
#include "../platform/save_store.h"

extern u32 g_gameFlags;
extern s32 g_dt;      /* the frame's time, 4096 = one 60th of a second */
extern s32 g_dtRawMs; /* the frame's time in ms, unscaled */
extern s32 g_frameCount2;
extern u32 *g_screenLayerBase;

#define HOTBAR_EMPTY HOTBAR_SLOTS /* the cursor on empty hands: after slot 10, before slot 1 */
#define HOTBAR_COMMIT_MS 450      /* the cursor's rest before its item is equipped */
#define HOTBAR_PENDING_MS 1000    /* the longest a choice waits for a swap to be allowed */
#define HOTBAR_SHOW_MS 2500       /* on screen after the last thing that showed it */
#define HOTBAR_HIDDEN (-0x20)     /* the slide: 0 on screen, HOTBAR_HIDDEN gone (the wheel's) */
#define HOTBAR_Y 30               /* the slots' centre line on the 512 x 240 screen, slid fully in */
#define HOTBAR_GAP 4              /* between two slots' frames */

static u8 s_enabled;
static u8 s_loaded; /* the setting read from CfgGame */
static u16 s_slots[HOTBAR_SLOTS]; /* each slot's class, CLASSID_NONE free */
static u16 s_equipped = CLASSID_NONE; /* as Hotbar_Update was last told */
static u8 s_browsing;   /* the cursor is out (d-pad, mouse wheel): its slot is chosen when it rests */
static u8 s_cursor;     /* 0..9, or HOTBAR_EMPTY */
static s32 s_commitMs;  /* time left before the cursor's slot is chosen */
static u8 s_pending;    /* a choice waiting for the swap */
static u16 s_pendingClass; /* what it chose: a class, or CLASSID_NONE to put the item away */
static s32 s_pendingMs;
static s32 s_showMs;
static s16 s_slide = HOTBAR_HIDDEN;

/* ---- the setting ---- */

/* the slot actions read while the hotbar is on (they take the d-pad from Move), the wheel's button while it is off */
static void Hotbar_ApplyInput()
{
    u8 a;
    for (a = GA_SLOT_1; a <= GA_SLOT_NEXT; a++)
        Input_SetActionEnabled(ICTX_GAMEPLAY, a, s_enabled);
    Input_SetActionEnabled(ICTX_GAMEPLAY, GA_ITEMWHEEL, !s_enabled);
}

static void Hotbar_LoadSetting()
{
    SaveKey *key;
    u8 on = 0;
    unsigned type = 0, size = sizeof(on);
    s_loaded = 1;
    if (Save_KeyExists("CfgGame") && (key = Save_OpenKey("CfgGame")) != 0) {
        if (Save_QueryValue(key, "ItemHotbar", &type, &on, &size) != SAVE_OK || type != 3 || size != sizeof(on) ||
            on > 1)
            on = 0;
        Save_CloseKey(key);
    }
    s_enabled = on;
    Hotbar_ApplyInput();
}

u8 Hotbar_Enabled()
{
    return s_enabled;
}

/* switched from the pause menu: saved at once; the wheel is closed, and nothing half-chosen is carried over */
void Hotbar_SetEnabled(u8 on)
{
    SaveKey *key;
    s_enabled = on ? 1 : 0;
    s_loaded = 1;
    if ((key = Save_OpenKey("CfgGame")) != 0) {
        Save_SetValue(key, "ItemHotbar", 3 /* REG_BINARY */, &s_enabled, sizeof(s_enabled));
        Save_CloseKey(key);
    }
    Hotbar_ApplyInput();
    Inventory_SetWheelOpen(0);
    s_browsing = s_pending = 0;
    s_showMs = 0;
}

/* ---- the slots ---- */

void Hotbar_Reset()
{
    u8 i;
    if (!s_loaded)
        Hotbar_LoadSetting();
    for (i = 0; i < HOTBAR_SLOTS; i++)
        s_slots[i] = CLASSID_NONE;
    s_equipped = CLASSID_NONE;
    s_browsing = s_pending = 0;
    s_showMs = 0;
    s_slide = HOTBAR_HIDDEN;
}

static s32 Hotbar_SlotOf(u16 classId)
{
    u8 i;
    if (classId == CLASSID_NONE)
        return HOTBAR_EMPTY;
    for (i = 0; i < HOTBAR_SLOTS; i++)
        if (s_slots[i] == classId)
            return i;
    return -1;
}

void Hotbar_OnClassAdded(u16 classId)
{
    u8 i;
    if (Hotbar_SlotOf(classId) < 0)
        for (i = 0; i < HOTBAR_SLOTS; i++)
            if (s_slots[i] == CLASSID_NONE) {
                s_slots[i] = classId;
                break;
            }
    s_showMs = HOTBAR_SHOW_MS;
}

void Hotbar_OnClassEmptied(u16 classId)
{
    s32 slot = Hotbar_SlotOf(classId);
    if (slot < 0 || slot == HOTBAR_EMPTY)
        return;
    s_slots[slot] = CLASSID_NONE;
    if (s_browsing && s_cursor == slot)
        s_cursor = HOTBAR_EMPTY;
    if (s_pending && s_pendingClass == classId)
        s_pending = 0;
}

/* ---- choosing ---- */

static void Hotbar_Choose(u16 classId)
{
    s_pending = 1;
    s_pendingClass = classId;
    s_pendingMs = HOTBAR_PENDING_MS;
    s_showMs = HOTBAR_SHOW_MS;
}

/* the cursor one stop along: the carried slots and empty hands, round */
static void Hotbar_Step(s32 dir)
{
    u8 i;
    for (i = 0; i < HOTBAR_SLOTS + 1; i++) {
        s_cursor = (u8)((s_cursor + dir + HOTBAR_SLOTS + 1) % (HOTBAR_SLOTS + 1));
        if (s_cursor == HOTBAR_EMPTY || s_slots[s_cursor] != CLASSID_NONE)
            return;
    }
}

s32 Hotbar_Update(u16 equipped, s32 allowed, s32 scroll)
{
    s32 slot, steps = scroll;
    u8 k;
    s_equipped = equipped;
    for (k = 0; k < HOTBAR_SLOTS; k++)
        if (Input_Pressed(ICTX_GAMEPLAY, GA_SLOT_1 + k)) {
            s_showMs = HOTBAR_SHOW_MS;
            if (s_slots[k] != CLASSID_NONE) {
                s_browsing = 0;
                Hotbar_Choose(s_slots[k] == equipped ? CLASSID_NONE : s_slots[k]);
            }
        }
    if (Input_Pressed(ICTX_GAMEPLAY, GA_SLOT_PREV))
        steps--;
    if (Input_Pressed(ICTX_GAMEPLAY, GA_SLOT_NEXT))
        steps++;
    if (steps) {
        if (!s_browsing) {
            slot = Hotbar_SlotOf(s_pending ? s_pendingClass : equipped);
            s_cursor = (u8)(slot < 0 ? HOTBAR_EMPTY : slot);
            s_browsing = 1;
        }
        s_pending = 0;
        for (; steps > 0; steps--)
            Hotbar_Step(1);
        for (; steps < 0; steps++)
            Hotbar_Step(-1);
        s_commitMs = HOTBAR_COMMIT_MS;
        s_showMs = HOTBAR_SHOW_MS;
    } else if (s_browsing && (s_commitMs -= g_dtRawMs) <= 0) {
        s_browsing = 0;
        Hotbar_Choose(s_cursor == HOTBAR_EMPTY ? CLASSID_NONE : s_slots[s_cursor]);
    }
    if (!s_pending)
        return 0;
    if (s_pendingClass == equipped) { /* already in hand (or stepped back to it) */
        s_pending = 0;
        return 0;
    }
    if (!allowed) {
        if ((s_pendingMs -= g_dtRawMs) <= 0)
            s_pending = 0;
        return 0;
    }
    s_pending = 0;
    if (s_pendingClass == CLASSID_NONE)
        Inventory_ClearSelection();
    else
        Inventory_SelectClass(s_pendingClass);
    return 1;
}

/* ---- on screen ---- */

void Hotbar_UpdateFx()
{
    s16 step;
    if (s_showMs > 0)
        s_showMs -= g_dtRawMs;
    step = (s16)(g_dt * 0xb4 >> 12);
    if (s_enabled && (s_showMs > 0 || s_browsing || s_pending || (g_gameFlags & GF_ITEM_FLY))) {
        if ((s_slide += step) > 0)
            s_slide = 0;
    } else if ((s_slide -= step) < HOTBAR_HIDDEN) {
        s_slide = HOTBAR_HIDDEN;
    }
}

/* a colour's three channels scaled by f / 4096 */
static u32 Hotbar_Fade(u32 rgb, s32 f)
{
    return ((rgb >> 16 & 0xff) * f >> 12) << 16 | ((rgb >> 8 & 0xff) * f >> 12) << 8 | ((rgb & 0xff) * f >> 12);
}

/* the slots with an item, side by side and centred along the top (each still shows its own key, so the numbers may
 * skip), slid up and faded out together; the one chosen (the cursor while it is out, else the item in hand) bright
 * with the wheel's turning crayon, the others lit. Nothing carried: nothing drawn */
void Hotbar_Render()
{
    s32 w, h, pitch, x, y, fade, k, lit, shown = 0;
    if (!s_enabled || s_slide <= HOTBAR_HIDDEN)
        return;
    for (k = 0; k < HOTBAR_SLOTS; k++)
        if (s_slots[k] != CLASSID_NONE)
            shown++;
    if (!shown)
        return;
    InvWheel_SlotSize(&w, &h);
    pitch = w + HOTBAR_GAP;
    x = 256 - pitch * (shown - 1) / 2;
    y = HOTBAR_Y + s_slide;
    fade = ((s_slide - HOTBAR_HIDDEN) << 12) / -HOTBAR_HIDDEN;
    lit = s_browsing ? s_cursor : Hotbar_SlotOf(s_pending ? s_pendingClass : s_equipped);
    HudElement hud(HudElement::Centre, HudElement::Start, 256.0f, (float)y);
    Text_SetFont(FONT_DEBUG);
    Text_SetWindow(g_screenLayerBase + 8, 0, 0, 0x200, 0xf0, 1);
    for (k = 0; k < HOTBAR_SLOTS; k++) {
        if (s_slots[k] == CLASSID_NONE)
            continue;
        Text_SetColor(Hotbar_Fade(0x505090, fade));
        InvWheel_DrawSlot(s_slots[k], x, y, Hotbar_Fade(k == lit ? 0x808080 : 0x585858, fade),
                          k == lit ? (u8)(((u32)g_frameCount2 >> 2) & 0xff) : 0);
        Text_SetColor(Hotbar_Fade(k == lit ? 0x808080 : 0x606060, fade));
        Text_SetCursor((s16)(x - w / 2 + 3), (s16)(y - h / 2 + 2));
        Text_PrintFmt("%d", (int)((k + 1) % 10));
        x += pitch;
    }
    Text_SetColor(0x808080);
}
