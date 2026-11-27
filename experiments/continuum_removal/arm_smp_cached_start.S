.syntax unified
.cpu cortex-a9
.fpu vfpv3
.arm
.global _start
.section .text.start
_start:
 cpsid if
 mrc p15,0,r4,c0,c0,5
 and r4,r4,#3
 cmp r4,#0
 ldreq sp,=0x07020000
 ldrne sp,=0x07040000
 mrc p15,0,r0,c1,c0,2
 orr r0,r0,#0x00f00000
 mcr p15,0,r0,c1,c0,2
 isb
 mov r0,#0x40000000
 vmsr fpexc,r0
 cmp r4,#0
 bne wait_table
 ldr r0,=0x00018000
 mov r1,#0
 ldr r5,=0x00000c02
1:
 orr r2,r5,r1,lsl #20
 str r2,[r0,r1,lsl #2]
 add r1,r1,#1
 cmp r1,#4096
 bne 1b
 ldr r2,=0x00011c02
 str r2,[r0]
 mov r1,#1
 ldr r5,=0x00015de6
2:
 orr r2,r5,r1,lsl #20
 str r2,[r0,r1,lsl #2]
 add r1,r1,#1
 cmp r1,#512
 bne 2b
#ifdef CR_OUTPUT_NONCACHE
 /* Map output DDR sections 0x02000000..0x023fffff as shareable normal
    non-cacheable: the non-coherent HP port writes these pages. */
 mov r1,#32
 ldr r5,=0x00011c02
8: orr r2,r5,r1,lsl #20
 str r2,[r0,r1,lsl #2]
 add r1,r1,#1
#ifdef CR_EXTRA_OUTPUT_SECTION
 cmp r1,#37
#else
 cmp r1,#36
#endif
 bne 8b
#endif
#ifdef CR_INTEGER_INPUT_NONCACHE
 /* Converted inputs 0x05000000..0x054fffff are written by the CPU and
    read through the non-coherent PL HP port. */
 mov r1,#80
 ldr r5,=0x00011c02
9: orr r2,r5,r1,lsl #20
 str r2,[r0,r1,lsl #2]
 add r1,r1,#1
 cmp r1,#85
 bne 9b
#endif
 dsb sy
 ldr r0,=0xf8f0000c
 ldr r1,=0xffff
 str r1,[r0]
 ldr r0,=0xf8f00000
 ldr r1,[r0]
 orr r1,r1,#1
 str r1,[r0]
 dsb sy
#ifdef CR_L2
 /* PL310 setup follows Xilinx standalone Xil_L2CacheEnable defaults. */
 ldr r0,=0xf8f02104
 ldr r1,[r0]
 ldr r2,=0xfff1ffff
 and r1,r1,r2
 ldr r2,=0x72360000
 orr r1,r1,r2
 str r1,[r0]
 ldr r0,=0xf8f02108
 ldr r1,=0x111
 str r1,[r0]
 ldr r0,=0xf8f0210c
 ldr r1,=0x121
 str r1,[r0]
 ldr r0,=0xf8f0221c
 ldr r1,[r0]
 ldr r0,=0xf8f02220
 str r1,[r0]
 ldr r0,=0xf8f0277c
 ldr r1,=0xffff
 str r1,[r0]
7: ldr r1,[r0]
 cmp r1,#0
 bne 7b
 ldr r0,=0xf8f02730
 mov r1,#0
 str r1,[r0]
 dsb sy
 ldr r0,=0xf8f02100
 mov r1,#1
 str r1,[r0]
 dsb sy
#endif
 ldr r0,=0x17000
 mov r1,#1
 str r1,[r0]
 dsb sy
 b configure
wait_table:
 ldr r0,=0x17000
3: ldr r1,[r0]
 cmp r1,#1
 bne 3b
 dmb sy
configure:
 mov r0,#0
 mcr p15,2,r0,c0,c0,0
 isb
 mrc p15,1,r0,c0,c0,0
 ubfx r1,r0,#13,#15
 ubfx r2,r0,#3,#10
 and r3,r0,#7
 add r3,r3,#4
 clz r5,r2
4: mov r6,r1
5: lsl r7,r2,r5
 orr r7,r7,r6,lsl r3
 mcr p15,0,r7,c7,c6,2
 subs r6,r6,#1
 bpl 5b
 subs r2,r2,#1
 bpl 4b
 dsb sy
 mov r0,#0
 mcr p15,0,r0,c7,c5,0
 mcr p15,0,r0,c8,c7,0
 mcr p15,0,r0,c2,c0,2
 ldr r0,=0x00018000
 mcr p15,0,r0,c2,c0,0
 mvn r0,#0
 mcr p15,0,r0,c3,c0,0
 mrc p15,0,r0,c1,c0,1
 orr r0,r0,#0x40
 mcr p15,0,r0,c1,c0,1
 isb
 mrc p15,0,r0,c1,c0,0
 orr r0,r0,#0x1800
 orr r0,r0,#5
 mcr p15,0,r0,c1,c0,0
 dsb sy
 isb
 bl main
6: b 6b
