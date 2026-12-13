#ifndef PHX_VEHICLE_AIM_H
#define PHX_VEHICLE_AIM_H
#include <math.h>

/* For in-game projectiles, find the time when the projectile and the moving
   target cover the same distance from the firing position. */
static float vehicle_intercept_time(const float origin[3], const float target[3],
                                    const float velocity[3], float speed)
{
    float distance2 = 0, radial = 0, margin = speed * speed;
    for (int i = 0; i < 3; i++) {
        float delta = target[i] - origin[i];
        distance2 += delta * delta;
        radial += delta * velocity[i];
        margin -= velocity[i] * velocity[i];
    }
    float disc = radial * radial + margin * distance2;
    if (disc < 0) return 0;
    float denom = sqrtf(disc) - radial;
    return denom > 0 ? distance2 / denom : 0;
}
#endif
