#include "calibrator.h"
#include "string.h"
#include "vector.h"
#include "board.h"
#include "param.h"
#include "lsh.h"
#include "imu.h"
#include "mag.h"
#include "uorb.h"
#include "events.h"
#include "sphere_fit.h"
#include "app_pilink.h"

#define MAG_SAMPLES_NUM  2000
#define ACC_SAMPLES_NUM  100
#define GYRO_SAMPLES_NUM 100

struct calibrator_data_s{
    orb_id_t imu_id;
    orb_id_t mag_id;
    
    struct calibrate_status_s calib_status;
    
    float  param_acc_calib_status;
    int    acc_samples_counter;
    struct vector3f_s acc_samples;
    struct vector3f_s accel_offset;

    int    gyro_samples_counter;
    struct vector3f_s gyro_samples;
    struct vector3f_s gyro_offset;

    int      mag_samples_counter;
    uint64_t mag_update_timestamp;
    
    struct vector3f_s mag_value_max;
    struct vector3f_s mag_value_min;
    struct vector3f_s mag_offset;
    struct vector3f_s mag_radius;
};


static void acc_calib_start(struct calibrator_data_s *calibrator)
{
    calibrator->calib_status.acc = CALIB_STATUS_START;
}

static int acc_calib_apply(struct calibrator_data_s *calibrator,struct vector3f_s acc)
{
    int result;

    calibrator->acc_samples = vector3f_add(calibrator->acc_samples,acc);
    
    calibrator->calib_status.acc_progress = calibrator->acc_samples_counter * 100 / ACC_SAMPLES_NUM;

    lsh_printf("\racc calibration progress: %d %%", calibrator->calib_status.acc_progress);

    if(calibrator->acc_samples_counter >= ACC_SAMPLES_NUM){
        calibrator->accel_offset = vector3f_scale(calibrator->acc_samples,1.0f / (float)calibrator->acc_samples_counter);
        calibrator->accel_offset.data[2] += 9.79f;

        lsh_printf("\r\nacc offset:%3.3f,%3.3f,%3.3f\r\n",
            calibrator->accel_offset.data[0],calibrator->accel_offset.data[1],calibrator->accel_offset.data[2]);
        
        result = 1;
    }else{
        calibrator->acc_samples_counter++;
        result = 0;
    }

    return result;
}



static void acc_calib_param_save(struct calibrator_data_s *calibrator)
{
    (void)param_set(ACC_CALIB_STATUS_NAME,1.0f);  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8
    (void)param_set(ACC_OFFSET_X_NAME,calibrator->accel_offset.data[0]);  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8
    (void)param_set(ACC_OFFSET_Y_NAME,calibrator->accel_offset.data[1]);  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8
    (void)param_set(ACC_OFFSET_Z_NAME,calibrator->accel_offset.data[2]);  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8

    (void)param_set(ACC_CALIB_STATUS_NAME,(float)calibrator->calib_status.acc);  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8
    (void)param_save();
}

static void acc_calib_update(struct calibrator_data_s *calibrator)
{
    struct imu_data_s imu;
    
    switch(calibrator->calib_status.acc){
        case CALIB_STATUS_START:
            calibrator->acc_samples_counter = 0;     
            calibrator->acc_samples = vector3f_init(0,0,0);
            // cppcheck-suppress misra-c2012-17.3
            (void)event_send("ACC CAL START",0);  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8
            
            lsh_printf("acc calibration started\r\n");
            calibrator->calib_status.acc = CALIB_STATUS_DOING;
            break;
        case CALIB_STATUS_DOING:
            // cppcheck-suppress misra-c2012-17.3
            if(orb_copy(calibrator->imu_id,&imu,sizeof(imu),0) > 0){
                if(acc_calib_apply(calibrator,imu.acc) == 1){
                    // cppcheck-suppress misra-c2012-17.3
                    (void)event_send("ACC CAL DONE",0);  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8
                    lt_msleep(100);
                    lsh_printf("acc calibration done\r\n");
                    calibrator->calib_status.acc = CALIB_STATUS_CALIBED;
                    acc_calib_param_save(calibrator);
                }
            }
            break;
        default:
            break;
   } 
}


/******* gyro calibration ********/

