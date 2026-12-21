/* [SWS_Adc_91003] Adc_EnableGroupNotification */

#include "Adc_Internal.h"

void Adc_EnableGroupNotification(
    Adc_GroupType Group
)
{
    boolean Previous = Adc_Enter();

    if (Adc_DriverState == ADC_STATE_UNINIT)
    {
        (void)Det_ReportError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_ENABLE_GROUP_NOTIFICATION, ADC_E_UNINIT);
    }
    else if (Group >= ADC_MAX_GROUPS_PER_HW_UNIT)
    {
        (void)Det_ReportError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_ENABLE_GROUP_NOTIFICATION, ADC_E_PARAM_GROUP);
    }
    else if (Adc_ConfigPtr->AdcHwUnit.AdcGroup[Group].AdcNotification == NULL_PTR)
    {
        (void)Det_ReportError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_ENABLE_GROUP_NOTIFICATION, ADC_E_NOTIF_CAPABILITY);
    }
    else
    {
        Adc_GroupRuntime[Group].NotificationEnabled = TRUE;
    }
    Adc_Leave(Previous);
}

/* The completion interrupt is shared. Only the active owner publishes a result. */
void Adc_ConversionComplete(uint32 RequestId, Adc_ValueGroupType Result)
{
    Adc_NotificationType Callback = NULL_PTR;
    boolean Previous = Adc_Enter();
    Adc_GroupType Group = Adc_ActiveGroup;

    if ((Group < ADC_MAX_GROUPS_PER_HW_UNIT) && (RequestId == Adc_RequestId) &&
        (Adc_GroupRuntime[Group].GroupStatus == ADC_BUSY) &&
        (Adc_GroupRuntime[Group].ResultIndex == 0U))
    {
#ifdef ADC_HOST_TEST
        Adc_RequestPending = FALSE;
        Adc_InterruptEnabled = FALSE;
#else
        IfxSrc_disable(&SRC_VADC_G9_SR0);
#endif
        Adc_GroupRuntime[Group].ResultBufferPtr[0] = Result & 0x0FFFU;
        Adc_GroupRuntime[Group].ResultIndex = 1U;
        Adc_GroupRuntime[Group].GroupStatus = ADC_STREAM_COMPLETED;
        Adc_ActiveGroup = ADC_INVALID_GROUP_ID;
        if (Adc_GroupRuntime[Group].NotificationEnabled == TRUE)
        {
            Callback = Adc_ConfigPtr->AdcHwUnit.AdcGroup[Group].AdcNotification;
        }
    }
    Adc_Leave(Previous);

    if (Callback != NULL_PTR)
    {
        Callback();
    }
}

#ifndef ADC_HOST_TEST
IFX_INTERRUPT(Adc_ResultIsr, 0, 42)
{
    Ifx_EVADC_G_RES Result;
    Ifx_EVADC_G_REFCLR Clear = { 0 };

    Result.U = EVADC_G9RES11.U;
    Clear.B.REV11 = 1U;
    EVADC_G9REFCLR.U = Clear.U;
    IfxSrc_clearRequest(&SRC_VADC_G9_SR0);
    if ((Result.B.VF != 0U) && (Result.B.CHNR == 11U))
    {
        Adc_ConversionComplete(Adc_RequestId, (Adc_ValueGroupType)Result.B.RESULT);
    }
}
#endif
