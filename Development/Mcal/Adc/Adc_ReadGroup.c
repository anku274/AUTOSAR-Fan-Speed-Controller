/* [SWS_Adc_00369] Adc_ReadGroup */

#include "Adc_Internal.h"

Std_ReturnType Adc_ReadGroup(
    Adc_GroupType Group,
    Adc_ValueGroupType* DataBufferPtr
)
{
    Std_ReturnType RetVal = E_NOT_OK;
    boolean Previous = Adc_Enter();

    if (Adc_DriverState == ADC_STATE_UNINIT)
    {
        (void)Det_ReportError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_READ_GROUP, ADC_E_UNINIT);
    }
    else if (Group >= ADC_MAX_GROUPS_PER_HW_UNIT)
    {
        (void)Det_ReportError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_READ_GROUP, ADC_E_PARAM_GROUP);
    }
    else if (DataBufferPtr == NULL_PTR)
    {
        (void)Det_ReportError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_READ_GROUP, ADC_E_PARAM_POINTER);
    }
    else if (Adc_GroupRuntime[Group].GroupStatus == ADC_IDLE)
    {
        (void)Det_ReportRuntimeError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_READ_GROUP, ADC_E_IDLE);
    }
    /* [SWS_Adc_00330] Consume exactly one complete software-triggered sample. */
    else if ((Adc_GroupRuntime[Group].GroupStatus == ADC_STREAM_COMPLETED) &&
             (Adc_GroupRuntime[Group].ResultIndex == 1U))
    {
        DataBufferPtr[0] = Adc_GroupRuntime[Group].ResultBufferPtr[0];
        Adc_GroupRuntime[Group].ResultIndex = 0U;
        Adc_GroupRuntime[Group].GroupStatus = ADC_IDLE;
        RetVal = E_OK;
    }
    Adc_Leave(Previous);
    return RetVal;
}
