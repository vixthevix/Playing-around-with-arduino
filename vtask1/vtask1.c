#include "../vkernel/vkernel.h"



int main(void) {
	byte* sreg = (byte*) SREG;
	*sreg = 0;
	
	byte* portb = (byte*) PORTB;
	byte* ddrb = (byte*) DDRB;

	*ddrb = 0x0f;

	*portb = 1;

	unsigned char cycle = 0;

	unsigned int timeToWait = 500; //milliseconds

	while (1) {
		for (int i = 0; i < 3; i++) {
			*portb <<= 1;
			if (cycle) *portb = ~(*portb);
			vsleep(timeToWait);
			if (cycle) *portb = ~(*portb);

		}
		for (int i = 0; i < 3; i++) {
			*portb >>= 1;
			if (cycle) *portb = ~(*portb);
			vsleep(timeToWait);
			if (cycle) *portb = ~(*portb);
		}
		if (!cycle) *portb = ~(*portb);
		vsleep(timeToWait);
		if (!cycle) *portb = ~(*portb);
		cycle++;
		cycle %= 2;
	}
	return 0;
}
