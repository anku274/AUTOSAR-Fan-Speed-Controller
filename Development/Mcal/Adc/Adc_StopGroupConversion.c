/* [SWS_Adc_00368] Adc_StopGroupConversion */

#include "Adc_Internal.h"

boolean Adc_FlushQueue(void)
{
#ifdef ADC_HOST_TEST
    Adc_InterruptEnabled = FALSE;
    G0QMR0.B.FLUSH = 1U;
    Adc_RequestPending = FALSE;
    return (Adc_ConverterStuck == FALSE);
#else
    uint32 Remaining = 100000UL;
    Ifx_EVADC_G_REFCLR Clear = { 0 };

    IfxSrc_disable(&SRC_VADC_G9_SR0);
    IfxEvadc_clearQueue(&MODULE_EVADC.G[9], TRUE, IfxEvadc_RequestSource_queue0);
    __dsync();
    while (EVADC_G9ARBCFG.B.BUSY != 0U)
    {
        if (--Remaining == 0UL)
        {
            return FALSE;
        }
    }
    (void)EVADC_G9RES11.U;
    Clear.B.REV11 = 1U;
    EVADC_G9REFCLR.U = Clear.U;
    IfxSrc_clearRequest(&SRC_VADC_G9_SR0);
    return TRUE;
#endif
}

void Adc_StopGroupConversion(
    Adc_GroupType Group
)
{
    boolean Previous = Adc_Enter();

    if (Adc_DriverState == ADC_STATE_UNINIT)
    {
        (void)Det_ReportError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_STOP_GROUP_CONVERSION, ADC_E_UNINIT);
    }
    else if (Group >= ADC_MAX_GROUPS_PER_HW_UNIT)
    {
        (void)Det_ReportError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_STOP_GROUP_CONVERSION, ADC_E_PARAM_GROUP);
    }
    else if (Adc_ConfigPtr->AdcHwUnit.AdcGroup[Group].AdcGroupTriggSrc != ADC_TRIGG_SRC_SW)
    {
        (void)Det_ReportError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_STOP_GROUP_CONVERSION, ADC_E_WRONG_TRIGG_SRC);
    }
    else if (Adc_GroupRuntime[Group].GroupStatus == ADC_IDLE)
    {
        (void)Det_ReportRuntimeError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_STOP_GROUP_CONVERSION, ADC_E_IDLE);
    }
    else
    {
        /* Another group may own Q0 while this group's result awaits a read. */
        if (Adc_ActiveGroup == Group)
        {
            Adc_ActiveGroup = ADC_INVALID_GROUP_ID;
            if (Adc_FlushQueue() == FALSE)
            {
                Adc_HardwareFault = TRUE;
                (void)Det_ReportRuntimeError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_STOP_GROUP_CONVERSION, ADC_E_HARDWARE);
            }
        }
        Adc_GroupRuntime[Group].ResultIndex = 0U;
        Adc_GroupRuntime[Group].NotificationEnabled = FALSE;
        Adc_GroupRuntime[Group].GroupStatus = ADC_IDLE;
    }
    Adc_Leave(Previous);
}
