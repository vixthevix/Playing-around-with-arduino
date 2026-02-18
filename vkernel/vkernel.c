#include "vkernel.h"

void sei() {
    __asm__ __volatile__ ("sei" ::: "memory"); 
}

void cli() {
    __asm__ __volatile__ ("cli" ::: "memory"); 
}

void __vector_default() {
//    while (1);
//    byte* temp = (byte*) PORTD;
//    *temp = 0xff;
//    while (1);
}

//void __vector_16 (void) __attribute__((weak, alias("__vector_default")));



