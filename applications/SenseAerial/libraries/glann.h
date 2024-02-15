#ifndef _GLANN_H_
#define _GLANN_H_

#include "litos.h"

typedef float (*function)(float f);

#define glann_malloc       lt_malloc
#define glann_free         lt_free

struct glann_neure_s{ 
    function act_fun;
    function dev_fun;
    float input;
    float output;
    float goal;
};

struct glann_layer_s{
    struct glann_neure_s *neures;
    int nuere_num;
};

struct glann_weight_s{
    float *w;
    int current_layer_num;
    int forward_layer_num;
};

struct glann_network_s{
    int layer_num;
    struct glann_layer_s  *layers;
    struct glann_weight_s *weights;

    float learn_rate;
};


struct glann_iodata_s{
    float *input;
    float *output;
    float *probability;
    int    input_size;
    int    output_size;
};


void glann_weight_init(struct glann_weight_s *weight)
{
    int i,j;
    if(weight->w == NULL){
        return;
    }

    if(weight->current_layer_num == 0 || weight->forward_layer_num == 0){
        return;
    }

    for(i = 0; i < weight->current_layer_num; i++){
        for(j = 0; j < weight->forward_layer_num; j++){

            glann_weight_set(weight,i,j, (float)(rand() % 10000) / 10000.f);
        }
    }

}

__INLINE float glann_weight_get(struct glann_weight_s *weight, int neure_of_current, int neure_of_forward)
{
    return weight->w[neure_of_current * weight->current_layer_num + neure_of_forward];
}

__INLINE void glann_weight_set(struct glann_weight_s *weight, int neure_of_current, int neure_of_forward, float nw)
{
    weight->w[neure_of_current * weight->current_layer_num + neure_of_forward] = nw;
}

float LeakyReLU(float input)
{
    if(input > 0){
        return input;
    }
    return 0.01f * input;
}

float DevLeakyReLU(float input)
{
    if(input > 0){
        return 1.f;
    }
    return 0.01f;
}

int glann_network_create(struct glann_network_s *network, int *layers_describe, int layers_num)
{
    int i,j;

    if(layers_num < 2){
        return -1;
    }

    for(i = 0; i < layers_num; i++){
        if(layers_describe[i] < 1){
            return -2;
        }
    }

    network->layer_num = layers_num;
    network->layers    = (struct glann_layer_s  *)glann_malloc(network->layer_num * sizeof(struct glann_layer_s));
    network->weights   = (struct glann_weight_s *)glann_malloc((network->layer_num - 1) * sizeof(struct glann_weight_s));

    if(network->layers == NULL){
        return -3;
    }

    if(network->weights == NULL){
        glann_free(network->layers);
        return -4;
    }

    for(i = 0; i < network->layer_num; i++){
        network->layers[i].nuere_num = layers_describe[i];
        network->layers[i].neures    = (struct glann_neure_s *)glann_malloc(network->layers[i].nuere_num * sizeof(struct glann_neure_s));

        if(network->layers[i].neures == NULL){

            for(j = 0; j < i; j++){
                if(network->layers[j].neures != NULL){
                    glann_free(network->layers[j].neures);
                }
            }

            glann_free(network->layers);
            glann_free(network->weights);
            return -5;
        }

        for(j = 0; j < network->layers[i].nuere_num; j++){
            network->layers[i].neures[j].act_fun = LeakyReLU;
            network->layers[i].neures[j].dev_fun = DevLeakyReLU;
        }
    }

    for(i = 0; i < network->layer_num - 1; i++){
        network->weights[i].forward_layer_num = network->layers[i].nuere_num;
        network->weights[i].current_layer_num = network->layers[i-1].nuere_num;
        network->weights[i].w                 = (float *)glann_malloc(network->weights[i].forward_layer_num * network->weights[i].current_layer_num * sizeof(float));

        if(network->layers[i].neures == NULL){

            glann_free(network->layers);
            glann_free(network->weights);
            
            for(j = 0; j < network->layer_num; j++){
                glann_free(network->layers[j].neures);
            }

            for(j = 0; j < i; j++){
                if(network->weights[i].w != NULL){
                    glann_free(network->weights[i].w);
                }
            }
            return -6;
        }
    }
    

    
    return 0;
}


