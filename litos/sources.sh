#!/bin/zsh


src_files=(
# kernels
 ${LITOS_PROJECT_DIR}/litos/kernel/ipc.c \
 ${LITOS_PROJECT_DIR}/litos/kernel/irq.c \
 ${LITOS_PROJECT_DIR}/litos/kernel/mm.c \
 ${LITOS_PROJECT_DIR}/litos/kernel/stimer.c \
 ${LITOS_PROJECT_DIR}/litos/kernel/thread.c \
 ${LITOS_PROJECT_DIR}/litos/kernel/uorb.c \
 ${LITOS_PROJECT_DIR}/litos/kernel/syscall.c \
 ${LITOS_PROJECT_DIR}/litos/kernel/vfs.c \
 ${LITOS_PROJECT_DIR}/litos/kernel/freertos/croutine.c \
 ${LITOS_PROJECT_DIR}/litos/kernel/freertos/event_groups.c \
 ${LITOS_PROJECT_DIR}/litos/kernel/freertos/list.c \
 ${LITOS_PROJECT_DIR}/litos/kernel/freertos/queue.c \
 ${LITOS_PROJECT_DIR}/litos/kernel/freertos/stream_buffer.c \
 ${LITOS_PROJECT_DIR}/litos/kernel/freertos/tasks.c \
 ${LITOS_PROJECT_DIR}/litos/kernel/freertos/timers.c \
 ${LITOS_PROJECT_DIR}/litos/kernel/freertos/portable/GCC/ARM_CM4F/port.c \
 ${LITOS_PROJECT_DIR}/litos/kernel/freertos/portable/MemMang/heap_4.c \

#shell
 ${LITOS_PROJECT_DIR}/litos/shell/kserver.c \
 ${LITOS_PROJECT_DIR}/litos/shell/lib_dtoa_data.c \
 ${LITOS_PROJECT_DIR}/litos/shell/lib_dtoa_engine.c \
 ${LITOS_PROJECT_DIR}/litos/shell/lsh.c \

#drivers
 ${LITOS_PROJECT_DIR}/litos/drivers/devfs.c \
 ${LITOS_PROJECT_DIR}/litos/drivers/device.c \
 ${LITOS_PROJECT_DIR}/litos/drivers/ringbuffer.c \
 ${LITOS_PROJECT_DIR}/litos/drivers/serial.c \
 ${LITOS_PROJECT_DIR}/litos/drivers/spi.c \
 ${LITOS_PROJECT_DIR}/litos/drivers/i2c.c \
 ${LITOS_PROJECT_DIR}/litos/drivers/spi/ICM42688.c \
#  ${LITOS_PROJECT_DIR}/litos/drivers/spi/ICM40607.c \
#  ${LITOS_PROJECT_DIR}/litos/drivers/spi/spl06.c \
#  ${LITOS_PROJECT_DIR}/litos/drivers/i2c/qmc5883.c \
#  ${LITOS_PROJECT_DIR}/litos/drivers/general/ptty.c \

#main
 ${LITOS_PROJECT_DIR}/litos/main.c \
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

