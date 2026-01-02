#include "../vkernel/vkernel.h"

int main(void) {
	byte* sreg = (byte*) SREG;
	*sreg = 0;

	byte* ddrb = (byte*) DDRB;
	byte* portb = (byte*) PORTB;
	byte* ddrd = (byte*) DDRD;
	byte* portd = (byte*) PORTD;

	//first, set bits to output mode. this uses ddrd and ddrb
	
	*ddrd = 0xff;
	*ddrb = 0xff;

	//we are just gonna do the moving led light side to side
	
	unsigned int timeToWait = 100; //milliseconds
	
	unsigned char cycle = 0;

	*portb = 1;
	*portd = 1;

	while (1) {
		for (int i = 0; i < 7; i++) {
			*portd <<= 1;
			if (cycle) *portd = ~(*portd);
			*portb <<= 1;
			if (cycle) *portb = ~(*portb);
			vsleep(timeToWait);
			if (cycle) *portd = ~(*portd);
			if (cycle) *portb = ~(*portb);
		}
		for (int i = 0; i < 7; i++) {
			*portd >>= 1;
			if (cycle) *portd = ~(*portd);
			*portb >>= 1;
			if (cycle) *portb = ~(*portb);
			vsleep(timeToWait);
			if (cycle) *portd = ~(*portd);
			if (cycle) *portb = ~(*portb);
		}

		if (!cycle) *portd = ~(*portd);
		if (!cycle) *portb = ~(*portb);
		vsleep(timeToWait);
		if (!cycle) *portd = ~(*portd);
		if (!cycle) *portb = ~(*portb);

		cycle++;
		cycle %= 2;
	}

	return 0;

}
