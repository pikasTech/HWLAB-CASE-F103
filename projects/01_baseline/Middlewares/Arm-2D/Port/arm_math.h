#ifndef D601_ARM_2D_PORT_ARM_MATH_H
#define D601_ARM_2D_PORT_ARM_MATH_H

#include <stdint.h>
#include <limits.h>

typedef int8_t q7_t;
typedef int16_t q15_t;
typedef int32_t q31_t;
typedef int64_t q63_t;
typedef float float32_t;

#ifndef __STATIC_FORCEINLINE
#define __STATIC_FORCEINLINE static __inline
#endif

__STATIC_FORCEINLINE q31_t clip_q63_to_q31(q63_t value)
{
    if (value > (q63_t)INT32_MAX) {
        return (q31_t)INT32_MAX;
    }
    if (value < (q63_t)INT32_MIN) {
        return (q31_t)INT32_MIN;
    }
    return (q31_t)value;
}

#endif
