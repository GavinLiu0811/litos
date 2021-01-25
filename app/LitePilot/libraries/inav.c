#include "inav.h"
#include "string.h"

static void inav_iir_filter_init(inav_iir_filter *filter, float sample_freq, float cutoff_freq)
{
	// printf("frequent:%3.3f,%3.3f\n",sample_freq,cutoff_freq);
    if (cutoff_freq <= 0.0f) {
        // no filtering
        return;
    }
    float fr = sample_freq/cutoff_freq;
    float ohm = tanf(M_PI_F/fr);
    float c = 1.0f+2.0f*cosf(M_PI_F/4.0f)*ohm + ohm*ohm;
    filter->b_lp2p[0] = ohm*ohm/c;
    filter->b_lp2p[1] = 2.0f*filter->b_lp2p[0];
    filter->b_lp2p[2] = filter->b_lp2p[0];
	filter->a_lp2p[0] = 0;
    filter->a_lp2p[1] = 2.0f*(ohm*ohm-1.0f)/c;
    filter->a_lp2p[2] = (1.0f-2.0f*cosf(M_PI_F/4.0f)*ohm+ohm*ohm)/c;

	filter->delay_element_1 = 0.0f;
	filter->delay_element_2 = 0.0f;
}

static float inav_iir_filter_update(inav_iir_filter *filter, float rawdata)
{
	// do the filtering
    float delay_element_0 = rawdata - filter->delay_element_1 * filter->a_lp2p[1] - filter->delay_element_2 * filter->a_lp2p[2];
    if (!isfinite(delay_element_0)) {
        // don't allow bad values to propagate via the filter
        delay_element_0 = rawdata;
    }
    float output = delay_element_0 * filter->b_lp2p[0] + filter->delay_element_1 * filter->b_lp2p[1] + filter->delay_element_2 * filter->b_lp2p[2];
    
    filter->delay_element_2 = filter->delay_element_1;
    filter->delay_element_1 = delay_element_0;

    // return the value.  Should be no need to check limits
    return output;

}

static float inav_constrain(float input,float min,float max)
{
	if (isnan(input)) {
		return (min+max)*0.5f;
	}
	return ((input)<(min)?(min):((input)>(max)?(max):(input)));
}


