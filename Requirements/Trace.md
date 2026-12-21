# Requirements and evidence

Read against the [R25-11 ADC SWS](https://www.autosar.org/fileadmin/standards/R25-11/CP/AUTOSAR_CP_SWS_ADCDriver.pdf), sections 7 and 8. The [upstream requirements directory](https://github.com/Samarth-2409X/asr_project/tree/7356f1e08b60b651449faa1c391f3221c86fec13/Requirements) contains the same release in Docs/AUTOSAR_CP_SWS_ADCDriver.pdf. The [scoped design](https://github.com/Samarth-2409X/asr_project/tree/7356f1e08b60b651449faa1c391f3221c86fec13/Architecture_Design/Adc) is ADC_Driver_Scoped_SWS_TC3xx_EVADC (3).docx. Use its CPU0 scope, with the service behavior checked against the SWS.

## Service coverage

[Executable cases](../Validation/IntegrationTest/Adc/Test_Adc_Init.c) use invalid() for all six group services before Init and with group 2. Each error check requires exactly one event, module 123, instance 0, service, error number and correct reporting class. Numbers below are hex. Port_error models the development and runtime reporting paths.

|Service|SID|SWS_Adc ID|Host evidence|
|---|---|---|---|
|Adc_Init|00|00365, 00107|init_cases checks rejected configuration, failure before publication and duplicate initialization|
|Adc_SetupResultBuffer|0C|91000, 00423, 00433, 00434, 00457|Null, busy and unread rejection, storage guards and separate clients|
|Adc_StartGroupConversion|02|00367, 00426|Missing buffer, busy owner, same-group restart after completion, no stale read|
|Adc_StopGroupConversion|03|00368, 00360|Idle, cancel, late ticket, notification reset, other owner, stuck port|
|Adc_ReadGroup|04|00369, 00330, 00388, 00122|No busy copy, masked 0xABC, consumed result, idle error|
|Adc_EnableGroupNotification|07|91003|Plain process rejects missing callback, main observes completion exactly once|
|Adc_GetGroupStatus|09|00374|Idle, busy and full, callback re-entry outside lock|

Development errors are UNINIT 0A, ALREADY_INITIALIZED 0D, PARAM_POINTER 14, PARAM_GROUP 15, NOTIF_CAPABILITY 18 and BUFFER_UNINIT 19. Runtime BUSY 0B applies to setup outside idle and start during conversion. Runtime IDLE 0C applies to idle Stop and Read without available data. Busy Read returns E_NOT_OK silently. After consumption this profile retains no previous sample. Null Init follows upstream's 14 convention and null Read is a defensive extension. Invalid profile 80 and hardware failure 81 are project-specific. R25-11 table 91005 prints ADE for buffer error 19 while service prose uses ADC. No hardware trigger or mode selector is exposed.

## Init workbook crosswalk

Adc_Init_Requirements (5).xlsx, tab Adc_Init_Requirements, rows 5–36. The project-wide AUTOSAR_ADC_Requirements_Matrix (5) (1) (1).xlsx, tab ADC_Requirements, uses the SWS identifiers. Numeric references below use SWS_Adc unless marked otherwise. TC numbers expand to TC_ADC_INIT_nnn in init_cases. RV denotes design review, never an executed hardware test.

|Workbook ID|Reference|Evidence or disposition|
|---|---|---|
|REQ_ADC_001|00365|RV_01 header and executable call|
|REQ_ADC_002|00054|TC 005 mock checks installed profile, hardware pending|
|REQ_ADC_003|00056|TC 004 rejects unknown client, register isolation needs target review|
|REQ_ADC_004|00246|RV_02 private EVADC configuration in Port_init|
|REQ_ADC_005|00247|RV_03 shared system clock belongs to board startup|
|REQ_ADC_006|00248|RV_04 reserve SRC and EVADC before startup|
|REQ_ADC_007, REQ_ADC_008|00249, 00250|RV_05 startup owns write-once resources, review iLLD effects on board|
|NEW_01|00077|TC 003 default route off and first conversion silent|
|REQ_ADC_013|00307|TC 001 both clients idle|
|REQ_ADC_014|00107|TC 002 duplicate returns 0D|
|REQ_ADC_009, REQ_ADC_012|ECUC_Adc_00242, 00138|RV_06 one hardware unit only|
|REQ_ADC_010, REQ_ADC_011|ECUC_Adc_00087, ECUC_Adc_00088|RV_07 iLLD defaults, measure actual clock and divider|
|REQ_ADC_041, REQ_ADC_042|ECUC_Adc_00019, ECUC_Adc_00290|RV_08 mock validates 12 bits and 1000 ns, verify STCS on target|
|REQ_ADC_039|00122|main injects upper bits and reads masked value|
|REQ_ADC_045|00060|TC_ADC_INT_001 callback observes full status|
|REQ_ADC_060|91005|RV_09 expect() checks numeric codes|
|NEW_02|00505|RV_10 installed copy survives local config lifetime|
|NEW_03|00413|RV_11 shared client sequence, actual preemption pending|
|NEW_04, NEW_05|00228, 00483|RV_12 DeInit omitted, power API excluded|
|NEW_06|00434, 00294–00302, 00154|TC 008 invalid() covers six scoped calls|
|NEW_07, NEW_08|Fig 9.1, SWS_BSW_00150|RV_13 startup sequencing assumed, no EcuM|
|NEW_09|SWS_BSW_00050|TC 006 null pointer policy above|
|NEW_10|SWS_BSW_00071|TC 007 missing buffer after successful Init|
|NEW_11, NEW_12|SWS_BSW_00230, 00231|TC 008 before Init and TC 002 repeat|
|NEW_13|SWS_BSW_00188|RV_14 verify startup write-once ownership on board|

Adc_SetupResultBuffer_Requirements_v3 (5).xlsx, tab Adc_SetupResultBuffer_Req. REQ_SRB_001 through 009 map to setup success and diagnostic cases. 010 through 012 and 014 cover caller storage and one uint16_t bounded by sentinels. 013 streaming is excluded. 015 through 017 map to client isolation, index reset and setup before start.
