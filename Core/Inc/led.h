#ifndef LED_H
#define LED_H

#include "main.h"

/* Two plain 5 mm LEDs, HIGH = on. Wiring: pin -> resistor -> LED anode (long leg),
   cathode (short leg) -> GND. See docs/wiring_diagram.svg.
     Green  D5  / PB4  (LED_GREEN_Pin)  100 Ohm, Vf 3.0-3.3 V, so it is dim at 3.3 V
     Red    D10 / PA2  (LED_RED_Pin)    220 Ohm, Vf 2.0-2.2 V, about 5 mA            */

void led_init(void);              /* both off */
void led_green_set(uint8_t on);
void led_red_set(uint8_t on);
void led_printInfo(void);

#endif
