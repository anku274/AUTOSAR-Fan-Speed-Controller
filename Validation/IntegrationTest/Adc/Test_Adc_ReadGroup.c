#include "Test.h"

void Test_Adc_ReadGroup_BeforeInit(void)
{
    assert(Adc_ReadGroup(0U, NULL_PTR) == E_NOT_OK);
    Test_ExpectError(4U, 0x0AU, FALSE);
}

void Test_Adc_ReadGroup(void)
{
    static Adc_ValueGroupType Buffer[3] = { 17U, 0U, 29U };

    assert(Adc_ReadGroup(ADC_MAX_GROUPS_PER_HW_UNIT, NULL_PTR) == E_NOT_OK);
    Test_ExpectError(4U, 0x15U, FALSE);
    assert(Adc_SetupResultBuffer(1U, &Buffer[1]) == E_OK);
    Adc_ValueGroupType Result = 19U;

    assert(Adc_ReadGroup(1U, NULL_PTR) == E_NOT_OK);
    Test_ExpectError(4U, 0x14U, FALSE);
    assert(Adc_ReadGroup(1U, &Result) == E_NOT_OK);
    Test_ExpectError(4U, 12U, TRUE);
    Adc_StartGroupConversion(1U);
    assert(Adc_ReadGroup(1U, &Result) == E_NOT_OK);
    assert(Result == 19U);
    Adc_ConversionComplete(Adc_RequestId, 0xFABCU);
    assert(Adc_ReadGroup(1U, &Result) == E_OK);
    assert((Result == 0xABCU) && (Adc_GetGroupStatus(1U) == ADC_IDLE));
    Adc_StartGroupConversion(1U);
    Adc_ConversionComplete(Adc_RequestId, 400U);
    Adc_StartGroupConversion(1U);
    assert(Adc_ReadGroup(1U, &Result) == E_NOT_OK);
    assert(Result == 0xABCU);
    Adc_ConversionComplete(Adc_RequestId, 4095U);
    assert(Adc_ReadGroup(1U, &Result) == E_OK);
    assert(Result == 4095U);
    assert(Adc_ReadGroup(1U, &Result) == E_NOT_OK);
    Test_ExpectError(4U, 12U, TRUE);
    assert((Buffer[0] == 17U) && (Buffer[2] == 29U));
}
