/* [SWS_Adc_00374] Adc_GetGroupStatus */

#include "Adc_Internal.h"

Adc_StatusType Adc_GetGroupStatus(
    Adc_GroupType Group
)
{
    Adc_StatusType RetVal = ADC_IDLE;
    boolean Previous = Adc_Enter();

    if (Adc_DriverState == ADC_STATE_UNINIT)
    {
        (void)Det_ReportError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_GET_GROUP_STATUS, ADC_E_UNINIT);
    }
    else if (Group >= ADC_MAX_GROUPS_PER_HW_UNIT)
    {
        (void)Det_ReportError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_GET_GROUP_STATUS, ADC_E_PARAM_GROUP);
    }
    else
    {
        RetVal = Adc_GroupRuntime[Group].GroupStatus;
    }
    Adc_Leave(Previous);
    return RetVal;
}
