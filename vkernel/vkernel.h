#ifndef VKERNEL
#define VKERNEL

//ASM functions
extern void vsleep(unsigned int milliseconds);


//volatile means compiler doesnt mess around with it
typedef volatile unsigned char byte;


#define SREG 0x5f 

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


#endif
