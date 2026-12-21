#include "Test.h"

void Test_Adc_StopGroupConversion_BeforeInit(void)
{
    Adc_StopGroupConversion(0U);
    Test_ExpectError(3U, 0x0AU, FALSE);
}

void Test_Adc_StopGroupConversion(void)
{
    static Adc_ValueGroupType Buffer[3] = { 17U, 0U, 29U };

    Adc_StopGroupConversion(ADC_MAX_GROUPS_PER_HW_UNIT);
    Test_ExpectError(3U, 0x15U, FALSE);
    assert(Adc_SetupResultBuffer(1U, &Buffer[1]) == E_OK);
    uint32 LateRequest;
    Adc_ValueGroupType Result = 11U;

    Adc_StopGroupConversion(1U);
    Test_ExpectError(3U, 12U, TRUE);
    Adc_EnableGroupNotification(1U);
    Adc_StartGroupConversion(1U);
    LateRequest = Adc_RequestId;
    Adc_StopGroupConversion(1U);
    assert(!Adc_RequestPending && !Adc_InterruptEnabled && G0QMR0.B.FLUSH);
    assert(!Adc_GroupRuntime[1].NotificationEnabled && (Adc_GetGroupStatus(1U) == ADC_IDLE));
    assert(Adc_ReadGroup(1U, &Result) == E_NOT_OK);
    Test_ExpectError(4U, 12U, TRUE);
    assert(Result == 11U);
    Adc_StartGroupConversion(1U);
    Adc_ConversionComplete(LateRequest, 66U);
    assert((Buffer[1] == 0U) && (Adc_GetGroupStatus(1U) == ADC_BUSY));
    Adc_ConversionComplete(Adc_RequestId, 77U);
    assert((Buffer[1] == 77U) && (NotifySensor_CallCount == 1UL));
    Adc_StartGroupConversion(0U);
    Adc_StopGroupConversion(1U);
    assert(Adc_RequestPending && Adc_InterruptEnabled && (Adc_GetGroupStatus(0U) == ADC_BUSY));
    Adc_ConversionComplete(Adc_RequestId, 42U);
    assert((Adc_ReadGroup(0U, &Result) == E_OK) && (Result == 42U));
    Adc_ConverterStuck = TRUE;
    Adc_StartGroupConversion(1U);
    Adc_StopGroupConversion(1U);
    Test_ExpectError(3U, 0x81U, TRUE);
    Adc_StartGroupConversion(0U);
    Test_ExpectError(2U, 0x81U, TRUE);
    assert(!Adc_InterruptEnabled);
    assert((Buffer[0] == 17U) && (Buffer[2] == 29U));
}
