#include "hal_device.h"
#include "hal_data_define.h"
#include "stm32f4xx.h"
#include "stm32f4xx_ll_gpio.h"
#include "stm32f4xx_ll_bus.h"
#include "string.h"
#include "font.h"

/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_DC_PORT   GPIOB
/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_DC_PIN    LL_GPIO_PIN_12
/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_SCK_PORT  GPIOB
/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_SCK_PIN   LL_GPIO_PIN_13
/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_SDI_PORT  GPIOB
/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_SDI_PIN   LL_GPIO_PIN_15
/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_RST_PORT  GPIOB
/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_RST_PIN   LL_GPIO_PIN_14

/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_DC_SET    LL_GPIO_SetOutputPin(OLED_DC_PORT,OLED_DC_PIN)
/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_DC_CLR    LL_GPIO_ResetOutputPin(OLED_DC_PORT,OLED_DC_PIN)
/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_SCK_SET   LL_GPIO_SetOutputPin(OLED_SCK_PORT,OLED_SCK_PIN)
/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_SCK_CLR   LL_GPIO_ResetOutputPin(OLED_SCK_PORT,OLED_SCK_PIN)
/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_SDI_SET   LL_GPIO_SetOutputPin(OLED_SDI_PORT,OLED_SDI_PIN)
/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_SDI_CLR   LL_GPIO_ResetOutputPin(OLED_SDI_PORT,OLED_SDI_PIN)
/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_RST_SET   LL_GPIO_SetOutputPin(OLED_RST_PORT,OLED_RST_PIN)
/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_RST_CLR   LL_GPIO_ResetOutputPin(OLED_RST_PORT,OLED_RST_PIN)

#define OLED_CMD  0
#define OLED_DATA 1

#define OLED_FONT_SIZE 16
#define OLED_XLevelL		0x02
#define OLED_XLevelH		0x10
#define	OLED_Brightness	0xFF
#define OLED_WIDTH 	        128
#define OLED_HEIGHT 	    64

static void oled_delay_ms(unsigned int ms)
{
    volatile unsigned int a;
    unsigned int delay = ms;
    while(delay != 0U)
    {
        a=1800U;
        while(a != 0U){
            a--;
        }
        delay--;
    }
}

static void oled_write_byte(uint8_t dat,uint8_t type)
{
    uint8_t i;
    uint8_t data = dat;
    if(type != 0U){
      OLED_DC_SET;
    }else{
      OLED_DC_CLR;
    }

    for(i=0U;i<8U;i++){
        OLED_SCK_CLR;
        if((data & 0x80U) != 0U){
           OLED_SDI_SET;
        }else{
           OLED_SDI_CLR;
        }
        OLED_SCK_SET;
        data = (uint8_t)(data << 1U);
    }
    OLED_DC_SET;
}

static void oled_set_pos(uint8_t x, uint8_t y)
{
    oled_write_byte((uint8_t)(0xb0U + y),(uint8_t)OLED_CMD);
    oled_write_byte((uint8_t)(((x & 0xf0U) >> 4U) | 0x10U),(uint8_t)OLED_CMD);
    oled_write_byte((uint8_t)((x & 0x0fU) | 0x01U),(uint8_t)OLED_CMD);
}

static void oled_display_on(void)
{
    oled_write_byte(0X8DU,(uint8_t)OLED_CMD);
    oled_write_byte(0X14U,(uint8_t)OLED_CMD);
    oled_write_byte(0XAFU,(uint8_t)OLED_CMD);
}

static void oled_display_off(void)
{
    oled_write_byte(0X8DU,(uint8_t)OLED_CMD);
    oled_write_byte(0X10U,(uint8_t)OLED_CMD);
    oled_write_byte(0XAEU,(uint8_t)OLED_CMD);
}

static void oled_clear(void)
{
    uint8_t i,n;
    for(i=0U;i<8U;i++)
    {
        oled_write_byte((uint8_t)(0xb0U + i),(uint8_t)OLED_CMD);
        oled_write_byte(0x00U,(uint8_t)OLED_CMD);
        oled_write_byte(0x10U,(uint8_t)OLED_CMD);
        for(n=0U;n<128U;n++){
            oled_write_byte(0U,(uint8_t)OLED_DATA);
        }
    }
}

static void oled_show_char(uint8_t x,uint8_t y,uint8_t chr)
{
    uint8_t c = (uint8_t)((uint32_t)chr - 0x20U);
    uint8_t i=0U;
    uint8_t pos_x = x;
    uint8_t pos_y = y;
    if(pos_x > (uint8_t)127U){
        pos_x = 0U;
        pos_y = (uint8_t)(pos_y + 2U);
    }
    if(OLED_FONT_SIZE == 16){
        oled_set_pos(pos_x,pos_y);
        for(i=0U;i<8U;i++){
            oled_write_byte(F8X16[(uint32_t)c * 16U + i],(uint8_t)OLED_DATA);
        }
        oled_set_pos(pos_x,(uint8_t)(pos_y + 1U));
        for(i=0U;i<8U;i++){
            oled_write_byte(F8X16[(uint32_t)c * 16U + i + 8U],(uint8_t)OLED_DATA);
        }
    }else{
        oled_set_pos(pos_x,(uint8_t)(pos_y + 1U));
        for(i=0U;i<6U;i++){
            oled_write_byte(F6x8[c][i],(uint8_t)OLED_DATA);
        }
    }
}

