#!/bin/bash


src_files=(
    ${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/app_start.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/lsh_cmd.c \
    ${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/param.c \  
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/monitor.c \  
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/app_photo_taking.c \  
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/trigger.c \  
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/sensor.c \  
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/radar.c \  
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/app_pilink.c \  
	# libraries
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/libraries/events.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/libraries/param_manager.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/libraries/pilink/pilink.c 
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
