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

#define MAG_SAMPLES_NUM  1000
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
    float    mag_radius;
    struct vector3f_s *mag_samples;
    struct vector3f_s mag_offset;
    
};


void acc_calib_start(struct calibrator_data_s *calibrator)
{
	calibrator->calib_status.acc = CALIB_STATUS_START;
}

int acc_calib_apply(struct calibrator_data_s *calibrator,struct vector3f_s acc)
{
	calibrator->acc_samples = vector3f_add(calibrator->acc_samples,acc);

	if(calibrator->acc_samples_counter >= ACC_SAMPLES_NUM){
		calibrator->accel_offset = vector3f_scale(calibrator->acc_samples,1.0f / (float)calibrator->acc_samples_counter);
        calibrator->accel_offset.data[2] += 9.79f;

		lsh_printf("acc offset:%3.3f,%3.3f,%3.3f\r\n",
		    calibrator->accel_offset.data[0],calibrator->accel_offset.data[1],calibrator->accel_offset.data[2]);
		
	    return 1;
	}else{
		calibrator->acc_samples_counter++;
		return 0;
	}

}



void acc_calib_param_save(struct calibrator_data_s *calibrator)
{
    param_set(ACC_CALIB_STATUS_NAME,1.0f);
    param_set(ACC_OFFSET_X_NAME,calibrator->accel_offset.data[0]);
    param_set(ACC_OFFSET_Y_NAME,calibrator->accel_offset.data[1]);
    param_set(ACC_OFFSET_Z_NAME,calibrator->accel_offset.data[2]);

    param_set(ACC_CALIB_STATUS_NAME,(float)calibrator->calib_status.acc);
    param_save();
}

