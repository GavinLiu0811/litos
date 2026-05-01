/**
 * @file oled.c
 * @brief SSD1306 OLED 显示驱动（SPI 模拟接口）
 *
 * 基于 STM32F4 平台，使用 GPIO 模拟 SPI 时序驱动 SSD1306 OLED 显示屏。
 * 通过 HAL 设备框架提供标准设备接口（init/open/write/ioctl）。
 * 支持 6x8 和 8x16 两种字体的字符显示。
 *
 * @note 使用软件 SPI（GPIO 位带操作），无需硬件 SPI 外设。
 *       显示分辨率：128x64 像素。
 *
 * @author 自动生成
 * @date    2025-01-01
 * @version 1.0
 *
 * ChangeLog:
 * - 2025-01-01: 初始版本
 */

#include "hal_device.h"
#include "hal_data_define.h"
#include "stm32f4xx.h"
#include "stm32f4xx_ll_gpio.h"
#include "stm32f4xx_ll_bus.h"
#include "string.h"
#include "font.h"

/* ======================== GPIO 引脚定义 ======================== */

/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_DC_PORT   GPIOB   /**< 数据/命令选择引脚端口  */
/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_DC_PIN    LL_GPIO_PIN_12  /**< 数据/命令选择引脚号 (PB12) */
/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_SCK_PORT  GPIOB   /**< SPI 时钟引脚端口 */
/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_SCK_PIN   LL_GPIO_PIN_13  /**< SPI 时钟引脚号 (PB13) */
/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_SDI_PORT  GPIOB   /**< SPI 数据引脚端口 */
/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_SDI_PIN   LL_GPIO_PIN_15  /**< SPI 数据引脚号 (PB15) */
/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_RST_PORT  GPIOB   /**< 复位引脚端口 */
/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_RST_PIN   LL_GPIO_PIN_14  /**< 复位引脚号 (PB14) */

/* ======================== GPIO 操作宏 ======================== */

/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_DC_SET    LL_GPIO_SetOutputPin(OLED_DC_PORT,OLED_DC_PIN)    /**< DC 置高(数据模式) */
/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_DC_CLR    LL_GPIO_ResetOutputPin(OLED_DC_PORT,OLED_DC_PIN)  /**< DC 置低(命令模式) */
/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_SCK_SET   LL_GPIO_SetOutputPin(OLED_SCK_PORT,OLED_SCK_PIN)  /**< SCK 置高 */
/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_SCK_CLR   LL_GPIO_ResetOutputPin(OLED_SCK_PORT,OLED_SCK_PIN)/**< SCK 置低 */
/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_SDI_SET   LL_GPIO_SetOutputPin(OLED_SDI_PORT,OLED_SDI_PIN)  /**< SDI 置高 */
/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_SDI_CLR   LL_GPIO_ResetOutputPin(OLED_SDI_PORT,OLED_SDI_PIN)/**< SDI 置低 */
/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_RST_SET   LL_GPIO_SetOutputPin(OLED_RST_PORT,OLED_RST_PIN)  /**< 复位置高 */
/* cppcheck-suppress misra-c2012-2.5 */
#define OLED_RST_CLR   LL_GPIO_ResetOutputPin(OLED_RST_PORT,OLED_RST_PIN)/**< 复位置低 */

#define OLED_CMD  0  /**< 命令模式标志 */
#define OLED_DATA 1  /**< 数据模式标志 */

/** @brief 默认字体大小（像素高度） */
#define OLED_FONT_SIZE 16

/** @brief 列地址范围定义 */
#define OLED_XLevelL		0x02
#define OLED_XLevelH		0x10
/** @brief OLED 亮度最大值 */
#define	OLED_Brightness	    0xFF
/** @brief OLED 显示宽度（像素） */
#define OLED_WIDTH 	        128
/** @brief OLED 显示高度（像素） */
#define OLED_HEIGHT 	    64

/**
 * @brief 毫秒级延时（粗略软件延时）
 *
 * 使用空循环实现粗略的毫秒级延时，不依赖硬件定时器。
 *
 * @param[in] ms 延时毫秒数
 */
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

/**
 * @brief 向 OLED 写入一个字节（SPI 模拟）
 *
 * 通过 GPIO 模拟 SPI 时序发送一个字节。
 * 根据 type 参数设置 DC 引脚状态，区分命令和数据。
 * 数据采用 MSB 优先逐位发送。
 *
 * @param[in] dat  待发送的数据字节
 * @param[in] type 发送类型：OLED_CMD=命令, OLED_DATA=数据
 */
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

