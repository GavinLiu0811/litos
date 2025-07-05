#include "device_types.h"
#include "litos.h"

void led_thread(void *argv)
{
    int led = lt_dev_open("gpio",O_RDWR);
    struct gpio_info_s led1_info = {.port = GPIO_PORT_E, .pin = 2, .status = 0, .mode = GPIO_MODE_OUTPUT};
    struct gpio_info_s led2_info = {.port = GPIO_PORT_E, .pin = 3, .status = 1, .mode = GPIO_MODE_OUTPUT};
    struct gpio_info_s led3_info = {.port = GPIO_PORT_E, .pin = 4, .status = 1, .mode = GPIO_MODE_OUTPUT};
    
    if(led > -1){
        lt_dev_ioctl(led,LT_DEVICE_CTRL_CONFIG,&led1_info);
        lt_dev_ioctl(led,LT_DEVICE_CTRL_CONFIG,&led2_info);
        lt_dev_ioctl(led,LT_DEVICE_CTRL_CONFIG,&led3_info);
    }

    while(1){
        led1_info.status = !led1_info.status;
        lt_dev_write(led,&led1_info,sizeof(struct gpio_info_s),0);
        led2_info.status = !led2_info.status;
        lt_dev_write(led,&led2_info,sizeof(struct gpio_info_s),0);
        led3_info.status = !led3_info.status;
        lt_dev_write(led,&led3_info,sizeof(struct gpio_info_s),0);
         
        lt_msleep(2000);
    }
}

void led_start(void)
{
    lt_thread_create(led_thread,(char *)"led",512,NULL,20);
}