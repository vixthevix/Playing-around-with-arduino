#include "../vkernel/vkernel.h"

/*
This task will use the INT0 and INT1 interrupts to perform asynchronous actions along with main.
INT0 listens to PD2 and INT1 listens to PD3 (PD is PortD).
Hardware interrupts (ie with buttons hooked to PD2/3) require DDRD bit 2/3 to be in INPUT mode.
Software interrupts require DDRD bit 2/3 to be in OUPUT mode.

However, this isnt true async, its kinda like fast function calls, especially with the software interrupts.
Consider this to be an "interrupt function". they are good because they cannot be interrupted and trigger faster.
They are also safer generally and used in critical situations.

Async1 dealt with using EXT0.

Async2 will be about pseudo true async, using preemptive scheduling (from OSC!!!)
Look at notes 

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


//this test code will be multischeduling 2 to 3 functions. each one will blink an LED at different rates.
//eventually, each function will be able to do different things, such as one is LED, another is button IO etc.
//so we need to create structs or smth for this.

//every task would need to have the same kind of function. this depends on the definition below.
//this also means every function would need the exact same parameters regardless.
typedef void (*taskFn)(void);

typedef struct fnInfo {
    taskFn fn; //the function to be called
    byte* sp; //stack pointer
    byte active; //bool to see if active or no.
} fnInfo;

byte* fnInfoSpInit(byte* sp, taskFn fn) {
    //the CPU SP stuff reads the bottom of the stack in a specific order when pushing or popping data.
    //
    // BOTTOM ---
    // SREG
    // GPRs
    // PC
    // TOP ---

    //first, the PC. quite literally its just the first address of the function call.
    //type casting needed to get the address, as well as bit shifting to get high and low bytes.
    //stack stores things in reverse, so we need the low byte first then the high byte.

    unsigned long fnAddr = (unsigned long) fn;
    
    //low byte
    *sp = (fnAddr & 0xff);
    sp--; //shifts the address itself.

    //high byte
    *sp = (fnAddr >> 8); //shift over a full byte.
    sp--;

    //second, the GPRs. They are meant to be empty so we zero them out. 
    //the arduino has 32 GPRs.

    for (int i = 0; i < 32; i++) {
        *sp = 0;
        sp--;
    }

    //finally, SREG. In order for the function to actually be interrupted and loaded with timer0, we must allow
    //the function to be interrupted using SREG.
    
    *sp = 0b10000000; //last bit enables interupts (kind of like sei function);
    //dont decrement since we are done.

    return sp;
}

void fnInfoInit(fnInfo* info, taskFn fn, byte fnStack[TASKSTACKSIZE]) {
    info->fn = fn;
    info->active = 0;
    
    //stack grows downwards, so point to top
    //however, we must init with special function (see notes).
    info->sp = fnInfoSpInit(&fnStack[TASKSTACKSIZE - 1], fn);
}

//timer0 setup

byte* tccr0a = (byte*) TCCR0A;
byte* tccr0b = (byte*) TCCR0B;
byte* timsk0 = (byte*) TIMSK0;

void setup_timer0() {
    cli();
    *tccr0a = 0; //normal mode
    *tccr0b = 0b00000011; 
    *timsk0 = 0b00000001; 
    sei();
}



//we can now define the main vkernel loop.
//actually nevermind.
//
//our main loop will actually just straight up be the timer0 interrupt timer. it will track the time and perform
//swaps. because of this, all of our functions in the queue must be infinite loops (for now).

//for starters, we need a circular queue struct or something.

//10 tasks max at a time
#define FNINFOMAX 10
typedef struct fnInfoQueue {
    fnInfo tasks[FNINFOMAX];
    byte taskCount;
    
    //store index trackers
    byte front;
    byte back;
} fnInfoQueue;

void fnInfoQueueInit(fnInfoQueue* q) {
    q->taskCount = 0;
    q->front = 0;
    q->back = 0;
}

void fnInfoQueueAdd(fnInfoQueue* q, taskFn fn, byte fnStack[TASKSTACKSIZE]) {
    ///we store where front is and bump up front.
    //first we check the taskCount;

    if (q->taskCount == FNINFOMAX) return;

    fnInfoInit(&(q->tasks[q->front]), fn, fnStack);
    q->front += 1;
    q->front %= FNINFOMAX;
    q->taskCount++;
}

fnInfo fnInfoQueuePop(fnInfoQueue* q) {
    ///we store where front is and bump up front.
    //first we check the taskCount;

    if (q->taskCount == 0) return (fnInfo){NULL, NULL, 0};

    fnInfo cur = q->tasks[q->back];
    q->back += 1;
    q->back %= FNINFOMAX;
    q->taskCount--;

    return cur;
}


//we need to count every set interval to see if a program is still active
//for this, we need a global pointer (or index) to the current program being executed

volatile unsigned long timer0_time = 0;
volatile unsigned long asyncTime = 0;
volatile fnInfo* currentFn;
byte currentFnIndex = 0;
fnInfoQueue q;
const unsigned long quantum = 10; //10 milliseconds give or take

//we do need two functions. first, we need something to schedule
//the program to move on to the next task using the global index.

// since the interrupt will be naked, we cannot put any C code in it.
// we need a separate function to put our C in to call from the ASM.

void tick() {
    if (!asyncTime) {
        currentFnIndex++;
        if (currentFnIndex >= q.taskCount) currentFnIndex = 0;
        currentFn = &(q.tasks[currentFnIndex]);
    }
    timer0_time++;
    asyncTime++;
    if (asyncTime >= quantum) asyncTime = 0;
}

// INTR(TIMER0_OVERFLOW) {
//cannot use macro as we must ensure no extra code is added by the compiler.
//the naked attribute ensures this.
__attribute__((naked)) void TIMER0_OVERFLOW(void) {
    /*
    Three addresses we are using are
    SREG 0x3f
    SPL 0x3d
    SPH 0x3e
    */
    
    //step 1: save everything to the stack
    __asm__ __volatile__ (
        "push r0 \n\t"
        "in r0, 0x3f \n\t"   //read SREG
        "push r0 \n\t"       //save SREG
        "eor r1, r1 \n\t"    //gcc requires r1 to be 0 in order to function
        "push r1 \n\t"
        "push r2 \n\t"  "push r3 \n\t"  "push r4 \n\t"  "push r5 \n\t"
        "push r6 \n\t"  "push r7 \n\t"  "push r8 \n\t"  "push r9 \n\t"
        "push r10 \n\t" "push r11 \n\t" "push r12 \n\t" "push r13 \n\t"
        "push r14 \n\t" "push r15 \n\t" "push r16 \n\t" "push r17 \n\t"
        "push r18 \n\t" "push r19 \n\t" "push r20 \n\t" "push r21 \n\t"
        "push r22 \n\t" "push r23 \n\t" "push r24 \n\t" "push r25 \n\t"
        "push r26 \n\t" "push r27 \n\t" "push r28 \n\t" "push r29 \n\t"
        "push r30 \n\t" "push r31 \n\t"
    );

    //step 2: save the current stack pointer to currentFn
    //this is because currentFn's stack has changed, so its sp must as well.
    //currentfn->sp is located 2 bytes away from the start of the struct (fn pointer)

    __asm__ __volatile__ (
        "lds r26, currentFn \n\t"     // Load low byte of pointer address
        "lds r27, currentFn + 1 \n\t" // Load high byte of pointer address
        //in AVR asm, the symbol X represents the registers r26:r27.
        //this is why its commonly used to temporarily store addresses,
        //like how we are doing here.

        //sp offset
        "adiw r26, 2 \n\t"            
        
        "in r0, 0x3d \n\t"            // Read Hardware SPL
        "st X+, r0 \n\t"              // Store into struct, increment X
        "in r0, 0x3e \n\t"            // Read Hardware SPH
        "st X, r0 \n\t"               // Store into struct
    );

    //step 3: update currentFn

    __asm__ __volatile__ (
        "call tick \n\t"
    );

    //step 4: update SPH and SPL
    //we just switched functions, so our previous SP is invalid.
    //we must use the new currentFn's sp to update SP.

    __asm__ __volatile__ (
        // Reload X from 'currentFn' (It might have changed!)
        "lds r26, currentFn \n\t"
        "lds r27, currentFn + 1 \n\t"
        
        // Add Offset 2
        "adiw r26, 2 \n\t"
        
        // Read Struct and Write to Hardware SP
        "ld r0, X+ \n\t"     // Load Low Byte
        "out 0x3d, r0 \n\t"  // Update SPL
        "ld r0, X \n\t"      // Load High Byte
        "out 0x3e, r0 \n\t"  // Update SPH
    );

    //step 5: get back the top of the stack with the GPRs, SREG and other stuff
    //the inverse of step 1 with the new currentFN

    __asm__ __volatile__ (
        "pop r31 \n\t" "pop r30 \n\t" "pop r29 \n\t" "pop r28 \n\t"
        "pop r27 \n\t" "pop r26 \n\t" "pop r25 \n\t" "pop r24 \n\t"
        "pop r23 \n\t" "pop r22 \n\t" "pop r21 \n\t" "pop r20 \n\t"
        "pop r19 \n\t" "pop r18 \n\t" "pop r17 \n\t" "pop r16 \n\t"
        "pop r15 \n\t" "pop r14 \n\t" "pop r13 \n\t" "pop r12 \n\t"
        "pop r11 \n\t" "pop r10 \n\t" "pop r9 \n\t"  "pop r8 \n\t"
        "pop r7 \n\t"  "pop r6 \n\t"  "pop r5 \n\t"  "pop r4 \n\t"
        "pop r3 \n\t"  "pop r2 \n\t"  "pop r1 \n\t"
        
        "pop r0 \n\t"        // Pop saved SREG
        "out 0x3f, r0 \n\t"  // Restore SREG
        "pop r0 \n\t"        // Restore real R0
        
        "reti \n\t"          // Return to new task
    );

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




