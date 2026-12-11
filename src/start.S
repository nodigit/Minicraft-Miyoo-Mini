.syntax unified
.arm
.global _start
.type _start,%function
_start:
 mov r5,r0
 ldr r1,[sp],#4
 mov r2,sp
 bic sp,sp,#7
 mov r4,sp
 mov r3,#0
 sub sp,sp,#16
 str r3,[sp]
 str r5,[sp,#4]
 str r4,[sp,#8]
 ldr r0,=main
 bl __libc_start_main
 mov r7,#1
 svc #0
.section .note.GNU-stack,"",%progbits
