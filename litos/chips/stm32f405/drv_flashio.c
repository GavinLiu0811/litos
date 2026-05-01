/**
 * @file    drv_flashio.c
 * @brief   STM32F405 内部 Flash 读写驱动，提供扇区擦除、按字/字节编程等功能
 * @author  Auto-generated
 * @date    2025-05-01
 *
 * ChangeLog:
 * - 初始版本
 */

#include "device.h"
#include "stm32f4xx.h"
#include "litos.h"

#ifndef VDD_VALUE
/** @brief 默认 VDD 电压值（mV），用于判断是否允许编程 */
#define VDD_VALUE 3300
#endif

/**
 * @brief Flash 扇区描述结构体
 */
struct flash_sector_s{
	uint32_t addr;  /**< 扇区起始地址 */
	uint32_t size;  /**< 扇区大小（字节） */
};

/** @brief Flash 扇区号掩码 */
#define SECTOR_MASK              ((uint32_t)0xFFFFFF07)

/** @brief RDP 键值 */
#define RDP_KEY                  ((uint16_t)0x00A5)

/** @brief Flash 解锁 KEY1 */
#define FLASH_KEY1               ((uint32_t)0x45670123)
/** @brief Flash 解锁 KEY2 */
#define FLASH_KEY2               ((uint32_t)0xCDEF89AB)
/** @brief Flash 选项字节解锁 KEY1 */
#define FLASH_OPT_KEY1           ((uint32_t)0x08192A3B)
/** @brief Flash 选项字节解锁 KEY2 */
#define FLASH_OPT_KEY2           ((uint32_t)0x4C5D6E7F)


/** @brief STM32F405 Flash 扇区地址映射表（Bank1 + Bank2） */
const static uint32_t flash_sector_addr_map[] =
{
    0x08000000,
    0x08004000,
    0x08008000,
    0x0800C000,
    0x08010000,
    0x08020000,
    0x08040000,
    0x08060000,
    0x08080000,
    0x080A0000,
    0x080C0000,
    0x080E0000,
    0x08100000,
    0x08104000,
    0x08108000,
    0x0810C000,
    0x08110000,
    0x08120000,
    0x08140000,
    0x08160000,
    0x08180000,
    0x081A0000,
    0x081C0000,
    0x081E0000,
    0x08200000,
};


#define FLASH_FLAG_EOP                 ((uint32_t)0x00000001)  /*!< FLASH 操作完成标志 */
#define FLASH_FLAG_OPERR               ((uint32_t)0x00000002)  /*!< FLASH 操作错误标志 */
#define FLASH_FLAG_WRPERR              ((uint32_t)0x00000010)  /*!< FLASH 写保护错误标志 */
#define FLASH_FLAG_PGAERR              ((uint32_t)0x00000020)  /*!< FLASH 编程对齐错误标志 */
#define FLASH_FLAG_PGPERR              ((uint32_t)0x00000040)  /*!< FLASH 编程并行错误标志 */
#define FLASH_FLAG_PGSERR              ((uint32_t)0x00000080)  /*!< FLASH 编程顺序错误标志 */
#define FLASH_FLAG_BSY                 ((uint32_t)0x00010000)  /*!< FLASH 忙标志 */
#define IS_FLASH_CLEAR_FLAG(FLAG) ((((FLAG) & (uint32_t)0xFFFFFF0C) == 0x00000000) && ((FLAG) != 0x00000000))

#define VoltageRange_1        ((uint8_t)0x00)  /*!< 器件工作范围：1.8V ~ 2.1V */
#define VoltageRange_2        ((uint8_t)0x01)  /*!< 器件工作范围：2.1V ~ 2.7V */
#define VoltageRange_3        ((uint8_t)0x02)  /*!< 器件工作范围：2.7V ~ 3.6V */
#define VoltageRange_4        ((uint8_t)0x03)  /*!< 器件工作范围：2.7V ~ 3.6V + 外部 Vpp */