/*
EICRA sets the mode, EIMSK enables the interrupt, EIFR holds the state of the interrupt (on or off).
use eicra and eimsk for set up, not sure if we need to use eifr

with EICRA manipulate the last 4 bits. last two are for int0, front two are for int1.
    00 - held at a low level
    01 - on both rising and falling edges (0 -> 1 and 1 -> 0)
    10 - falling edge
    11 - rising edge

*/

// byte* eicra = (byte*) EICRA;
// byte* eimsk = (byte*) EIMSK;
// byte* eifr = (byte*) EIFR;

// void setup_ext0() {
//     cli();
//     //set up eicra in dual mode
//     *eicra = 0b00000001;
//     *eimsk = 0b00000001;
    
//     sei();
// }


// //for now just have it sleep for a bit
// INTR(EXT0) {
//     *portb = 0x00;
//     vsleep(1000); //1 second
//     *portb = 0xff;
//     vsleep(1000);
// }

// void callEXT0() {
//     *portd ^= 0x04; //PD2
// }


//lets make some default tasks
//give each one a stack too

byte fn1Stack[TASKSTACKSIZE];
void fn1() {
    volatile unsigned long curTime = vmillis();
    const unsigned long limit = 500; //milliseconds
    char on = 0;
    while (1) {
        if ((vmillis() - curTime) >= limit) {
            curTime = vmillis();
            on = 1;
        }
        if (on) {
            on = 0;
            *portb ^= 0b00001000;
        }
    }
}

byte fn2Stack[TASKSTACKSIZE];
void fn2() {
    volatile unsigned long curTime = vmillis();
    const unsigned long limit = 1000; //milliseconds
    char on = 0;
    while (1) {
        if ((vmillis() - curTime) >= limit) {
            curTime = vmillis();
            on = 1;
        }
        if (on) {
            on = 0;
            *portb ^= 0b00000001;
        }
    }
}


int main() {

    //set up our queue, and timer0. as well as other stuff.
    fnInfoQueueInit(&q);
    fnInfoQueueAdd(&q, fn1, fn1Stack);
    fnInfoQueueAdd(&q, fn2, fn2Stack);

    //set up the currentFn
    currentFn = &(q.tasks[0]);
    currentFnIndex = 0;

    *ddrb = 0xff; //output

    //now we setup our timer
    setup_timer0();

    while (1); //we're done :)

    return 0;
}
