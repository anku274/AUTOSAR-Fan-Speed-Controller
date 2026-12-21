#ifndef FAN_PORT_H
#define FAN_PORT_H
#include "Adc.h"
/* CPU0 exclusive area must restore the previous interrupt state. */
bool Port_enter(void);
void Port_leave(bool previous);
bool Port_init(const Adc_ConfigType *cfg);
void Port_submit(uint32_t ticket);
bool Port_cancel(void);
void Port_route(bool active);
void Port_error(uint16_t module, uint8_t instance, uint8_t service,
                uint8_t error, bool runtime);
void Adc_Complete(uint32_t ticket, uint16_t raw);
#endif
