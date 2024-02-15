#include "inav.h"
#include "string.h"


void inav_init(struct inav_estimator_s *est, struct inav_estimator_params_s *param, int hz)
{
	memset(est,0x00,sizeof(struct inav_estimator_s));
	memcpy(&(est->params),param,sizeof(struct inav_estimator_params_s));

	for(int i = 0; i < 3; i++){
		est->position_accuracy.data[i] = GPS_EPH_EPV_MAX;
		lpfilter_init(&est->acc_filter[i], hz, 15);
	}
}

void inav_apply_att(struct inav_estimator_s *est,struct quaternion_s q)
{
	est->qacc = q;
	est->q_updated = true;
}

void inav_apply_acc(struct inav_estimator_s *est,struct vector3f_s acc)
{
	est->acc_body = acc;
	est->acc_updated = true;
}

void inav_apply_gps(struct inav_estimator_s *est,struct inav_gps_report_s gps)
{
	est->gps = gps;
	est->gps_updated = true;
}

void inav_apply_baro(struct inav_estimator_s *est,float baro_alt)
{
	est->baro_alt = baro_alt;
	est->baro_updated = true;
}

void inav_apply_vision(struct inav_estimator_s *est,struct inav_vision_report_s vision)
{
	est->vision = vision;
	est->vision_updated = true;
}


static void inav_predict(struct inav_estimator_s *est,struct vector3f_s acc,float dt)
{ 
	if (isfinite(dt)) {
        
        est->pos_est_ned = vector3f_add(est->pos_est_ned,vector3f_scale(est->vel_est_ned,dt));
        est->pos_est_ned = vector3f_add(est->pos_est_ned,vector3f_scale(acc,dt * dt * 0.5f));
        
        est->vel_est_ned = vector3f_add(est->vel_est_ned,vector3f_scale(acc,dt));
	}
}

static void inav_pos_correct(struct inav_estimator_s *est, int channel,float e, float w,float dt)
{
    if (isfinite(e) && isfinite(w) && isfinite(dt)) {
        float ewdt = e * w * dt;
        est->pos_est_ned.data[channel] += w * ewdt;
        est->vel_est_ned.data[channel] +=  ewdt;
    }
}

static void inav_vel_correct(struct inav_estimator_s *est, int channel,float e, float w,float dt)
{
    if (isfinite(e) && isfinite(w) && isfinite(dt)) {
        float ewdt = e * w * dt;
        est->vel_est_ned.data[channel] +=  ewdt;
    }
}

