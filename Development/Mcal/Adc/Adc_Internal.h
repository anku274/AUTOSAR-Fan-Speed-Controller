#ifndef ADC_INTERNAL_H
#define ADC_INTERNAL_H

#include "Adc.h"
#include "Det.h"

#define ADC_E_CONFIG                            (0x80U)
#define ADC_E_HARDWARE                          (0x81U)

/* [SWS_BSW_00071] Internal ADC Driver Initialization State */
typedef enum Adc_StateType_Tag
{
    ADC_STATE_UNINIT = 0x00U,
    ADC_STATE_INIT   = 0x01U
} Adc_StateType;

/* Per-Group Runtime State Structure ([SWS_Adc_00077], [SWS_Adc_00307]) */
typedef struct Adc_GroupRuntimeType_Tag
{
    Adc_StatusType      GroupStatus;         /* [SWS_Adc_00307] Current group conversion status */
    Adc_ValueGroupType* ResultBufferPtr;     /* [SWS_Adc_00420] Application result buffer pointer */
    boolean             NotificationEnabled; /* [SWS_Adc_00077] Group notification state */
    uint8               ResultIndex;
} Adc_GroupRuntimeType;

extern Adc_StateType         Adc_DriverState;
extern const Adc_ConfigType* Adc_ConfigPtr;
extern Adc_GroupRuntimeType  Adc_GroupRuntime[ADC_MAX_GROUPS_PER_HW_UNIT];
extern Adc_GroupType         Adc_ActiveGroup;
extern boolean               Adc_HardwareFault;
extern uint32                Adc_RequestId;

#ifdef ADC_HOST_TEST
extern boolean Adc_Locked;
static inline boolean Adc_Enter(void)
{
    boolean Previous = Adc_Locked;
    Adc_Locked = TRUE;
    return Previous;
}
#define Adc_Leave(Previous)                     (Adc_Locked = (Previous))
#else
#include "IfxCpu.h"
#include "IfxEvadc_Adc.h"
#include "IfxEvadc_reg.h"
#include "IfxSrc.h"
#include "IfxSrc_reg.h"
#define Adc_Enter()                             IfxCpu_disableInterrupts()
#define Adc_Leave(Previous)                     IfxCpu_restoreInterrupts(Previous)
#endif

extern boolean Adc_FlushQueue(void);
extern void Adc_ConversionComplete(uint32 RequestId, Adc_ValueGroupType Result);
#endif
