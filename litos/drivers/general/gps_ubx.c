/**
 * @file gps_ubx.c
 * @brief UBX 协议 GPS 模块驱动实现
 *
 * 本文件实现了基于 u-blox UBX 协议（二进制协议）的 GPS 接收器驱动。
 * 通过 HAL 设备框架提供初始化、配置、数据读取功能。
 *
 * 支持以下配置：
 * - 波特率设置为 115200
 * - NAV-PVT 消息输出（位置、速度、时间）
 * - 动态模型配置
 * - 10Hz 测量速率
 *
 * @author 自动生成
 * @date    2025-01-01
 * @version 1.0
 *
 * ChangeLog:
 * - 2025-01-01: 初始版本
 */

#include "hal_device.h"
#include "hal_sensor.h"
#include "ubx.h"

/**
 * @struct ubx_dev_data_s
 * @brief UBX 设备私有数据结构
 *
 * 每个 UBX GPS 设备实例持有的运行时数据。
 */
struct ubx_dev_data_s{
    ubx_decoder_t    ubx_decoder; /**< UBX 协议帧解码器状态 */
    int uart_fd;                  /**< UART 设备文件描述符 */
};

/**
 * @brief 配置 GPS 模块参数
 *
 * 依次发送以下配置命令到 GPS 模块：
 * 1. CFG-PRT：配置串口波特率为 115200
 * 2. CFG-MSG：使能 NAV-PVT 消息输出，速率 1
 * 3. CFG-NAV5：配置动态模型和定位模式
 * 4. CFG-RATE：设置测量速率 100ms（10Hz）
 *
 * @param[in] dev      HAL 设备指针
 * @param[in] buadrate 波特率（当前未使用，固定 115200）
 * @param[in] retry    重试次数（当前未使用）
 *
 * @return 1 始终返回成功
 */
static int ubx_config_gps(struct hal_dev_s *dev,uint32_t buadrate,uint8_t retry)
{
    uint8_t buffer[256];
    int msg_length;
    ubx_buf_t		t_buf;

    /* cppcheck-suppress misra-c2012-11.5 */
    struct ubx_dev_data_s *ubx_dev = (struct ubx_dev_data_s *)dev->priv_data;

    (void)buadrate;
    (void)retry;

    (void)memset(&t_buf.payload_tx_cfg_prt, 0, sizeof(t_buf.payload_tx_cfg_prt));
    t_buf.payload_tx_cfg_prt.portID		= UBX_TX_CFG_PRT_PORTID;
    t_buf.payload_tx_cfg_prt.mode		= UBX_TX_CFG_PRT_MODE;
    t_buf.payload_tx_cfg_prt.baudRate	= 115200;
    t_buf.payload_tx_cfg_prt.inProtoMask	= UBX_TX_CFG_PRT_INPROTOMASK;
    t_buf.payload_tx_cfg_prt.outProtoMask	= UBX_TX_CFG_PRT_OUTPROTOMASK;
    msg_length = ubx_pack_message(buffer,UBX_MSG_CFG_PRT, t_buf.raw, sizeof(t_buf.payload_tx_cfg_prt));
    (void)hal_dev_write(ubx_dev->uart_fd,buffer,msg_length,0);
    /* wait ack to continue */

    (void)memset(&t_buf.payload_tx_cfg_msg, 0, sizeof(t_buf.payload_tx_cfg_msg));
    t_buf.payload_tx_cfg_msg.msgClass = UBX_CLASS_NAV;
    t_buf.payload_tx_cfg_msg.msgID    = UBX_ID_NAV_PVT;
    t_buf.payload_tx_cfg_msg.rate     = 1;
    msg_length = ubx_pack_message(buffer,UBX_MSG_CFG_MSG, t_buf.raw, sizeof(t_buf.payload_tx_cfg_msg));
    (void)hal_dev_write(ubx_dev->uart_fd,buffer,msg_length,0);
    /* wait ack to continue */

    (void)memset(&t_buf.payload_tx_cfg_nav5, 0, sizeof(t_buf.payload_tx_cfg_nav5));
    t_buf.payload_tx_cfg_nav5.mask		= UBX_TX_CFG_NAV5_MASK;
    t_buf.payload_tx_cfg_nav5.dynModel	= UBX_TX_CFG_NAV5_DYNMODEL;
    t_buf.payload_tx_cfg_nav5.fixMode	= UBX_TX_CFG_NAV5_FIXMODE;
    msg_length = ubx_pack_message(buffer,UBX_MSG_CFG_NAV5, t_buf.raw, sizeof(t_buf.payload_tx_cfg_nav5));
    (void)hal_dev_write(ubx_dev->uart_fd,buffer,msg_length,0);
    /* wait ack to continue */

    (void)memset(&t_buf.payload_tx_cfg_rate, 0, sizeof(t_buf.payload_tx_cfg_rate));
    t_buf.payload_tx_cfg_rate.measRate       = 100;    /* 100ms for 10Hz */
    t_buf.payload_tx_cfg_rate.navRate        = UBX_TX_CFG_RATE_NAVRATE;
    t_buf.payload_tx_cfg_rate.timeRef        = UBX_TX_CFG_RATE_TIMEREF;
    /* wait ack to continue */
    msg_length = ubx_pack_message(buffer,UBX_MSG_CFG_RATE, t_buf.raw, sizeof(t_buf.payload_tx_cfg_rate));
    (void)hal_dev_write(ubx_dev->uart_fd,buffer,msg_length,0);

    return 1;
}

