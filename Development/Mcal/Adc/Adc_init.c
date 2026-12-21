/* [SWS_Adc_00365] AUTOSAR Classic Platform R25-11 ADC Driver - Adc_Init Implementation (TC39x EVADC CPU0) */

#include "Adc_Internal.h"

Adc_StateType         Adc_DriverState = ADC_STATE_UNINIT;
const Adc_ConfigType* Adc_ConfigPtr   = NULL_PTR;
Adc_GroupRuntimeType  Adc_GroupRuntime[ADC_MAX_GROUPS_PER_HW_UNIT];
Adc_GroupType         Adc_ActiveGroup = ADC_INVALID_GROUP_ID;
boolean               Adc_HardwareFault;
uint32                Adc_RequestId;

#ifdef ADC_HOST_TEST
Adc_EvadcClcType     CLC;
Adc_EvadcGlobcfgType GLOBCFG;
Adc_EvadcIclassType  G0ICLASS0, G0ICLASS1;
Adc_EvadcChctrType   G0CHCTR0, G0CHCTR1;
Adc_EvadcQmrType     G0QMR0;
uint32               G0QINR0;
boolean              Adc_RequestPending;
boolean              Adc_CalibrationFailed;
boolean              Adc_ConverterStuck;
boolean              Adc_InterruptEnabled;
boolean              Adc_Locked;

/* EVADC Register Configuration Constants */
#define ADC_GLOBCFG_CPWC_MASK                   (1UL << 15U) /* Write control enable for SUPLEV/USC */
#define ADC_GLOBCFG_USC_SHIFT                   (12U)        /* Unsynchronized clock source shift */
#define ADC_GLOBCFG_CLKSRC_MASK                 (1UL)        /* Clock source bit mask */
#define ADC_STCS_MASK                           (0x1FU)      /* 5-bit STCS bitfield mask (0U..31U) */

#else
static boolean Adc_InitHardware(void)
{
    IfxEvadc_Adc               Module;
    IfxEvadc_Adc_Group         Group;
    IfxEvadc_Adc_Channel       Channel;
    IfxEvadc_Adc_Config        ModuleConfig;
    IfxEvadc_Adc_GroupConfig   GroupConfig;
    IfxEvadc_Adc_ChannelConfig ChannelConfig;
    boolean                    Previous;
    boolean                    Ready;

    IfxEvadc_Adc_initModuleConfig(&ModuleConfig, &MODULE_EVADC);
    if (IfxEvadc_Adc_initModule(&Module, &ModuleConfig) != IfxEvadc_Status_noError)
    {
        return FALSE;
    }

    IfxEvadc_Adc_initGroupConfig(&GroupConfig, &Module);
    GroupConfig.groupId = (IfxEvadc_GroupId)9U;
    GroupConfig.master = GroupConfig.groupId;
    GroupConfig.analogConverterMode = IfxEvadc_AnalogConverterMode_normalOperation;
    GroupConfig.arbiter.requestSlotQueue0Enabled = TRUE;
    GroupConfig.queueRequest[0].triggerConfig.gatingMode = IfxEvadc_GatingMode_always;
    GroupConfig.inputClass[0].sampleTime = 1.0e-6F;
    GroupConfig.inputClass[0].conversionMode = IfxEvadc_ChannelNoiseReduction_standardConversion;
    GroupConfig.startupCalibration = TRUE;
    if ((IfxEvadc_Adc_initGroup(&Group, &GroupConfig) != IfxEvadc_Status_noError) ||
        (EVADC_G9ARBCFG.B.CAL != 0U))
    {
        return FALSE;
    }

    IfxEvadc_Adc_initChannelConfig(&ChannelConfig, &Group);
    ChannelConfig.channelId = IfxEvadc_ChannelId_11;
    ChannelConfig.inputClass = IfxEvadc_InputClasses_group0;
    ChannelConfig.resultRegister = IfxEvadc_ChannelResult_11;
    ChannelConfig.rightAlignedStorage = FALSE; /* iLLD writes RESPOS directly. */
    ChannelConfig.resultPriority = 42U;
    ChannelConfig.resultSrcNr = IfxEvadc_SrcNr_group0;
    ChannelConfig.resultServProvider = IfxSrc_Tos_cpu0;

    Previous = Adc_Enter();
    Ready = (IfxEvadc_Adc_initChannel(&Channel, &ChannelConfig) == IfxEvadc_Status_noError);
    IfxSrc_disable(&SRC_VADC_G9_SR0);
    Ready = Ready && Adc_FlushQueue() && (EVADC_G9CHCTR11.B.RESPOS == 0U) &&
            (EVADC_G9CHCTR11.B.RESREG == 11U) && (EVADC_G9RCR11.B.SRGEN != 0U) &&
            (EVADC_G9REVNP1.B.REV11NP == 0U);
    Adc_Leave(Previous);
    return Ready;
}
#endif

