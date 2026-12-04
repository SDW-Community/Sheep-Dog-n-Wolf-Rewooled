/*
 * CamShot: a scripted camera shot an object holds while something it launched flies (the seesaw, Rock and SmallRock
 * launches, the Bull's tossed sheep). Start freezes Ralph (unless noFreeze), Update holds the camera every frame and,
 * after a second, lets the player cut the shot short; Stop (or the skip) unfreezes Ralph and releases the camera.
 * (The original linked these into the seesaw's object file; they belong to none of their users.)
 *
 * The skip: while the shot holds Ralph frozen it owns the input (ICTX_CAMSHOT, pushed by Start, popped when Ralph is
 * let go) and its Skip action ends it. A shot that leaves Ralph playable (the Bull's) ends when he is moved, jumps,
 * runs or acts. An attract demo replays the recorded pad, so there the disc's any-button test still reads g_pad.
 */
#include "sdw_types.h"
#include "sdw_enums.h"
#include "scenaric_props.h"
#include "sdw_classes.h"

#include "camera.h"
#include "../engine/input.h"
#include "../engine/input/input_actions.h"
#include "../app/app_main.h"

extern Wolf *g_pWolf;
extern s32 g_dtMs;
void Camera_StartScripted(ScnObject *owner, Camera *cam, u16 rotX, u16 rotY, u16 rotZ, Vec3s *pos, u16 focal, u32 mode,
                          s32 time);

#define SDW_INLINE_FREE_CAMERA_ISSCRIPTCONTROLLED 1
#include "camera_inlines.h"
#undef SDW_INLINE_FREE_CAMERA_ISSCRIPTCONTROLLED

#define CAMSHOT_SKIP_AFTER_MS 1000 /* the shot is seen this long before it can be skipped */

/* the disc's skip test, for the recorded pad of an attract demo: the left stick off centre, a new press of any button
 * but the d-pad, or a face button, L1, R1, L2 or R2 let go */
static s32 Pad_AnySkipInput(Pad *pad)
{
    s32 h = 0;
    s32 v = 0;
    if (pad->cur.typeLen.type == PADTYPE_ANALOG) {
        Pad_AnalogToStick(pad->cur.leftX, pad->cur.leftY, &h, &v);
        v = -v;
        if (h || v)
            return 1;
    }
    if (g_pad.GetChangedPress((u16) ~(PAD_UP | PAD_RIGHT | PAD_DOWN | PAD_LEFT)) != PAD_ALL_RELEASED)
        return 1;
    if ((!(pad->cur.buttons & ~(u16)~PAD_CROSS) && (pad->prev.buttons & ~(u16)~PAD_CROSS)) ||
        (!(pad->cur.buttons & ~(u16)~PAD_CIRCLE) && (pad->prev.buttons & ~(u16)~PAD_CIRCLE)) ||
        (!(pad->cur.buttons & ~(u16)~PAD_SQUARE) && (pad->prev.buttons & ~(u16)~PAD_SQUARE)) ||
        (!(pad->cur.buttons & ~(u16)~PAD_TRIANGLE) && (pad->prev.buttons & ~(u16)~PAD_TRIANGLE)) ||
        (!(pad->cur.buttons & ~(u16)~PAD_L1) && (pad->prev.buttons & ~(u16)~PAD_L1)) ||
        (!(pad->cur.buttons & ~(u16)~PAD_R1) && (pad->prev.buttons & ~(u16)~PAD_R1)) ||
        (!(pad->cur.buttons & ~(u16)~PAD_L2) && (pad->prev.buttons & ~(u16)~PAD_L2)) ||
        (!(pad->cur.buttons & ~(u16)~PAD_R2) && (pad->prev.buttons & ~(u16)~PAD_R2)))
        return 1;
    return 0;
}

/* the player asks to end the shot: its own Skip while Ralph is frozen, else Ralph played (as ScnControllable::ReadPad
 * reads him); neither reads anything while another context is on top (a cinematic, a menu) */
static s32 CamShot_SkipRequested(s32 wolfFrozen)
{
    s32 x, y;
    if (Input_GetMode() != INPUT_MODE_LIVE)
        return Pad_AnySkipInput(&g_pad);
    if (wolfFrozen)
        return Input_Pressed(ICTX_CAMSHOT, CSA_SKIP);
    return Input_Axis2D(ICTX_GAMEPLAY, GX_MOVE, &x, &y) || Input_Pressed(ICTX_GAMEPLAY, GA_JUMP) ||
           Input_Pressed(ICTX_GAMEPLAY, GA_RUN) || Input_Pressed(ICTX_GAMEPLAY, GA_ACTION);
}

void CamShot::Init(u32 flags)
{
    cam = 0;
    elapsedMs = 0;
    wolfFrozen = 0;
    noFreeze = flags;
}

void CamShot::Stop(ScnObject *owner)
{
    if (cam) {
        if (wolfFrozen) {
            g_pWolf->HandleMessage(owner, MSG_UNFREEZE, 0);
            Input_PopContext(ICTX_CAMSHOT);
        }
        if (Camera_IsScriptControlled())
            Camera_ReleaseAny();
        Init(noFreeze);
    }
}

void CamShot::Update(ScnObject *owner)
{
    if (cam) {
        elapsedMs += g_dtMs;
        if (elapsedMs >= CAMSHOT_SKIP_AFTER_MS && CamShot_SkipRequested(wolfFrozen)) {
            Stop(owner);
            return;
        }
        Camera_StartScripted(0, &g_camera, cam->rot[0], cam->rot[1], cam->rot[2], &cam->eye, cam->focal, param, 0x1000);
    }
}

/* the input is the shot's while Ralph is frozen: what is held now (the jump that landed on the seesaw) is ignored
 * until let go. Only one owner can hold Ralph frozen, so at most one shot owns the input: an entry left by a shot
 * re-initialised while it ran (Rock's Init before Start) is dropped first, as Cine::Start does */
void CamShot::Start(CamSetup *setup, ScnObject *owner, u32 flags)
{
    cam = setup;
    elapsedMs = 0;
    param = flags;
    if (!noFreeze && g_pWolf->HandleMessage(owner, MSG_FREEZE, 0))
        wolfFrozen = 1;
    else
        wolfFrozen = 0;
    Input_PopContext(ICTX_CAMSHOT);
    if (wolfFrozen)
        Input_PushContext(ICTX_CAMSHOT);
}
