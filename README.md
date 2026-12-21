# AUTOSAR Fan Speed Controller

A potentiometer sets the requested speed. The TC397 EVADC samples its voltage, software converts the 12-bit reading to a rounded duty percentage, and a board PWM peripheral would drive a suitable fan interface. At 0, 2048 and 4095 counts the requests are 0%, 50% and 100%. This is open-loop control. Actual RPM depends on the fan and electronics.

This academic portfolio implements the ADC path and a PWM callback boundary. The desktop test injects readings and captures duty requests. The TC397 adapter needs a board project. No PWM timer, power stage, speed feedback, physical measurements or safety certification are supplied.

## Run on Windows

From the repository root in PowerShell with GCC on PATH run

```powershell
gcc --version
.\test.cmd
```

Observed with MinGW GCC 6.3.0 on Windows, C11, optimization and strict warnings as errors

```text
PASS no callback (6 checks)
PASS seven APIs and fan integration (271 checks)
```

The script builds a fresh executable and runs two processes so startup state is real C static initialization. A failed check prints its source line and returns a failure exit code. Counts include mock invariants.

## Follow one sample

1. Call `Adc_Init(&FanConfig)` once. For notifications supply a configuration copy with a non-null callback before Init. The driver snapshots the configuration.
2. Register a dedicated, persistent uint16_t with `Adc_SetupResultBuffer(0, &sample)`. Keep it writable and untouched until idle and detached by replacement. Use separate storage per client.
3. Optionally call `Adc_EnableGroupNotification(0)`. Then call `Adc_StartGroupConversion(0)`. One software request enters Q0 without refill.
4. Poll `Adc_GetGroupStatus(0)` or signal a task from the callback. The ISR stores the sample before publishing ADC_STREAM_COMPLETED. This means the single slot is full.
5. Call `Fan_update(setDutyPercent)` in the task. It calls `Adc_ReadGroup` and updates PWM only after a successful read. Read returns the group to ADC_IDLE. Alternatively read directly. Starting again before reading discards the old result.
6. Use `Adc_StopGroupConversion` to cancel or discard an unread result. It disables that client's notifications and retains the buffer. Normal read leaves notifications enabled.

## Folder map

- [Development/Mcal/Adc](Development/Mcal/Adc) contains the seven services and the port contract.
- [Development/Mcal/cfg](Development/Mcal/cfg) selects G9 CH11, 12 bits and a requested 1 microsecond sample.
- [Development/Mcal/TC397](Development/Mcal/TC397) supplies the CPU0 iLLD adapter.
- [Development/IoHwAb/IoHwAb_Adc](Development/IoHwAb/IoHwAb_Adc) contains the small application example.
- [Validation/IntegrationTest/Adc](Validation/IntegrationTest/Adc) contains the mock, Init cases and full sequence test.
- [Requirements](Requirements/Trace.md) maps workbook IDs, service IDs and diagnostics. [Architecture_Design/Adc](Architecture_Design/Adc/TC397.md) explains concurrency and gives the target build steps.

- [Report](Report) holds the redacted [ADC project report](Report/Project_Report_AUTOSAR_ADC_Driver.pdf) and [EVADC design report](Report/AUTOSAR_EVADC_MCAL_SDP_Report.pdf) with private sharing permission. Their historical tests and broader design claims are separate from this revision. Identifying front matter, contacts and an editor screenshot were omitted. Printed page numbers are retained.

## Provenance and scope

Ankush's prior academic work focused on ADC validation, including Init requirements and test analysis. This independent Codex-assisted extension supplies newly written source, tests and documentation for all seven services. The [original project](https://github.com/Samarth-2409X/asr_project/tree/7356f1e08b60b651449faa1c391f3221c86fec13) credits [AnkushSJ and Samarth-2409X through its GitHub contribution history](https://github.com/Samarth-2409X/asr_project/graphs/contributors). Handles identify upstream contributors only.

The original Adc.h declares seven services. Development/Mcal/Adc contains Adc_init.c, Adc_SetupResultBuffer.c and Adc_StartGroupConversion.c. Validation/IntegrationTest/Adc contains corresponding tests including Test_Adc_StartGroupConverstion.c. Init references G0 input classes and the Start queue write is commented out. No separate Stop, Read, EnableNotification or Status definitions or dedicated tests appeared in that snapshot. This implementation retains the public service signatures and uses its own configuration layout and shared driver state.

No upstream redistribution grant was identified. Obtain applicable permissions before importing any team files or third-party materials. Use vendor software under its own terms. The project models a restricted AUTOSAR Classic profile. It excludes DeInit, hardware triggers, continuous conversion, streaming, priority scheduling, multicore access and full MCAL integration.
