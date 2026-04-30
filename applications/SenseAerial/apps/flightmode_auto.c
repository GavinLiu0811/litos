#include "controller.h"
#include "flightmode_manager.h"
#include "lsh.h"
#include "uorb.h"
#include "manual.h"
#include "system.h"
#include "board.h"
#include "app_pilink.h"
#include "hrtimer.h"


#define AUTO_VEL_SP_MAX   (1.0f)
#define AUTO_RATE_SP_MAX  (0.01f)  // cppcheck-suppress misra-c2012-2.5
#define AUTO_YAW_P        (1.f)

struct controller_setpoint_s auto_actual_setpoint;  // cppcheck-suppress misra-c2012-8.4
struct controller_setpoint_s auto_expect_setpoint;  // cppcheck-suppress misra-c2012-8.4

static int auto_mode_init(void)
{
    return 0;
}

static int auto_mode_enter(void)
{
    int i;
    struct controller_mode_s mode;
    char curr_mode[LT_MAX_OBJ_NAME_LEN];
    struct flight_mode_data_s fdata;
    
    flightmode_get_data(&fdata);

    lsh_printf("position accuracy is %7.3f %7.3f %7.3f\r\n",fdata.local_pos.position_accuracy.data[0],fdata.local_pos.position_accuracy.data[1],fdata.local_pos.position_accuracy.data[2]);
    float pos_accuracy = vector3f_length(fdata.local_pos.position_accuracy);

    if(pos_accuracy > 4.f){
        lsh_printf("[POSCTL]Rejected! position is unvalid[%f]\r\n",pos_accuracy);
        return -1;  // cppcheck-suppress misra-c2012-15.5
    }

    if(vector3f_length(fdata.local_pos.vel) > 2.f){
        lsh_printf("[POSCTL]velocity is unvalid now\r\n");
        return -1;  // cppcheck-suppress misra-c2012-15.5
    }

    flightmode_get_current(curr_mode);
    
    for(i = 0; i < 3;i++){
        mode.vel_source[i]    = SETPOINT_SOURCE_MANUAL;
        mode.att_source[i]    = SETPOINT_SOURCE_CONTROLLER;
        mode.rate_source[i]   = SETPOINT_SOURCE_CONTROLLER;
        mode.force_source[i]  = SETPOINT_SOURCE_CONTROLLER;
        mode.torque_source[i] = SETPOINT_SOURCE_CONTROLLER;
    }
    mode.rate_source[2]  = SETPOINT_SOURCE_MANUAL;    

    auto_actual_setpoint.timestamp    = hrtimer_get_us();
    auto_actual_setpoint.pos          = fdata.local_pos.pos;
    auto_actual_setpoint.vel          = vector3f_init(0,0,0);
    auto_actual_setpoint.att.data[2]  = fdata.att.eulur.data[2];
    auto_actual_setpoint.rate.data[2] = 0;

    auto_expect_setpoint = auto_actual_setpoint;

    lsh_printf("[AUTO]set pos sp to:%f %f %f\r\n",auto_expect_setpoint.pos.data[0],auto_expect_setpoint.pos.data[1],auto_expect_setpoint.pos.data[2]);

    flightmode_set_controller_mode(&mode);
    flightmode_set_setpoint(&auto_actual_setpoint);

	return 0;
}

static float get_min_diff_of_yaw(float a, float b){
    if((a - b) > M_PI_F){
        return a - 2.f * M_PI_F - b;  // cppcheck-suppress misra-c2012-15.5
    }else if((a - b) < (-M_PI_F)){
        return a + 2.f * M_PI_F - b;  // cppcheck-suppress misra-c2012-15.5
    }else{
        return a - b;
    }
}

static void auto_mode_update(float dt)
{
    struct flight_mode_data_s fdata;
    
    (void)dt;
    flightmode_get_data(&fdata);

    /****  consider it carefully ****/
    if(vector3f_length(fdata.local_pos.position_accuracy) > 5.f){
        flightmode_set("STOP");  // cppcheck-suppress misra-c2012-7.4
        lsh_printf("[AUTO]vel unvalid, switch to STOP mode\r\n");
    }

    /* update expect sp when ex sp updated */
    if(fdata.ex_pos_sp.timestamp > auto_expect_setpoint.timestamp){
        auto_expect_setpoint.timestamp   = fdata.ex_pos_sp.timestamp;
        auto_expect_setpoint.pos         = vector3f_from_array(fdata.ex_pos_sp.pos);
        struct vector3f_s eulur_sp       = Q_to_eulur( Q_init( fdata.ex_pos_sp.qatt[0], fdata.ex_pos_sp.qatt[1], fdata.ex_pos_sp.qatt[2], fdata.ex_pos_sp.qatt[3]));  // cppcheck-suppress misra-c2012-9.3
        auto_expect_setpoint.att.data[2] = eulur_sp.data[2];
        lsh_printf("[AUTO]set pos sp to:%f %f %f yaw is %7.2f\r\n", \
		    auto_expect_setpoint.pos.data[0],auto_expect_setpoint.pos.data[1],auto_expect_setpoint.pos.data[2],eulur_sp.data[2]);

		//lsh_printf("[AUTO]set pos sp to:%7.4f %7.4f %7.4f %7.4f\r\n", fdata.ex_pos_sp.qatt[0], fdata.ex_pos_sp.qatt[1], fdata.ex_pos_sp.qatt[2], fdata.ex_pos_sp.qatt[3]);
    }

    /* rotate yaw first, set position setpoint after yaw is ok */
    if(fabs(  get_min_diff_of_yaw( fdata.att.eulur.data[2], auto_expect_setpoint.att.data[2]) ) < 0.7f ){
		if( vector3f_get_distance(auto_expect_setpoint.pos, fdata.local_pos.pos) < 1.0f ){
        	auto_actual_setpoint = auto_expect_setpoint;
		}else{
			lsh_printf("[AUTO]pos sp is too far\r\n");
		}
    }else{
        auto_actual_setpoint.att.data[2] = auto_expect_setpoint.att.data[2];
    }

     /* calulate rate sp by yaw error */
    float yaw_error = get_min_diff_of_yaw( auto_actual_setpoint.att.data[2], fdata.att.eulur.data[2]);
    auto_actual_setpoint.rate.data[2] = constrain_float(yaw_error * AUTO_YAW_P, -0.4f, 0.4f);

    auto_actual_setpoint.vel = vector3f_minus(auto_actual_setpoint.pos,fdata.local_pos.pos);
    auto_actual_setpoint.vel = vector3f_scale(auto_actual_setpoint.vel,1.0f);

    for(int i = 0; i < 3;i++){
        auto_actual_setpoint.vel.data[i] = constrain_float(auto_actual_setpoint.vel.data[i], -AUTO_VEL_SP_MAX, AUTO_VEL_SP_MAX);
    }
    
    flightmode_set_setpoint(&auto_actual_setpoint);
}

struct flight_mode_s auto_mode;  // cppcheck-suppress misra-c2012-8.4

void auto_mode_register(void)  // cppcheck-suppress misra-c2012-8.4
{
    auto_mode.init   = auto_mode_init;
    auto_mode.enter  = auto_mode_enter;
    auto_mode.update = auto_mode_update;
    if(flightmode_register(&auto_mode,"AUTO") != 0)  // cppcheck-suppress misra-c2012-7.4
{
        lsh_printf("failed to register auto mode\r\n");
    }
}

