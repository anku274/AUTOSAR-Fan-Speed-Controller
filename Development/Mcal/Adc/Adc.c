#include "Port.h"

enum { INIT=0, START=2, STOP=3, READ=4, ENABLE=7, STATUS=9, SETUP=12 };
/* Two logical clients share one physical input and one request slot. */
typedef struct {
    Adc_StatusType phase;
    Adc_ValueGroupType *base;
    unsigned next;
    bool enabled;
} Client;
static Client clients[2];
static Client *owner;
static Adc_ConfigType installed;
static bool initialized, fault;
static uint32_t epoch;

static void report(uint8_t sid, uint8_t code)
{
    Port_error(123, 0, sid, code, code == ADC_E_BUSY || code == ADC_E_IDLE ||
                                  code == FAN_E_HARDWARE);
}

static Client *lookup(Adc_GroupType id, uint8_t sid)
{
    if (!initialized) report(sid, ADC_E_UNINIT);
    else if (id >= 2) report(sid, ADC_E_PARAM_GROUP);
    else return &clients[id];
    return NULL;
}

void Adc_Init(const Adc_ConfigType *cfg)
{
    /* Startup only. Publish the configuration after successful calibration. */
    if (initialized) report(INIT, ADC_E_ALREADY_INITIALIZED);
    else if (!cfg) report(INIT, ADC_E_PARAM_POINTER);
    else if (cfg->hardwareGroup != 9 || cfg->channel != 11 ||
             cfg->resolution != 12 || cfg->sampleNs != 1000)
        report(INIT, FAN_E_CONFIG);
    else if (!Port_init(cfg)) report(INIT, FAN_E_HARDWARE);
    else {
        installed = *cfg;
        Port_route(false);
        initialized = true;
    }
}

Std_ReturnType Adc_SetupResultBuffer(Adc_GroupType id, Adc_ValueGroupType *buf)
{
    bool key = Port_enter();
    Client *c = lookup(id, SETUP);
    Std_ReturnType rc = E_NOT_OK;
    if (c) {
        if (!buf) report(SETUP, ADC_E_PARAM_POINTER);
        else if (c->phase != ADC_IDLE) report(SETUP, ADC_E_BUSY);
        else {
            c->base = buf;
            c->next = 0;
            rc = E_OK;
        }
    }
    Port_leave(key);
    return rc;
}

void Adc_StartGroupConversion(Adc_GroupType id)
{
    bool key = Port_enter();
    Client *c = lookup(id, START);
    if (c) {
        if (!c->base) report(START, ADC_E_BUFFER_UNINIT);
        else if (fault) report(START, FAN_E_HARDWARE);
        else if (owner) report(START, ADC_E_BUSY);
        else {
            c->next = 0;
            c->phase = ADC_BUSY;
            owner = c;
            Port_route(true);
            Port_submit(++epoch);
        }
    }
    Port_leave(key);
}

void Adc_Complete(uint32_t ticket, uint16_t raw)
{
    void (*callback)(void) = NULL;
    bool key = Port_enter();
    Client *c = owner;
    if (c && ticket == epoch && c->phase == ADC_BUSY && c->next == 0) {
        c->base[c->next++] = raw & 0x0FFFu;
        c->phase = ADC_STREAM_COMPLETED;
        owner = NULL;
        Port_route(false);
        if (c->enabled) callback = installed.notify;
    }
    Port_leave(key);
    if (callback) callback();
}

void Adc_StopGroupConversion(Adc_GroupType id)
{
    bool key = Port_enter();
    Client *c = lookup(id, STOP);
    if (c) {
        if (c->phase == ADC_IDLE) report(STOP, ADC_E_IDLE);
        else {
            if (owner == c) {
                owner = NULL;
                Port_route(false);
                if (!Port_cancel()) {
                    fault = true;
                    report(STOP, FAN_E_HARDWARE);
                }
            }
            c->enabled = false;
            c->next = 0;
            c->phase = ADC_IDLE;
        }
    }
    Port_leave(key);
}

Std_ReturnType Adc_ReadGroup(Adc_GroupType id, Adc_ValueGroupType *out)
{
    bool key = Port_enter();
    Client *c = lookup(id, READ);
    Std_ReturnType rc = E_NOT_OK;
    if (c) {
        if (!out) report(READ, ADC_E_PARAM_POINTER);
        else if (c->phase == ADC_IDLE) report(READ, ADC_E_IDLE);
        else if (c->phase == ADC_STREAM_COMPLETED && c->next == 1) {
            *out = c->base[0];
            c->phase = ADC_IDLE;
            c->next = 0;
            rc = E_OK;
        }
    }
    Port_leave(key);
    return rc;
}

void Adc_EnableGroupNotification(Adc_GroupType id)
{
    bool key = Port_enter();
    Client *c = lookup(id, ENABLE);
    if (c) {
        if (!installed.notify) report(ENABLE, ADC_E_NOTIF_CAPABILITY);
        else c->enabled = true;
    }
    Port_leave(key);
}

Adc_StatusType Adc_GetGroupStatus(Adc_GroupType id)
{
    bool key = Port_enter();
    Client *c = lookup(id, STATUS);
    Adc_StatusType value = c ? c->phase : ADC_IDLE;
    Port_leave(key);
    return value;
}
