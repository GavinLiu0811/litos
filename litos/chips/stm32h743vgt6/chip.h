#ifndef _CHIP_H_
#define _CHIP_H_

#if   defined ( __CC_ARM )
  #include "cmsis_armcc.h"
#elif defined (__ARMCC_VERSION) && (__ARMCC_VERSION >= 6010050)
  #include "cmsis_armclang.h"
#elif defined ( __GNUC__ )
  #include "cmsis_gcc.h"
#endif

#endif