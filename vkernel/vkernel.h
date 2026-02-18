#ifndef VKERNEL
#define VKERNEL

//FOR THE RECORD
//setting ddr_ bits to 1 makes them input, setting to 0 makes them output

#define NULL (void*)0

#define TASKSTACKSIZE 128

//ASM functions
extern void vsleep(unsigned int milliseconds);


//volatile means compiler doesnt mess around with it
typedef volatile unsigned char byte;

//status register and stack pointer (high and low)
#define SREG 0x5f
#define SPH 0x5e
#define SPL 0x5d

#define TCCR0A 0x44
#define TCCR0B 0x45
#define TCNT0 0x46
#define OCR0A 0x47
#define OCR0B 0x48

#define TIMSK0 0x6e
#define TIMSK1 0x6f
#define TIMSK2 0x70

#define PINB 0x23 
#define DDRB 0x24 
#define PORTB 0x25 

#define PINC 0x26 
#define DDRC 0x27 
#define PORTC 0x28

#define PIND 0x29
#define DDRD 0x2a
#define PORTD 0x2b

#define UDR0 0xc6
#define UBRR0H 0xc5
#define UBRR0L 0xc4

#define UCSR0C 0xc2
#define UCSR0B 0xc1
#define UCSR0A 0xc0

#define EICRA 0x69
#define EIMSK 0x3d
#define EIFR 0x3c







//interrupt vectors, defined here but funcionality is user defined
//we begin from 1, as interrupt 0 is address 0x0000, the very beginning of code. we dont need it at all, and its only used upon power on / reset. 

//a question also arrises, what if an interrupt triggers that the programmer hasnt written code to deal with?
//if we do signal, used, exteranally visible for all, that could work, but what if we want to log errors for interupts that we dont want, so that they are prevented or tested for in debugging?
//what we can do is define a default "interrupt_panic" function, that every other interrupt links to. if an interrupt is not defined and it triggers, the code will jump to interrupt_panic instead. thisis good for DRY.

//some more notes, consider this the fallback interrupt functionality. 
//if an interrupt is enabled via registers (like the ones for INT0, for instance), but the FUNCTIONALITY of the interrupt isnt defined by us, when the interrupt triggers, it doesnt know where to go, so it will go to this vector default.
extern void __vector_default (void) __attribute__((signal, used, externally_visible));

//we dont need to have prototypes for each vector, as they are built in to the cpu/compiler.

//we will follow the AVR way of a function macro that takes in the interrupt type as an input

#define INTR(interrupt) \
    __attribute__((signal, used, externally_visible)) void interrupt(void)

//these are for detecting changes in voltage in any pin. very fast.
#define EXT0 __vector_1
#define EXT1 __vector_2

#define PINCHANGE0 __vector_3
#define PINCHANGE1 __vector_4
#define PINCHANGE2 __vector_5

#define WATCHDOG __vector_6

#define TIMER0_OVERFLOW __vector_16







//sei and cli for enabling/disabling interrupts

void sei();

void cli();


#endif
