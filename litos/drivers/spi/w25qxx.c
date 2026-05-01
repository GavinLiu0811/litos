/**
 * @file w25qxx.c
 * @brief W25QXX SPI Flash 存储器驱动
 * @author aozima (original RT-Thread), adapted for litos
 * @date 2011
 *
 * ChangeLog:
 * - 2011-12-16  aozima   the first version (RT-Thread)
 * - 2012-05-06  aozima   can page write
 * - 2012-08-23  aozima   add flash lock
 * - 2012-08-24  aozima   fixed write status register BUG
 *
 * 本驱动通过 SPI 接口与 Winbond W25QXX 系列 SPI Flash 通信，
 * 支持 4KB 扇区擦除、页编程、数据读取等操作。
 * 兼容 W25Q16/32/64/128 系列和 MX25L16。
 */

#include <stdint.h>
#include "w25qxx.h"
#include "lsh.h"
// cppcheck-suppress misra-c2012-2.5
#define FLASH_TRACE(format,...) \
    do { \
        lsh_printf(format, ##__VA_ARGS__); \
    } while (0)

/** @brief 页大小（字节） */
enum { PAGE_SIZE = 4096 };

/**
 * @brief JEDEC 制造商 ID（Winbond）
 */
enum { MF_ID = 0xEF };

/**
 * @defgroup W25QXX_DeviceID W25QXX Device IDs
 * @brief JEDEC 设备 ID（存储器类型和容量）
 * @{
 */
enum {
    MTC_W25Q16_BV_CL_CV = 0x4015, /**< W25Q16BV / W25Q16CL / W25Q16CV */
    MTC_W25Q16_DW       = 0x6015, /* W25Q16DW  */
    MTC_W25Q32_BV       = 0x4016, /* W25Q32BV */
    MTC_W25Q32_DW       = 0x6016, /* W25Q32DW */
    MTC_W25Q64_BV_CV    = 0x4017, /* W25Q64BV W25Q64CV */
    MTC_W25Q64_DW       = 0x4017, /* W25Q64DW */
    MTC_W25Q128_BV      = 0x4018, /* W25Q128BV */
    MTC_W25Q256_FV      = 0x0000, /**< W25Q256FV (未实现) */
};
/** @} */

/** @brief MX25L16 设备 ID */
enum { MX25L16 = 0x3015 };

/**
 * @defgroup W25QXX_Commands W25QXX SPI Commands
 * @brief SPI 命令列表
 * @{
 */
enum {
    CMD_WRSR       = 0x01, /**< Write Status Register（写状态寄存器） */
    CMD_PP         = 0x02, /* Page Program */
    CMD_READ       = 0x03, /* Read Data */
    CMD_WRDI       = 0x04, /* Write Disable */
    CMD_RDSR1      = 0x05, /* Read Status Register-1 */
    CMD_WREN       = 0x06, /* Write Enable */
    CMD_FAST_READ  = 0x0B, /* Fast Read */
    CMD_ERASE_4K   = 0x20, /* Sector Erase:4K */
    CMD_RDSR2      = 0x35, /* Read Status Register-2 */
    CMD_ERASE_32K  = 0x52, /* 32KB Block Erase */
    CMD_JEDEC_ID   = 0x9F, /* Read JEDEC ID */
    CMD_ERASE_full = 0xC7, /* Chip Erase */
    CMD_ERASE_64K  = 0xD8, /**< 64KB Block Erase（64KB 块擦除） */
};
/** @} */

/** @brief 哑字节 / 空字节 */
enum { DUMMY = 0xFF };

/* Forward declarations */
/**
 * @brief 读取 W25QXX 状态寄存器
 * @param[in] dev LT 设备指针
 * @return 状态寄存器值
 */
static uint8_t w25qxx_read_status(struct lt_dev_s *dev);
/**
 * @brief 等待 W25QXX 忙状态结束
 * @param[in] dev LT 设备指针
 */
static void w25qxx_wait_busy(struct lt_dev_s *dev);
/**
 * @brief 从 W25QXX 读取数据
 * @param[in]  dev    LT 设备指针
 * @param[out] buffer 数据缓冲区
 * @param[in]  size   读取大小（字节）
 * @param[in]  offset 读取偏移地址
 * @return 实际读取的字节数
 */
static uint32_t w25qxx_read(struct lt_dev_s *dev, uint8_t *buffer, uint32_t size, uint32_t offset);
/**
 * @brief 向 W25QXX 写入一页数据（含擦除）
 * @param[in] dev       LT 设备指针
 * @param[in] page_addr 页地址（字节地址，应为 4096 的倍数）
 * @param[in] buffer    写入数据缓冲区
 * @return PAGE_SIZE（4096 字节）
 */
static uint32_t w25qxx_page_write(struct lt_dev_s *dev, uint32_t page_addr, const uint8_t *buffer);
/**
 * @brief 初始化 Flash 片选 GPIO 引脚
 */
static void w25qxx_pin_init(void);

/**
 * @brief 获取 Flash 互斥锁
 * @param[in] flash_device Flash 设备指针
 * @return LT_OK 成功, 其他 超时
 */
static lt_status flash_lock(struct w25qxx_dev_s *flash_device)
{
    return lt_mutex_take(flash_device->lock, 10);
}

/**
 * @brief 释放 Flash 互斥锁
 * @param[in] flash_device Flash 设备指针
 */
static void flash_unlock(struct w25qxx_dev_s *flash_device)
{
    lt_mutex_release(flash_device->lock);
}

/**
 * @brief 读取 W25QXX 状态寄存器-1
 * @param[in] dev LT 设备指针
 * @return 状态寄存器值
 */
static uint8_t w25qxx_read_status(struct lt_dev_s *dev)
{
    uint8_t recv;
    uint8_t send;
    send = (uint8_t)CMD_RDSR1;
    (void)spi_write_then_read(dev, &send, 1U, &recv, 1U);
    return recv;
}

/**
 * @brief 等待 W25QXX 忙状态结束
 *
 * 轮询状态寄存器的 BUSY 位直到非忙。
 * @param[in] dev LT 设备指针
 */
static void w25qxx_wait_busy(struct lt_dev_s *dev)
{
    while ((w25qxx_read_status(dev) & 0x01U) != 0U)
    {
        /* spin */
    }
}

/**
 * @brief 从 W25QXX 读取数据
 * @param[in]  dev    LT 设备指针
 * @param[out] buffer 数据缓冲区
 * @param[in]  size   读取大小（字节）
 * @param[in]  offset 读取偏移地址
 * @return 实际读取的字节数
 */
static uint32_t w25qxx_read(struct lt_dev_s *dev, uint8_t *buffer, uint32_t size, uint32_t offset)
{
    uint8_t send_buffer[4];

    send_buffer[0] = (uint8_t)CMD_WRDI;
    (void)spi_write(dev, send_buffer, 1U);

    send_buffer[0] = (uint8_t)CMD_READ;
    send_buffer[1] = (uint8_t)(offset >> 16);
    send_buffer[2] = (uint8_t)(offset >> 8);
    send_buffer[3] = (uint8_t)(offset);

    (void)spi_write_then_read(dev, send_buffer, 4U, buffer, size);

    return size;
}

/**
 * @brief 向 W25QXX 写入一页数据（含扇区擦除和页编程）
 *
 * 先擦除 4KB 扇区，然后以 256 字节为单位写入数据。
 * @param[in] dev       LT 设备指针
 * @param[in] page_addr 页地址（字节地址，应为 4096 的倍数）
 * @param[in] buffer    写入数据缓冲区
 * @return PAGE_SIZE（4096 字节）
 */
static uint32_t w25qxx_page_write(struct lt_dev_s *dev, uint32_t page_addr, const uint8_t *buffer)
{
    uint32_t index;
    uint32_t addr = page_addr;
    uint8_t send_buffer[4];
    const uint8_t *buf = buffer;

    send_buffer[0] = (uint8_t)CMD_WREN;
    (void)spi_write(dev, send_buffer, 1U);

    send_buffer[0] = (uint8_t)CMD_ERASE_4K;
    send_buffer[1] = (uint8_t)(addr >> 16);
    send_buffer[2] = (uint8_t)(addr >> 8);
    send_buffer[3] = (uint8_t)(addr);
    (void)spi_write(dev, send_buffer, 4U);

    w25qxx_wait_busy(dev); /* wait erase done */

    const uint8_t *wr_buf = buf;
    for (index = 0; index < (PAGE_SIZE / 256U); index++)
    {
        send_buffer[0] = (uint8_t)CMD_WREN;
        (void)spi_write(dev, send_buffer, 1U);

        send_buffer[0] = (uint8_t)CMD_PP;
        send_buffer[1] = (uint8_t)(addr >> 16);
        send_buffer[2] = (uint8_t)(addr >> 8);
        send_buffer[3] = (uint8_t)(addr);

        (void)spi_write_then_write(dev, send_buffer, 4U, wr_buf, 256U);

        /* cppcheck-suppress misra-c2012-10.3 */
        wr_buf += 256U;
        addr += 256U;
        w25qxx_wait_busy(dev);
    }

    send_buffer[0] = (uint8_t)CMD_WRDI;
    (void)spi_write(dev, send_buffer, 1U);

    return PAGE_SIZE;
}

/**
 * @brief 初始化 Flash 片选 GPIO 引脚
 *
 * 配置 CS 引脚为推挽输出并拉高。
 */
static void w25qxx_pin_init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_AHB1PeriphClockCmd(FLASH_CS_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin = FLASH_CS_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;

    GPIO_Init(FLASH_CS_PORT, &GPIO_InitStructure);
    GPIO_SetBits(FLASH_CS_PORT, FLASH_CS_PIN);
}

/**
 * @brief 初始化 W25QXX Flash 设备
 *
 * 复位 SPI Flash、读取 JEDEC ID 校验制造商、
 * 根据设备 ID 识别 Flash 容量并创建互斥锁。
 * @param[in] dev LT 设备指针
 * @return 0 成功, -1 失败
 */
static int w25qxx_flash_init(struct lt_dev_s *dev)
{
    int ret = 0;
    // cppcheck-suppress misra-c2012-11.5
    struct lt_spi_dev_s *spi_dev = (struct lt_spi_dev_s *)dev;
    // cppcheck-suppress misra-c2012-11.5
    struct w25qxx_dev_s *flash = (struct w25qxx_dev_s *)spi_dev->user_data;

    w25qxx_pin_init();

    /* init flash */
    {
        uint8_t cmd;
        uint8_t id_recv[3];
        uint16_t memory_type_capacity;

        cmd = (uint8_t)0xFFU; /* reset SPI FLASH, cancel all cmd in processing. */
        (void)spi_write(dev, &cmd, 1U);

        cmd = (uint8_t)CMD_WRDI;
        (void)spi_write(dev, &cmd, 1U);

        /* read flash id */
        cmd = (uint8_t)CMD_JEDEC_ID;
        (void)spi_write_then_read(dev, &cmd, 1U, id_recv, 3U);

        if (id_recv[0] != MF_ID)
        {
            FLASH_TRACE("Manufacturers ID error!\r\n");
            FLASH_TRACE("JEDEC Read-ID Data : %02X %02X %02X\r\n", id_recv[0], id_recv[1], id_recv[2]);
            ret = -1;
        }
        else
        {
            flash->lock = lt_mutex_create();

            if (flash->lock == NULL)
            {
                FLASH_TRACE("Can not create mutex for flash!\r\n");
                ret = -1;
            }
            else
            {
                flash->geometry.bytes_per_sector = 4096;
                flash->geometry.block_size = 4096; /* block erase: 4k */

                /* get memory type and capacity */
                memory_type_capacity = (uint16_t)(((uint16_t)id_recv[1] << 8) | (uint16_t)id_recv[2]);

                if (memory_type_capacity == (uint16_t)MTC_W25Q128_BV)
                {
                    FLASH_TRACE("W25Q128BV detection\r\n");
                    flash->geometry.sector_count = 4096;
                }
                else if (memory_type_capacity == (uint16_t)MTC_W25Q64_BV_CV)
                {
                    FLASH_TRACE("W25Q64BV or W25Q64CV detection\r\n");
                    flash->geometry.sector_count = 2048;
                }
                else if (memory_type_capacity == (uint16_t)MTC_W25Q64_DW)
                {
                    FLASH_TRACE("W25Q64DW detection\r\n");
                    flash->geometry.sector_count = 2048;
                }
                else if (memory_type_capacity == (uint16_t)MTC_W25Q32_BV)
                {
                    FLASH_TRACE("W25Q32BV detection\r\n");
                    flash->geometry.sector_count = 1024;
                }
                else if (memory_type_capacity == (uint16_t)MTC_W25Q32_DW)
                {
                    FLASH_TRACE("W25Q32DW detection\r\n");
                    flash->geometry.sector_count = 1024;
                }
                else if (memory_type_capacity == (uint16_t)MTC_W25Q16_BV_CL_CV)
                {
                    FLASH_TRACE("W25Q16BV or W25Q16CL or W25Q16CV detection\r\n");
                    flash->geometry.sector_count = 512;
                }
                else if (memory_type_capacity == (uint16_t)MTC_W25Q16_DW)
                {
                    FLASH_TRACE("W25Q16DW detection\r\n");
                    flash->geometry.sector_count = 512;
                }
                else if (memory_type_capacity == (uint16_t)MX25L16)
                {
                    FLASH_TRACE("MX25L16 detection\r\n");
                    flash->geometry.sector_count = 512;
                }
                else
                {
                    FLASH_TRACE("Memory Capacity error!\r\n");
                    ret = -1;
                }
            }
        }
    }

    return ret;
}

/**
 * @brief 打开 W25QXX Flash 设备
 *
 * 写使能后清除状态寄存器，确保 Flash 可写。
 * @param[in] dev   LT 设备指针
 * @param[in] oflag 打开标志
 * @return 0 成功, -1 失败
 */
static int w25qxx_flash_open(struct lt_dev_s *dev, uint16_t oflag)
{
    int ret = 0;
    uint8_t send_buffer[3];

    // cppcheck-suppress misra-c2012-11.5
    struct lt_spi_dev_s *spi_dev = (struct lt_spi_dev_s *)dev;
    // cppcheck-suppress misra-c2012-11.5
    struct w25qxx_dev_s *flash = (struct w25qxx_dev_s *)spi_dev->user_data;

    (void)oflag;

    if (flash_lock(flash) == LT_OK)
    {
        send_buffer[0] = (uint8_t)CMD_WREN;
        (void)spi_write(dev, send_buffer, 1U);

        send_buffer[0] = (uint8_t)CMD_WRSR;
        send_buffer[1] = 0U;
        send_buffer[2] = 0U;
        (void)spi_write(dev, send_buffer, 3U);

        w25qxx_wait_busy(dev);

        flash_unlock(flash);
    }
    else
    {
        ret = -1;
    }

    return ret;
}

/**
 * @brief 关闭 W25QXX Flash 设备
 * @param[in] dev LT 设备指针
 * @return 0 成功
 */
static int w25qxx_flash_close(struct lt_dev_s *dev)
{
    (void)dev;
    return 0;
}

/**
 * @brief W25QXX Flash 设备 IO 控制
 *
 * 支持获取块设备几何信息（扇区大小、扇区数、块大小）。
 * @param[in] dev  LT 设备指针
 * @param[in] cmd  控制命令
 * @param[in] args 命令参数
 * @return 0 成功, -1 失败
 */
static int w25qxx_flash_control(struct lt_dev_s *dev, uint8_t cmd, void *args)
{
    int ret = 0;
    // cppcheck-suppress misra-c2012-11.5
    struct lt_spi_dev_s *spi_dev = (struct lt_spi_dev_s *)dev;
    // cppcheck-suppress misra-c2012-11.5
    struct w25qxx_dev_s *flash = (struct w25qxx_dev_s *)spi_dev->user_data;

    if (cmd == DEVICE_CTRL_BLK_GETGEOME)
    {
        struct lt_dev_block_geometry_s *geometry;

        // cppcheck-suppress misra-c2012-11.5
        geometry = (struct lt_dev_block_geometry_s *)args;
        if (geometry == NULL)
        {
            ret = -1;
        }
        else
        {
            geometry->bytes_per_sector = flash->geometry.bytes_per_sector;
            geometry->sector_count = flash->geometry.sector_count;
            geometry->block_size = flash->geometry.block_size;
        }
    }

    return ret;
}

/**
 * @brief 拉低片选信号，选中 W25QXX
 */
static void w25qxx_cs_take(void)
{
    GPIO_ResetBits(FLASH_CS_PORT, FLASH_CS_PIN);
}

/**
 * @brief 拉高片选信号，释放 W25QXX
 */
static void w25qxx_cs_release(void)
{
    GPIO_SetBits(FLASH_CS_PORT, FLASH_CS_PIN);
}

/**
 * @brief 从 W25QXX Flash 读取数据
 * @param[in]  dev    LT 设备指针
 * @param[out] buffer 数据缓冲区
 * @param[in]  size   扇区数量
 * @param[in]  pos    起始扇区号
 * @return size（成功）, -1（失败）
 */
static int w25qxx_flash_read(struct lt_dev_s *dev, void *buffer, int size, int pos)
{
    int ret = size;
    // cppcheck-suppress misra-c2012-11.5
    struct lt_spi_dev_s *spi_dev = (struct lt_spi_dev_s *)dev;
    // cppcheck-suppress misra-c2012-11.5
    struct w25qxx_dev_s *flash = (struct w25qxx_dev_s *)spi_dev->user_data;

    if (flash_lock(flash) == LT_OK)
    {
        // cppcheck-suppress misra-c2012-11.5
        (void)w25qxx_read(dev, (uint8_t *)buffer,
                           ((uint32_t)(size) * (uint32_t)((int)flash->geometry.bytes_per_sector)),
                           ((uint32_t)(pos) * (uint32_t)((int)flash->geometry.bytes_per_sector)));

        flash_unlock(flash);
    }
    else
    {
        ret = -1;
    }

    return ret;
}

/**
 * @brief 向 W25QXX Flash 写入数据
 * @param[in] dev    LT 设备指针
 * @param[in] buffer 写入数据缓冲区
 * @param[in] size   扇区数量
 * @param[in] pos    起始扇区号
 * @return size（成功）, -1（失败）
 */
static int w25qxx_flash_write(struct lt_dev_s *dev, const void *buffer, int size, int pos)
{
    int ret = size;
    int i = 0;
    int block = size;
    // cppcheck-suppress misra-c2012-11.5
    const uint8_t *ptr = (const uint8_t *)buffer;
    // cppcheck-suppress misra-c2012-11.5
    struct lt_spi_dev_s *spi_dev = (struct lt_spi_dev_s *)dev;
    // cppcheck-suppress misra-c2012-11.5
    struct w25qxx_dev_s *flash = (struct w25qxx_dev_s *)spi_dev->user_data;

    (void)spi_dev;

    if (flash_lock(flash) == LT_OK)
    {
        while (block > 0)
        {
            (void)w25qxx_page_write(dev,
                                    /* cppcheck-suppress misra-c2012-10.8 */
                                    ((uint32_t)((pos + i)) * (uint32_t)((int)flash->geometry.bytes_per_sector)),
                                    ptr);
            ptr += PAGE_SIZE;    /* cppcheck-suppress misra-c2012-18.4 */
            i++;
            block--;
        }

        flash_unlock(flash);
    }
    else
    {
        ret = -1;
    }

    return ret;
}

/* cppcheck-suppress misra-c2012-8.9 */
static struct lt_spi_dev_s  w25qxx_spi_dev;
/* cppcheck-suppress misra-c2012-8.9 */
static struct w25qxx_dev_s  w25qxx_data;

/**
 * @brief 初始化并注册 W25QXX SPI Flash 设备
 *
 * 配置 SPI 总线（端口 1, 速率 10MHz, SPI 模式 0），
 * 注册 Flash 到设备管理框架。
 * @return spi_device_register 的返回值
 */
/* cppcheck-suppress misra-c2012-8.7 */
int w25qxx_init(void)
{
    w25qxx_spi_dev.port       = 1;
    w25qxx_spi_dev.cfg.speed  = 10000000; /* 50MHz */
    w25qxx_spi_dev.cfg.mode   = (uint8_t)(LT_SPI_MODE_0 | LT_SPI_MSB);
    w25qxx_spi_dev.cfg.width  = 8;
    w25qxx_spi_dev.cs_take    = w25qxx_cs_take;
    w25qxx_spi_dev.cs_release = w25qxx_cs_release;

    /* register device */
    w25qxx_spi_dev.dev.type    = LT_Device_Class_Block;
    w25qxx_spi_dev.dev.init    = w25qxx_flash_init;
    w25qxx_spi_dev.dev.open    = w25qxx_flash_open;
    w25qxx_spi_dev.dev.close   = w25qxx_flash_close;
    w25qxx_spi_dev.dev.read    = w25qxx_flash_read;
    w25qxx_spi_dev.dev.write   = w25qxx_flash_write;
    w25qxx_spi_dev.dev.ioctl   = w25qxx_flash_control;

    w25qxx_spi_dev.user_data = &w25qxx_data;

    return spi_device_register(&w25qxx_spi_dev, "w25qxx-0",
                               DEVICE_FLAG_RDWR | DEVICE_FLAG_STANDALONE);
}
