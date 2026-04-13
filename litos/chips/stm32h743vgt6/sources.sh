#!/bin/bash

src_files=(
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/boards/${LITOS_BOARD}/board.c
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/os_port/port.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/stlib/CMSIS/Device/ST/STM32H7xx/Source/Templates/system_stm32h7xx.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/stlib/CMSIS/Device/ST/STM32H7xx/Source/Templates/gcc/startup_stm32h743xx.s \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/stlib/Src/stm32h7xx_ll_tim.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/stlib/Src/stm32h7xx_ll_gpio.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/stlib/Src/stm32h7xx_ll_usart.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/stlib/Src/stm32h7xx_ll_rcc.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/stlib/Src/stm32h7xx_ll_utils.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/stlib/Src/stm32h7xx_ll_spi.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/drv_gpio.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/drv_serial.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/drv_spi.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/hrtimer.c \
)

set -e

for cfile in ${src_files[*]}
do
    if [ "${cfile##*.}"x = "c"x ];then
        filename=${cfile##*/}
        echo "CC ${filename}.c -o ${filename}.o"
        ${CC} -c ${cfile} -o ${LITOS_PROJECT_DIR}/build/${filename}.o ${LITOS_INCLUDES} ${CHIP_INCLUDES} ${APP_INCLUDES} ${CFLAGS}
    fi

    if [ "${cfile##*.}"x = "s"x ];then
        filename=${cfile##*/}
        echo "CC ${filename}.s -o ${filename}.o"
        ${CC} -c ${cfile} -o ${LITOS_PROJECT_DIR}/build/${filename}.o ${LITOS_INCLUDES} ${CHIP_INCLUDES} ${APP_INCLUDES} ${ASFLAGS}
    fi
done