int glann_network_run(struct glann_network_s *network, struct glann_iodata_s *dat)
{
    int i,j,k;
    struct glann_layer_s *input_layer = network->layers;

    if(input_layer == NULL){
        return -1;
    }

    if(dat->input_size != input_layer->nuere_num){
        return -2;
    }

    if(dat->output_size != network->layers[network->layer_num - 1].nuere_num){
        return -3;
    }

    for(i = 0;i < input_layer->nuere_num;i++){
        input_layer->neures[i].input = dat->input[i];
        input_layer->neures[i].output = input_layer->neures[i].act_fun(input_layer->neures->input);
    }

    for(i = 1;i < network->layer_num; i++){
        struct glann_layer_s *current_layer = &(network->layers[i]);
        struct glann_layer_s *forward_layer = &(network->layers[i-1]);
        struct glann_weight_s *weights      = &(network->weights[i-1]);

        for(j = 0;j < current_layer->nuere_num;j++){
            current_layer->neures[j].input = 0;
            for(k = 0; k < forward_layer->nuere_num; k++){
                current_layer->neures[j].input += forward_layer->neures[j].output * glann_weight_get(weights,j,k);
            }
            current_layer->neures[j].output = current_layer->neures->act_fun(current_layer->neures[j].input);
        }
    }

    float total_result = 0;

    for(i = 0; i < dat->output_size; i++){
        dat->output[i] = network->layers[network->layer_num - 1].neures[i].output;
        total_result += dat->output[i];
    }

    if(total_result < 1e-10f){
        return -4;
    }


    for(i = 0; i < dat->output_size; i++){
        dat->probability[i] = dat->output[i] / total_result;
    }

    return 0;
    

}

int glann_network_train(struct glann_network_s *network, struct glann_iodata_s *dat)
{
    int i,j,k;

    struct glann_layer_s *output_layer = &(network->layers[network->layer_num-1]);
    if(output_layer->nuere_num != dat->output_size){
        return -1;
    }

    for(i = 0; i < output_layer->nuere_num; i++){
        output_layer->neures[i].goal = dat->output[i];
    }

    glann_network_run(network,dat);

    struct glann_layer_s  *current_layer = &(network->layers[network->layer_num-1]);
    struct glann_layer_s  *forward_layer = &(network->layers[network->layer_num-2]);
    struct glann_weight_s *weight        = &(network->weights[network->layer_num-2]);

    for(j = 0; j < current_layer->nuere_num; j++){
        struct glann_neure_s *neu = &(current_layer->neures[j]);
        float sigma =  neu->dev_fun(neu->output) * (neu->goal - neu->output);
        sigma *= network->learn_rate;
        for(k = 0; k < forward_layer->nuere_num; k++){   
            float w = glann_weight_get(weight,j,k);
            w += sigma * forward_layer->neures[k].output;
            glann_weight_set(weight,j,k,w);
        }
    }
    
    for(i = network->layer_num-2; i > 0; i++){
        struct glann_layer_s  *forward_layer   = &(network->layers[i-1]);
        struct glann_layer_s  *current_layer   = &(network->layers[i]);
        struct glann_layer_s  *backward_layer  = &(network->layers[i+1]);

        struct glann_weight_s *current_weight  = &(network->weights[i-1]);
        struct glann_weight_s *backward_weight = &(network->weights[i]);

        for(j = 0; j < current_layer->nuere_num; j++){
            float sigma = 0;
            for(k = 0; k < backward_layer->nuere_num;k++){
                struct glann_neure_s *neu = &(backward_layer->neures[k]);
                sigma += glann_weight_get(backward_weight,k,j) * neu->dev_fun(neu->output) * (neu->goal - neu->output);
            }

            sigma = network->learn_rate * current_layer->neures[j].output * (1 - current_layer->neures[j].output) * sigma;
            
            current_layer->neures[j].goal = 0;
            for(k = 0; k < forward_layer->nuere_num; k++){   
                float w = glann_weight_get(weight,j,k);
                w += sigma * forward_layer->neures[k].output;
                current_layer->neures[j].goal += w * forward_layer->neures[k].output;
                glann_weight_set(weight,j,k,w);
            }

            current_layer->neures[j].goal = current_layer->neures[j].act_fun(current_layer->neures[j].goal);
        }
    }
}



#endif