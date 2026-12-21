/* [SWS_Adc_91000] AUTOSAR Classic Platform R25-11 ADC Driver - Adc_SetupResultBuffer Implementation (TC39x EVADC CPU0) */

#include "Adc_Internal.h"

/* [SWS_Adc_91000] 8.3.2 Initializes the group conversion result buffer pointer (Service ID: 0x0CU) */
Std_ReturnType Adc_SetupResultBuffer(
    Adc_GroupType Group,
    Adc_ValueGroupType* DataBufferPtr
)
{
    boolean Previous = Adc_Enter();
    Std_ReturnType RetVal = E_NOT_OK;

    /* [SWS_Adc_00434] [SWS_Adc_91005] Check if ADC driver has been initialized */
    if (Adc_DriverState == ADC_STATE_UNINIT)
    {
#if (ADC_DEV_ERROR_DETECT == STD_ON)
        (void)Det_ReportError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_SETUP_RESULT_BUFFER, ADC_E_UNINIT);
#endif
    }
    /* [SWS_Adc_00423] [SWS_Adc_91005] Validate requested ADC channel group ID */
    else if (Group >= ADC_MAX_GROUPS_PER_HW_UNIT)
    {
#if (ADC_DEV_ERROR_DETECT == STD_ON)
        (void)Det_ReportError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_SETUP_RESULT_BUFFER, ADC_E_PARAM_GROUP);
#endif
    }
    /* [SWS_Adc_00457] [SWS_Adc_91005] Validate application result buffer pointer */
    else if (DataBufferPtr == NULL_PTR)
    {
#if (ADC_DEV_ERROR_DETECT == STD_ON)
        (void)Det_ReportError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_SETUP_RESULT_BUFFER, ADC_E_PARAM_POINTER);
#endif
    }
    /* [SWS_Adc_00433] [SWS_Adc_91006] Report runtime error ADC_E_BUSY if group is not in ADC_IDLE state */
    else if (Adc_GroupRuntime[Group].GroupStatus != ADC_IDLE)
    {
        (void)Det_ReportRuntimeError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_SETUP_RESULT_BUFFER, ADC_E_BUSY);
    }
    else
    {
        /* [SWS_Adc_00420] Initialize group result buffer start address */
        Adc_GroupRuntime[Group].ResultBufferPtr = DataBufferPtr;
        Adc_GroupRuntime[Group].ResultIndex = 0U;
        RetVal = E_OK;
    }

    Adc_Leave(Previous);
    return RetVal;
}