void inav_init(inav_estimator *est, inav_estimator_params *param)
{
	int i;

	for(i = 0;i < 3;i++){
		est->acc_ned[i]        = 0.0f;
		est->acc_body[i]       = 0.0f;
		est->acc_bias_body[i]  = 0.0f;
		est->gps_corr[i][0]   = 0.0f;
		est->gps_corr[i][1]   = 0.0f;
	}

	inav_iir_filter_init(&(est->acc_filter[0]),1.0f/INAV_UPDATE_INTERVAL,40.0f);
	inav_iir_filter_init(&(est->acc_filter[1]),1.0f/INAV_UPDATE_INTERVAL,40.0f);
	inav_iir_filter_init(&(est->acc_filter[2]),1.0f/INAV_UPDATE_INTERVAL,50.0f);
	
	memset(&(est->dcm),0x00, 9 * sizeof(float));
	memset(&(est->gps),0x00,sizeof(inav_gps_report));
	memset(&(est->ref),0x00,sizeof(map_projection_reference_s));
	memset(&(est->dcm_buffer),0x00,INAV_EST_BUF_SIZE * 9 *sizeof(float));
	memset(&(est->pos_est_buffer),0x00,INAV_EST_BUF_SIZE * 6 *sizeof(float));
	memcpy(&(est->params),param,sizeof(inav_estimator_params));

	est->gps_valid    = false;
	est->gps_updated  = false;
	est->acc_updated  = false;
	est->dcm_updated  = false;
	est->buf_w_ptr    = 0;
	est->baro_corr_p  = 0.0f;
	est->baro_corr_v  = 0.0f;
	est->baro_offset  = 0.0f;
	est->baro_alt     = 0.0f;
	est->baro_updated = 0.0f;
	est->baro_inited  = false;
	est->baro_valid   = false;
	est->pos_xy_est_valid = false;
	est->vel_xy_est_valid = false;
	est->pos_z_est_valid  = false;
	est->gps_check_timer = 0.0f;
	est->x_est_ned[0] = 0.0f;
	est->x_est_ned[1] = 0.0f;
	est->y_est_ned[0] = 0.0f;
	est->y_est_ned[1] = 0.0f;
	est->z_est_ned[0] = 0.0f;
	est->z_est_ned[1] = 0.0f;
	est->eph      = GPS_EPH_EPV_MAX;
	est->epv      = GPS_EPH_EPV_MAX;

	est->lidar_valid    = false;
	est->lidar_updated   = false;
	est->terrain_should_update = true;
	est->lidar_distance = 0.0f;
	est->baro_shift     = 0.0f;
	est->terrain        = 0.0f;
	est->dis_groud      = 0.0f;
	est->lidar_corr     = 0.0f;
}
void inav_apply_dcm(inav_estimator *est,float dcm[3][3])
{
	memcpy(&(est->dcm),dcm,9 * sizeof(float));
	est->dcm_updated = true;
}
void inav_apply_acc(inav_estimator *est,float *acc)
{
	memcpy(&(est->acc_body),acc,3 * sizeof(float));
	est->acc_updated = true;
}
void inav_apply_gps(inav_estimator *est,inav_gps_report *gps)
{
	memcpy(&(est->gps),gps, sizeof(inav_gps_report));
	est->gps_updated = true;
}

void inav_apply_baro(inav_estimator *est,float baro_alt)
{
	est->baro_alt = baro_alt;
	est->baro_updated = true;
}

void inav_apply_flow(inav_estimator *est,inav_flow_report *flow)
{
	memcpy(&(est->flow),flow,sizeof(inav_flow_report));
	est->flow_updated = true;
}

void inav_apply_lidar(inav_estimator *est,float distance)
{
	est->lidar_distance = distance;
	est->lidar_updated = true;
}


static void inav_inertial_filter_predict(float dt, float x[2], float acc)
{
	if (isfinite(dt)) {
		if (!isfinite(acc)) {
			acc = 0.0f;
		}

		x[0] += x[1] * dt + acc * dt * dt / 2.0f;
		x[1] += acc * dt;
	}
}
	
static void inav_inertial_filter_correct(float e, float dt, float x[2], int i, float w)
{
	if (isfinite(e) && isfinite(w) && isfinite(dt)) {
		float ewdt = e * w * dt;
		x[i] += ewdt;

		if (i == 0) {
			x[1] += w * ewdt;
		}
	}
}

