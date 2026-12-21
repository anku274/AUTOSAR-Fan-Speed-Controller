#ifndef FAN_H
#define FAN_H
#include "Adc.h"
static inline bool Fan_update(void (*pwmPercent)(uint8_t))
{
    Adc_ValueGroupType sample;
    if (!pwmPercent || Adc_ReadGroup(0, &sample) != E_OK) return false;
    pwmPercent((uint8_t)((sample * 100UL + 2047UL) / 4095UL));
    return true;
}
#endif
