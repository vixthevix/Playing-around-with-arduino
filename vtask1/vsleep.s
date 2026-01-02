; vsleep.s

.global vsleep

vsleep:
;the inputted milliseconds are stored in r25:r24. since unsigned
;int is 2 bytes on arduino, we store high byte in r25 and low byte in r24

;we need to be able to wait 1 millisecond.
;on the arduino, one clock cycle is 6.25*10^-5 milliseconds
;for each millisecond in our input, we must perform 16000 1 clock cycle instructions
;maths came out wrong initially, so modified it so each loop has 4 clock cycles instead of 1
;this is split into 3 loops: number of milliseconds loop (with r24 and r25), a 20 loop, and a 200 loop

;registers we can use safely are r18 - r27 (with the exception of r25 and r24 ofc)

;for safety, we will store 20 and 200 in r20 and r21 respectively

ldi r20, 20
ldi r21, 200

cpi r24,0
brne vs_start
;else
cpi r25,0
brne vs_start
;else everything is 0, so we end
rjmp end


vs_start: ;init loops, these ldi happen less frequently so should be safe
mov r18,r20
mov r19,r21

vs_125_loop:
dec r18 ;1 cc

	vs_128_loop:
	dec r19 ;1 cc
	cpi r19,0
	brne vs_128_loop

mov r19,r21
cpi r18,0
brne vs_125_loop

;now our r24 and r25 comparison
cpi r24,0
brne dec_r24
;else its 0
cpi r25,0
brne dec_r25
; else everything is 0 so we end

end:
ret

dec_r24:
dec r24
rjmp vs_start

dec_r25:
dec r25
ldi r24, 0xff
rjmp vs_start



