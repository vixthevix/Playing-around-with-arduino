#include "../vkernel/vkernel.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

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

void sendString(const byte* string) {

	int i = 0;
	while (string[i]) {
		
		while (!(*ucsr0a & 0b100000)) {}
		*udr0 = string[i];
		i++;
	}
	//finish things off with newline
//	while (!(*ucsr0a & 0b100000)) {}
//	*udr0 = '\n';
//	while (!(*ucsr0a & 0b100000)) {}
//	*udr0 = '\r';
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


byte finishChar = 0x18; //a safe unprintable character that signifies end of message recv

volatile int waitForLinux(byte* initBuffer, byte size) {
	//start with an initial buffer size, this will reduce the number of reallocs we have to do
	unsigned int maxSize = 0xffff; //max size is 2 bytes size 
	unsigned int initSize = 0xff; //byte size
	unsigned int curSize = 0;
	//byte* initBuffer = (byte*) calloc(initSize, sizeof(byte));
	//byte initBuffer[100];
	byte finishedRecv = 0;
	while (!finishedRecv) {
		byte curRecv = recieveByte();
		
		//we check if this byte is empty
		if (curRecv == '\n') {
			finishedRecv = 1;
			//also check if this is the first character
			if (curSize == 0) {
				//free(initBuffer);
				return -1;
			}
			break;
		}
		//otherwise update buffer
		initBuffer[curSize] = curRecv;
		curSize++;
		if (curSize >= size) {
			break;
		}
	}
	
	//just realloc to the current size and return it
	//initBuffer = (byte*) realloc(initBuffer, sizeof(byte) * (curSize + 1));	
	return curSize;
}

void processMorse(const byte* code) {
	
	const unsigned int waitSize = 250; //milliseconds

	unsigned int codesize = strlen(code);
	for (int i = 0; i < codesize; i++) {
		byte part = code[i];

		switch (part) {
			case '.': {
					setLED(0xff);
					vsleep(waitSize);
					setLED(0);
					vsleep(waitSize);
					break;
				  }

			case '-': {
					setLED(0xff);
					vsleep(waitSize * 3);
					setLED(0);
					vsleep(waitSize);
					break;
				  }
			
			case ' ': {
					setLED(0);
					vsleep(waitSize * 2);
					break;
				  }
			
			case 'w': {
					setLED(0);
					vsleep(waitSize * 4);
					break;
				  }
			
			default:  {
					setLED(0);
					vsleep(waitSize * 4);
					break;
				  }

		}
	}
}

void processData(byte* data, byte dataSize) {
	//what we can do is translate the data into morse code first, then have a separate function handle that data
	//use a switch case
	
	//we need a place to store the current character
	//since sizes will be an issue, I will create a cap on the string length of data in the linux side of things
	//furthermore, the data will be cleaned. 
	//all commas turn into full stops
	//every other punctuation is replaced with space.
	//only punctuation is full stop.
	//if there is a space in front of full stop, it is removed (everything comes backwards)
	//also, all lower case letters become capital.
	//all of that is done on linux side of things however.
	//actually for now, all punctuation is replaced with spaces. because i cba
	


	//unsigned int dataSize = strlen(data);
	//since the max morse code is 5 characters long (numbers), we will multiply dataSize by 5
	//if not using numbers, by 4.
	//also to accomodate for waiting periods, we add two more, so 7 (or 6)
	//byte* morseData = (byte*) calloc((dataSize + 1) * 7, sizeof(byte));
	//byte* mptr = morseData;

	//actually, we dont have to accomodate for anything.
	//we can just run the LED loop while its processing the data
	
	
	for (int i = 0; i < dataSize; i++) {
		byte curByte = data[i];
		
		switch (curByte) {
	    case 'A':
                processMorse(".- ");
                sendString(".- ");
                break;
            case 'B':
                processMorse("-... ");
                sendString("-... ");
                break;
            case 'C':
                processMorse("-.-. ");
                sendString("-.-. ");
                break;
            case 'D':
                processMorse("-.. ");
                sendString("-.. ");
                break;
            case 'E':
                processMorse(". ");
                sendString(". ");
                break;
            case 'F':
                processMorse("..-. ");
                sendString("..-. ");
                break;
            case 'G':
                processMorse("--. ");
                sendString("--. ");
                break;
            case 'H':
                processMorse(".... ");
                sendString(".... ");
                break;
            case 'I':
                processMorse(".. ");
                sendString(".. ");
                break;
            case 'J':
                processMorse(".--- ");
                sendString(".--- ");
                break;
            case 'K':
                processMorse("-.- ");
                sendString("-.- ");
                break;
            case 'L':
                processMorse(".-.. ");
                sendString(".-.. ");
                break;
            case 'M':
                processMorse("-- ");
                sendString("-- ");
                break;
            case 'N':
                processMorse("-. ");
                sendString("-. ");
                break;
            case 'O':
                processMorse("--- ");
                sendString("--- ");
                break;
            case 'P':
                processMorse(".--. ");
                sendString(".--. ");
                break;
            case 'Q':
                processMorse("--.- ");
                sendString("--.- ");
                break;
            case 'R':
                processMorse(".-. ");
                sendString(".-. ");
                break;
            case 'S':
                processMorse("... ");
                sendString("... ");
                break;
            case 'T':
                processMorse("- ");
                sendString("- ");
                break;
            case 'U':
                processMorse("..- ");
                sendString("..- ");
                break;
            case 'V':
                processMorse("...- ");
                sendString("...- ");
                break;
            case 'W':
                processMorse(".-- ");
                sendString(".-- ");
                break;
            case 'X':
                processMorse("-..- ");
                sendString("-..- ");
                break;
            case 'Y':
                processMorse("-.-- ");
                sendString("-.-- ");
                break;
            case 'Z':
                processMorse("--.. ");
                sendString("--.. ");
                break;
            case '0':
                processMorse("----- ");
                sendString("----- ");
                break;
            case '1':
                processMorse(".---- ");
                sendString(".---- ");
                break;
            case '2':
                processMorse("..--- ");
                sendString("..--- ");
                break;
            case '3':
                processMorse("...-- ");
                sendString("...-- ");
                break;
            case '4':
                processMorse("....- ");
                sendString("....- ");
                break;
            case '5':
                processMorse("..... ");
                sendString("..... ");
                break;
            case '6':
                processMorse("-.... ");
                sendString("-.... ");
                break;
            case '7':
                processMorse("--... ");
                sendString("--... ");
                break;
            case '8':
                processMorse("---.. ");
                sendString("---.. ");
                break;
            case '9':
                processMorse("----. ");
                sendString("----. ");
                break;        
	    case ' ':
                processMorse("w");
		sendString("/ "); //signifying new line
		break;
		}
		//we add two more waits, for the space between letters. every letter, by default, ends with a wait.
		//this logic applies to space as well
		//mptr += sprintf(mptr, "ww");
	}
	
	//then realloc to save space and free data.
	//morseData = (byte*) realloc(morseData, sizeof(byte) * (strlen(morseData) + 2));
	//morseData[strlen(morseData)] = '\n';
	//free(data);
	sendString("\n"); //to signify end
			  //
	
	//return morseData;

}

int main() {
	unsigned int baudRate = 8; //or 103
	setBaudRate(baudRate);
	*ucsr0b = 0b00011000; //bits 3 and 4 for send and recv
	

	
	unsigned char going = 1;
	while (going) {
		//first, we wait for the linux program to send over data
		byte data[100];
		volatile int dataSize = waitForLinux(data, 100);
		if (dataSize == -1) {
			going = 0;
			setLED(0);
			break;
		}
		
		//second, analyse the string. for each character, do the morse code on the LED, and translate it
		//into the morse code equivalent with - and . (add to a string with malloc)

		//byte* morse = processData(data);
		processData(data, dataSize);
		//third and finally, send over the string
		//sendString(morse);
		//free(morse);
		//free(data);
	}
	setLED(0b10101010);
	while (1) {}
	return 0;
}
