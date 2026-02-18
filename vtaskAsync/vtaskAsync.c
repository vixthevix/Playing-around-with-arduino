#include "../vkernel/vkernel.h"

/*
This task will use the INT0 and INT1 interrupts to perform asynchronous actions along with main.
INT0 listens to PD2 and INT1 listens to PD3 (PD is PortD).
Hardware interrupts (ie with buttons hooked to PD2/3) require DDRD bit 2/3 to be in INPUT mode.
Software interrupts require DDRD bit 2/3 to be in OUPUT mode.

However, this isnt true async, its kinda like fast function calls, especially with the software interrupts.
Consider this to be an "interrupt function". they are good because they cannot be interrupted and trigger faster.
They are also safer generally and used in critical situations.
*/

//addresses we need

byte* portb = (byte*) PORTB;
byte* ddrb = (byte*) DDRB;
byte* pinb = (byte*) PINB;

byte* portd = (byte*) PORTD;
byte* ddrd = (byte*) DDRD;

byte* portc = (byte*) PORTC;
byte* ddrc = (byte*) DDRC;
byte* pinc = (byte*) PINC;


/*
EICRA sets the mode, EIMSK enables the interrupt, EIFR holds the state of the interrupt (on or off).
use eicra and eimsk for set up, not sure if we need to use eifr

with EICRA manipulate the last 4 bits. last two are for int0, front two are for int1.
    00 - held at a low level
    01 - on both rising and falling edges (0 -> 1 and 1 -> 0)
    10 - falling edge
    11 - rising edge

*/

byte* eicra = (byte*) EICRA;
byte* eimsk = (byte*) EIMSK;
byte* eifr = (byte*) EIFR;

void setup_ext0() {
    cli();
    //set up eicra in dual mode
    *eicra = 0b00000001;
    *eimsk = 0b00000001;
    
    sei();
}


//for now just have it sleep for a bit
INTR(EXT0) {
    *portb = 0x00;
    vsleep(1000); //1 second
    *portb = 0xff;
    vsleep(1000);
}

void callEXT0() {
    *portd ^= 0x04; //PD2
}

int main() {
    setup_ext0();
    //set portb in output mode
    *ddrb = 0xff;
    *portb = 0x00;
    
    //set portd in output mode.
    *ddrd = 0xff;
    *portd = 0x00;

    //use special functions for enabling portd.

    while (1) {
        callEXT0();
    }

    return 0;
}
