#!/bin/bash

rm ${LITOS_PROJECT_DIR}/openocd.cfg
touch ${LITOS_PROJECT_DIR}/openocd.cfg
echo "set _HEXFILE ${LITOS_PROJECT_DIR}/build/${LITOS_APP}.hex" >> ${LITOS_PROJECT_DIR}/openocd.cfg
echo "source [find interface/cmsis-dap.cfg]" >> ${LITOS_PROJECT_DIR}/openocd.cfg
echo "source [find target/stm32h7x.cfg]" >> ${LITOS_PROJECT_DIR}/openocd.cfg
echo "adapter speed 500"  >> ${LITOS_PROJECT_DIR}/openocd.cfg

openocd -f ./openocd.cfg -c 'init' -c 'reset halt' -c 'program $_HEXFILE' -c 'reset' -c 'exit'