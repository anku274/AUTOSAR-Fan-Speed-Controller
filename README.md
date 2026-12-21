# AUTOSAR ADC Driver

## Project Overview

The ADC driver converts an analog input into a digital sample. An application selects a channel group, supplies a result buffer and requests a conversion. When the conversion finishes, the driver stores the 12-bit result and updates the group status. The application can check the status or receive a notification before reading the sample.

## Objectives

- Configure the ADC channels and sampling time during initialization.
- Start and stop software-triggered, one-shot conversions.
- Keep results separate when two logical groups use the same conversion queue.
- Report invalid requests and verify the driver response through integration tests.

## Hardware and Software

### Hardware

The target is the Infineon AURIX TC397 on CPU0. The EVADC configuration uses Group 9, Channel 11, Queue 0 and a right-aligned result. The two logical groups share the input. Only one conversion can be active at a time.

### Software

The driver follows the AUTOSAR Classic ADC service interfaces. Each service has its own C source file and integration test. The desktop tests model Group 0 with two channels and use the Default Error Tracer (DET) logs to check development and runtime errors.

| ADC service | Function |
| --- | --- |
| Adc_Init | Applies the configuration and sets both groups to idle. |
| Adc_SetupResultBuffer | Registers storage for one sample. |
| Adc_StartGroupConversion | Requests a conversion and marks the group busy. |
| Adc_StopGroupConversion | Cancels a request or discards an unread result and disables notifications for that group. |
| Adc_ReadGroup | Copies the completed sample and returns the group to idle. |
| Adc_EnableGroupNotification | Enables the configured callback for the group. |
| Adc_GetGroupStatus | Reports the current conversion state. |

## Repository Structure

```text
.
|-- Architecture_Design/Adc/
|-- Development/
|   `-- Mcal/
|       |-- Adc/                 ADC services and shared driver state
|       `-- cfg/                 Channel and group configuration
|-- Report/                      Project reports
|-- Requirements/                Requirements traceability
|-- Validation/IntegrationTest/Adc/
|   |-- Test_Adc_*.c             Seven service tests
|   |-- Det.c, Det.h             Error reporting
|   |-- Std_Types.h              Standard data types
|   `-- main.c, Test.h           Test sequence and checks
`-- test.cmd
```

## Contributors

[AnkushSJ](https://github.com/AnkushSJ) and [Samarth-2409X](https://github.com/Samarth-2409X) · [Original project contributors](https://github.com/Samarth-2409X/asr_project/graphs/contributors)
