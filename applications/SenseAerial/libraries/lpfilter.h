
#ifndef _LOWPASSFILTER2P_H_
#define _LOWPASSFILTER2P_H_

#include <mathlib.h>

struct lpfilter_s{
	float cutoff_freq;
	float a_lp2p[3];
	float b_lp2p[3];
	float delay_element_1;		// buffered sample -1
	float delay_element_2;		// buffered sample -2
};

void  lpfilter_init(struct lpfilter_s *filter_param, float sample_freq, float cutoff_freq);

float lpfilter_update(struct lpfilter_s *filter_param, float rawdata);


#endif