static int gyro_calib_apply(struct calibrator_data_s *calibrator,struct vector3f_s gyro)
{
    int result;
    float gyro_length = vector3f_length(gyro);
    
    if(gyro_length > 0.1f){
        calibrator->gyro_samples_counter = 0;
        calibrator->gyro_samples = vector3f_init(0,0,0);
        result = 0;
    }else{
        calibrator->calib_status.gyro_progress = calibrator->gyro_samples_counter * 100 / GYRO_SAMPLES_NUM;

        lsh_printf("\rgyro calibration progress: %d %%", calibrator->calib_status.gyro_progress);
        
        calibrator->gyro_samples = vector3f_add(calibrator->gyro_samples,gyro);

        if(calibrator->gyro_samples_counter >= GYRO_SAMPLES_NUM){    
            
            calibrator->gyro_offset = vector3f_scale(calibrator->gyro_samples,1.f / (float)GYRO_SAMPLES_NUM);

            float gyro_off_length = vector3f_length(calibrator->gyro_offset);

            if(gyro_off_length > 0.5f){
                lsh_printf("[WARNING]gyro offset is to large!\r\n");
                lsh_printf("offset:%5.3f,%5.3f,%5.3f , length: %f\r\n",
                calibrator->gyro_offset.data[0],calibrator->gyro_offset.data[1],calibrator->gyro_offset.data[2],gyro_off_length);
            }else{
                lsh_printf("gyro offset:%3.3f,%3.3f,%3.3f\r\n",
                calibrator->gyro_offset.data[0],calibrator->gyro_offset.data[1],calibrator->gyro_offset.data[2]);
            }
        
            result = 1;
        }else{
            calibrator->gyro_samples_counter++;
            result = 0;
        }
    }

    return result;
}

static void gyro_calib_param_save(struct calibrator_data_s *calibrator)
{
    (void)param_set(GYRO_CALIB_STATUS_NAME,1.0f);  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8
    (void)param_set(GYRO_OFFSET_X_NAME,calibrator->gyro_offset.data[0]);  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8
    (void)param_set(GYRO_OFFSET_Y_NAME,calibrator->gyro_offset.data[1]);  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8
    (void)param_set(GYRO_OFFSET_Z_NAME,calibrator->gyro_offset.data[2]);  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8

    (void)param_set(GYRO_CALIB_STATUS_NAME,(float)calibrator->calib_status.gyro);  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8
    (void)param_save();
}

static void gyro_calib_update(struct calibrator_data_s *calibrator)
{
    struct imu_data_s imu;
    switch(calibrator->calib_status.gyro){
        case CALIB_STATUS_START:
            calibrator->gyro_samples_counter = 0;     
            calibrator->gyro_samples = vector3f_init(0,0,0);
            lsh_printf("gyro calibration started\r\n");
            calibrator->calib_status.gyro = CALIB_STATUS_DOING;
            break;
        case CALIB_STATUS_DOING:
            // cppcheck-suppress misra-c2012-17.3
            if(orb_copy(calibrator->imu_id,&imu,sizeof(imu),0) > 0){
                if(gyro_calib_apply(calibrator,imu.gyro) == 1){
                    calibrator->calib_status.gyro = CALIB_STATUS_CALIBED;
                    gyro_calib_param_save(calibrator);
                }
            }
            break;
        default:
            break;
   } 
}



/******* mag calibration ********/


static int mag_calib_apply(struct calibrator_data_s *calibrator,struct vector3f_s mag,struct vector3f_s gyro)
{
    int i;
    int result;

    calibrator->calib_status.mag_progress = calibrator->mag_samples_counter * 100 / MAG_SAMPLES_NUM;
    lsh_printf("\rmag calibration progress: %d %%", calibrator->calib_status.mag_progress);
    
    // cppcheck-suppress misra-c2012-17.3
    if(vector3f_length(gyro) < 0.3f){
        result = 0;
    }else if(calibrator->mag_samples_counter >= MAG_SAMPLES_NUM){
        
        calibrator->mag_offset = vector3f_add(calibrator->mag_value_max,calibrator->mag_value_min);
        calibrator->mag_offset = vector3f_scale(calibrator->mag_offset,0.5f);
        
        calibrator->mag_radius = vector3f_minus(calibrator->mag_value_max,calibrator->mag_value_min);
        calibrator->mag_radius = vector3f_scale(calibrator->mag_radius,0.5f);

        lsh_printf("[MCAL] magnetmeter calibration end ...\r\n");
        lsh_printf("[MCAL] new offset:%-8.3f,  %-8.3f,  %-8.3f\r\n",
            calibrator->mag_offset.data[0],calibrator->mag_offset.data[1],calibrator->mag_offset.data[2]);
        
        lsh_printf("[MCAL] new radius:%-8.3f,  %-8.3f,  %-8.3f\r\n",
            calibrator->mag_radius.data[0],calibrator->mag_radius.data[1],calibrator->mag_radius.data[2]);
        lsh_printf("please hold the plane on level ...\r\n");
        result = 1;
    }else{
        for(i = 0;i < 3;i++){
            if(mag.data[i] > calibrator->mag_value_max.data[i]){
                if((mag.data[i] - calibrator->mag_value_max.data[i]) < 2000.f){
                    calibrator->mag_value_max.data[i] = (mag.data[i] * 0.5f) + (calibrator->mag_value_max.data[i] * 0.5f);
                }
            }
            
            if(mag.data[i] < calibrator->mag_value_min.data[i]){
                if((calibrator->mag_value_max.data[i] - mag.data[i]) < 2000.f){
                    calibrator->mag_value_min.data[i] = (mag.data[i] * 0.5f) + (calibrator->mag_value_min.data[i] * 0.5f);
                }
            }
            
        }
        
        calibrator->mag_samples_counter++;
        
        result = 0;
    }

    return result;
}



