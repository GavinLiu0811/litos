#ifndef _BOARD_H_
#define _BOARD_H_

#define  PILINK_BOARD_ID   0x02

#define  PILINK_DEVICE    "/dev/ttyS6"
#define  PILINK2_DEVICE   "/dev/ttyS1"
#define  SBUS_DEVICE      "/dev/ttyS5"
#define  SHELL_DEVICE     "/dev/ttyP1"
#define  GPS_DEVICE       "/dev/ttyS4"

#ifdef __cplusplus
extern "C" {
#endif

#define BOARD_PIN_SHTTER_PORT    GPIO_PORT_A
#define BOARD_PIN_SHTTER_PIN     11

#define BOARD_PIN_FOCUS_PORT     GPIO_PORT_A
#define BOARD_PIN_FOCUS_PIN      12

#define BOARD_PIN_FLASH1_PORT    GPIO_PORT_C
#define BOARD_PIN_FLASH1_PIN     12

#define BOARD_PIN_FLASH2_PORT    GPIO_PORT_C
#define BOARD_PIN_FLASH2_PIN     13

#define BOARD_PIN_FLASH3_PORT    GPIO_PORT_B
#define BOARD_PIN_FLASH3_PIN     7

#define BOARD_PIN_FLASH4_PORT    GPIO_PORT_B
#define BOARD_PIN_FLASH4_PIN     5

#define BOARD_PIN_FLASH5_PORT    GPIO_PORT_B
#define BOARD_PIN_FLASH5_PIN     6

#define BOARD_PIN_FANEN_PORT     GPIO_PORT_A
#define BOARD_PIN_FANEN_PIN      8

#define BOARD_PIN_DCSW1_PORT     GPIO_PORT_C
#define BOARD_PIN_DCSW1_PIN      0

#define BOARD_PIN_DCSW2_PORT     GPIO_PORT_C
#define BOARD_PIN_DCSW2_PIN      1

#define BOARD_PIN_ACSW1_PORT     GPIO_PORT_C
#define BOARD_PIN_ACSW1_PIN      2

#define BOARD_PIN_CAMEN_PORT     GPIO_PORT_B
#define BOARD_PIN_CAMEN_PIN      0

#define BOARD_PIN_12VEN_PORT     GPIO_PORT_C
#define BOARD_PIN_12VEN_PIN      3

#define BOARD_PIN_5VEN_PORT      GPIO_PORT_B
#define BOARD_PIN_5VEN_PIN       1


void board_reboot(void);


#ifdef __cplusplus
}
#endif

#endif
