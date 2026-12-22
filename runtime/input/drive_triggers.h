// What a controller with force triggers (DualSense, Flydigi Apex 5) does in a race: the accelerator's resistance, the
// brake's, and a drift's shaking, from the game's buttons and the kart's state (kart_feel.c). Pure, no window system or
// DLL: input.c drive_triggers feeds it, renhdrum_host_win.c passes the result on.
//
// The game accelerates with A and brakes with B, which no trigger presses unless the player binds one. So each action is
// felt on the triggers bound to it, and one bound to none on a racing game's usual side: the brake left, the accelerator
// and the drift right. Where actions share a trigger the drift goes first, then the brake, then the accelerator.
#pragma once
#include <math.h>
#include <string.h>

enum { DRIVE_NONE, DRIVE_THROTTLE, DRIVE_BRAKE, DRIVE_DRIFT };   // what a trigger plays
enum { DRIVE_LEFT = 1, DRIVE_RIGHT = 2 };                        // bits of the *_on masks

typedef struct {
    int driving;                          // in a race, not paused, no menu over it
    int accel, brake, drift;              // the game's buttons, after the bindings
    int accel_on, brake_on, drift_on;     // the triggers bound to each (DRIVE_LEFT | DRIVE_RIGHT), 0: none
    float speed, steer;                   // 0..1 of the top speed; the left stick's x, -1..1
    int air;                              // falling or gliding: the wheels touch nothing
} DriveIn;
typedef struct { int what; float level; } DriveTrigger;   // DRIVE_*, 0..1
typedef struct { int drifting; DriveTrigger side[2]; } DriveState;   // zeroed at start; side 0 left, 1 right

static inline void drive_triggers_step(DriveState *s, const DriveIn *in) {
    if (!in->driving) {
        memset(s, 0, sizeof *s);
        return;
    }
    float speed = in->speed > 0 ? in->speed < 1 ? in->speed : 1 : 0;   // a NaN counts as 0
    // The drift button held straight charges a jump, and at a standstill does nothing: a drift starts with the stick
    // turned, and lasts, counter-steered too, until the button is let go or the kart nearly stops
    if (!in->drift || speed < 0.2f) s->drifting = 0;
    else if (speed > 0.35f && fabsf(in->steer) > 0.3f) s->drifting = 1;
    DriveTrigger want[2] = {{DRIVE_NONE, 0}, {DRIVE_NONE, 0}};
    const struct { int on, sides, what; float level; } act[] = {   // the later ones win a shared trigger
        {in->accel, in->accel_on ? in->accel_on : DRIVE_RIGHT, DRIVE_THROTTLE, 0.4f + 0.6f * speed},
        {in->brake, in->brake_on ? in->brake_on : DRIVE_LEFT, DRIVE_BRAKE, 0.5f + 0.5f * speed},
        {s->drifting && !in->air, in->drift_on ? in->drift_on : DRIVE_RIGHT, DRIVE_DRIFT, 0.5f + 0.5f * speed},
    };
    for (int a = 0; a < 3; a++)
        for (int k = 0; k < 2; k++)
            if (act[a].on && act[a].sides >> k & 1) want[k].what = act[a].what, want[k].level = act[a].level;
    // The level moves in steps: the speed's jitter would rewrite the trigger's effect again and again
    for (int k = 0; k < 2; k++)
        if (want[k].what != s->side[k].what || fabsf(want[k].level - s->side[k].level) > 0.1f) s->side[k] = want[k];
}
