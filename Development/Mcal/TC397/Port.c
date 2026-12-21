/* TC39B iLLD adapter. Exclusive EVADC startup, G9 Q0, RES11 and SR0.
 * CPU0 only. Reserve priority 42 in the board project. */
#include "Port.h"
#include "IfxEvadc_Adc.h"
#include "IfxCpu.h"
#include "IfxSrc.h"
#include "IfxSrc_reg.h"
#include "IfxEvadc_reg.h"

static IfxEvadc_Adc module;
static IfxEvadc_Adc_Group group;
static IfxEvadc_Adc_Channel channel;
static volatile uint32_t active;
volatile struct {
    uint16_t moduleId;
    uint8_t instance, service, code;
    bool runtime;
} FanDiagnostic;

void Port_error(uint16_t mod,uint8_t instance,uint8_t service,uint8_t code,bool rt)
{
    FanDiagnostic.moduleId=mod;
    FanDiagnostic.instance=instance;
    FanDiagnostic.service=service;
    FanDiagnostic.code=code;
    FanDiagnostic.runtime=rt;
}

bool Port_enter(void) { return IfxCpu_disableInterrupts() != FALSE; }
void Port_leave(bool key) { IfxCpu_restoreInterrupts(key); }

void Port_route(bool on)
{
    if (on) IfxSrc_enable(&SRC_VADC_G9_SR0);
    else IfxSrc_disable(&SRC_VADC_G9_SR0);
}

static void acknowledge(void)
{
    Ifx_EVADC_G_REFCLR clear = {0};
    clear.B.REV11 = 1;
    EVADC_G9REFCLR.U = clear.U;
    IfxSrc_clearRequest(&SRC_VADC_G9_SR0);
}

bool Port_cancel(void)
{
    unsigned long remaining = 100000UL;
    IfxEvadc_clearQueue(&MODULE_EVADC.G[9], TRUE, IfxEvadc_RequestSource_queue0);
    __dsync();
    while (EVADC_G9ARBCFG.B.BUSY) {
        if (--remaining == 0) return false;
    }
    (void)EVADC_G9RES11.U;
    acknowledge();
    return true;
}

bool Port_init(const Adc_ConfigType *cfg)
{
    IfxEvadc_Adc_Config m;
    IfxEvadc_Adc_GroupConfig g;
    IfxEvadc_Adc_ChannelConfig c;
    IfxEvadc_Adc_initModuleConfig(&m, &MODULE_EVADC);
    if (IfxEvadc_Adc_initModule(&module,&m) != IfxEvadc_Status_noError) return false;
    IfxEvadc_Adc_initGroupConfig(&g,&module);
    g.groupId = (IfxEvadc_GroupId)cfg->hardwareGroup;
    g.master = g.groupId;
    g.analogConverterMode = IfxEvadc_AnalogConverterMode_normalOperation;
    g.arbiter.requestSlotQueue0Enabled = TRUE;
    g.queueRequest[0].triggerConfig.gatingMode = IfxEvadc_GatingMode_always;
    g.inputClass[0].sampleTime = cfg->sampleNs * 1.0e-9f;
    g.inputClass[0].conversionMode = IfxEvadc_ChannelNoiseReduction_standardConversion;
    g.startupCalibration = TRUE;
    if (IfxEvadc_Adc_initGroup(&group,&g) != IfxEvadc_Status_noError ||
        EVADC_G9ARBCFG.B.CAL) return false;
    IfxEvadc_Adc_initChannelConfig(&c,&group);
    c.channelId = IfxEvadc_ChannelId_11;
    c.inputClass = IfxEvadc_InputClasses_group0;
    c.resultRegister = IfxEvadc_ChannelResult_11;
    /* This iLLD writes the boolean directly to RESPOS. Zero selects right. */
    c.rightAlignedStorage = FALSE;
    c.resultPriority = 42;
    c.resultSrcNr = IfxEvadc_SrcNr_group0;
    c.resultServProvider = IfxSrc_Tos_cpu0;
    bool key = Port_enter();
    bool ok = IfxEvadc_Adc_initChannel(&channel,&c) == IfxEvadc_Status_noError;
    Port_route(false);
    ok = ok && Port_cancel() && !EVADC_G9CHCTR11.B.RESPOS &&
         EVADC_G9CHCTR11.B.RESREG == 11 && EVADC_G9RCR11.B.SRGEN &&
         EVADC_G9REVNP1.B.REV11NP == 0;
    Port_leave(key);
    return ok;
}

void Port_submit(uint32_t ticket)
{
    active = ticket;
    /* Open gate, one immediate request, no refill or external trigger. */
    IfxEvadc_Adc_addToQueue(&channel,IfxEvadc_RequestSource_queue0,0);
}

IFX_INTERRUPT(FanResult, 0, 42)
{
    Ifx_EVADC_G_RES result;
    result.U = EVADC_G9RES11.U;
    acknowledge();
    if (result.B.VF && result.B.CHNR == 11)
        Adc_Complete(active,(uint16_t)result.B.RESULT);
}
