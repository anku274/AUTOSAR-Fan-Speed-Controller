#include "Test.h"

void Test_Adc_EnableGroupNotification_BeforeInit(void)
{
    Adc_EnableGroupNotification(0U);
    Test_ExpectError(7U, 0x0AU, FALSE);
}

void Test_Adc_EnableGroupNotification(void)
{
    static Adc_ValueGroupType Buffer[3] = { 17U, 0U, 29U };

    Adc_EnableGroupNotification(ADC_MAX_GROUPS_PER_HW_UNIT);
    Test_ExpectError(7U, 0x15U, FALSE);
    assert(Adc_SetupResultBuffer(1U, &Buffer[1]) == E_OK);
    Adc_EnableGroupNotification(0U);
    Test_ExpectError(7U, 0x18U, FALSE);
    Adc_EnableGroupNotification(1U);
    Adc_EnableGroupNotification(1U);
    assert(!Adc_InterruptEnabled);
    Adc_StartGroupConversion(1U);
    Adc_ConversionComplete(Adc_RequestId, 88U);
    Adc_ConversionComplete(Adc_RequestId, 99U);
    assert(NotifySensor_Published && (NotifySensor_CallCount == 1UL));
    assert(Buffer[1] == 88U);
    Adc_StopGroupConversion(1U);
    assert(!Adc_GroupRuntime[1].NotificationEnabled);
    assert((Buffer[0] == 17U) && (Buffer[2] == 29U));
}
