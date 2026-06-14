#include "modulation.h"

int32_t MOD_AM_TX_Init(MOD_AM_TX_Handle_t *pHandle, float carrier_frequency, float carrier_ampl, float modulation_depth) {
    OSC_Init(&pHandle->local_oscillator, carrier_ampl, 0.5f, carrier_frequency, OSC_Type_SinCompute);
    pHandle->modulation_depth = modulation_depth;
    pHandle->carrier_ampl = carrier_ampl;

    return 0;
}

float MOD_AM_TX_Calc(MOD_AM_TX_Handle_t *pHandle, float x) {
    return OSC_CalcValueF(&pHandle->local_oscillator) * (x * pHandle->modulation_depth + 1);
}

int32_t MOD_PM_TX_Init(MOD_PM_TX_Handle_t *pHandle, float carrier_frequency, float carrier_ampl, float phase_deviation) {
    pHandle->phase_deviation = phase_deviation;
    pHandle->carrier_ampl = carrier_ampl;
    pHandle->carrier_frequency = carrier_frequency;
    pHandle->carrier_phase = 0.0f;

    return 0;
}

float MOD_PM_TX_Calc(MOD_PM_TX_Handle_t *pHandle, float x) {
    pHandle->carrier_phase += pHandle->carrier_frequency / CODEC_fs * PDSP_2PI;
    while(pHandle->carrier_phase > PDSP_2PI) 
        pHandle->carrier_phase -= PDSP_2PI;

    return pHandle->carrier_ampl * sin(pHandle->carrier_phase + x * pHandle->phase_deviation);
}

int32_t MOD_FM_TX_Init(MOD_FM_TX_Handle_t *pHandle, float carrier_frequency, float carrier_ampl, float max_deviation) {
    pHandle->max_deviation = max_deviation;
    pHandle->carrier_ampl = carrier_ampl;
    pHandle->carrier_frequency = carrier_frequency;
    pHandle->carrier_phase = 0.0f;

    return 0;
}

float MOD_FM_TX_Calc(MOD_FM_TX_Handle_t *pHandle, float x) {
    pHandle->carrier_phase += (pHandle->carrier_frequency + x * pHandle->max_deviation) / CODEC_fs * PDSP_2PI;
    while(pHandle->carrier_phase > PDSP_2PI) 
        pHandle->carrier_phase -= PDSP_2PI;

    return pHandle->carrier_ampl * sin(pHandle->carrier_phase);
}

//-----------------

int32_t MOD_BitSampler_Init(MOD_BitSampler_Handle_t *pHandle, uint8_t *data, uint8_t bit_count, float symbol_time){
    pHandle->bit_index = 0;
    pHandle->bit_time = 0;
    pHandle->symbol_time = symbol_time;
    pHandle->bit_count = bit_count;
    pHandle->data_to_send = data;

    return 0;
}

uint8_t MOD_BitSampler_GetSample(MOD_BitSampler_Handle_t *pHandle) {
    uint8_t result = pHandle->data_to_send[pHandle->bit_index] != 0;

    pHandle->bit_time += 1 / CODEC_fs;
    if(pHandle->bit_time > pHandle->symbol_time) {
        pHandle->bit_time = 0;
        pHandle->bit_index++;
        if(pHandle->bit_index >= pHandle->bit_count)
            pHandle->bit_index = 0;
    }

    return result;
}

int32_t MOD_ASK_TX_Init(MOD_ASK_TX_Handle_t *pHandle, float carrier_frequency, float carrier_ampl, float a0, float a1, uint8_t *data, uint8_t bit_count, uint8_t cpps) {
    OSC_Init(&pHandle->local_oscillator, carrier_ampl, 0.5f, carrier_frequency, OSC_Type_SinCompute);
    pHandle->carrier_ampl = carrier_ampl;
    pHandle->a0 = a0;
    pHandle->a1 = a1;
    MOD_BitSampler_Init(&pHandle->bit_sampler, data, bit_count, cpps * 1 / carrier_frequency);

    return 0;
}

float MOD_ASK_TX_Calc(MOD_ASK_TX_Handle_t *pHandle) {
    const uint8_t bit_value = MOD_BitSampler_GetSample(&pHandle->bit_sampler);
    return OSC_CalcValueF(&pHandle->local_oscillator) * (bit_value ? pHandle->a0 : pHandle->a1);
}

int32_t MOD_PSK_TX_Init(MOD_PSK_TX_Handle_t *pHandle, float carrier_frequency, float carrier_ampl, uint8_t *data, uint8_t bit_count, uint8_t cpps) {
    OSC_Init(&pHandle->local_oscillator, carrier_ampl, 0.5f, carrier_frequency, OSC_Type_SinCompute);
    MOD_BitSampler_Init(&pHandle->bit_sampler, data, bit_count, cpps * 1 / carrier_frequency);
    return 0;
}

float MOD_PSK_TX_Calc(MOD_PSK_TX_Handle_t *pHandle) {
    const uint8_t bit_value = MOD_BitSampler_GetSample(&pHandle->bit_sampler);
    return OSC_CalcValueF(&pHandle->local_oscillator) * (bit_value ? -1 : 1);
}

int32_t MOD_FSK_TX_Init(MOD_FSK_TX_Handle_t *pHandle, float carrier_ampl, float f0, float f1, uint8_t *data, uint8_t bit_count, float symbol_time) {
    OSC_Init(&pHandle->local_oscillator, carrier_ampl, 0.5f, 0, OSC_Type_SinCompute);
    MOD_BitSampler_Init(&pHandle->bit_sampler, data, bit_count, symbol_time);
    pHandle->f0 = f0;
    pHandle->f1 = f1;
    return 0;
}

float MOD_FSK_TX_Calc(MOD_FSK_TX_Handle_t *pHandle) {
    const uint8_t bit_value = MOD_BitSampler_GetSample(&pHandle->bit_sampler);
    OSC_SetFrequency(&pHandle->local_oscillator, (bit_value ? pHandle->f0 : pHandle->f1));
    return OSC_CalcValueF(&pHandle->local_oscillator);
}

int32_t MOD_AM_RX_Init(MOD_AM_RX_Handle_t *pHandle, float lp_freq) {
    FILTER_FIR_CalculateCoefficientsLowPassFloat(pHandle->coefficients, AM_RX_FILTER_LENGTH, lp_freq, CODEC_fs);
    FILTER_FIR_InitFloat(&pHandle->filter, pHandle->coefficients, AM_RX_FILTER_LENGTH, FILTER_FIR_BufferType_Index);
    return 0;
}

float MOD_AM_RX_Calc(MOD_AM_RX_Handle_t *pHandle, float x) {
    float filtered = FILTER_FIR_CalcValueFloat(&pHandle->filter, x*x);
    return sqrt(filtered);
}