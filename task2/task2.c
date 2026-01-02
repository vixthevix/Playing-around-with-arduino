#include "../vkernel.h"

int main(void) 
{
	volatile unsigned char* sreg = (volatile unsigned char*) SREG;
	volatile unsigned char* portb = (volatile unsigned char*) PORTB;
	volatile unsigned char* ddrb = (volatile unsigned char*) DDRB;
	
	*sreg = 0;

	*ddrb = 0x0f; //this sets bits 0-3 in PORTB to output mode
	
	*portb = 0b1101; //set these LEDS on and off
	
	while (1) {}

	return 0;
}
