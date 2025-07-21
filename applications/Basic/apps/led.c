#include "device_types.h"
#include "litos.h"

void led_thread(void *argv)
{
    int led = lt_dev_open("gpio",O_RDWR);
    struct gpio_info_s led1_info = {.port = GPIO_PORT_E, .pin = 15, .status = 0, .mode = LT_GPIO_MODE_OUTPUT};
    struct gpio_info_s led2_info = {.port = GPIO_PORT_E, .pin = 13, .status = 1, .mode = LT_GPIO_MODE_OUTPUT};
    struct gpio_info_s led3_info = {.port = GPIO_PORT_E, .pin = 14, .status = 1, .mode = LT_GPIO_MODE_OUTPUT};
    
    if(led > -1){
        lt_dev_ioctl(led,LT_DEVICE_CTRL_CONFIG,&led1_info);
        lt_dev_ioctl(led,LT_DEVICE_CTRL_CONFIG,&led2_info);
        lt_dev_ioctl(led,LT_DEVICE_CTRL_CONFIG,&led3_info);
    }

    int ttyS4 = lt_dev_open("ttyS4", O_RDWR);

    unsigned char buf[32];

    while(1){
        led1_info.status = 0;
        lt_dev_write(led,&led1_info,sizeof(struct gpio_info_s),0);
        led2_info.status = 0;
        lt_dev_write(led,&led2_info,sizeof(struct gpio_info_s),0);
        led3_info.status = 0;
        lt_dev_write(led,&led3_info,sizeof(struct gpio_info_s),0);
         
        lt_msleep(200);

        led1_info.status = 1;
        lt_dev_write(led,&led1_info,sizeof(struct gpio_info_s),0);
        led2_info.status = 1;
        lt_dev_write(led,&led2_info,sizeof(struct gpio_info_s),0);
        led3_info.status = 1;
        lt_dev_write(led,&led3_info,sizeof(struct gpio_info_s),0);
         
        lt_msleep(200);

        lt_dev_write(ttyS4, "hello\r\n", 7, 0);

        int len = lt_dev_read(ttyS4, buf, 32, 0);
        if(len > 0){
            lt_dev_write(ttyS4, buf, len, 0);
        }
    }
}

void led_start(void)
{
    lt_thread_create(led_thread,(char *)"led",512,NULL,20);
}