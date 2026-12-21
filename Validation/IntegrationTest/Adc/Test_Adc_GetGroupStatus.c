#include "Test.h"

void Test_Adc_GetGroupStatus_BeforeInit(void)
{
    assert(Adc_GetGroupStatus(0U) == ADC_IDLE);
    Test_ExpectError(9U, 0x0AU, FALSE);
}

void Test_Adc_GetGroupStatus(void)
{
    static Adc_ValueGroupType Buffer[3] = { 17U, 0U, 29U };

    assert(Adc_GetGroupStatus(ADC_MAX_GROUPS_PER_HW_UNIT) == ADC_IDLE);
    Test_ExpectError(9U, 0x15U, FALSE);
    assert(Adc_SetupResultBuffer(1U, &Buffer[1]) == E_OK);
    assert(Adc_GetGroupStatus(1U) == ADC_IDLE);
    Adc_StartGroupConversion(1U);
    assert(Adc_GetGroupStatus(1U) == ADC_BUSY);
    assert(G0QINR0 == 1UL);
    Adc_ConversionComplete(Adc_RequestId, 123U);
    assert(Adc_GetGroupStatus(1U) == ADC_STREAM_COMPLETED);
    assert(NotifySensor_CallCount == 0UL);
    Adc_StopGroupConversion(1U);
    assert(Adc_GetGroupStatus(1U) == ADC_IDLE);
    assert((Buffer[0] == 17U) && (Buffer[2] == 29U));
}
