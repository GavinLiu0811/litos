#include "inav.h"
#include "string.h"


void inav_init(struct inav_estimator_s *est, struct inav_estimator_params_s *param)
{
	memset(est,0x00,sizeof(struct inav_estimator_s));
	memcpy(&(est->params),param,sizeof(struct inav_estimator_params_s));

	est->eph      = GPS_EPH_EPV_MAX;
	est->epv      = GPS_EPH_EPV_MAX;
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

void inav_apply_flow(struct inav_estimator_s *est,struct inav_flow_report_s flow)
{
	est->flow = flow;
	est->flow_updated = true;
}

void inav_apply_lidar(struct inav_estimator_s *est,float distance)
{
	est->lidar_distance = distance;
	est->lidar_updated = true;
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
				INAV_DEBUG("[inav]baro offset:%f!\n",est->baro_offset);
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

		/*  check if estimation of altitude goes wrong */	
		if (est->lidar_valid == false){
			if(fabs(est->baro_corr_p) > 5.0f){
				for(i = 0 ; i < INAV_EST_BUF_SIZE;i++){
					est->pos_est_buffer[i].data[2] = est->baro_offset - est->baro_alt;
					est->vel_est_buffer[i].data[2] = 0.0f;
				}
				est->acc_bias_body = vector3f_init(0,0,0);

				est->pos_est_ned.data[2] = est->baro_offset - est->baro_alt;
				est->pos_est_ned.data[2] = 0.0f;
				est->pos_z_est_valid = false;
				INAV_DEBUG("[INAV]the difference between altitude estimation and baro is too large,reset it.\n");
			}
		}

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


			if(est->gps.vel_valid == true){ 
                est->gps_vel_corr = vector3f_minus(est->gps.vel_ned,est->vel_est_buffer[est_i]);
			}else{
				est->gps_vel_corr = vector3f_init(0,0,0);
			}
			est->qgps = est->q_buffer[est_i];
            
			est->w_gps_xy = GPS_EPH_EPV_MIN / fmaxf(GPS_EPH_EPV_MIN, est->gps.eph);
			est->w_gps_z  = GPS_EPH_EPV_MIN / fmaxf(GPS_EPH_EPV_MIN, est->gps.epv);

		}else{
			if((est->gps.eph < GPS_EPH_EPV_VALID) && (est->gps.eph > 0.1f) && (est->gps.fix_type == 3) && (est->baro_valid == true)){
				map_projection_init(&(est->ref), est->gps.lat, est->gps.lon,0);
                INAV_DEBUG("[INAV]HOME pos inited:%f,%f,%f\n",est->gps.lat, est->gps.lon,est->gps.alt);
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
				INAV_DEBUG("[inav]GPS signal lost!\n");
			}
		}else{
			if (est->gps.eph > 0.1f && est->gps.eph <  GPS_EPH_EPV_VALID && est->gps.fix_type == 3) {
				est->gps_valid = true;
				INAV_DEBUG("[inav]GPS signal found!\n");
			}
		}
		est->gps_updated = false;
	}else{ 
	    /* check if gps message lost*/
		est->gps_check_timer += dt;
		if((est->gps_check_timer > INAV_GPS_TIMEOUT) && (est->gps_valid == true)){
			est->gps_valid = false;
			INAV_DEBUG("[inav]GPS message lost!\n");
		}
	}

	if(est->lidar_updated){
		if(est->lidar_valid == false){
			est->lidar_valid = true;
		}
        float coszz = est->qacc.w * est->qacc.w - est->qacc.x * est->qacc.x - est->qacc.y * est->qacc.y + est->qacc.z * est->qacc.z;
 		est->dis_groud = est->lidar_distance * coszz;
		
		if(est->terrain_should_update == true){
			est->terrain_should_update = false;
			est->terrain = est->pos_est_ned.data[2] + est->dis_groud;
		}

		est->lidar_corr = est->terrain - est->dis_groud - est->pos_est_ned.data[2];

		if(est->lidar_corr > 0.2f){
			est->terrain_should_update = true;
			est->lidar_corr = 0.0f;
		}
	}

	if(est->flow_updated == true){
		if(est->flow.xy_quality >= INAV_FLOW_QUALITY){
			est->flow_valid = true;
			
			//printf("B: %f %f ",est->flow.vel_body[0],est->flow.vel_body[1]);

            est_i = est->buf_w_ptr - 1 - min(INAV_EST_BUF_SIZE - 1, max(0, (int)(est->params.delay_flow / INAV_UPDATE_INTERVAL)));
			if (est_i < 0) {
				est_i += INAV_EST_BUF_SIZE;
			}		
			
            est->flow_vel_ned = Q_rotate(est->flow.vel_body,est->q_buffer[est_i]);
            est->flow_corr = vector3f_minus(est->flow_vel_ned,est->vel_est_buffer[est_i]);
            est->flow_corr.data[2] = 0;

			//printf(" N: %f %f\n",est->flow_vel_ned[0],est->flow_vel_ned[1]);
	
		}else{
			if(est->flow_valid == true){
				est->flow_valid = false;
				INAV_DEBUG("[inav]bad flow data\n");
			}
			est->flow_corr = vector3f_init(0,0,0);
		}
		
		est->flow_check_timer = 0.0f;
		est->flow_updated = false;
	}else{
		est->flow_check_timer += dt;
		if((est->flow_check_timer > INAV_FLOW_TIMEOUT) && (est->flow_valid == true)){
			est->flow_valid = false;
			est->flow_corr = vector3f_init(0,0,0);
			INAV_DEBUG("[inav]flow message lost!\n");
		}
	}

	if(est->eph < 0.00001f){
		est->eph = 0.001f;
	}

	/*  eph  will increase over time */
	if (est->eph < GPS_EPH_EPV_MAX) {
		est->eph *= 1.0f + dt;
	}

	if (est->epv < 0.000001f) { 
		est->epv = 0.001;
	}

	/*   epv will increase over time */
	if (est->epv < GPS_EPH_EPV_MAX) {
		est->epv *= 1.0f + dt;	
	}


	bool use_gps_xy = est->ref.init_done && est->gps_valid && est->params.w_xy_gps_p > INAV_MIN_VALID_WEIGHT;
	bool use_gps_z =  est->ref.init_done && est->gps.epv < (GPS_EPH_EPV_VALID * 0.5f) && est->params.w_z_gps_p > INAV_MIN_VALID_WEIGHT;

	bool use_flow_xy = est->flow_valid && (!use_gps_xy);

	bool can_estimate_xy = use_gps_xy || use_flow_xy;

	float w_xy_gps_p = est->params.w_xy_gps_p * est->w_gps_xy;
	float w_xy_gps_v = est->params.w_xy_gps_v * est->w_gps_xy;
	float w_z_gps_p  = est->params.w_z_gps_p  * est->w_gps_z;
	float w_z_gps_v  = est->params.w_z_gps_v  * est->w_gps_z;

	if (use_gps_z) {
		float offs_corr = est->gps_pos_corr.data[2] * w_z_gps_p * dt;
		est->baro_offset += offs_corr;
		est->baro_corr_p += offs_corr;
	}	

	/* accelerometer bias correction for GPS (use buffered rotation matrix) */
	struct vector3f_s accel_bias_corr = { 0.0f, 0.0f, 0.0f };
	if (use_gps_xy) {
        accel_bias_corr = vector3f_scale(est->gps_pos_corr,-w_xy_gps_p * w_xy_gps_p);
        accel_bias_corr = vector3f_minus(accel_bias_corr,vector3f_scale(est->gps_vel_corr,w_xy_gps_v));
        accel_bias_corr.data[2] = 0.f;
	}
	
	if (use_gps_z) {
		accel_bias_corr.data[2]  = -est->gps_pos_corr.data[2] * w_z_gps_p * w_z_gps_p;
		accel_bias_corr.data[2] -=  est->gps_vel_corr.data[2] * w_z_gps_v;
	}
    
    accel_bias_corr = vector3f_scale(accel_bias_corr,est->params.w_acc_bias);

	/* transform error vector from NED frame to body frame */
    
    est->acc_bias_body = vector3f_add(est->acc_bias_body,Q_rotate(accel_bias_corr,est->qacc));

	if (use_flow_xy) {
        accel_bias_corr = vector3f_scale(est->flow_corr,-est->params.w_xy_flow_v);
        accel_bias_corr = vector3f_scale(accel_bias_corr,est->params.w_acc_bias);
    }
    

	est->acc_bias_body = vector3f_add(est->acc_bias_body,Q_rotate(accel_bias_corr,est->qacc));

	/* correct  z by baro or lidar */ 
	accel_bias_corr = vector3f_init(0,0,0);
	if (est->lidar_valid){
		accel_bias_corr.data[2] -= est->lidar_corr * est->params.w_z_lidar * est->params.w_z_lidar;
	} else {
		accel_bias_corr.data[2] -= est->baro_corr_p * est->params.w_z_p_baro * est->params.w_z_p_baro;
	}
    accel_bias_corr = vector3f_scale(accel_bias_corr,est->params.w_acc_bias);
	
	est->acc_bias_body = vector3f_add(est->acc_bias_body,Q_rotate(accel_bias_corr,est->qacc));
    

	/*  predict xyz by accel */
	inav_predict(est,est->acc_ned,dt);

	if (est->lidar_valid){
        inav_pos_correct(est,2,est->lidar_corr,est->params.w_z_lidar,dt);
	} else {
        inav_pos_correct(est,2,est->baro_corr_p,est->params.w_z_p_baro,dt);
        inav_vel_correct(est,2,est->baro_corr_v,est->params.w_z_v_baro,dt);
	}
	
	if (use_gps_z) {
		est->epv = fminf(est->epv, est->gps.epv);
        
        inav_pos_correct(est,2,est->gps_pos_corr.data[2],w_z_gps_p,dt);
        inav_vel_correct(est,2,est->gps_vel_corr.data[2],w_z_gps_v,dt);
	}

	if (!(isfinite(est->vel_est_ned.data[2]) && isfinite(est->pos_est_ned.data[2]))) {
		INAV_DEBUG("[INAV]Bad estimation for z\n");
		est->pos_z_est_valid = false;
	}else{
		est->pos_z_est_valid = true;
	}

	/* end of correct  z by baro or lidar */ 
	
	/* correct  xy by gps  or flow*/
	if (can_estimate_xy) {
		bool pos_valid = false;
		bool vel_valid = false;

		if(use_flow_xy){
            inav_vel_correct(est,0,est->flow_corr.data[0],est->params.w_xy_flow_v,dt);
            inav_vel_correct(est,1,est->flow_corr.data[1],est->params.w_xy_flow_v,dt);

			if ( isfinite(est->vel_est_ned.data[0]) && isfinite(est->vel_est_ned.data[1])) {
				vel_valid = true;
			}else{
				INAV_DEBUG("[INAV]Bad estimation for xy!\n");
			}
		}
		
		if (use_gps_xy) {
			est->eph = fminf(est->eph, est->gps.eph);

            inav_pos_correct(est,0,est->gps_pos_corr.data[0],est->params.w_xy_gps_p,dt);
            inav_pos_correct(est,1,est->gps_pos_corr.data[1],est->params.w_xy_gps_p,dt);
            
			if (est->gps.vel_valid ) {
                inav_vel_correct(est,0,est->gps_vel_corr.data[0],est->params.w_xy_gps_v,dt);
                inav_vel_correct(est,1,est->gps_vel_corr.data[1],est->params.w_xy_gps_v,dt);
			}

			if (isfinite(est->pos_est_ned.data[0]) && isfinite(est->pos_est_ned.data[1]) && isfinite(est->vel_est_ned.data[0]) && isfinite(est->vel_est_ned.data[1])) {
				pos_valid = true;
				vel_valid = true;
			}else{
				INAV_DEBUG("[INAV]Bad estimation for xy!\n");
			}
		}

		/* calculate position by integrating velocity of flow when only vel is available */
		if(pos_valid == false && vel_valid == true){
			est->pos_est_ned.data[0] += est->vel_est_ned.data[0] * dt;
			est->pos_est_ned.data[1] += est->vel_est_ned.data[1] * dt;
		}
		
		est->pos_xy_est_valid = pos_valid;
		est->vel_xy_est_valid = vel_valid;	
	}else{
		est->pos_xy_est_valid = false;
		est->vel_xy_est_valid = false;
	}
	/* end of correct  xy by gps  or flow*/
	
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
    
	lp->eph    = est->eph;
	lp->epv    = est->epv;

    memcpy(&(lp->ref),&(est->ref),sizeof(map_projection_reference_s));
    
	lp->pos_xy_valid = est->pos_xy_est_valid;
	lp->vel_xy_valid = est->vel_xy_est_valid;
	lp->pos_z_valid = est->pos_z_est_valid;
}



