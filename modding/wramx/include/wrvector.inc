/* ==========================================================================
 *  wrvector.inc -- vector helpers, like AMX Mod X's xs.inc. Vectors are
 *  Float:v[3] with y up.
 * ========================================================================== */
#if defined _wrvector_included
  #endinput
#endif
#define _wrvector_included

stock vec_set(Float:out[3], Float:x, Float:y, Float:z) { out[0] = x; out[1] = y; out[2] = z; }
stock vec_copy(const Float:a[3], Float:out[3]) { out[0] = a[0]; out[1] = a[1]; out[2] = a[2]; }
stock vec_add(const Float:a[3], const Float:b[3], Float:out[3]) { out[0] = a[0] + b[0]; out[1] = a[1] + b[1]; out[2] = a[2] + b[2]; }
stock vec_sub(const Float:a[3], const Float:b[3], Float:out[3]) { out[0] = a[0] - b[0]; out[1] = a[1] - b[1]; out[2] = a[2] - b[2]; }
stock vec_scale(const Float:a[3], Float:s, Float:out[3]) { out[0] = a[0] * s; out[1] = a[1] * s; out[2] = a[2] * s; }
/** out = a + b * s */
stock vec_mad(const Float:a[3], const Float:b[3], Float:s, Float:out[3]) { out[0] = a[0] + b[0] * s; out[1] = a[1] + b[1] * s; out[2] = a[2] + b[2] * s; }
stock Float:vec_dot(const Float:a[3], const Float:b[3]) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
stock vec_cross(const Float:a[3], const Float:b[3], Float:out[3])
{
    new Float:x = a[1] * b[2] - a[2] * b[1], Float:y = a[2] * b[0] - a[0] * b[2], Float:z = a[0] * b[1] - a[1] * b[0];
    out[0] = x; out[1] = y; out[2] = z;
}
stock Float:vec_length(const Float:a[3]) { return floatsqroot(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]); }
stock Float:vec_distance(const Float:a[3], const Float:b[3])
{
    new Float:d[3];
    vec_sub(a, b, d);
    return vec_length(d);
}
/** Makes a unit vector; returns false (and leaves out unchanged) for a zero vector. */
stock bool:vec_normalize(const Float:a[3], Float:out[3])
{
    new Float:l = vec_length(a);
    if (l < 0.000001) return false;
    vec_scale(a, 1.0 / l, out);
    return true;
}
/** Linear blend: t = 0 gives a, t = 1 gives b. */
stock vec_lerp(const Float:a[3], const Float:b[3], Float:t, Float:out[3])
{
    out[0] = a[0] + (b[0] - a[0]) * t; out[1] = a[1] + (b[1] - a[1]) * t; out[2] = a[2] + (b[2] - a[2]) * t;
}
/** Horizontal direction from a yaw angle in degrees (0 = +z). */
stock vec_from_yaw(Float:deg, Float:out[3])
{
    out[0] = floatsin(deg, degrees); out[1] = 0.0; out[2] = floatcos(deg, degrees);
}