/* [SWS_Adc_00365] 8.3.1 Initializes the ADC hardware units and driver (Service ID: 0x00U) */
void Adc_Init(const Adc_ConfigType* ConfigPtr)
{
#ifdef ADC_HOST_TEST
    uint8         ChIdx;
#endif
    Adc_GroupType GrpIdx;

    /* [SWS_Adc_00107] Report ADC_E_ALREADY_INITIALIZED if Adc_Init is called when already initialized */
    if (Adc_DriverState == ADC_STATE_INIT)
    {
#if (ADC_DEV_ERROR_DETECT == STD_ON)
        (void)Det_ReportError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_INIT, ADC_E_ALREADY_INITIALIZED);
#endif
        return;
    }

    /* [SWS_Adc_00054] Validate configuration pointer */
    if (ConfigPtr == NULL_PTR)
    {
#if (ADC_DEV_ERROR_DETECT == STD_ON)
        (void)Det_ReportError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_INIT, ADC_E_PARAM_POINTER);
#endif
        return;
    }

    for (GrpIdx = 0U; GrpIdx < ADC_MAX_GROUPS_PER_HW_UNIT; GrpIdx++)
    {
        const AdcGroupType* GroupPtr = &ConfigPtr->AdcHwUnit.AdcGroup[GrpIdx];
        const AdcChannelType* ChannelPtr = &ConfigPtr->AdcHwUnit.AdcChannel[GrpIdx];

        if ((GroupPtr->AdcGroupId != GrpIdx) ||
            (GroupPtr->AdcGroupAccessMode != ADC_ACCESS_MODE_SINGLE) ||
            (GroupPtr->AdcGroupConversionMode != ADC_CONV_MODE_ONESHOT) ||
            (GroupPtr->AdcStreamingNumSamples != 1U) ||
            (GroupPtr->AdcChannel.AdcChannelId != ChannelPtr->AdcChannelId) ||
            (GroupPtr->AdcChannel.AdcChannelSampTime != ChannelPtr->AdcChannelSampTime) ||
#ifdef ADC_HOST_TEST
            (ConfigPtr->AdcHwUnit.HwUnitId != 0UL) || (ConfigPtr->AdcHwUnit.ClkSrc > 1UL) ||
            (ChannelPtr->AdcChannelId != GrpIdx) || (ChannelPtr->AdcChannelSampTime > 31U))
#else
            (ConfigPtr->AdcHwUnit.HwUnitId != 9UL) || (ConfigPtr->AdcHwUnit.ClkSrc != 0UL) ||
            (ChannelPtr->AdcChannelId != 11U) || (ChannelPtr->AdcChannelSampTime != 1U))
#endif
        {
            (void)Det_ReportError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_INIT, ADC_E_CONFIG);
            return;
        }
    }

#ifdef ADC_HOST_TEST
    if ((Adc_CalibrationFailed == TRUE) || (CLC.DISS.B != 0UL))
    {
        (void)Det_ReportRuntimeError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_INIT, ADC_E_HARDWARE);
        return;
    }
    CLC.DISR.B = 0U;
    G0QMR0.B.ENGT = 1U;
    /* [ECUC_Adc_00489] ClkSrc: 0 = synchronized, 1 = unsynchronized; CPWC enables the write */
    GLOBCFG.U = ADC_GLOBCFG_CPWC_MASK |
                ((ConfigPtr->AdcHwUnit.ClkSrc & ADC_GLOBCFG_CLKSRC_MASK) << ADC_GLOBCFG_USC_SHIFT);

    /* [SWS_Adc_00056] Initialize only configured EVADC channels and sampling times */
    for (ChIdx = 0U; ChIdx < ADC_MAX_CHANNELS_PER_HW_UNIT; ChIdx++)
    {
        const AdcChannelType* ChannelPtr = &ConfigPtr->AdcHwUnit.AdcChannel[ChIdx];

        /* [SWS_Adc_00511] Configure standard-conversion sample time (STCS) for this input class */
        if (ChIdx == 0U)
        {
            G0ICLASS0.STCS.B = (uint32)(ChannelPtr->AdcChannelSampTime & ADC_STCS_MASK);
        }
        else
        {
            G0ICLASS1.STCS.B = (uint32)(ChannelPtr->AdcChannelSampTime & ADC_STCS_MASK);
        }

        /* [SWS_Adc_00506] Select the input class configured above for the requested channel */
        switch (ChannelPtr->AdcChannelId)
        {
            case 0U:
                G0CHCTR0.ICLSEL.B = (uint32)ChIdx;
                break;

            case 1U:
                G0CHCTR1.ICLSEL.B = (uint32)ChIdx;
                break;

            default:
                /* Unmapped channel ID: no hardware register modified */
                break;
        }
    }

#else
    if (Adc_InitHardware() == FALSE)
    {
        (void)Det_ReportRuntimeError(ADC_MODULE_ID, ADC_INSTANCE_ID, ADC_SID_INIT, ADC_E_HARDWARE);
        return;
    }
#endif
    Adc_ConfigPtr = ConfigPtr;
    /* [SWS_Adc_00077] [SWS_Adc_00307] Disable notifications and set all groups to ADC_IDLE */
    for (GrpIdx = 0U; GrpIdx < ADC_MAX_GROUPS_PER_HW_UNIT; GrpIdx++)
    {
        Adc_GroupRuntime[GrpIdx].GroupStatus         = ADC_IDLE;
        Adc_GroupRuntime[GrpIdx].ResultBufferPtr     = NULL_PTR;
        Adc_GroupRuntime[GrpIdx].ResultIndex         = 0U;
        Adc_GroupRuntime[GrpIdx].NotificationEnabled = FALSE;
    }

    /* [SWS_BSW_00071] Mark ADC driver state as initialized */
    Adc_DriverState = ADC_STATE_INIT;
}