/**
 * @brief 设置 OLED 显示位置（页坐标）
 *
 * SSD1306 的显示分为 8 页（每页 8 像素高），
 * 在写入数据前需要设置目标页和列地址。
 *
 * @param[in] x 列地址（0~127）
 * @param[in] y 页地址（0~7）
 */
static void oled_set_pos(uint8_t x, uint8_t y)
{
    oled_write_byte((uint8_t)(0xb0U + y),(uint8_t)OLED_CMD);
    oled_write_byte((uint8_t)(((x & 0xf0U) >> 4U) | 0x10U),(uint8_t)OLED_CMD);
    oled_write_byte((uint8_t)((x & 0x0fU) | 0x01U),(uint8_t)OLED_CMD);
}

/**
 * @brief 打开 OLED 显示
 *
 * 发出显示开启命令序列。
 */
static void oled_display_on(void)
{
    oled_write_byte(0X8DU,(uint8_t)OLED_CMD);
    oled_write_byte(0X14U,(uint8_t)OLED_CMD);
    oled_write_byte(0XAFU,(uint8_t)OLED_CMD);
}

/**
 * @brief 关闭 OLED 显示
 *
 * 发出显示关闭命令序列。
 */
static void oled_display_off(void)
{
    oled_write_byte(0X8DU,(uint8_t)OLED_CMD);
    oled_write_byte(0X10U,(uint8_t)OLED_CMD);
    oled_write_byte(0XAEU,(uint8_t)OLED_CMD);
}

/**
 * @brief 清除 OLED 屏幕
 *
 * 遍历所有 8 页，每页 128 列，全部写入 0x00。
 */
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

/**
 * @brief 在指定位置显示一个 ASCII 字符
 *
 * 根据 OLED_FONT_SIZE 选择 8x16 或 6x8 字体：
 * - 8x16：分上下两半写入 F8X16[] 字库
 * - 6x8：写入 F6x8[][] 字库
 *
 * @param[in] x   列地址（0~127）
 * @param[in] y   页地址（0~7）
 * @param[in] chr 待显示字符（ASCII 码）
 */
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

/**
 * @brief 初始化 OLED 控制 GPIO
 *
 * 配置 PB12~PB15 为推挽输出模式，使能 GPIOB 时钟。
 */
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

/**
 * @brief HAL 设备初始化接口
 *
 * 初始化 OLED GPIO，执行硬件复位，发送 SSD1306 初始化命令序列，
 * 清除屏幕并设置初始显示位置。
 *
 * @param[in] dev HAL 设备指针
 *
 * @return 0 始终返回成功
 */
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

/**
 * @brief HAL 设备打开接口
 *
 * 当前为占位实现。
 *
 * @param[in] dev   HAL 设备指针
 * @param[in] oflag 打开标志
 *
 * @return 0 始终返回成功
 */
static int oled_open(struct hal_dev_s *dev, uint16_t oflag)
{
    (void)dev;
    (void)oflag;

    return 0;
}

/**
 * @brief HAL 设备写入接口
 *
 * 当前为占位实现（显示数据通过 ioctl 传递）。
 *
 * @param[in] dev    HAL 设备指针
 * @param[in] buffer 数据缓冲区
 * @param[in] size   数据大小
 * @param[in] pos    写入位置
 *
 * @return 0 始终返回成功
 */
static int oled_write(struct hal_dev_s *dev, const void *buffer, int size,int pos)
{
    (void)dev;
    (void)buffer;
    (void)size;
    (void)pos;

    return 0;
}

/**
 * @brief HAL 设备 IO 控制接口
 *
 * 支持命令：
 * - IO_CMD_USR1：显示字符串，参数为 struct lcd_string_s 指针
 *
 * @param[in] dev  HAL 设备指针
 * @param[in] cmd  控制命令
 * @param[in] args 命令参数指针
 *
 * @return 0 始终返回成功
 */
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
struct hal_dev_s oled_dev;  /**< OLED HAL 设备实例 */

/* cppcheck-suppress misra-c2012-8.4 */
/**
 * @brief 注册 OLED 设备到 HAL 框架
 *
 * 创建 OLED 设备实例并注册到 HAL 设备管理器。
 * 设备名 "oled"，支持读写和 ioctl 操作。
 *
 * @return 0 始终返回成功
 */
int oled_register(void)
{
    oled_dev.init  = oled_init;
    oled_dev.open  = oled_open;
    oled_dev.write = oled_write;
    oled_dev.ioctl = oled_ioctl;

    (void)hal_dev_register(&oled_dev,"oled",HAL_O_RDWR | HAL_DEV_STANDALONE);
    return 0;
}