#define FLASH_PSIZE_BYTE           ((uint32_t)0x00000000)  /*!< 编程宽度：8 位 */
#define FLASH_PSIZE_HALF_WORD      ((uint32_t)0x00000100)  /*!< 编程宽度：16 位 */
#define FLASH_PSIZE_WORD           ((uint32_t)0x00000200)  /*!< 编程宽度：32 位 */
#define FLASH_PSIZE_DOUBLE_WORD    ((uint32_t)0x00000300)  /*!< 编程宽度：64 位 */
#define CR_PSIZE_MASK              ((uint32_t)0xFFFFFCFF)  /*!< PSIZE 位域掩码 */


/**
 * @brief Flash 操作状态枚举
 */
typedef enum
{
  FLASH_BUSY = 1,            /**< Flash 忙 */
  FLASH_ERROR_PGS,           /**< 编程顺序错误 */
  FLASH_ERROR_PGP,           /**< 编程并行错误 */
  FLASH_ERROR_PGA,           /**< 编程对齐错误 */
  FLASH_ERROR_WRP,           /**< 写保护错误 */
  FLASH_ERROR_PROGRAM,       /**< 编程错误 */
  FLASH_ERROR_OPERATION,     /**< 操作错误 */
  FLASH_COMPLETE             /**< 操作完成 */
}FLASH_Status;


/**
 * @brief  解锁 Flash 控制器
 * @note   写入正确的 KEY 序列后才能操作 Flash CR 寄存器
 */
void FLASH_Unlock(void)
{
  if((FLASH->CR & FLASH_CR_LOCK) != RESET){
    FLASH->KEYR = FLASH_KEY1;
    FLASH->KEYR = FLASH_KEY2;
  }
}


/**
 * @brief  锁定 Flash 控制器
 */
void FLASH_Lock(void)
{
  FLASH->CR |= FLASH_CR_LOCK;
}

/**
 * @brief  获取 Flash 当前状态
 * @retval FLASH_COMPLETE   操作完成
 * @retval FLASH_BUSY       Flash 忙
 * @retval 其他错误状态
 */
FLASH_Status FLASH_GetStatus(void)
{
  FLASH_Status flashstatus = FLASH_COMPLETE;

  if((FLASH->SR & FLASH_FLAG_BSY) == FLASH_FLAG_BSY)
  {
    flashstatus = FLASH_BUSY;
  }
  else
  {
    if((FLASH->SR & FLASH_FLAG_WRPERR) != (uint32_t)0x00)
    {
      flashstatus = FLASH_ERROR_WRP;
    }
    else
    {
      if((FLASH->SR & (uint32_t)0xEF) != (uint32_t)0x00)
      {
        flashstatus = FLASH_ERROR_PROGRAM;
      }
      else
      {
        if((FLASH->SR & FLASH_FLAG_OPERR) != (uint32_t)0x00)
        {
          flashstatus = FLASH_ERROR_OPERATION;
        }
        else
        {
          flashstatus = FLASH_COMPLETE;
        }
      }
    }
  }
  /* 返回 Flash 状态 */
  return flashstatus;
}

/**
 * @brief  等待上一次 Flash 操作完成
 * @retval FLASH_COMPLETE  操作成功完成
 * @retval 其他错误状态
 * @note   内部轮询 BUSY 标志，每次等待 5ms
 */
FLASH_Status FLASH_WaitForLastOperation(void)
{
  __IO FLASH_Status status = FLASH_COMPLETE;

  /* 检查 Flash 状态 */
  status = FLASH_GetStatus();

  /* 等待 Flash 操作完成（轮询 BUSY 标志）
     即使操作失败，BUSY 标志也会被复位，错误标志会被置位 */
  while(status == FLASH_BUSY)
  {
    lt_msleep(5);
    status = FLASH_GetStatus();
  }
  /* 返回操作状态 */
  return status;
}


/**
 * @brief  根据地址获取对应的 Flash 扇区编号
 * @param[in] Address   Flash 地址
 * @return   扇区编号（0~23）
 */
