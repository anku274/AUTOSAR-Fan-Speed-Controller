#include "Port.h"
#include "Fan.h"
#include <stdio.h>
#include <stdlib.h>

static unsigned checks, calls, errors, stops, duty;
static uint32_t ticket;
static bool irq, locked, ready, stuck, pending;
static unsigned service, code, runtime;
#define CHECK(expr) do { ++checks; if (!(expr)) { \
    fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#expr); exit(1); } } while (0)

bool Port_enter(void) { CHECK(!locked); locked=true; return true; }
void Port_leave(bool previous) { CHECK(previous && locked); locked=false; }
void Port_route(bool on) { irq=on; }
void Port_submit(uint32_t t)
{
    CHECK(locked && irq && !pending);
    pending=true;
    ticket=t;
}
bool Port_cancel(void)
{
    CHECK(locked && !irq && pending);
    ++stops;
    pending=false;
    return !stuck;
}
bool Port_init(const Adc_ConfigType *cfg)
{
    CHECK(cfg->sampleNs==1000 && cfg->resolution==12);
    CHECK(cfg->hardwareGroup==9 && cfg->channel==11);
    return ready;
}
void Port_error(uint16_t module,uint8_t instance,uint8_t sid,uint8_t err,bool rt)
{
    CHECK(module==123 && instance==0);
    ++errors;
    service=sid;
    code=err;
    runtime=rt;
}
static void expect(unsigned sid,unsigned err,unsigned rt)
{
    CHECK(errors==1 && service==sid && code==err && runtime==rt);
    errors=0;
}
static void complete(uint16_t sample)
{
    CHECK(irq && pending);
    pending=false;
    Adc_Complete(ticket,sample);
    CHECK(!irq);
}
static void callback(void)
{
    CHECK(!locked && Adc_GetGroupStatus(0)==ADC_STREAM_COMPLETED);
    ++calls;
}
static void pwm(uint8_t value) { duty=value; }

static void invalid(Adc_GroupType g,unsigned err)
{
    uint16_t v=51;
    CHECK(Adc_SetupResultBuffer(g,&v)==E_NOT_OK); expect(12,err,0);
    Adc_StartGroupConversion(g); expect(2,err,0);
    Adc_StopGroupConversion(g); expect(3,err,0);
    CHECK(Adc_ReadGroup(g,&v)==E_NOT_OK && v==51); expect(4,err,0);
    Adc_EnableGroupNotification(g); expect(7,err,0);
    CHECK(Adc_GetGroupStatus(g)==ADC_IDLE); expect(9,err,0);
}

static void init_cases(void)
{
    Adc_ConfigType cfg=FanConfig;
    invalid(0,10); /* TC_ADC_INIT_008 NEW_06 NEW_11 */
    Adc_Init(NULL); expect(0,20,0); /* TC_ADC_INIT_006 NEW_09 */
    cfg.channel=10;
    Adc_Init(&cfg); expect(0,128,0);
    cfg=FanConfig;
    cfg.sampleNs=0;
    Adc_Init(&cfg); expect(0,128,0);
    cfg=FanConfig;
    cfg.notify=callback;
    Adc_Init(&cfg); expect(0,129,1);
    invalid(0,10);
    ready=true;
    Adc_Init(&cfg); /* TC_ADC_INIT_005 REQ_ADC_002 */
    CHECK(Adc_GetGroupStatus(0)==ADC_IDLE && Adc_GetGroupStatus(1)==ADC_IDLE);
    /* TC_ADC_INIT_001 REQ_ADC_013, TC_ADC_INIT_003 NEW_01 */
    CHECK(!irq && !pending && !errors);
    Adc_Init(&FanConfig); expect(0,13,0); /* TC_ADC_INIT_002 REQ_ADC_014 NEW_12 */
    invalid(2,21); /* TC_ADC_INIT_004 REQ_ADC_003 */
    Adc_StartGroupConversion(0); expect(2,25,0); /* TC_ADC_INIT_007 NEW_10 */
}

int main(int argc,char **argv)
{
    uint16_t b[]={17,0,29}, other=0, out=19;
    uint32_t late;
    (void)argv;
    if (argc>1) {
        ready=true;
        Adc_Init(&FanConfig);
        Adc_EnableGroupNotification(0); expect(7,24,0);
        printf("PASS no callback (%u checks)\n",checks);
        return 0;
    }
    init_cases();
    Adc_StopGroupConversion(0); expect(3,12,1);
    CHECK(Adc_ReadGroup(0,&out)==E_NOT_OK && out==19); expect(4,12,1);
    CHECK(Adc_ReadGroup(0,NULL)==E_NOT_OK); expect(4,20,0);
    CHECK(Adc_SetupResultBuffer(0,NULL)==E_NOT_OK); expect(12,20,0);
    CHECK(Adc_SetupResultBuffer(0,b+1)==E_OK);
    CHECK(Adc_SetupResultBuffer(1,&other)==E_OK);
    Adc_StartGroupConversion(0);
    CHECK(Adc_GetGroupStatus(0)==ADC_BUSY);
    CHECK(Adc_ReadGroup(0,&out)==E_NOT_OK && out==19 && !errors);
    Adc_StartGroupConversion(1); expect(2,11,1);
    Adc_StartGroupConversion(0); expect(2,11,1);
    CHECK(Adc_SetupResultBuffer(0,&other)==E_NOT_OK); expect(12,11,1);
    complete(0xfabc);
    CHECK(!calls && b[1]==0xabc);
    CHECK(Adc_SetupResultBuffer(0,&other)==E_NOT_OK); expect(12,11,1);
    CHECK(Adc_ReadGroup(0,&out)==E_OK && out==0xabc);
    CHECK(Adc_GetGroupStatus(0)==ADC_IDLE);
    Adc_EnableGroupNotification(0);
    Adc_StartGroupConversion(0);
    complete(55); /* TC_ADC_INT_001 REQ_ADC_045 */
    Adc_Complete(ticket,56);
    CHECK(calls==1 && b[1]==55);
    Adc_StartGroupConversion(1);
    Adc_StopGroupConversion(0);
    CHECK(irq && !stops && Adc_GetGroupStatus(1)==ADC_BUSY);
    complete(42);
    CHECK(Adc_ReadGroup(1,&out)==E_OK && out==42);
    Adc_StartGroupConversion(0);
    late=ticket;
    Adc_StopGroupConversion(0);
    CHECK(stops==1 && !pending && !irq && Adc_GetGroupStatus(0)==ADC_IDLE);
    CHECK(Adc_ReadGroup(0,&out)==E_NOT_OK && out==42); expect(4,12,1);
    Adc_StartGroupConversion(0);
    Adc_Complete(late,99);
    CHECK(b[1]==55 && Adc_GetGroupStatus(0)==ADC_BUSY);
    complete(123);
    Adc_StartGroupConversion(0);
    CHECK(!Fan_update(pwm) && !errors);
    complete(4095);
    CHECK(Fan_update(pwm) && duty==100);
    Adc_StartGroupConversion(0);
    complete(2048);
    CHECK(Fan_update(pwm) && duty==50);
    Adc_StartGroupConversion(0);
    complete(0);
    CHECK(Fan_update(pwm) && !duty);
    CHECK(calls==1 && b[0]==17 && b[2]==29 && !errors);
    stuck=true;
    Adc_StartGroupConversion(0);
    Adc_StopGroupConversion(0); expect(3,129,1);
    Adc_StartGroupConversion(1); expect(2,129,1);
    CHECK(!pending && !irq);
    printf("PASS seven APIs and fan integration (%u checks)\n",checks);
    return 0;
}
