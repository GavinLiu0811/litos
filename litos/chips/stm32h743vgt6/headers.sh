#!/bin/bash

export CHIP_INCLUDES="\
 -I${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/stlib/CMSIS/Device/ST/STM32H7xx/Include\
 -I${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/stlib/CMSIS/Core/Include\
 -I${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/stlib/CMSIS/Core_A/Include\
 -I${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/stlib/Inc\
 -I${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/boards/${LITOS_BOARD}\
 -I${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/os_port\
 -I${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}"

export CHIP_DEFINES="-DSTM32H7\
 -DHSE_VALUE=8000000\
 -DHSE_STARTUP_TIMEOUT=100\
 -DEXTERNAL_CLOCK_VALUE=8000000\
 -DHSI_VALUE=64000000\
 -DLSI_VALUE=32000\
 -DVDD_VALUE=3300\
 -DPREFETCH_ENABLE=1\
 -DINSTRUCTION_CACHE_ENABLE=1\
 -DDATA_CACHE_ENABLE=1\
 -DSTM32H743xx\
 -DUSE_FULL_LL_DRIVER"

CPU="-mcpu=cortex-m7"
# fpu
FPU="-mfpu=fpv5-d16"
# float-abi
FLOAT="-mfloat-abi=hard"
# mcu
export CHIP_CPU_FLAG="${CPU} ${FPU} ${FLOAT} -mthumb"
export OCD_CHIP_ID="stm32h7x" 