#include "../vkernel/vkernel.h"

byte* portb = (byte*) PORTB;
byte* ddrb = (byte*) DDRB;
byte* pinb = (byte*) PINB;

byte* portd = (byte*) PORTD;
byte* ddrd = (byte*) DDRD;



int main() {
    
    //for now, assume portb is input and portd is output
    *ddrd = 0xff;
    *ddrb = 0x00;

    *portd = 0x00;
    *portb = 0xff; //for safety

    //we know the button is not pressed when its 0. for inputs, we read from pinb

    //the reason we turn on the LED when pinb returns 0 is because, when we provide portb with 0xff (all high voltage), it sits at a high. when pinb reads it, it will read a 1. when the button is pushed (completing the circuit), a new path of least resistance appears for the voltage (directly to ground). as a result, the voltage drops from 5V to 0V, and pinb reads portb as 0.
    //this is called a Pull-Up resistor.

    while (1) {
        //since a voltage cannot be 0, we must assume low voltage is 1
//        if (((*pinb & 0x01) == 0) && ((*pinb & 0x02) == 0)) { //AND gate
//        if (((*pinb & 0x01) == 0) || ((*pinb & 0x02) == 0)) { //OR gate
        if (!((*pinb & 0x01) == 0) != !((*pinb & 0x02) == 0)) { //XOR gate
            *portd = 0xff;
        }
        else {
            *portd = 0x00;
        }
    }

    return 0;
}
