
#include "sdw_types.h"
#include "sdw_enums.h"
#include "scenaric_props.h"
#define SDW_MEMBERS_ScnObject       \
    static void *operator new(uptr); \
    void StartCamera(u16, u16, u16, Vec3s *, u16, u32);
#include "sdw_classes.h"
#define SDW_INLINE_SCNOBJECT_GETCLASSID 1
#define SDW_INLINE_SCNOBJECT_SETVISIBLE_S32 1
#include "../engine/scenaric_inlines.h"
#undef SDW_INLINE_SCNOBJECT_GETCLASSID
#undef SDW_INLINE_SCNOBJECT_SETVISIBLE_S32
extern Wolf *g_pWolf;
#include "../engine/input.h"
#include "../engine/fixed_math.h"
#include "../app/app_main.h"
#include "../engine/scn_tools.h"
#include "../engine/interface.h"
#include "camera.h"
#include "../engine/time.h"

#include "../engine/input/input_actions.h"
#include "../platform/platform.h"

/* the mouse's look speed, a share of the orbit camera's sensitivity (angle units per pixel) */
#define TELESCOPE_MOUSE_SCALE 0.5f
/* the fractions of an angle unit the mouse moved and the view has not taken yet; cleared when looking starts */
static float s_mousePitch, s_mouseYaw;
/* the telescope Ralph looks through (ICTX_TELESCOPE): pushed with MSG_USE, popped by Telescope_ReleaseInput */
static Telescope *s_telescopeOwner;
/* stepping back from it, whichever way (Exit, a reset): give the input back */
static void Telescope_ReleaseInput(Telescope *telescope)
{
    if (s_telescopeOwner == telescope) {
        Input_PopContext(ICTX_TELESCOPE);
        s_telescopeOwner = 0;
    }
}

void Camera_StartScripted(ScnObject *, Camera *, u16, u16, u16, Vec3s *, u16, u32, s32);
#define SDW_INLINE_SCNOBJECT_STARTCAMERA_U16_U16_U16_VEC3S_U16_U32 1
#include "../engine/scenaric_inlines.h"
#undef SDW_INLINE_SCNOBJECT_STARTCAMERA_U16_U16_U16_VEC3S_U16_U32
#define SDW_INLINE_FREE_PROPU32_VOID_U32 1
#include "../engine/scn_tools_inlines.h"
#undef SDW_INLINE_FREE_PROPU32_VOID_U32
#define SDW_INLINE_FREE_BOX_CONTAINSPOINT_BOX_VEC3S 1
#include "../engine/coll_box_inlines.h"
#undef SDW_INLINE_FREE_BOX_CONTAINSPOINT_BOX_VEC3S
void Telescope::PostLoadInit()
{
    void *a = record;
    focalByMode[0] = (u16)PropU32(a, 0x1c);
    camDistByMode[0] = (u16)PropU32(a, 0);
    normalBox = Scn_GetPropBox(a, 0x18);
    focalByMode[1] = (u16)PropU32(a, 0x24);
    camDistByMode[1] = (u16)PropU32(a, 4);
    reverseBox = Scn_GetPropBox(a, 0x20);
    initVertAngle = (s16)PropU32(a, 0xc);
    initHorAngle = (s16)PropU32(a, 8);
    maxVertAngle = (s16)PropU32(a, 0x14);
    maxHorAngle = (s16)PropU32(a, 0x10);
    maxHorAngle *= 11;
    maxVertAngle *= 11;
    initHorAngle *= 11;
    initVertAngle *= 11;
    wolfFrozen = 0;
    state = TELESCOPE_IDLE;
    mode = TELESCOPE_NORMAL;
    s_telescopeOwner = 0; /* a level left while looking: Input_ResetContexts already emptied the stack */
}
void Telescope::Reset()
{
    Telescope_ReleaseInput(this);
    SetVisible(1);
    wolfFrozen = 0;
    state = TELESCOPE_IDLE;
    mode = TELESCOPE_NORMAL;
}
static const HudControlRow s_telescopeControls[1] = {{TS_EXIT, HUD_CONTROL_NONE, "EXIT"}};
void Telescope::Update()
{
    switch (state) {
        case TELESCOPE_STARTING:
            Hud_DrawTelescopeMask(*(bool *)&mode);
            state = TELESCOPE_VIEWING;
            break;
        case TELESCOPE_VIEWING:
            if (!UpdateView()) /* still looking (not the frame Ralph steps back) */
                Hud_DrawControlPanels(ICTX_TELESCOPE, s_telescopeControls, 1, 16, 1); /* in front of the mask (4) */
            Hud_DrawTelescopeMask(*(bool *)&mode);
            break;
    }
}
/* the look speeds below were made for the disc's stick reading (Pad_StickToDeadzonedAxes: a square dead zone, each
 * axis's raw offset scaled to 256 at 120, so about 119 just past the dead zone). The input layer's (Pad_AnalogToStick)
 * has a round dead zone and rises from 0 at its edge: one component of it back to the disc's, from the stick's
 * strength (0..256 over offsets 56..120) */