static void mag_calib_param_save(struct calibrator_data_s *calibrator)
{

    (void)param_set(MAG_OFFSET_X_NAME,calibrator->mag_offset.data[0]);  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8
    (void)param_set(MAG_OFFSET_Y_NAME,calibrator->mag_offset.data[1]);  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8
    (void)param_set(MAG_OFFSET_Z_NAME,calibrator->mag_offset.data[2]);  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8
    (void)param_set(MAG_RADIUS_NAME,calibrator->mag_radius.data[0]);  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8
    (void)param_set(MAG_CALIB_STATUS_NAME,(float)calibrator->calib_status.mag);  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8

    (void)param_save();
}

static void mag_calib_update(struct calibrator_data_s *calibrator)
{
    int ret;
    struct mag_data_s  mag;
    struct imu_data_s  imu;
    
    switch(calibrator->calib_status.mag){
        case CALIB_STATUS_START:
            calibrator->mag_samples_counter = 0; 

            calibrator->mag_value_max = vector3f_init(-2000.f,-2000.f,-2000.f);
            calibrator->mag_value_min = vector3f_init(2000.f,2000.f,2000.f);
            
            lsh_printf("mag calibration started, rotate the drone please! \r\n");
            // cppcheck-suppress misra-c2012-17.3
            (void)event_send("MAG CAL START",0);  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8
            calibrator->calib_status.mag = CALIB_STATUS_DOING;
            break;
        case CALIB_STATUS_DOING:
            // cppcheck-suppress misra-c2012-17.3
            if((orb_copy(calibrator->imu_id,&imu,sizeof(imu),0) > 0) && (orb_copy(calibrator->mag_id,&mag,sizeof(mag),100) > 0)){
                ret = mag_calib_apply(calibrator,mag.raw,imu.gyro);
                if(ret == 1){
                    calibrator->calib_status.mag = CALIB_STATUS_CALIBED;

                    mag_calib_param_save(calibrator);
                    // cppcheck-suppress misra-c2012-17.3
                    (void)event_send("MAG CAL DONE",0);  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8
                }else if(ret < 0){
                    calibrator->calib_status.mag = CALIB_STATUS_UNCAL;
                }else{
                    /* nothing */
                }
            }
            break;
        default:
            break;
   } 
}


static void calibrator_thread(void *arg)
{
    struct calibrator_data_s calibrator;
    orb_topic_t calib_status_topic = orb_advertise("calib_status",sizeof(struct calibrate_status_s));  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8
    
    (void)arg;
    (void)memset(&calibrator,0x00,sizeof(calibrator));
    
    calibrator.imu_id = orb_subscribe("imu");  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8
    calibrator.mag_id = orb_subscribe("mag");  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8
    
    while(1){
        if(event_recv("ACC CALIB",NULL) != 0){  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8
            calibrator.calib_status.acc = CALIB_STATUS_START;
            // cppcheck-suppress misra-c2012-17.3
            (void)event_delete("ACC CALIB");  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8
        }
        
        if(event_recv("MAG CALIB",NULL) != 0){  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8
            calibrator.calib_status.mag = CALIB_STATUS_START;
            // cppcheck-suppress misra-c2012-17.3
            (void)event_delete("MAG CALIB");  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8
        }
        
        if(event_recv("GYRO CALIB",NULL) != 0){  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8
            calibrator.calib_status.gyro = CALIB_STATUS_START;
            // cppcheck-suppress misra-c2012-17.3
            (void)event_delete("GYRO CALIB");  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8
        }
        
        acc_calib_update(&calibrator);
        gyro_calib_update(&calibrator);
        mag_calib_update(&calibrator);
        
        (void)orb_publish(calib_status_topic,&calibrator.calib_status,sizeof(struct calibrate_status_s));
        
        lt_msleep(20);
    }
}

/* cppcheck-suppress misra-c2012-8.7 */
/* cppcheck-suppress misra-c2012-8.7 */
void calibrator_start(void)
{
    (void)lt_thread_create(calibrator_thread,(char *)"Calibrator",512,NULL,12);  // cppcheck-suppress misra-c2012-11.8 // cppcheck-suppress misra-c2012-7.4
}

/* cppcheck-suppress misra-c2012-8.7 */
int calibrator_main(int argc,char *argv[])
{
    (void)argc;
    if(argc == 3){
        if(strcmp(argv[1],"cal") == 0){
            if(strcmp(argv[2],"acc") == 0){
                // cppcheck-suppress misra-c2012-17.3
                (void)event_send("ACC CALIB",0);  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8
            }
            
            if(strcmp(argv[2],"mag") == 0){
                // cppcheck-suppress misra-c2012-17.3
                (void)event_send("MAG CALIB",0);  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8
            }
            
            if(strcmp(argv[2],"gyro") == 0){
                // cppcheck-suppress misra-c2012-17.3
                (void)event_send("GYRO CALIB",0);  // cppcheck-suppress misra-c2012-7.4 // cppcheck-suppress misra-c2012-11.8
            }
        }
        
    }
    return 0;
}
