#!/bin/bash

src_files=(
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/attitude_estimator.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/app_pilink.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/pilink_stream.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/actuator.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/baro.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/calibrator.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/controller.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/flightmode_velctl.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/flightmode_posctl.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/flightmode_takeoff.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/flightmode_altitude.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/flightmode_attitude.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/flightmode_manager.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/flightmode_stop.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/flightmode_auto.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/flightmode_land.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/gps.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/imu.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/mag.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/manual.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/monitor.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/param.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/position_estimator.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/system.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/apps/start.c \

	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/lsh_cmd.c \

	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/libraries/glahrs.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/libraries/derivativelimiter.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/libraries/events.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/libraries/geo.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/libraries/inav.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/libraries/lpfilter.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/libraries/mc_att_control.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/libraries/mc_pos_control.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/libraries/param_manager.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/libraries/pid.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/libraries/pilink/pilink.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/libraries/quaternion.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/libraries/rotation.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/libraries/sphere_fit.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/libraries/ubx.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/libraries/vector.c \
	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/libraries/land_detector.c

	${LITOS_PROJECT_DIR}/applications/${LITOS_APP}/lsh_cmd.c \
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