uint32_t FLASH_GetSector(uint32_t Address)
{
    uint32_t sector = 24;

    for(sector = 0;sector < sizeof(flash_sector_addr_map) / 4 - 1;sector++){
        if(Address > flash_sector_addr_map[sector] && Address < flash_sector_addr_map[sector+1]){
            break;
        }
    }
    sector--;
    if(sector < 12){
        return sector;
    }else{
        return sector + 4;
    }
}


/**
 * @brief  擦除指定 Flash 扇区
 * @param[in] FLASH_Sector   要擦除的扇区编号
 * @param[in] VoltageRange   电压范围
 * @retval FLASH_COMPLETE  擦除成功
 * @retval 其他错误状态
 */
FLASH_Status FLASH_EraseSector(uint32_t FLASH_Sector, uint8_t VoltageRange)
{
  uint32_t tmp_psize = 0x0;
  FLASH_Status status = FLASH_COMPLETE;

  if(VoltageRange == VoltageRange_1)
  {
     tmp_psize = FLASH_PSIZE_BYTE;
  }
  else if(VoltageRange == VoltageRange_2)
  {
    tmp_psize = FLASH_PSIZE_HALF_WORD;
  }
  else if(VoltageRange == VoltageRange_3)
  {
    tmp_psize = FLASH_PSIZE_WORD;
  }
  else
  {
    tmp_psize = FLASH_PSIZE_DOUBLE_WORD;
  }
  /* 等待上一次操作完成 */
  status = FLASH_WaitForLastOperation();

  if(status == FLASH_COMPLETE)
  {
    /* 如果上一次操作完成，则继续执行擦除 */
    FLASH->CR &= CR_PSIZE_MASK;
    FLASH->CR |= tmp_psize;
    FLASH->CR &= SECTOR_MASK;
    FLASH->CR |= FLASH_CR_SER | (FLASH_Sector << 3);
    FLASH->CR |= FLASH_CR_STRT;

    /* 等待擦除操作完成 */
    status = FLASH_WaitForLastOperation();

    /* 擦除完成后，清除 SER 位 */
    FLASH->CR &= (~FLASH_CR_SER);
    FLASH->CR &= SECTOR_MASK;
  }
  /* 返回擦除状态 */
  return status;
}

/**
 * @brief  编程 Flash 一个字节
 * @param[in] Address   编程地址
 * @param[in] Data      要写入的数据
 * @retval FLASH_COMPLETE  编程成功
 * @retval 其他错误状态
 */
FLASH_Status FLASH_ProgramByte(uint32_t Address, uint8_t Data)
{
  FLASH_Status status = FLASH_COMPLETE;

  /* 等待上一次操作完成 */
  status = FLASH_WaitForLastOperation();

  if(status == FLASH_COMPLETE)
  {
    /* 如果上一次操作完成，则继续执行编程 */
    FLASH->CR &= CR_PSIZE_MASK;
    FLASH->CR |= FLASH_PSIZE_BYTE;
    FLASH->CR |= FLASH_CR_PG;

    *(__IO uint8_t*)Address = Data;

    /* 等待编程操作完成 */
    status = FLASH_WaitForLastOperation();

    /* 编程完成后，清除 PG 位 */
    FLASH->CR &= (~FLASH_CR_PG);
  }

  /* 返回编程状态 */
  return status;
}

/**
 * @brief  编程 Flash 一个字（32 位）
 * @param[in] Address   编程地址（需 4 字节对齐）
 * @param[in] Data      要写入的 32 位数据
 * @retval FLASH_COMPLETE  编程成功
 * @retval 其他错误状态
 */
FLASH_Status FLASH_ProgramWord(uint32_t Address, uint32_t Data)
{
  FLASH_Status status = FLASH_COMPLETE;

  /* 等待上一次操作完成 */
  status = FLASH_WaitForLastOperation();

  if(status == FLASH_COMPLETE)
  {
    /* 如果上一次操作完成，则继续执行编程 */
    FLASH->CR &= CR_PSIZE_MASK;
    FLASH->CR |= FLASH_PSIZE_WORD;
    FLASH->CR |= FLASH_CR_PG;

    *(__IO uint32_t*)Address = Data;

    /* 等待编程操作完成 */
    status = FLASH_WaitForLastOperation();

    /* 编程完成后，清除 PG 位 */
    FLASH->CR &= (~FLASH_CR_PG);
  }
  /* 返回编程状态 */
  return status;
}

