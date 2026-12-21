#ifndef ADC_TEST_H
#define ADC_TEST_H

#include "Adc_Internal.h"
#include "Adc_PBcfg.h"
#include <assert.h>

extern uint32 NotifySensor_CallCount;
extern boolean NotifySensor_Published;
extern void Test_ExpectError(uint8 Service, uint8 Error, boolean Runtime);
extern void Test_NoErrors(void);

extern void Test_Adc_Init(void);
extern void Test_Adc_SetupResultBuffer(void);
extern void Test_Adc_StartGroupConversion(void);
extern void Test_Adc_StopGroupConversion(void);
extern void Test_Adc_ReadGroup(void);
extern void Test_Adc_EnableGroupNotification(void);
extern void Test_Adc_GetGroupStatus(void);
extern void Test_Adc_StartGroupConversion_Hardware(void);
extern void Test_Adc_SetupResultBuffer_BeforeInit(void);
extern void Test_Adc_StartGroupConversion_BeforeInit(void);
extern void Test_Adc_StopGroupConversion_BeforeInit(void);
extern void Test_Adc_ReadGroup_BeforeInit(void);
extern void Test_Adc_EnableGroupNotification_BeforeInit(void);
extern void Test_Adc_GetGroupStatus_BeforeInit(void);
extern void Test_Adc_StartGroupConversion_NoBuffer(void);
#endif