static void oled_gpio_init(void)
{
    LL_GPIO_InitTypeDef GPIO_InitStruct = {0U};

    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOB);

    GPIO_InitStruct.Pin = (uint32_t)(LL_GPIO_PIN_12 | LL_GPIO_PIN_13 | LL_GPIO_PIN_14 | LL_GPIO_PIN_15);
    GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
    GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
    LL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

static int oled_init(struct hal_dev_s *dev)
{
    (void)dev;

    oled_gpio_init();
    OLED_RST_SET;
    oled_delay_ms(100U);
    OLED_RST_CLR;
    oled_delay_ms(100U);
    OLED_RST_SET;

    oled_write_byte(0xAEU,(uint8_t)OLED_CMD);
    oled_write_byte(0x00U,(uint8_t)OLED_CMD);
    oled_write_byte(0x10U,(uint8_t)OLED_CMD);
    oled_write_byte(0x40U,(uint8_t)OLED_CMD);
    oled_write_byte(0x81U,(uint8_t)OLED_CMD);
    oled_write_byte(0xCFU,(uint8_t)OLED_CMD);
    oled_write_byte(0xA1U,(uint8_t)OLED_CMD);
    oled_write_byte(0xC8U,(uint8_t)OLED_CMD);
    oled_write_byte(0xA6U,(uint8_t)OLED_CMD);
    oled_write_byte(0xA8U,(uint8_t)OLED_CMD);
    oled_write_byte(0x3FU,(uint8_t)OLED_CMD);
    oled_write_byte(0xD3U,(uint8_t)OLED_CMD);
    oled_write_byte(0x00U,(uint8_t)OLED_CMD);
    oled_write_byte(0xD5U,(uint8_t)OLED_CMD);
    oled_write_byte(0x80U,(uint8_t)OLED_CMD);
    oled_write_byte(0xD9U,(uint8_t)OLED_CMD);
    oled_write_byte(0xF1U,(uint8_t)OLED_CMD);
    oled_write_byte(0xDAU,(uint8_t)OLED_CMD);
    oled_write_byte(0x12U,(uint8_t)OLED_CMD);
    oled_write_byte(0xDBU,(uint8_t)OLED_CMD);
    oled_write_byte(0x40U,(uint8_t)OLED_CMD);
    oled_write_byte(0x20U,(uint8_t)OLED_CMD);
    oled_write_byte(0x02U,(uint8_t)OLED_CMD);
    oled_write_byte(0x8DU,(uint8_t)OLED_CMD);
    oled_write_byte(0x14U,(uint8_t)OLED_CMD);
    oled_write_byte(0xA4U,(uint8_t)OLED_CMD);
    oled_write_byte(0xA6U,(uint8_t)OLED_CMD);
    oled_write_byte(0xAFU,(uint8_t)OLED_CMD);
    oled_write_byte(0xAFU,(uint8_t)OLED_CMD);
    oled_clear();
    oled_set_pos(0U,0U);

    return 0;
}

static int oled_open(struct hal_dev_s *dev, uint16_t oflag)
{
    (void)dev;
    (void)oflag;

    return 0;
}

static int oled_write(struct hal_dev_s *dev, const void *buffer, int size,int pos)
{
    (void)dev;
    (void)buffer;
    (void)size;
    (void)pos;

    return 0;
}

static int oled_ioctl(struct hal_dev_s *dev, uint8_t cmd, void *args)
{
    int i;
    struct lcd_string_s *str;
    int pos_x,pos_y;
    int str_len;

    (void)dev;

    if(cmd == (uint8_t)IO_CMD_USR1){
        /* cppcheck-suppress misra-c2012-11.5 */
        str = (struct lcd_string_s *)args;
        str_len = (int)strlen(str->str);
        pos_x = str->x;
        pos_y = str->y;
        for(i = 0;i < str_len;i++){
            oled_show_char((uint8_t)pos_x,(uint8_t)pos_y,(uint8_t)str->str[i]);
            pos_x += 8;
            if(pos_x > (OLED_WIDTH - 8)){
                break;
            }
        }
    }
    return 0;
}

/* cppcheck-suppress misra-c2012-8.4 */
struct hal_dev_s oled_dev;

/* cppcheck-suppress misra-c2012-8.4 */
int oled_register(void)
{
    oled_dev.init  = oled_init;
    oled_dev.open  = oled_open;
    oled_dev.write = oled_write;
    oled_dev.ioctl = oled_ioctl;

    (void)hal_dev_register(&oled_dev,"oled",HAL_O_RDWR | HAL_DEV_STANDALONE);
    return 0;
}
