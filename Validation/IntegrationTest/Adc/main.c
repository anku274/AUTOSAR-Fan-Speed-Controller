#include "Test.h"
#include <stdio.h>

void Test_NoErrors(void)
{
    assert(Det_DevErrorLog.ErrorCount == 0UL);
    assert(Det_RuntimeErrorLog.ErrorCount == 0UL);
    assert(Adc_Locked == FALSE);
}

void Test_ExpectError(uint8 Service, uint8 Error, boolean Runtime)
{
    const Det_ErrorLogType* Log = Runtime ? &Det_RuntimeErrorLog : &Det_DevErrorLog;

    assert(Log->ModuleId == 123U);
    assert(Log->InstanceId == 0U);
    assert(Log->ApiId == Service);
    assert(Log->ErrorId == Error);
    assert(Log->ErrorCount == 1UL);
    assert((Det_DevErrorLog.ErrorCount + Det_RuntimeErrorLog.ErrorCount) == 1UL);
    assert(Adc_Locked == FALSE);
    Det_ResetLogs();
}

int main(int argc, char** argv)
{
    (void)argv;
    if (argc > 1)
    {
        Adc_Init(&adcConfig_HwTrigg);
        Test_NoErrors();
        Test_Adc_StartGroupConversion_Hardware();
        puts("PASS hardware trigger rejection");
        return 0;
    }

    Test_Adc_SetupResultBuffer_BeforeInit();
    Test_Adc_StartGroupConversion_BeforeInit();
    Test_Adc_StopGroupConversion_BeforeInit();
    Test_Adc_ReadGroup_BeforeInit();
    Test_Adc_EnableGroupNotification_BeforeInit();
    Test_Adc_GetGroupStatus_BeforeInit();
    puts("PASS six pre-init checks");
    Test_Adc_Init();
    Test_NoErrors();
    puts("PASS Adc_Init");
    Test_Adc_StartGroupConversion_NoBuffer();
    Test_Adc_SetupResultBuffer();
    Test_NoErrors();
    puts("PASS Adc_SetupResultBuffer");
    Test_Adc_StartGroupConversion();
    Test_NoErrors();
    puts("PASS Adc_StartGroupConversion");
    Test_Adc_GetGroupStatus();
    Test_NoErrors();
    puts("PASS Adc_GetGroupStatus");
    Test_Adc_ReadGroup();
    Test_NoErrors();
    puts("PASS Adc_ReadGroup");
    Test_Adc_EnableGroupNotification();
    Test_NoErrors();
    puts("PASS Adc_EnableGroupNotification");
    Test_Adc_StopGroupConversion();
    Test_NoErrors();
    puts("PASS Adc_StopGroupConversion");
    return 0;
}