static s32 Telescope_DiscStick(s32 value, u16 strength)
{
    s32 raw = value * (0x38 + strength / 4) / strength; /* the raw offset from the centre along this axis */
    raw = raw * 256 / 0x78;
    return raw > 256 ? 256 : raw < -256 ? -256 : raw;
}

/* looking through it (TELESCOPE_VIEWING): the sticks, the keys / d-pad and the mouse turn the view, Exit steps back.
 * The input is ICTX_TELESCOPE's (pushed with MSG_USE) */
s32 Telescope::UpdateView()
{
    Vec3s a;
    s32 b;
    Vec4i c = {0, 0, camDistByMode[mode]};
    Mat34s d;
    s32 e;
    s32 stickX, stickY, stepX, stepY, mouseX, mouseY;
    float lookX, lookY;
    u16 strength;
    b = 0;
    e = b;
    /* the sticks (TX_LOOK, +y up), in the disc's reading (+y down): e yaw, b pitch */
    strength = Input_Axis2D(ICTX_TELESCOPE, TX_LOOK, &stickX, &stickY);
    if (strength) {
        e = Telescope_DiscStick(stickX, strength);
        b = -Telescope_DiscStick(stickY, strength);
    }
    if (e | b) {
        /* past 100 on an axis: a speed by how far beyond */
        if (e > 100) {
            e -= 100;
            if (yawOffset > -maxHorAngle)
                yawOffset += (s16)Time_ScaleStep(-(e / 10), yawRemainder);
        } else if (e < -100) {
            e += 100;
            if (yawOffset < maxHorAngle)
                yawOffset += (s16)Time_ScaleStep(-e / 10, yawRemainder);
        }
        if (b < -100) {
            b += 100;
            if (pitchOffset > -maxVertAngle)
                pitchOffset += (s16)Time_ScaleStep(b / 10, pitchRemainder);
        } else if (b > 100) {
            b -= 100;
            if (pitchOffset < maxVertAngle)
                pitchOffset += (s16)Time_ScaleStep(b / 10, pitchRemainder);
        }
    } else {
        /* the stick still: the movement keys and the d-pad (TX_STEP, +y up) at 10 a step, the disc's digital pad
         * speed; right over left, up over down */
        Input_Axis2D(ICTX_TELESCOPE, TX_STEP, &stepX, &stepY);
        if (stepX > 0) {
            if (yawOffset > -maxHorAngle)
                yawOffset += (s16)Time_ScaleStep(-10, yawRemainder);
        } else if (stepX < 0) {
            if (yawOffset < maxHorAngle)
                yawOffset += (s16)Time_ScaleStep(10, yawRemainder);
        }
        if (stepY < 0) {
            if (pitchOffset < maxVertAngle)
                pitchOffset += (s16)Time_ScaleStep(10, pitchRemainder);
        } else if (stepY > 0) {
            if (pitchOffset > -maxVertAngle)
                pitchOffset += (s16)Time_ScaleStep(-10, pitchRemainder);
        }
    }
    /* the mouse (TX_LOOK): a distance, added as it is in the stick's directions (right turns the yaw down, down the
     * pitch up), the fractions kept for the next frames, then held to the limits */
    Input_AxisDelta(ICTX_TELESCOPE, TX_LOOK, &mouseX, &mouseY);
    if (mouseX || mouseY) {
        s_mousePitch += mouseY * g_camMouseSensitivity * TELESCOPE_MOUSE_SCALE;
        s_mouseYaw -= mouseX * g_camMouseSensitivity * TELESCOPE_MOUSE_SCALE;
        yawOffset += (s16)s_mouseYaw;
        pitchOffset += (s16)s_mousePitch;
        s_mouseYaw -= (s16)s_mouseYaw;
        s_mousePitch -= (s16)s_mousePitch;
        if (yawOffset > maxHorAngle)
            yawOffset = maxHorAngle;
        else if (yawOffset < -maxHorAngle)
            yawOffset = -maxHorAngle;
        if (pitchOffset > maxVertAngle)
            pitchOffset = maxVertAngle;
        else if (pitchOffset < -maxVertAngle)
            pitchOffset = -maxVertAngle;
    }
    /* the orbit camera's own count of the mouse's motion, emptied: it would turn the camera by all of it afterwards */
    Platform_TakeMouseLook(&lookX, &lookY);
    /* Original word loads zero-extend these two base angles. */
    a.x = (u16)basePitch + pitchOffset;
    a.y = (u16)baseYaw + yawOffset;
    a.z = 0;
    Mat34s_FromEulerYXZ(&a, &d);
    Mat34s_TransformTransposedVec3i(&d, (Vec3i *)&c, &c);
    eye.x = c.x + pos.x;
    eye.y = c.y - 180 + pos.y;
    eye.z = c.z + pos.z;
    StartCamera((u16)basePitch + pitchOffset, (u16)baseYaw + yawOffset, baseRoll, &eye, focal, 0);
    if (Input_Pressed(ICTX_TELESCOPE, TS_EXIT)) {
        Camera_ReleaseScripted(this);
        state = TELESCOPE_IDLE;
        Telescope_ReleaseInput(this);
        if (wolfFrozen) {
            g_pWolf->HandleMessage(this, MSG_UNFREEZE, 0);
            wolfFrozen = 0;
        }
        SetVisible(1);
        return 1;
    }
    return 0;
}
sptr Telescope::HandleMessage(ScnObject *sender, u32 message, void *)
{
    Vec3s a;
    Vec4i b = {0, 0, camDistByMode[mode]};
    Vec3s c;
    Mat34s d;
    switch (message) {
        case MSG_USE:
            yawRemainder = pitchRemainder = 0;
            eye = pos;
            c = rot;
            a.x = initVertAngle;
            a.y = 0x800 - c.y + initHorAngle;
            a.z = 0;
            Mat34s_FromEulerYXZ(&a, &d);
            Mat34s_TransformTransposedVec3i(&d, (Vec3i *)&b, &b);
            SetVisible(0);
            yawOffset = initHorAngle;
            pitchOffset = initVertAngle;
            if (!mode)
                baseYaw = 0x800 - c.y;
            else {
                baseYaw = -c.y;
                pitchOffset = -initVertAngle;
            }
            basePitch = 0;
            baseRoll = 0;
            if (focalByMode[mode] < 0)
                focalByMode[mode] = 0x300;
            focal = focalByMode[mode];
            eye.x = b.x + pos.x;
            eye.y = b.y - 180 + pos.y;
            eye.z = b.z + pos.z;
            StartCamera(basePitch, baseYaw, baseRoll, &eye, focal, 0);
            wolfFrozen = g_pWolf->HandleMessage(this, MSG_FREEZE, 0);
            state = TELESCOPE_STARTING;
            if (!s_telescopeOwner) { /* looking owns the input until Ralph steps back; the press that got him here
                                      * is ignored until released */
                Input_PushContext(ICTX_TELESCOPE);
                s_telescopeOwner = this;
                s_mousePitch = s_mouseYaw = 0;
            }
            break;
        case MSG_QUERY_ACTION:
            if (sender->GetClassId() == CLASSID_WOLF) {
                if (reverseBox && Box_ContainsPoint(reverseBox, &g_pWolf->pos)) {
                    mode = TELESCOPE_REVERSE;
                    return CTX_TELESCOPE;
                }
                if (normalBox && Box_ContainsPoint(normalBox, &g_pWolf->pos)) {
                    mode = TELESCOPE_NORMAL;
                    return CTX_TELESCOPE;
                }
            }
            break;
        case MSG_FREEZE:
            wolfFrozen = 0;
            return 1;
    }
    return 0;
}
ScnObject *Telescope_Create(void *record)
{
    ScnLogic *object = new Telescope;
    object = (ScnLogic *)object->Init(record);
    return object;
}
