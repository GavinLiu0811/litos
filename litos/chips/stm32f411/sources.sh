#!/bin/bash


src_files=(
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/stlib/CMSIS/Device/ST/STM32F4xx/Source/Templates/system_stm32f4xx.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/stlib/src/stm32f4xx_ll_adc.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/stlib/src/stm32f4xx_ll_pwr.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/stlib/src/stm32f4xx_ll_gpio.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/stlib/src/stm32f4xx_ll_rcc.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/stlib/src/stm32f4xx_ll_spi.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/stlib/src/stm32f4xx_ll_utils.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/stlib/src/stm32f4xx_ll_i2c.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/stlib/src/stm32f4xx_ll_rng.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/stlib/src/stm32f4xx_ll_tim.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/stlib/src/stm32f4xx_ll_dma.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/stlib/src/stm32f4xx_ll_lptim.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/stlib/src/stm32f4xx_ll_usart.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/drv_i2c.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/drv_gpio.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/drv_serial.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/drv_spi.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/drv_flashio.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/drv_rgb_led.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/drv_actuator_pwm.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/drv_encoder.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/drv_motor_pwm.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/hrtimer.c \
    ${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/boards/${LITOS_BOARD}/board.c \
	${LITOS_PROJECT_DIR}/litos/chips/${LITOS_CHIP}/stlib/CMSIS/Device/ST/STM32F4xx/Source/Templates/gcc/startup_stm32f405xx.s
#
	${LITOS_PROJECT_DIR}/litos/drivers/spi/icm40607.c \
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