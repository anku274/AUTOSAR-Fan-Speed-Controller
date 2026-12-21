#ifndef FAN_ADC_H
#define FAN_ADC_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

typedef uint16_t Adc_GroupType;
typedef uint16_t Adc_ValueGroupType;
typedef uint8_t Std_ReturnType;
enum { E_OK, E_NOT_OK };
typedef enum { ADC_IDLE, ADC_BUSY, ADC_COMPLETED, ADC_STREAM_COMPLETED } Adc_StatusType;
typedef struct {
    uint8_t hardwareGroup, channel, resolution;
    uint16_t sampleNs;
    void (*notify)(void);
} Adc_ConfigType;

enum {
    ADC_E_UNINIT = 0x0A, ADC_E_BUSY, ADC_E_IDLE, ADC_E_ALREADY_INITIALIZED,
    ADC_E_PARAM_POINTER = 0x14, ADC_E_PARAM_GROUP,
    ADC_E_NOTIF_CAPABILITY = 0x18, ADC_E_BUFFER_UNINIT,
    FAN_E_CONFIG = 0x80, FAN_E_HARDWARE
};
extern const Adc_ConfigType FanConfig;
void Adc_Init(const Adc_ConfigType *config);
Std_ReturnType Adc_SetupResultBuffer(Adc_GroupType group, Adc_ValueGroupType *buffer);
void Adc_StartGroupConversion(Adc_GroupType group);
void Adc_StopGroupConversion(Adc_GroupType group);
Std_ReturnType Adc_ReadGroup(Adc_GroupType group, Adc_ValueGroupType *out);
void Adc_EnableGroupNotification(Adc_GroupType group);
Adc_StatusType Adc_GetGroupStatus(Adc_GroupType group);
#endif
