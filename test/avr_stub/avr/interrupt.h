// Host stub of <avr/interrupt.h>: the interrupt handler becomes a plain function.
#ifndef AVR_STUB_INTERRUPT_H
#define AVR_STUB_INTERRUPT_H

#define cli()
#define TIMER3_OVF_vect timer3_ovf_vect
#define ISR(vector) void vector(void)

#endif