/**
 * @brief 初始化 UBX GPS 设备
 *
 * 打开 UART 设备并初始化 UBX 协议解码器。
 *
 * @param[in] dev HAL 设备指针
 *
 * @retval 0  初始化成功
 * @retval -1 初始化失败（设备数据为空或 UART 打开失败）
 */
static int ubx_init(struct hal_dev_s *dev)
{
    int result = -1;
    /* cppcheck-suppress misra-c2012-11.5 */
    struct ubx_dev_data_s *ubx_dev = (struct ubx_dev_data_s *)dev->priv_data;

    if(ubx_dev != NULL){
        ubx_dev->uart_fd = hal_dev_open("ttyS3", HAL_O_RDWR);

        if(ubx_dev->uart_fd >= 0){
            ubx_decoder_init(&ubx_dev->ubx_decoder);
            result = 0;
        }
    }

    return result;
}

/**
 * @brief 打开 UBX GPS 设备
 *
 * 当前为占位实现，实际打开操作在 init 中完成。
 *
 * @param[in] dev   HAL 设备指针
 * @param[in] oflag 打开标志
 *
 * @return 0 始终返回成功
 */
static int ubx_open(struct hal_dev_s *dev, uint16_t oflag)
{
    (void)dev;
    (void)oflag;

    return 0;
}

/**
 * @brief 从 GPS 模块读取位置数据
 *
 * 从 UART 读取原始数据，通过 UBX 解码器解析。
 * 当完成一个完整的 NAV-PVT 帧解码后，将数据复制到输出缓冲区。
 *
 * @param[in]  dev    HAL 设备指针
 * @param[out] buffer 输出缓冲区，需为 struct gps_info_s 大小
 * @param[in]  size   缓冲区大小
 * @param[in]  pos    读取位置（当前未使用）
 *
 * @retval 1  成功解码一帧 GPS 数据
 * @retval -1 读取失败或缓冲区不足
 */
static int ubx_read(struct hal_dev_s *dev, void *buffer, int size,int pos)
{
    int count = 0;
    char buf[256];
    int flag = 0;
    int ret = -1;
    int i;
    /* cppcheck-suppress misra-c2012-11.5 */
    struct ubx_dev_data_s *ubx_dev = (struct ubx_dev_data_s *)dev->priv_data;
    /* cppcheck-suppress misra-c2012-11.5 */
    struct gps_info_s *report = (struct gps_info_s *)buffer;

    (void)pos;

    if((size >= (int)sizeof(struct gps_info_s)) && (ubx_dev != NULL)){

        count = (int)hal_dev_read(ubx_dev->uart_fd,buf,256,0);

        if(count > 0){
            for(i = 0 ;i < count;i++){
                flag =  ubx_parse_char(&ubx_dev->ubx_decoder,buf[i]);
                if(flag == 1){
                    ubx_copy(&ubx_dev->ubx_decoder,report);
                    ret = 1;
                }
            }
        }
    }
    return ret;
}

/**
 * @brief 注册 UBX GPS 设备到 HAL 框架
 *
 * 创建设备实例并注册到 HAL 设备管理器中。
 * 设备名 "gps-ubx"，支持读写操作。
 *
 * @return 0 始终返回成功
 */
int ubx_register(void)
{
    static struct ubx_dev_data_s t_ubx_dev_data;
    static struct hal_dev_s t_ubx_dev;
    struct hal_dev_s *ubx_dev = &t_ubx_dev;

    ubx_dev->init  = ubx_init;
    ubx_dev->read  = ubx_read;
    ubx_dev->write = NULL;
    ubx_dev->priv_data = &t_ubx_dev_data;

    (void)hal_dev_register(ubx_dev,"gps-ubx",HAL_O_RDWR | HAL_DEV_STANDALONE);
    return 0;
}
