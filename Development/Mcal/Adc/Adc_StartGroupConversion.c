/* [SWS_Adc_00367] AUTOSAR Classic Platform R25-11 ADC Driver - Adc_StartGroupConversion Implementation (TC39x EVADC CPU0) */

#include "Adc_Internal.h"

/* [SWS_Adc_00367] 8.3.4 Starts the conversion of all channels of the requested ADC Channel group (Service ID: 0x02U) */
void Adc_StartGroupConversion(
    Adc_GroupType Group
)
{
    boolean Previous = Adc_Enter();
    /* [SWS_Adc_00294] [SWS_Adc_91005] Check if ADC driver has been initialized */
    if ((Adc_DriverState == ADC_STATE_UNINIT) || (Adc_ConfigPtr == NULL_PTR))
    {
#if (ADC_DEV_ERROR_DETECT == STD_ON)
        (void)Det_ReportError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_START_GROUP_CONVERSION, ADC_E_UNINIT);
#endif
    }
    /* [SWS_Adc_00125] [SWS_Adc_91005] Validate requested ADC channel group ID */
    else if (Group >= ADC_MAX_GROUPS_PER_HW_UNIT)
    {
#if (ADC_DEV_ERROR_DETECT == STD_ON)
        (void)Det_ReportError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_START_GROUP_CONVERSION, ADC_E_PARAM_GROUP);
#endif
    }
    /* [SWS_Adc_00424] [SWS_Adc_91005] Check if result buffer has been initialized for the group */
    else if (Adc_GroupRuntime[Group].ResultBufferPtr == NULL_PTR)
    {
#if (ADC_DEV_ERROR_DETECT == STD_ON)
        (void)Det_ReportError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_START_GROUP_CONVERSION, ADC_E_BUFFER_UNINIT);
#endif
    }
    /* [SWS_Adc_00133] [SWS_Adc_91005] Check if trigger source is configured as Software API (ADC_TRIGG_SRC_SW) */
    else if ((Adc_ConfigPtr != NULL_PTR) &&
             (Adc_ConfigPtr->AdcHwUnit.AdcGroup[Group].AdcGroupTriggSrc != ADC_TRIGG_SRC_SW))
    {
#if (ADC_DEV_ERROR_DETECT == STD_ON)
        (void)Det_ReportError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_START_GROUP_CONVERSION, ADC_E_WRONG_TRIGG_SRC);
#endif
    }
    else if (Adc_HardwareFault == TRUE)
    {
        (void)Det_ReportRuntimeError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_START_GROUP_CONVERSION, ADC_E_HARDWARE);
    }
    /* [SWS_Adc_00426] An unread one-shot result can be superseded. */
    else if (Adc_ActiveGroup != ADC_INVALID_GROUP_ID)
    {
        (void)Det_ReportRuntimeError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_START_GROUP_CONVERSION, ADC_E_BUSY);
    }
    else
    {
        Adc_ChannelType Channel = Adc_ConfigPtr->AdcHwUnit.AdcGroup[Group].AdcChannel.AdcChannelId;

        Adc_GroupRuntime[Group].ResultIndex = 0U;
        Adc_GroupRuntime[Group].GroupStatus = ADC_BUSY;
        Adc_ActiveGroup = Group;
        Adc_RequestId++;

        /* One immediate Q0 entry. RF and EXTR remain clear. */
#ifdef ADC_HOST_TEST
        Adc_InterruptEnabled = TRUE;
        G0QMR0.B.FLUSH = 0U;
        G0QINR0 = Channel;
        Adc_RequestPending = TRUE;
#else
        IfxSrc_enable(&SRC_VADC_G9_SR0);
        IfxEvadc_addToQueue(&MODULE_EVADC.G[9], (IfxEvadc_ChannelId)Channel, IfxEvadc_RequestSource_queue0, 0U);
#endif
    }
    Adc_Leave(Previous);
}
