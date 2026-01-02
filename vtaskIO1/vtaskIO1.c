#include "../vkernel/vkernel.h"

byte* udr0 = (byte*) UDR0;	
byte* ubrr0h = (byte*) UBRR0H;
byte* ubrr0l = (byte*) UBRR0L;
byte* ucsr0b = (byte*) UCSR0B;
byte* ucsr0a = (byte*) UCSR0A;
byte* sreg = (byte*) SREG;
byte* ddrb = (byte*) DDRB;
byte* portb = (byte*) PORTB;
byte* portd = (byte*) PORTD;
byte* ddrd = (byte*) DDRD;

void setBaudRate(volatile unsigned int rate) {
	*ubrr0h = (byte) (rate >> 8); //take last byte by shifting it to the first byte
	*ubrr0l = (byte) (rate & 0xff);//take first byte via masking
}

void sendString(const char* string, volatile unsigned int ubrr) {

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

byte recieveByte() {
	*ucsr0b = 0b00011000; //set bits 3 and 4 for transmitting and recieving
	while (!(*ucsr0a & 0b10000000)) {}

	return *udr0;
}

void setLED(byte bits) {
	//*ucsr0b = 0b00000000; //set bits 3 and 4 for transmitting and recieving
	*ddrd = 0xf0;
	*ddrb = 0x0f;

	//currently, cuz idk, portb will lower 4 bits and portd will be upper 4 bits
	
	*portb = bits & 0x0f;
	*portd = bits & 0xf0;
}

void bitNumberDisplay() {
	byte number = recieveByte();
	number -= '0';
	if (number < 0 || number > 9) return;

	setLED(1 << (number-1));
}

int main(void) {
	unsigned int baudRate = 8; //or 103	
	//sendString("Hello world!", baudRate);
	
	setBaudRate(baudRate);
	*ucsr0b = 0b00011000; //set bits 3 and 4 for transmitting and recieving

	while (1) {
		//this is for displaying ASCII
		//setLED(recieveByte());
		bitNumberDisplay();

	}
	return 0;
}