void acc_calib_update(struct calibrator_data_s *calibrator)
{
    struct imu_data_s imu;
    
	switch(calibrator->calib_status.acc){
        case CALIB_STATUS_START:
		    calibrator->acc_samples_counter = 0; 	
    	    calibrator->acc_samples = vector3f_init(0,0,0);
    	    event_send("ACC CAL START",0);
    	    lsh_printf("acc calibration started\r\n");
    	    calibrator->calib_status.acc = CALIB_STATUS_DOING;
    	    break;
    	case CALIB_STATUS_DOING:
            if(orb_copy(calibrator->imu_id,&imu,sizeof(imu),0) > 0){
                if(acc_calib_apply(calibrator,imu.acc) == 1){
                    event_send("ACC CAL DONE",0);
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

int gyro_calib_apply(struct calibrator_data_s *calibrator,struct vector3f_s gyro)
{
    float gyro_length = vector3f_length(gyro);
    if(gyro_length > 0.1f){
        calibrator->gyro_samples_counter = 0;
        calibrator->gyro_samples = vector3f_init(0,0,0);
        return 0;
    }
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
	
	    return 1;
	}else{
		calibrator->gyro_samples_counter++;
		return 0;
	}
}

void gyro_calib_param_save(struct calibrator_data_s *calibrator)
{
    param_set(GYRO_CALIB_STATUS_NAME,1.0f);
    param_set(GYRO_OFFSET_X_NAME,calibrator->gyro_offset.data[0]);
    param_set(GYRO_OFFSET_Y_NAME,calibrator->gyro_offset.data[1]);
    param_set(GYRO_OFFSET_Z_NAME,calibrator->gyro_offset.data[2]);

    param_set(GYRO_CALIB_STATUS_NAME,(float)calibrator->calib_status.gyro);
    param_save();
}

void gyro_calib_update(struct calibrator_data_s *calibrator)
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


int mag_calib_apply(struct calibrator_data_s *calibrator,struct vector3f_s mag,struct vector3f_s gyro)
{
    if(vector3f_length(gyro) < 0.3f){
        return 0;
    }

	if(calibrator->mag_samples_counter >= MAG_SAMPLES_NUM){
		sphere_fit_least_squares(calibrator->mag_samples,MAG_SAMPLES_NUM,
		    1000,0.0f,&calibrator->mag_offset,&calibrator->mag_radius);
		lsh_printf("[MCAL] magnetmeter calibration end ...\r\n");
		lsh_printf("[MCAL] new offset:%-8.3f,  %-8.3f,  %-8.3f,  %-8.3f\r\n",
		    calibrator->mag_offset.data[0],calibrator->mag_offset.data[1],calibrator->mag_offset.data[1],calibrator->mag_radius);
		lsh_printf("please hold the plane on level ...\r\n");
	    return 1;
	}else{
	    if(calibrator->mag_samples != NULL){
    	    calibrator->mag_samples[calibrator->mag_samples_counter] = mag;
		    calibrator->mag_samples_counter++;
		}else{
            return -1;
		}
		return 0;
	}

}



void mag_calib_param_save(struct calibrator_data_s *calibrator)
{

    param_set(MAG_OFFSET_X_NAME,calibrator->mag_offset.data[0]);
	param_set(MAG_OFFSET_Y_NAME,calibrator->mag_offset.data[1]);
	param_set(MAG_OFFSET_Z_NAME,calibrator->mag_offset.data[2]);
	param_set(MAG_RADIUS_NAME,calibrator->mag_radius);
	param_set(MAG_CALIB_STATUS_NAME,(float)calibrator->calib_status.mag);

    param_save();
}

void mag_calib_update(struct calibrator_data_s *calibrator)
{
    int ret;
    struct mag_data_s  mag;
    struct imu_data_s  imu;
    
	switch(calibrator->calib_status.mag){
        case CALIB_STATUS_START:
		    calibrator->mag_samples_counter = 0; 
		    calibrator->mag_samples = lt_malloc(sizeof(struct vector3f_s) * MAG_SAMPLES_NUM);
        	
		    if(calibrator->mag_samples == NULL){
    	        lsh_printf("Failed to start mag calibration,out of memory!\r\n");
                calibrator->calib_status.mag = CALIB_STATUS_UNCAL;
                return;
    	    }
            
    	    lsh_printf("mag calibration started\r\n");
    	    event_send("MAG CAL START",0);
    	    calibrator->calib_status.mag = CALIB_STATUS_DOING;
    	    break;
    	case CALIB_STATUS_DOING:
            if((orb_copy(calibrator->imu_id,&imu,sizeof(imu),0) > 0) && (orb_copy(calibrator->mag_id,&mag,sizeof(mag),100) > 0)){
                ret = mag_calib_apply(calibrator,mag.data,imu.gyro);
                if(ret == 1){
                    calibrator->calib_status.mag = CALIB_STATUS_CALIBED;

                    mag_calib_param_save(calibrator);
                    event_send("MAG CAL DONE",0);
                    lt_free(calibrator->mag_samples);
                }else if(ret < 0){
                    calibrator->calib_status.mag = CALIB_STATUS_UNCAL;
                }
            }
            break;
        default:
            break;
   } 
}


void calibrator_thread(void *arg)
{
    struct calibrator_data_s calibrator;
    
    memset(&calibrator,0x00,sizeof(calibrator));
    
    calibrator.imu_id = orb_subscribe("imu");
    calibrator.mag_id = orb_subscribe("mag");
    
    
    while(1){
        if(event_recv("ACC CALIB",NULL)){
            calibrator.calib_status.acc = CALIB_STATUS_START;
            event_delete("ACC CALIB");
        }
        
        if(event_recv("MAG CALIB",NULL)){
            calibrator.calib_status.mag = CALIB_STATUS_START;
             event_delete("MAG CALIB");
        }
        
        if(event_recv("GYRO CALIB",NULL)){
            calibrator.calib_status.gyro = CALIB_STATUS_START;
             event_delete("GYRO CALIB");
        }
        
        acc_calib_update(&calibrator);
        gyro_calib_update(&calibrator);
        mag_calib_update(&calibrator);
        
        lt_msleep(20);
    }
}

void calibrator_start(void)
{
    lt_thread_create(calibrator_thread,(char *)"Calibrator",1024,NULL,12);
}


int calibrator_main(int argc,char *argv[])
{
    if(argc == 3){
        if(strcmp(argv[1],"cal") == 0){
            if(strcmp(argv[2],"acc") == 0){
                event_send("ACC CALIB",0);
            }
            
            if(strcmp(argv[2],"mag") == 0){
                event_send("MAG CALIB",0);
            }
            
            if(strcmp(argv[2],"gyro") == 0){
                event_send("GYRO CALIB",0);
            }
        }
        
    }
    return 0;
}