void inav_update(inav_estimator *est,float dt)
{
	int i,j;
	int est_i;

    /*  check if estimation of acc bias goes wrong */
	float acc_bias_length = length3(est->acc_bias_body[0],est->acc_bias_body[1],est->acc_bias_body[2]);
	if(acc_bias_length > 1.0f){
		if(est->vel_xy_est_valid == true){
			INAV_DEBUG("[INAV] fatal error: accel bias [%f] is too large!\r\n",acc_bias_length);
		}
		est->pos_xy_est_valid = false;
		est->pos_z_est_valid  = false;
		est->vel_xy_est_valid = false;

		memset(&(est->pos_est_buffer),0,sizeof(est->pos_est_buffer));
		memset(&(est->x_est_ned),0,sizeof(est->x_est_ned));
		memset(&(est->y_est_ned),0,sizeof(est->y_est_ned));
		memset(&(est->z_est_ned),0,sizeof(est->z_est_ned));
		memset(&(est->acc_bias_body),0,sizeof(est->acc_bias_body));
		
		return;
	}

	/*   update acc in ned */
	if(est->acc_updated == true && est->dcm_updated == true){

		for (i = 0; i < 3; i++){
			est->acc_body[i] -= est->acc_bias_body[i];
		}
		for (i = 0; i < 3; i++){
			est->acc_ned[i] = 0.0f;
			for (j = 0; j < 3; j++) {
				est->acc_ned[i] += est->dcm[i][j] * est->acc_body[j];
			}
			
		}
		est->acc_ned[2] += INAV_CONSTANTS_ONE_G;
		for (i = 0; i < 3; i++) {
			est->acc_ned[i] = inav_iir_filter_update(&(est->acc_filter[i]),est->acc_ned[i]);
		}

		est->acc_updated = false;
		est->dcm_updated = false;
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

		est->baro_vel = -(est->baro_alt - est->baro_alt_last) / est->baro_corr_dt;
		est->baro_alt_last = est->baro_alt;
		est_i = est->buf_w_ptr - 1 - min(INAV_EST_BUF_SIZE - 1, max(0, (int)(est->params.delay_baro / INAV_UPDATE_INTERVAL)));
		if (est_i < 0) {
			est_i += INAV_EST_BUF_SIZE;
		}
		est->baro_corr_v = inav_constrain(est->baro_vel - est->pos_est_buffer[est_i][2][1],-5.0f,5.0f);
		est->baro_corr_p = est->baro_offset - est->baro_alt - est->pos_est_buffer[est_i][2][0];

		/*  check if estimation of altitude goes wrong */	
		if (est->lidar_valid == false){
			if(fabs(est->baro_corr_p) > 5.0f){
				for(i = 0 ; i < INAV_EST_BUF_SIZE;i++){
					est->pos_est_buffer[i][2][0] = est->baro_offset - est->baro_alt;
					est->pos_est_buffer[i][2][1] = 0.0f;
				}
				est->acc_bias_body[0] = 0.0f;
				est->acc_bias_body[1] = 0.0f;
				est->acc_bias_body[2] = 0.0f;
				est->z_est_ned[0] = est->baro_offset - est->baro_alt;
				est->z_est_ned[1] = 0.0f;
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
			map_projection_project(&(est->ref),est->gps.lat,est->gps.lon,&(est->gps_in_ned[0]),&(est->gps_in_ned[1]));
			est->gps_in_ned[2] = est->ref_alt - est->gps.alt;
			
			est_i = est->buf_w_ptr - 1 - min(INAV_EST_BUF_SIZE - 1, max(0, (int)(est->params.delay_gps / INAV_UPDATE_INTERVAL)));
			if (est_i < 0) {
				est_i += INAV_EST_BUF_SIZE;
			}

			est->gps_corr[0][0] = est->gps_in_ned[0] - est->pos_est_buffer[est_i][0][0];
			est->gps_corr[1][0] = est->gps_in_ned[1] - est->pos_est_buffer[est_i][1][0];
			est->gps_corr[2][0] = est->gps_in_ned[2] - est->pos_est_buffer[est_i][2][0];

			if(est->gps.vel_valid == true){ 
				est->gps_corr[0][1] = est->gps.vel_ned[0] - est->pos_est_buffer[est_i][0][1];
				est->gps_corr[1][1] = est->gps.vel_ned[1] - est->pos_est_buffer[est_i][1][1];
				est->gps_corr[2][1] = est->gps.vel_ned[2] - est->pos_est_buffer[est_i][2][1];
			}else{
				est->gps_corr[0][1] = 0.0f;
				est->gps_corr[1][1] = 0.0f;
				est->gps_corr[2][1] = 0.0f;
			}
			memcpy(est->gps_dcm, est->dcm_buffer[est_i], 9 * sizeof(float));
			est->w_gps_xy = GPS_EPH_EPV_MIN / fmaxf(GPS_EPH_EPV_MIN, est->gps.eph);
			est->w_gps_z  = GPS_EPH_EPV_MIN / fmaxf(GPS_EPH_EPV_MIN, est->gps.epv);

		}else{
			if((est->gps.eph < GPS_EPH_EPV_VALID) && (est->gps.eph > 0.1f) && (est->gps.fix_type == 3) && (est->baro_valid == true)){
				map_projection_init(&(est->ref), est->gps.lat, est->gps.lon);
                INAV_DEBUG("[INAV]HOME pos inited:%f,%f,%f\n",est->gps.lat, est->gps.lon,est->gps.alt);
				est->ref_alt = est->gps.alt + est->z_est_ned[0];
				est->x_est_ned[0] = 0.0f;
				est->y_est_ned[0] = 0.0f;

				est->x_est_ned[1] = est->gps.vel_ned[0];
				est->y_est_ned[1] = est->gps.vel_ned[1];
				est->ref.init_done = true;
			}
            est->gps_corr[0][0] = 0.0f;
            est->gps_corr[1][0] = 0.0f;
            est->gps_corr[2][0] = 0.0f;
            est->gps_corr[0][1] = 0.0f;
            est->gps_corr[1][1] = 0.0f;
            est->gps_corr[2][1] = 0.0f;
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
		est->dis_groud = est->lidar_distance * est->dcm[2][2];
		
		if(est->terrain_should_update == true){
			est->terrain_should_update = false;
			est->terrain = est->z_est_ned[0] + est->dis_groud;
		}

		est->lidar_corr = est->terrain - est->dis_groud - est->z_est_ned[0];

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
			
			for (i = 0; i < 3; i++){
				est->flow_vel_ned[i] = 0.0f;
				for (j = 0; j < 3; j++) {
					est->flow_vel_ned[i] += est->dcm_buffer[est_i][i][j] * est->flow.vel_body[j];
				}
			}

			est->flow_corr[0] = est->flow_vel_ned[0] - est->pos_est_buffer[est_i][0][1];
			est->flow_corr[1] = est->flow_vel_ned[1] - est->pos_est_buffer[est_i][1][1];
			//printf(" N: %f %f\n",est->flow_vel_ned[0],est->flow_vel_ned[1]);
	
		}else{
			if(est->flow_valid == true){
				est->flow_valid = false;
				INAV_DEBUG("[inav]bad flow data\n");
			}
			est->flow_corr[0] = 0.0f;
			est->flow_corr[1] = 0.0f;
			est->flow_corr[2] = 0.0f;
			
		}
		
		est->flow_check_timer = 0.0f;
		est->flow_updated = false;
	}else{
		est->flow_check_timer += dt;
		if((est->flow_check_timer > INAV_FLOW_TIMEOUT) && (est->flow_valid == true)){
			est->flow_valid = false;
			est->flow_corr[0] = 0.0f;
			est->flow_corr[1] = 0.0f;
			est->flow_corr[2] = 0.0f;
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
		float offs_corr = est->gps_corr[2][0] * w_z_gps_p * dt;
		est->baro_offset += offs_corr;
		est->baro_corr_p += offs_corr;
	}	

	/* accelerometer bias correction for GPS (use buffered rotation matrix) */
	float accel_bias_corr[3] = { 0.0f, 0.0f, 0.0f };
	if (use_gps_xy) {
		accel_bias_corr[0] -= est->gps_corr[0][0] * w_xy_gps_p * w_xy_gps_p;
		accel_bias_corr[0] -= est->gps_corr[0][1] * w_xy_gps_v;
		accel_bias_corr[1] -= est->gps_corr[1][0] * w_xy_gps_p * w_xy_gps_p;
		accel_bias_corr[1] -= est->gps_corr[1][1] * w_xy_gps_v;
	}
	
	if (use_gps_z) {
		accel_bias_corr[2] -= est->gps_corr[2][0] * w_z_gps_p * w_z_gps_p;
		accel_bias_corr[2] -= est->gps_corr[2][1] * w_z_gps_v;
		// printf("accel_bias_corr_z:%+3.3f\n",accel_bias_corr[2]);
	}

	/* transform error vector from NED frame to body frame */
	for (i = 0; i < 3; i++) {
		float c = 0.0f;

		for (j = 0; j < 3; j++) {
			c += est->gps_dcm[j][i] * accel_bias_corr[j];
		}

		if (isfinite(c)) {
			est->acc_bias_body[i] += c * est->params.w_acc_bias * dt;
		}
	}

	if (use_flow_xy) {
		accel_bias_corr[0] = -est->flow_corr[0] * est->params.w_xy_flow_v ;
		accel_bias_corr[1] = -est->flow_corr[1] * est->params.w_xy_flow_v;
		accel_bias_corr[2] = 0.0f;
	}

	/* transform error vector from NED frame to body frame */
	for (i = 0; i < 3; i++) {
		float c = 0.0f;

		for (j = 0; j < 3; j++) {
			c += est->dcm[j][i] * accel_bias_corr[j];
		}

		if (isfinite(c)) {
			est->acc_bias_body[i] += c * est->params.w_acc_bias * dt;
		}
	}

	accel_bias_corr[0] = 0.0f;
	accel_bias_corr[1] = 0.0f;
	accel_bias_corr[2] = 0.0f;

	/*  predict xyz by accel */
	inav_inertial_filter_predict(dt, est->z_est_ned, est->acc_ned[2]);
	inav_inertial_filter_predict(dt, est->x_est_ned, est->acc_ned[0] * est->params.w_xy_acc);
	inav_inertial_filter_predict(dt, est->y_est_ned, est->acc_ned[1] * est->params.w_xy_acc);
	/*  end of predict xyz by accel */

	/* correct  z by baro or lidar */ 
	
	if (est->lidar_valid){
		accel_bias_corr[2] -= est->lidar_corr * est->params.w_z_lidar * est->params.w_z_lidar;
	} else {
		accel_bias_corr[2] -= est->baro_corr_p * est->params.w_z_p_baro * est->params.w_z_p_baro;
	}
	
	for (i = 0; i < 3; i++) {
		float c = 0.0f;

		for (j = 0; j < 3; j++) {
			c += est->dcm[j][i] * accel_bias_corr[j];
		}

		if (isfinite(c)) {
			est->acc_bias_body[i] += c * est->params.w_acc_bias * dt;
		}
	}


	if (est->lidar_valid){
		inav_inertial_filter_correct(est->lidar_corr, dt, est->z_est_ned, 0, est->params.w_z_lidar);
	} else {
		inav_inertial_filter_correct(est->baro_corr_p, dt, est->z_est_ned, 0, est->params.w_z_p_baro);
		inav_inertial_filter_correct(est->baro_corr_v, dt, est->z_est_ned, 1, est->params.w_z_v_baro);
	}
	
	if (use_gps_z) {
		est->epv = fminf(est->epv, est->gps.epv);

		inav_inertial_filter_correct(est->gps_corr[2][0], dt, est->z_est_ned, 0, w_z_gps_p);
		inav_inertial_filter_correct(est->gps_corr[2][1], dt, est->z_est_ned, 1, w_z_gps_v);
	}

	if (!(isfinite(est->z_est_ned[0]) && isfinite(est->z_est_ned[1]))) {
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
			inav_inertial_filter_correct(est->flow_corr[0], dt, est->x_est_ned, 1, est->params.w_xy_flow_v);
			inav_inertial_filter_correct(est->flow_corr[1], dt, est->y_est_ned, 1, est->params.w_xy_flow_v);

			//w_xy_gps_v *= 0.5f;
			if (isfinite(est->x_est_ned[0]) && isfinite(est->x_est_ned[1]) && isfinite(est->y_est_ned[0]) && isfinite(est->y_est_ned[1])) {
				vel_valid = true;
			}else{
				INAV_DEBUG("[INAV]Bad estimation for xy!\n");
			}
		}
		
		if (use_gps_xy) {
			est->eph = fminf(est->eph, est->gps.eph);

			inav_inertial_filter_correct(est->gps_corr[0][0], dt, est->x_est_ned, 0, w_xy_gps_p);
			inav_inertial_filter_correct(est->gps_corr[1][0], dt, est->y_est_ned, 0, w_xy_gps_p);

			if (est->gps.vel_valid ) {
				inav_inertial_filter_correct(est->gps_corr[0][1], dt, est->x_est_ned, 1, w_xy_gps_v);
				inav_inertial_filter_correct(est->gps_corr[1][1], dt, est->y_est_ned, 1, w_xy_gps_v);
			}

			if (isfinite(est->x_est_ned[0]) && isfinite(est->x_est_ned[1]) && isfinite(est->y_est_ned[0]) && isfinite(est->y_est_ned[1])) {
				pos_valid = true;
				vel_valid = true;
			}else{
				INAV_DEBUG("[INAV]Bad estimation for xy!\n");
			}
		}

		/* calculate position by integrating velocity of flow when only vel is available */
		if(pos_valid == false && vel_valid == true){
			est->x_est_ned[0] += est->x_est_ned[1] * dt;
			est->y_est_ned[0] += est->y_est_ned[1] * dt;
		}
		
		est->pos_xy_est_valid = pos_valid;
		est->vel_xy_est_valid = vel_valid;	
	}else{
		est->pos_xy_est_valid = false;
		est->vel_xy_est_valid = false;
		memset(&(est->x_est_ned),0,sizeof(est->x_est_ned));
		memset(&(est->y_est_ned),0,sizeof(est->y_est_ned));
	}
	/* end of correct  xy by gps  or flow*/
	
	if (dt > (INAV_UPDATE_INTERVAL - 0.001f)) {
		/* push current estimate to buffer */
		est->pos_est_buffer[est->buf_w_ptr][0][0] = est->x_est_ned[0];
		est->pos_est_buffer[est->buf_w_ptr][0][1] = est->x_est_ned[1];
		est->pos_est_buffer[est->buf_w_ptr][1][0] = est->y_est_ned[0];
		est->pos_est_buffer[est->buf_w_ptr][1][1] = est->y_est_ned[1];
		est->pos_est_buffer[est->buf_w_ptr][2][0] = est->z_est_ned[0];
		est->pos_est_buffer[est->buf_w_ptr][2][1] = est->z_est_ned[1];

		/* push current rotation matrix to buffer */
		memcpy(est->dcm_buffer[est->buf_w_ptr], est->dcm, sizeof(est->dcm));

		est->buf_w_ptr++;
		if (est->buf_w_ptr >= INAV_EST_BUF_SIZE) {
			est->buf_w_ptr = 0;
		}
	}

	
}

void inav_get_local_pos(inav_estimator *est,inav_local_pos *lp)
{
	lp->pos[0] = est->x_est_ned[0];
	lp->pos[1] = est->y_est_ned[0];
	lp->pos[2] = est->z_est_ned[0];

	lp->vel[0] = est->x_est_ned[1];
	lp->vel[1] = est->y_est_ned[1];
	lp->vel[2] = est->z_est_ned[1];

	lp->acc[0] = est->acc_ned[0];
	lp->acc[1] = est->acc_ned[1];
	lp->acc[2] = est->acc_ned[2];

	lp->eph    = est->eph;
	lp->epv    = est->epv;

    memcpy(&(lp->ref),&(est->ref),sizeof(map_projection_reference_s));
	lp->pos_xy_valid = est->pos_xy_est_valid;
	lp->vel_xy_valid = est->vel_xy_est_valid;
	lp->pos_z_valid = est->pos_z_est_valid;
}



