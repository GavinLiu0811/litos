#!/bin/bash


src_files=(
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}//main.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}//attitude_estimator.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}//app_pilink.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}//pilink_stream.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}//actuator.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}//baro.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}//calibrator.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}//controller.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}//flightmode_velctl.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}//flightmode_posctl.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/flightmode_takeoff.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/flightmode_altitude.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/flightmode_attitude.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/flightmode_manager.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/flightmode_stop.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/flightmode_auto.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/flightmode_land.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/gps.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/imu.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/mag.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/manual.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/monitor.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/param.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/position_estimator.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/system.c \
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
