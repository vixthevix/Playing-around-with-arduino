#include "../vkernel/vkernel.h"

byte* udr0 = (byte*) UDR0;	
byte* ubrr0h = (byte*) UBRR0H;
byte* ubrr0l = (byte*) UBRR0L;
byte* ucsr0b = (byte*) UCSR0B;
byte* ucsr0a = (byte*) UCSR0A;

void setBaudRate(volatile unsigned int rate) {
	*ubrr0h = (byte) (rate >> 8); //take last byte by shifting it to the first byte
	*ubrr0l = (byte) (rate & 0xff);//take first byte via masking
}

void sendString(const char* string, volatile unsigned int ubrr) {
	setBaudRate(ubrr);
	*ucsr0b = 0b00001000;

	int i = 0;
	while (string[i]) {
		
		while (!(*ucsr0a & 0b100000)) {}
		*udr0 = string[i];
		i++;
	}
	//finish things off with newline
	while (!(*ucsr0a & 0b100000)) {}
	*udr0 = '\n';
	while (!(*ucsr0a & 0b100000)) {}
	*udr0 = '\r';
}

int main(void) {
	
	//remember, in our build.py, we set the baud rate to 115200.
	//the arduino hardware is smart, so to avoid reading random noise, we take more samples.
	//16 times more specifically
	//115200 * 16
	//
	//then, we take into account the clock cycle. the baud rate tells us how many bits are read/sent per second
	//the clock tells us how many instructions can be executed per second, or in other words, how long does the clock take to cycle?
	//clock/baud = how much time to wait (in cycles) per bit sent/read
	//
	//finally, we subtract 1, since the PC counts from 0
	//
	//this results in a ubrr value of 8 (rounded from 7.68)
	//for maybe better results, set baud rate to 9600 in build file, and here to 103 instead of 8 (same math applies)

	//volatile unsigned int baudRate = 8;
	//setBaudRate(baudRate);

	//set ucsr0b (control register) to transmitter enabled mode. ie set flag 4
	//*ucsr0b = 0b00001000;

	//now we can send over a byte (character)
	//to do this, we need to make sure a certain buffer is empty.
	//this current buffer capacity can be determined from bit 5 of ucsr0a. we need to make sure its 1 before sending
	//while (!(*ucsr0a & 0b100000)) {}

	//then we write to udr0
	//*udr0 = 'v';

	sendString("Hello world!", 8);
	

	while (1) {}
	return 0;
}