void inav_update(struct inav_estimator_s *est,float dt)
{
	int i;
	int est_i;

    /*  check if estimation of acc bias goes wrong */
	float acc_bias_length = vector3f_length(est->acc_bias_body);
	if(acc_bias_length > 10.0f){
		if(est->vel_xy_est_valid == true){
			INAV_DEBUG("[INAV] fatal error: accel bias [%f] is too large!\r\n",acc_bias_length);
		}
		est->pos_xy_est_valid = false;
		est->pos_z_est_valid  = false;
		est->vel_xy_est_valid = false;

		memset(&(est->pos_est_buffer),0,sizeof(est->pos_est_buffer));
        memset(&(est->vel_est_buffer),0,sizeof(est->vel_est_buffer));
        
        est->pos_est_ned   = vector3f_init(0,0,0);
        est->vel_est_ned   = vector3f_init(0,0,0);
        est->acc_bias_body = vector3f_init(0,0,0);
		return;
	}

	/*   update acc in ned */
	if(est->acc_updated == true && est->q_updated == true){

        est->acc_body = vector3f_minus(est->acc_body,est->acc_bias_body);
        est->acc_ned  = Q_rotate(est->acc_body,est->qacc);
		est->acc_ned.data[2] += INAV_CONSTANTS_ONE_G;

		for(int i = 0; i < 3; i++){
			est->acc_ned.data[i] = lpfilter_update(&est->acc_filter[i], est->acc_ned.data[i]);
		}

		est->acc_updated = false;
		est->q_updated = false;
	}else{
	    est->pos_xy_est_valid = false;
		est->vel_xy_est_valid = false;
		return;
	}

	est->baro_corr_dt += dt;
	/* check if baro inited  */
	if(est->baro_updated == true){
		if(est->baro_inited == false){
			est->baro_valid = false;
			est->baro_init_cnt++;
			est->baro_offset += est->baro_alt;
			if(est->baro_init_cnt >= 100){
				est->baro_offset /= est->baro_init_cnt;
				est->baro_inited = true;
				est->baro_valid  = true;
				est->baro_corr_p = 0.0f;
				est->baro_corr_v = 0.0f;
				INAV_DEBUG("[inav]baro offset:%f!\r\n",est->baro_offset);
			}else{
				est->baro_corr_dt = 0.0f;
				return;
			}
		}

		est->baro_vel  = -(est->baro_alt - est->baro_alt_last);
        est->baro_vel /= est->baro_corr_dt;
		est->baro_alt_last = est->baro_alt;
		est_i = est->buf_w_ptr - 1 - min(INAV_EST_BUF_SIZE - 1, max(0, (int)(est->params.delay_baro / INAV_UPDATE_INTERVAL)));
		if (est_i < 0) {
			est_i += INAV_EST_BUF_SIZE;
		}
		est->baro_corr_v = constrain_float(est->baro_vel - est->vel_est_buffer[est_i].data[2],-5.0f,5.0f);
		est->baro_corr_p = est->baro_offset - est->baro_alt - est->pos_est_buffer[est_i].data[2];

		est->baro_corr_dt = 0.0f;
		est->baro_updated = false;
	}else{
        if(est->baro_corr_dt > 2.0f){
            if(est->baro_valid  == true){
                est->baro_valid  = false;
            }
        }
	}   
	
	if(est->gps_updated == true){
		est->gps_check_timer = 0.0f;
		if(est->ref.init_done == true){
			map_projection_project(&(est->ref),est->gps.lat,est->gps.lon,&(est->gps_in_ned.data[0]),&(est->gps_in_ned.data[1]));
			est->gps_in_ned.data[2] = est->ref_alt - est->gps.alt;
			
			est_i = est->buf_w_ptr - 1 - min(INAV_EST_BUF_SIZE - 1, max(0, (int)(est->params.delay_gps / INAV_UPDATE_INTERVAL)));
			if (est_i < 0) {
				est_i += INAV_EST_BUF_SIZE;
			}
            
            est->gps_pos_corr = vector3f_minus(est->gps_in_ned,est->pos_est_buffer[est_i]);
			est->gps_pos_corr.data[2] = 0.f;

			if(est->gps.vel_valid == true){ 
                est->gps_vel_corr = vector3f_minus(est->gps.vel_ned,est->vel_est_buffer[est_i]);
				est->gps_vel_corr.data[2] = 0.f;
			}else{
				est->gps_vel_corr = vector3f_init(0,0,0);
			}
			est->qgps = est->q_buffer[est_i];
            
			est->w_gps = GPS_EPH_EPV_MIN / fmaxf(GPS_EPH_EPV_MIN, est->gps.eph);
		}else{
			if((est->gps.eph < GPS_EPH_EPV_VALID) && (est->gps.eph > 0.1f) && (est->gps.fix_type == 3) && (est->baro_valid == true)){
				map_projection_init(&(est->ref), est->gps.lat, est->gps.lon,0);
                INAV_DEBUG("[INAV]HOME pos inited:%f,%f,%f\r\n",est->gps.lat, est->gps.lon,est->gps.alt);
				est->ref_alt = est->gps.alt + est->pos_est_ned.data[2];
				est->pos_est_ned.data[0] = 0.0f;
				est->pos_est_ned.data[1] = 0.0f;

				est->vel_est_ned.data[0] = est->gps.vel_ned.data[0];
				est->vel_est_ned.data[1] = est->gps.vel_ned.data[1];
				est->ref.init_done = true;
			}
            est->gps_pos_corr = vector3f_init(0,0,0);
            est->gps_vel_corr = vector3f_init(0,0,0);
		}

		/* check quality of gps signal */
		if(est->gps_valid == true){
			if(est->gps.eph > GPS_EPH_EPV_VALID || est->gps.fix_type < 3){
				est->gps_valid = false;
				/* no GPS lock */
				INAV_DEBUG("[inav]GPS signal lost!\r\n");
			}
		}else{
			if (est->gps.eph > 0.1f && est->gps.eph <  GPS_EPH_EPV_VALID && est->gps.fix_type == 3) {
				est->gps_valid = true;
				INAV_DEBUG("[inav]GPS signal found!\r\n");
			}
		}
		est->gps_updated = false;
	}else{ 
	    /* check if gps message lost*/
		est->gps_check_timer += dt;
		if((est->gps_check_timer > INAV_GPS_TIMEOUT) && (est->gps_valid == true)){
			est->gps_valid = false;
			INAV_DEBUG("[inav]GPS message lost!\r\n");
		}
	}

	if(est->vision_updated == true){
		if(vector3f_length(est->vision.accuracy) <= INAV_VISION_VALID_ACCURACY){
			est->vision_valid = true;
			
            est_i = est->buf_w_ptr - 1 - min(INAV_EST_BUF_SIZE - 1, max(0, (int)(est->params.delay_vision / INAV_UPDATE_INTERVAL)));
			if (est_i < 0) {
				est_i += INAV_EST_BUF_SIZE;
			}		
			
            est->vision_pos_corr = vector3f_minus(est->vision.pos_ned,est->pos_est_buffer[est_i]);
			est->vision_vel_corr = vector3f_minus(est->vision.vel_ned,est->vel_est_buffer[est_i]);

		}else{
			if(est->vision_valid == true){
				est->vision_valid = false;
				INAV_DEBUG("[inav]bad vision data\r\n");
			}
			est->vision_vel_corr = vector3f_init(0,0,0);
			est->vision_pos_corr = vector3f_init(0,0,0);
		}
		
		est->vision_check_timer = 0.0f;
		est->vision_updated = false;
	}else{
		est->vision_check_timer += dt;
		if((est->vision_check_timer > INAV_VISION_TIMEOUT) && (est->vision_valid == true)){
			est->vision_valid = false;
			est->vision_vel_corr = vector3f_init(0,0,0);
			est->vision_pos_corr = vector3f_init(0,0,0);
			INAV_DEBUG("[inav]vision message lost!\r\n");
		}
	}

	for(i = 0;i < 3; i++){
		if(est->position_accuracy.data[i] < 0.001f){
			est->position_accuracy.data[i] = 0.001f;
		}

		if(est->position_accuracy.data[i] <  GPS_EPH_EPV_MAX){
			est->position_accuracy.data[i] *= 1.0f + dt;
		}
	}

	bool use_gps_xy = est->ref.init_done && est->gps_valid;
	bool use_vision = est->vision_valid && (!use_gps_xy);
	bool can_estimate_xy = use_gps_xy || use_vision;
	bool can_estimate_z  = use_vision || est->baro_valid;

	struct vector3f_s accel_bias_corr = { 0.0f, 0.0f, 0.0f };

	/****** accelerometer bias correction for GPS (use buffered quaternion) */
	if (use_gps_xy) {
		float w_gps_p = est->params.w_gps_p * est->w_gps;
		float w_gps_v = est->params.w_gps_v * est->w_gps;
        accel_bias_corr = vector3f_scale(est->gps_pos_corr,-w_gps_p * w_gps_p);
        accel_bias_corr = vector3f_minus(accel_bias_corr,vector3f_scale(est->gps_vel_corr,w_gps_v));
		 /* transform error vector from NED frame to body frame */
		accel_bias_corr = vector3f_scale(accel_bias_corr,est->params.w_acc_bias);
		est->acc_bias_body = vector3f_add(est->acc_bias_body,Q_rotate(accel_bias_corr,Q_inverse(est->qacc)));	
	}


	/****** accelerometer bias correction for vision (use buffered quaternion) */
	if (use_vision) {  
		accel_bias_corr = vector3f_scale(est->vision_vel_corr, -est->params.w_vision_v);
		accel_bias_corr = vector3f_scale(accel_bias_corr,est->params.w_acc_bias);
		est->acc_bias_body = vector3f_add(est->acc_bias_body,Q_rotate(accel_bias_corr,Q_inverse(est->qacc)));
    }

	/* correct  z by baro or lidar */ 
	if(est->baro_valid){
		accel_bias_corr = vector3f_init(0.0f, 0.0f, 0.0f);
		accel_bias_corr.data[2] -= est->baro_corr_p * est->params.w_z_p_baro * est->params.w_z_p_baro;
		accel_bias_corr = vector3f_scale(accel_bias_corr,est->params.w_acc_bias);
		est->acc_bias_body = vector3f_add(est->acc_bias_body,Q_rotate(accel_bias_corr,Q_inverse(est->qacc)));
	}

	/*  predict xyz by accel */
	inav_predict(est,est->acc_ned,dt);

	if(est->baro_valid){
		est->position_accuracy.data[2] = 0.3f;
		inav_pos_correct(est,2,est->baro_corr_p,est->params.w_z_p_baro,dt);
		inav_vel_correct(est,2,est->baro_corr_v,est->params.w_z_v_baro,dt);
	}
	
	if (!(isfinite(est->vel_est_ned.data[2]) && isfinite(est->pos_est_ned.data[2]))) {
		INAV_DEBUG("[INAV]Bad estimation for z\r\n");
		est->pos_z_est_valid = false;
	}else{
		est->pos_z_est_valid = true;
	}

	/* end of correct  z by baro or lidar */ 

	if(!can_estimate_z){
		est->pos_est_ned.data[2] = 0.f;
		est->vel_est_ned.data[2] = 0.f;
	}
	
	/* correct  xy by gps  or vision*/
	if (can_estimate_xy) {
		bool pos_valid = false;
		bool vel_valid = false;

		if(use_vision){
			for(i = 0;i < 3; i++){
				est->position_accuracy.data[i] = fminf(est->position_accuracy.data[i], est->vision.accuracy.data[i]);
			}

			inav_pos_correct(est,0,est->vision_pos_corr.data[0],est->params.w_vision_p,dt);
            inav_pos_correct(est,1,est->vision_pos_corr.data[1],est->params.w_vision_p,dt);
			inav_pos_correct(est,2,est->vision_pos_corr.data[2],est->params.w_vision_p,dt);

            inav_vel_correct(est,0,est->vision_vel_corr.data[0],est->params.w_vision_v,dt);
            inav_vel_correct(est,1,est->vision_vel_corr.data[1],est->params.w_vision_v,dt);
			inav_vel_correct(est,2,est->vision_vel_corr.data[2],est->params.w_vision_v,dt);

			if ( isfinite(est->vel_est_ned.data[0]) && isfinite(est->vel_est_ned.data[1]) && isfinite(est->vel_est_ned.data[2])) {
				vel_valid = true;
				pos_valid = true;
			}else{
				INAV_DEBUG("[INAV]Bad estimation for xy!\r\n");
			}
		}
		
		if (use_gps_xy) {
			for(i = 0;i < 3; i++){
				est->position_accuracy.data[i] = fminf(est->position_accuracy.data[i], est->gps.eph);
			}

            inav_pos_correct(est,0,est->gps_pos_corr.data[0],est->params.w_gps_p,dt);
            inav_pos_correct(est,1,est->gps_pos_corr.data[1],est->params.w_gps_p,dt);
            
			if (est->gps.vel_valid ) {
                inav_vel_correct(est,0,est->gps_vel_corr.data[0],est->params.w_gps_v,dt);
                inav_vel_correct(est,1,est->gps_vel_corr.data[1],est->params.w_gps_v,dt);
			}

			if (isfinite(est->pos_est_ned.data[0]) && isfinite(est->pos_est_ned.data[1]) && isfinite(est->vel_est_ned.data[0]) && isfinite(est->vel_est_ned.data[1])) {
				pos_valid = true;
				vel_valid = true;
			}else{
				INAV_DEBUG("[INAV]Bad estimation for xy!\r\n");
			}
		}

		/* calculate position by integrating velocity of vision when only vel is available */
		if(pos_valid == false && vel_valid == true){
			est->pos_est_ned.data[0] += est->vel_est_ned.data[0] * dt;
			est->pos_est_ned.data[1] += est->vel_est_ned.data[1] * dt;
		}
		
		est->pos_xy_est_valid = pos_valid;
		est->vel_xy_est_valid = vel_valid;	
	}else{
		est->pos_est_ned = vector3f_init(0,0,est->pos_est_ned.data[2]);
		est->vel_est_ned = vector3f_init(0,0,est->vel_est_ned.data[2]);

		est->pos_xy_est_valid = false;
		est->vel_xy_est_valid = false;
	}
	/* end of correct  xy by gps  or vision*/
	
	if (dt > (INAV_UPDATE_INTERVAL - 0.001f)) {
		/* push current estimate to buffer */
		est->pos_est_buffer[est->buf_w_ptr] = est->pos_est_ned;
        est->vel_est_buffer[est->buf_w_ptr] = est->vel_est_ned;
        est->q_buffer[est->buf_w_ptr] = est->qacc;

		est->buf_w_ptr++;
		if (est->buf_w_ptr >= INAV_EST_BUF_SIZE) {
			est->buf_w_ptr = 0;
		}
	}
}

void inav_get_local_pos(struct inav_estimator_s *est,struct inav_local_pos_s *lp)
{
	lp->pos = est->pos_est_ned;
	lp->vel = est->vel_est_ned;
	lp->acc = est->acc_ned;
    
	lp->position_accuracy = est->position_accuracy;

    memcpy(&(lp->ref),&(est->ref),sizeof(map_projection_reference_s));
}