/**
 * @brief  从 Flash 读取数据（按 32 位字读取）
 * @param[in]  dev     设备对象指针
 * @param[out] buffer  存放读取数据的缓冲区
 * @param[in]  buflen  要读取的字数
 * @param[in]  pos     读取偏移地址
 * @return    buflen   返回读取的字数
 */
static int32_t flash_read(struct lt_dev_s *dev, void *buffer, int32_t buflen,int32_t pos)
{

    int i;
	uint32_t addr;
    uint32_t *data;

    /* 启动时总有 PGPERR 和 PGSERR，原因不明，在这里清除 */
    FLASH->SR = 0xF0;

    data = (uint32_t *)buffer;
	struct flash_sector_s *sct = (struct flash_sector_s *)dev->priv_data;

	addr = sct->addr + pos;

	for(i = 0;i < buflen ;i++){
		*data = *((volatile uint32_t *)addr);
		data++;
		addr+=4;
	}
	return buflen;
}

/**
 * @brief  Flash 设备初始化
 * @param[in] dev  设备对象指针
 * @retval 0  成功
 */
static int32_t  flash_init (struct lt_dev_s *dev)
{
  FLASH_Lock();
	return 0;
}

/**
 * @brief  打开 Flash 设备
 * @param[in] dev   设备对象指针
 * @param[in] flag  打开标志
 * @retval 0  成功
 */
static int32_t flash_open(struct lt_dev_s *dev,uint16_t flag)
{
  FLASH_Lock();
	return 0;
}

/**
 * @brief  向 Flash 写入数据（先擦除扇区再编程）
 * @param[in] dev     设备对象指针
 * @param[in] buffer  待写入数据缓冲区
 * @param[in] buflen  要写入的字数
 * @param[in] pos     写入偏移地址
 * @retval buflen  写入成功
 * @retval -1      参数错误或电压不足
 * @note   写入前会先擦除整个扇区，电压低于 2.7V 时禁止写入
 */
static int32_t flash_write(struct lt_dev_s *dev, const void *buffer, int32_t buflen,int32_t pos)
{
	uint32_t sector_number;
	uint32_t *data = (uint32_t *)buffer;
	uint32_t  addr;

	int i;

    /* 启动时总有 PGPERR 和 PGSERR，原因不明，在这里清除 */
    FLASH->SR = 0xF0;

	struct flash_sector_s *sct = (struct flash_sector_s *)dev->priv_data;

	if(buflen > sct->size){
		return -1;
	}

	if(VDD_VALUE < 2700){
		return -1;
	}

	FLASH_Unlock();
	sector_number = FLASH_GetSector(sct->addr);
	FLASH_EraseSector(sector_number,VoltageRange_3);

	addr = sct->addr + pos;
	for(i = 0;i < buflen;i++){
		FLASH_ProgramWord(addr,*data);
		data++;
		addr+=4;
	}

	FLASH_Lock();

	return buflen;
}

/** @brief Sector 23 描述（0x080E0000, 128KB） */
struct flash_sector_s sector23 = {
	.addr = 0x080E0000,
	.size = 128 * 1024,
};

/** @brief Flash 设备实例 */
struct lt_dev_s flash_dev;

/**
 * @brief  注册 Flash 设备到 LiteOS 设备框架
 * @retval 0  注册成功
 * @retval 其他  注册失败
 */
int32_t flash_dev_register(void)
{
	flash_dev.open = flash_open;
	flash_dev.read = flash_read;
	flash_dev.write = flash_write;
	flash_dev.priv_data = &sector23;
	flash_dev.init  = flash_init;

	return lt_dev_register(&flash_dev,"flash",O_RDWR);

}
