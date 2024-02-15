#!/bin/bash

export LITOS_INCLUDES="\
 -I${LITOS_PROJECT_DIR}/litos/drivers/i2c\
 -I${LITOS_PROJECT_DIR}/litos/drivers/spi\
 -I${LITOS_PROJECT_DIR}/litos/drivers/general\
 -I${LITOS_PROJECT_DIR}/litos/drivers\
 -I${LITOS_PROJECT_DIR}/litos/kernel\
 -I${LITOS_PROJECT_DIR}/litos/kernel/freertos/include\
 -I${LITOS_PROJECT_DIR}/litos/kernel/freertos/portable/GCC/ARM_CM4F\
 -I${LITOS_PROJECT_DIR}/litos/shell"