#pragma once
inline bool isfinite(float x){return __builtin_isfinite(x);}
inline float fabsf(float x){return __builtin_fabsf(x);}
inline double fabs(double x){return __builtin_fabs(x);}
inline double floor(double x){return __builtin_floor(x);}
inline float ceilf(float x){return __builtin_ceilf(x);}
inline float sqrtf(float x){return __builtin_sqrtf(x);}
inline float fmaxf(float a,float b){return a>b?a:b;}
inline float fminf(float a,float b){return a<b?a:b;}
float sinf(float);
float cosf(float);
float acosf(float);
