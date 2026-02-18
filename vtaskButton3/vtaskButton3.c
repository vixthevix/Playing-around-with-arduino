#include "../vkernel/vkernel.h"

byte* portb = (byte*) PORTB;
byte* ddrb = (byte*) DDRB;
byte* pinb = (byte*) PINB;

byte* portd = (byte*) PORTD;
byte* ddrd = (byte*) DDRD;

//addresses for timers
byte* tccr0a = (byte*) TCCR0A;
byte* tccr0b = (byte*) TCCR0B;
byte* timsk0 = (byte*) TIMSK0;


/* We need to make debouncing code. essentially, press the button -> saves a time and a reading -> 
 * use a conditional to check
 * if enough time has passed -> check if the reading has changed
 *
 * to do this, all we need is a way of tracking time. 
 * a naive approach uses our sleep function
 * a different one uses a counter value (vtaskButton3)
 * 
 * this is the ultimate counter that properly uses interrupts to set up a timer
 *
 * */

//first we have to define what our interrupt will do
//use a vkernel defined macro to define
volatile unsigned long timer0_time = 0;

INTR(TIMER0_OVERFLOW) {
    timer0_time++;
}

//now we have to set up our millis function

void setup_vmillis() {
    cli();

    *tccr0a = 0; //normal mode
    *tccr0b = 0b00000011; //this sets the tick frequency to 64, which results in around 1000 overflows per second. Remember that at every overflow TIMER_0_OVERFLOW executes and increaes our variable.

    //we need to let the device know that we are enabling overflow interrupts specifically, since there are different kinds.
    //we use timsk0 for this.

    *timsk0 = 0b00000001; //last bit is flag for Timer Overflow Interrupts (TOI)



    //enable global interrupts now
    sei();
}

unsigned long vmillis() {
    unsigned long ms = 0;

    //in order to get an accurate value, we need to temporarily disable interrupts, because the timer
    //can increment midway through our read.

    cli();
    ms = timer0_time;
    sei();
    return ms;
}


int main() {
    setup_vmillis();
    //for now, assume portb is input and portd is output
    *ddrd = 0xff;
    *ddrb = 0x00;

    *portd = 0x00;
    *portb = 0xff; //for safety
     
    char running = 0, curstate = 0, laststate = 0, buttonstate = 0;

    unsigned long 
        lastDebounceTime = 0,
        debounceDelay = 10;

    while (1) {
        curstate = (*pinb & 0x01) == 0;
        
        //has the button been pressed/released?
        if (curstate != laststate) {
            lastDebounceTime = vmillis(); //get the current time
        }

        if ((vmillis() - lastDebounceTime) > debounceDelay) {
            //another check to see if the button state has changed.
            if (curstate != buttonstate) {
                buttonstate = curstate;

                if (curstate) {
                    running = !running;
                }
            }
        }

        if (running) *portd = 0xff;
        else *portd = 0x00;


        laststate = curstate;
    }
    return 0;
}
