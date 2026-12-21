#ifndef ADC_CFG_H
#define ADC_CFG_H

#include "Std_Types.h"

/* Pre-Compile Development Error Detection Switch ([ECUC_Adc_00405]) */
#define ADC_DEV_ERROR_DETECT                    (STD_ON)

/* Pre-Compile Optional API Switches (AUTOSAR SWS 10.2.2 AdcGeneral) */
#define ADC_START_STOP_CONV_API                 (STD_ON)
#define ADC_ENABLE_START_STOP_GROUP_API         (ADC_START_STOP_CONV_API) /* [ECUC_Adc_00406] */
#define ADC_GRP_NOTIF_CAPABILITY                (STD_ON)          /* [ECUC_Adc_00105] */
#define ADC_READ_GROUP_API                      (STD_ON)          /* [ECUC_Adc_00394] */
#define ADC_RESULT_ALIGNMENT                    (ADC_ALIGN_RIGHT) /* [ECUC_Adc_00444] */

/* [SWS_Adc_00099] Configured Symbolic Channel and Group IDs */
#ifdef ADC_HOST_TEST
#define ADC_CHANNEL_ID0                         (0U)
#define ADC_CHANNEL_ID1                         (1U)
#endif
#define ADC_GROUP_ID0                           (0U)
#define ADC_GROUP_ID1                           (1U)
#define ADC_INVALID_GROUP_ID                    (0xFFU)

/* [SWS_Adc_00082] External IoHwAb Notification Callback */
extern void NotifySensor(void);

#ifdef ADC_HOST_TEST
#ifndef ADC_EVADC_REGS_DEFINED
#define ADC_EVADC_REGS_DEFINED

typedef struct Adc_RegBit_Tag
{
    uint32 B;
} Adc_RegBitType;

typedef struct Adc_EvadcClc_Tag
{
    Adc_RegBitType DISR;
    Adc_RegBitType DISS;
} Adc_EvadcClcType;

typedef struct Adc_EvadcGlobcfg_Tag
{
    uint32 U;
} Adc_EvadcGlobcfgType;

typedef struct Adc_EvadcIclass_Tag
{
    Adc_RegBitType STCS;
} Adc_EvadcIclassType;

typedef struct Adc_EvadcChctr_Tag
{
    Adc_RegBitType ICLSEL;
} Adc_EvadcChctrType;

typedef struct Adc_EvadcQmrBits_Tag
{
    uint32 ENGT  : 2;
    uint32 ENTR  : 1;
    uint32 RES1  : 5;
    uint32 CLRV  : 1;
    uint32 TREV  : 1;
    uint32 FLUSH : 1;
    uint32 CEV   : 1;
    uint32 RES2  : 20;
} Adc_EvadcQmrBitsType;

typedef union Adc_EvadcQmr_Tag
{
    uint32               U;
    Adc_EvadcQmrBitsType B;
} Adc_EvadcQmrType;

extern Adc_EvadcClcType     CLC;
extern Adc_EvadcGlobcfgType GLOBCFG;
extern Adc_EvadcIclassType  G0ICLASS0, G0ICLASS1;
extern Adc_EvadcChctrType   G0CHCTR0, G0CHCTR1;
extern Adc_EvadcQmrType     G0QMR0;
extern uint32               G0QINR0;
extern boolean              Adc_RequestPending;
extern boolean              Adc_CalibrationFailed;
extern boolean              Adc_ConverterStuck;
extern boolean              Adc_InterruptEnabled;
#endif
#else
#define ADC_CHANNEL_ID0                         (11U)
#define ADC_CHANNEL_ID1                         (11U)
#endif
#endif
