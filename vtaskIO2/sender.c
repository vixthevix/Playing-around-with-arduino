//this is linux side of things so no need for vkernel

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

//now the things needed to read the arduino
#include <unistd.h> //read and write
#include <termios.h>
#include <fcntl.h>
#include <errno.h>


void cleanBuffer(unsigned char* buffer) {
	//unsigned char* data = *buffer;
	
	for (int i = 0; i < strlen(buffer); i++) {
		unsigned char curChar = buffer[i];
		//first, convert lower case to upper case
		if ('a' <= curChar && curChar <= 'z') {
			curChar -= 32; //to convert to upper
		}

		//second, check if its not a letter or a number. converts punctuation to space
		if (curChar != '\n' && curChar != ' ' && (curChar < 'A' || curChar > 'Z') && (curChar < '0' || curChar > '9')) {
			curChar = ' ';
		}

		buffer[i] = curChar;

	}
}

int FDSETUP(int arduinoFD) {
	struct termios settings;
	if (tcgetattr(arduinoFD, &settings) != 0) {
		printf("error getting tcgetattr\n");
		return 1;
	}
	
	//now set up baud rate. currently at 115200, otherwise 9600
	cfsetispeed(&settings, B115200); //input
	cfsetospeed(&settings, B115200); //output
	
	//control flags
	settings.c_cflag &= ~PARENB;
	settings.c_cflag &= ~CSTOPB;
	settings.c_cflag |= CS8;
	settings.c_cflag &= ~CRTSCTS;
	settings.c_cflag |= CREAD | CLOCAL;

	//local flags
	settings.c_lflag &= ~ICANON;
	settings.c_lflag &= ~ECHO;
	settings.c_lflag &= ~ECHOE;
	settings.c_lflag &= ~ISIG;

	//IO flags
	
	settings.c_iflag &= ~(IXON|IXOFF|IXANY);
	settings.c_iflag &= ~(IGNBRK|BRKINT|PARMRK|ISTRIP|INLCR|IGNCR|ICRNL);


	settings.c_oflag &= ~OPOST;
	settings.c_oflag &= ~ONLCR;

	//blocking read settings. these deal with waiting for data to be read;
	settings.c_cc[VMIN] = 1; //read blocks until 1 byte recieved
	settings.c_cc[VTIME] = 0; //block forever, no timeout
	
	//apply these settings to arduinoFD
	if (tcsetattr(arduinoFD, TCSANOW, &settings) != 0) {
		printf("error applying settings to arduinoFD\n");
		return 1;
	}

	
	return 0;
}


int main(void) {
	
	unsigned char finishChar = 0x18; //same safe character arduino recognises
	
	//first, check if the arduino is plugged in. we also get its file descriptor in the process
	
	int arduinoFD = open("/dev/ttyUSB0", O_RDWR | O_NOCTTY); //allow read/write and dont make main terminal activity
	
	if (arduinoFD < 0) {
		printf("error getting arduinoFD\n");
		return 1;
	}

	//now we use termios
	if (FDSETUP(arduinoFD) != 0) {
		printf("FDSETUP error\n");
		return 1;
	}
	

	printf("Hi! welcome to arduino stuff. this is the morse code sender thing\n");
	bool going = true;
	//set the character limit to 100 characters.
	int charLimit = 100;

	while (going) {
		printf("Enter stuff to send to the arduino: ");
		unsigned char* buffer = (unsigned char*) calloc(charLimit, sizeof(unsigned char));
		//scanf("%s ", buffer);
		fgets(buffer, 100, stdin);
		printf("you have put in: %s\n", buffer);
		
		if (strlen(buffer) > charLimit) {
			printf("This sentence goes over the character limit of 100. Try again.\n");
		}
		else {
			//first, clean the string (turn all lower case into upper, and all punctuation into space
			//realloc first
			buffer = (unsigned char*) realloc(buffer, strlen(buffer) + 2);
			cleanBuffer(buffer);
			//also add that special character
			//buffer[strlen(buffer)] = '\n';
			//second, send over the buffer 1 byte at a time. (or not)
			write(arduinoFD, buffer, strlen(buffer));
			//finally, recieve the morse code one byte at a time, then print it
			//initialise a read buffer for the morse data, as well as an index to check when its 0
			//unsigned char* morseBuffer = (unsigned char*) calloc((strlen(buffer) + 1) * 7, 1);
			//unsigned int index = 0;
			unsigned char readByte = 0;
			bool recievedFirst = false;
			printf("sending %s\n", buffer);
			while (true) {
				int numBytes = read(arduinoFD, &readByte, 1);
				
				if (numBytes < 0) {
					printf("error reading: %s", strerror(errno));
					readByte = 1;
					break;
				}
				else if (numBytes > 0) {
					//we write this byte over.
					if (readByte == '\n') break;
					if (!recievedFirst) {
						printf("the arduino sent over the following morse code:\n");
						recievedFirst = true;
					}
					//morseBuffer[index] = readByte;
					printf("%c", readByte);
					//index++;
				}
			}
			
			//by now we either got an error, or we have filled our buffer.
			//if (readByte != 1) { //no error
			//	printf("the arduino sent over the morse code:\n%s\n", morseBuffer);
			//}
			//if (morseBuffer) free(morseBuffer);
		
		}
		if (buffer) free(buffer);

		//prompt to ask again
		printf("\nDo you wish to send something else? (y/n) ");
		char cont[10];
		//scanf("%c", &cont);
		fgets(cont, 10, stdin);
		if (cont[0] != 'y') {
			going = false;
			write(arduinoFD, "\n", 1);
		}

	}
	
	close(arduinoFD);
	return 0;
}
