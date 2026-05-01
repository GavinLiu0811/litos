/**
 * @file main.c
 * @brief LiteOS 系统主入口
 *
 * 系统启动入口，完成以下初始化流程：
 * 1. CPU 和硬件初始化（cpu_initialize）
 * 2. 创建系统初始化线程（init_thread）
 * 3. 启动 LiteOS 内核调度（lt_os_start）
 *
 * init_thread 在调度启动后执行：
 * - 虚拟文件系统 (VFS) 初始化
 * - 设备文件系统挂载
 * - 板级外设初始化
 * - 高精度定时器初始化
 * - uORB 消息总线初始化
 * - 启动 Shell 主线程
 * - 调用应用启动函数
 *
 * @author 自动生成
 * @date    2025-01-01
 * @version 1.0
 *
 * ChangeLog:
 * - 2025-01-01: 初始版本
 */

#include "litos.h"
#include "uorb.h"
#include "lsh_cmd.h"
#include "vfs.h"
#include "devfs.h"
#include "hrtimer.h"
#include "board.h"

/* 外部函数声明 */
void cpu_initialize(void);    /**< CPU 及内核外设初始化 */
void board_initialize(void);  /**< 板级外设初始化 */
void app_start(void);         /**< 用户应用启动入口 */

/**
 * @brief 系统初始化线程
 *
 * 在内核调度启动后执行，完成系统服务的初始化：
 * 1. 挂载 VFS 和设备文件系统
 * 2. 初始化板级外设
 * 3. 初始化高精度定时器和 uORB 消息总线
 * 4. 启动 Shell 交互线程
 * 5. 调用用户应用启动函数
 *
 * @param[in] param 线程参数（未使用）
 */
void init_thread(void *param)
{
    vfs_init();
    vfs_mount("/dev", &g_devfs, NULL);

    board_initialize();
    hrtimer_init();
    orb_init();
    
	lt_thread_create( lt_lsh_main, (const char *) "lsh", 1024, NULL, 15);

	lt_sleep(1);

	app_start();
    
	while(1){
		lt_sleep(100);
	}
}

/**
 * @brief 系统主入口
 *
 * 系统复位后的第一个 C 函数入口。
 * 执行 CPU 初始化后创建初始化线程，启动内核调度器。
 *
 * @return 正常运行时不会返回
 */
int main( void ) 
{
    cpu_initialize();

    lt_thread_create( init_thread, (const char *) "init", 512, NULL, 31);

    lt_os_start(); 

    for( ;; );  /* 不应执行到这里 */
}
