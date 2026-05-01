/**
 * @file    chip.h
 * @brief   STM32H743VGT6 芯片型号配置文件
 * @author  LitOS Team
 * @date    2024
 *
 * @details 根据编译器类型自动包含对应的 CMSIS 头文件。
 *          支持 ARMCC (CC_ARM / ARMCC_VERSION >= 6010050) 和 GCC 编译器。
 */

#ifndef _CHIP_H_
#define _CHIP_H_

#if   defined ( __CC_ARM )
  #include "cmsis_armcc.h"
#elif defined (__ARMCC_VERSION) && (__ARMCC_VERSION >= 6010050)
  #include "cmsis_armclang.h"
#elif defined ( __GNUC__ )
  #include "cmsis_gcc.h"
#endif

#endif /* _CHIP_H_ */
