#include "../vkernel/vkernel.h"

byte* portb = (byte*) PORTB;
byte* ddrb = (byte*) DDRB;
byte* pinb = (byte*) PINB;

byte* portd = (byte*) PORTD;
byte* ddrd = (byte*) DDRD;


/* We need to make debouncing code. essentially, press the button -> saves a time and a reading -> 
 * use a conditional to check
 * if enough time has passed -> check if the reading has changed
 *
 * to do this, all we need is a way of tracking time. 
 * a naive approach uses our sleep function
 * */

int main() {
    
    //for now, assume portb is input and portd is output
    *ddrd = 0xff;
    *ddrb = 0x00;

    *portd = 0x00;
    *portb = 0xff; //for safety
     
    char running = 0;
    char laststate = 0, curstate = 0;

    //try counter system
    int counter = 0;
    const int countermax = 500;
    char pressed = 0;

    while (1) {
        curstate = (*pinb & 0x01) == 0;
        //we detect if the button has been let go (even through bounces
        if (curstate) {
            counter++;
            if (counter >= countermax) {
                if (!pressed) {
                    running = !running;
                    pressed = 1;
                    if (running) *portd = 0xff;
                    else *portd = 0x00;

                }
                counter = countermax; //to avoid overflow
            }
        }
        else {
            counter--;
            if (counter <= 0) {
                counter = 0;
                pressed = 0;
            }
        }

    }

    return 0;
}
