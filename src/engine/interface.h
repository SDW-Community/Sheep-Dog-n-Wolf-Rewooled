#ifndef SDW_ENGINE_INTERFACE_H
#define SDW_ENGINE_INTERFACE_H

/* The functions and globals interface.cpp defines, declared once for every file that uses them. */
#include "sdw_types.h"

class ScnObject;
struct UiFrame;

extern s16 g_cannonOriginX;
extern s16 g_cannonOriginY;
extern s16 g_cannonTileH;
extern s16 g_cannonTileW;
extern s16 g_letterboxTimer;                            /* ms, 0..1500 */
extern char *g_strCancel;
extern char *g_strUiString1C;
extern char *g_strUiString1E;
extern char *g_strUiString21;
extern char *g_strValidate;
extern s16 g_telescopeOriginX;
extern u16 g_telescopeOriginY;
extern s16 g_telescopeTileH;
extern s16 g_telescopeTileW;
extern char *g_uiFooterText;
extern ScnObject *g_voiceOwner_2;
extern u32 g_voicePending;
extern u32 g_voicePlaying;
u8 Dialogue_Show(void *text, s32 arg);
void Dialogue_StopVoice();
void Fade_DrawOverlay(bool white, u8 level, s16 *rect);
void Hud_DrawCannonMask();
void Hud_DrawCannonControls(); /* the cannons' Fire / Exit panels (ICTX_CANNON), top-left (canonsimple.cpp) */
/* one panel of Hud_DrawControlPanels: the button of `action` - or of `action` / `action2`, as "A / D" - then the
 * label (upper case, the game font's) */
struct HudControlRow {
    u8 action;
    u8 action2; /* HUD_CONTROL_NONE: one button */
    const char *label;
};
#define HUD_CONTROL_NONE 0xff
/* the controls of a context (ICTX_*) while a device has the input: a crayon panel per row, one under the other from
 * `top` at the left of the screen, drawn as Ralph's action prompt (scn_controllable.cpp). `layer`: the icons'
 * (g_screenLayerBase + layer; the text one behind, the panel two), in front of an overlay drawn further back */
void Hud_DrawControlPanels(u8 ctx, const HudControlRow *rows, u8 count, s32 top, s32 layer = 7);
void Hud_DrawTelescopeMask(bool);
void Interface_Init();
void Letterbox_Update();
void Menu_BuildConfirmMenu();
void **Res_FindBitmapGroup(void *bmpRecord, u16 *outCount);
void StringBank_RandomiseGlyphs();
char *Text_GetUiString(u8 index);
void Ui_BuildFrameQuads(UiFrame *out, s16 *rect, u16 frameResId, u16 inset);
void Ui_DrawFlatRect(u32 *, s32, s32, s32, s32, u32);
void Ui_DrawFrameQuads(UiFrame *frame, s32 unusedArg);
void Ui_DrawGouraudRect(u32 *layer, s32 x0, s32 y0, s32 x1, s32 y1, u32 c0, u32 c1, u32 c2, u32 c3);
void Ui_DrawPanelFill(u32 colorRGB, s16 *rect);
void Ui_DrawRectOutline(s16 *rect, u32 colorRGB);
void Ui_DrawSubtitleBox(const char *text, const s16 *rect, u16 frameStyle);
/* ---- the boxes that wait for the player (interface.cpp): ICTX_TEXTBOX is on top while one does ----
 * Ui_DrawTextBox: a framed text box; when its text and the yes / no rows fit (box->fits) it is a question: the rows
 * drawn, the box input held and the cursor moved (box->confirmChoice: 1 yes, 0 no).
 * Ui_DrawMenuBox: the same with its own answer list (box->cursorRow). */
struct TextBox;
struct MenuBox;
void Ui_DrawTextBox(TextBox *box, u16 lineCount);
void Ui_DrawMenuBox(MenuBox *box);
/* this frame's answer to the box drawn: the question's 1 yes / 0 no (Confirm on a row; Cancel answers no), the list's
 * row (Confirm) or UI_BOX_CANCELLED (Cancel); UI_NO_ANSWER while there is none, or the box does not fit */
#define UI_NO_ANSWER (-1)
#define UI_BOX_CANCELLED (-2)
s32 Ui_TextBoxAnswer(const TextBox *box);
s32 Ui_MenuBoxAnswer(const MenuBox *box);
/* a message shown (a sign's): holds the box input this frame; whether Confirm or Cancel closed it */
u8 Ui_MessageDismissed();
/* holds the box input this frame (the boxes above do it themselves) */
void Ui_HoldBoxInput();
/* once a frame after the objects' updates: gives the input back when no box held it this frame */
void Ui_BoxInputEndFrame();

/* The functions and globals interface.cpp defines, declared once for every file that uses them. */

class AnimSprite;
struct DialogueShownFlags;
class Sprite;
class UiQuad;

extern AnimSprite g_animSpriteCrayon1;
extern UiQuad g_cannonMaskQuads[4];
extern DialogueShownFlags g_dialogueShownFlags; /* bit 0: Dialogue_Show printed the text this frame */
extern char g_menuFooterText[];
extern Sprite g_spriteCrayon2;
extern UiQuad g_telescopeMaskQuads[8];

#endif
