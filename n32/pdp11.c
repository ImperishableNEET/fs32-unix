/*
 * Integer PDP-11 interpreter adapted from js-pdp11 by Julius Schmidt (2011).
 * The earlier FieldCPU adaptation is based on the same MIT-licensed reference.
 * See ../reference/LICENSE and ../NOTICE.md for provenance.
 */
#include <stdbool.h>
#include "libn32.h"
#include "pdp11.h"
#include "platform.h"

enum {
    FLAGN = 8, FLAGZ = 4, FLAGV = 2, FLAGC = 1,
    INTBUS = 0004, INTINVAL = 0010, INTFAULT = 0250,
    INTCLOCK = 0100, INTRK = 0220, INTRX = 060, INTTX = 064
};

uint16_t memory[PDP_MEMORY_WORDS];
static uint16_t R[8], KSP, USP, PS, curPC, instr;
static uint16_t SR0, SR2, pars[16], pdrs[16];
static uint16_t LKS, TKS, TPS, keyboard;
static uint16_t RKDS, RKER, RKCS, RKWC, RKDA;
static uint32_t RKBA;
static unsigned curuser, prevuser, waiting, irqClock, irqRK, irqRX, irqTX;
static uint32_t last_tick;

static int32_t decode(int32_t address, int32_t write, int32_t user);
static void physwrite16(int32_t address, int32_t value);
static uint16_t mmuread16(unsigned address);
static void mmuwrite16(unsigned address, uint16_t value);
static uint16_t consread16(unsigned address);
static void conswrite16(unsigned address, uint16_t value);
static uint16_t rkread16(unsigned address);
static void rkwrite16(unsigned address, uint16_t value);
static void rkreset(void);
static uint32_t shift_signed(uint32_t value, unsigned count, unsigned width);
static void raise_trap(unsigned vector) __attribute__((noreturn));

struct trap_context { uint32_t registers[12]; };
static struct trap_context instruction_context, vector_context;
static struct trap_context *trap_target;
extern unsigned save_context(struct trap_context *context) __attribute__((returns_twice));
extern void resume_context(struct trap_context *context, unsigned vector) __attribute__((noreturn));

static int32_t xor(int32_t a, int32_t b)
{
    return (a || b) && !(a && b);
}

static void switchmode(int32_t newm)
{
    prevuser = curuser;
    curuser = newm;
    if(prevuser) USP = R[6];
    else KSP = R[6];
    if(curuser) R[6] = USP;
    else R[6] = KSP;
    PS &= 0007777;
    if(curuser) PS |= (1<<15)|(1<<14);
    if(prevuser) PS |= (1<<13)|(1<<12);
}

static int32_t physread16(int32_t a)
{
    if(a & 1) raise_trap(INTBUS);
    if(a < 0760000) return memory[a>>1];
    if(a == 0777546) return LKS;
    if(a == 0777570) return 0173030;
    if(a == 0777572) return SR0;
    if(a == 0777576) return SR2;
    if(a == 0777776) return PS;
    if((a & 0777770) == 0777560) return consread16(a);
    if((a & 0777760) == 0777400) return rkread16(a);
    if((a & 0777600) == 0772200 || (a & 0777600) == 0777600) return mmuread16(a);

    raise_trap(INTBUS);
}

static int32_t physread8(int32_t a)
{
    int32_t val;
    val = physread16(a & ~1);
    if(a & 1) return val >> 8;
    return val & 0xFF;
}

static void physwrite8(int32_t a, int32_t v)
{
    if(a < 0760000) {
        if(a & 1) {
            memory[a>>1] &= 0xFF;
            memory[a>>1] |= (v & 0xFF) << 8;
        } else {
            memory[a>>1] &= 0xFF00;
            memory[a>>1] |= v & 0xFF;
        }
    } else {
        if(a & 1) {
            physwrite16(a&~1, (physread16(a & ~1) & 0xFF) | ((v & 0xFF) << 8));
        } else {
            physwrite16(a&~1, (physread16(a) & 0xFF00) | (v & 0xFF));
        }
    }
}

static void physwrite16(int32_t a, int32_t v)
{
    if(a & 1) raise_trap(INTBUS);
    if(a < 0760000) memory[a>>1] = v;
    else if(a == 0777776) {
        switch((v & 0xffff) >> 14) {
        case 0: switchmode(false); break;
        case 3: switchmode(true); break;
        default: raise_trap(INTINVAL);
        }
        switch((v >> 12) & 3) {
        case 0: prevuser = false; break;
        case 3: prevuser = true; break;
        default: raise_trap(INTINVAL);
        }
        PS = v;
    }
    else if(a == 0777546) LKS = v;
    else if(a == 0777572) SR0 = v;
    else if((a & 0777770) == 0777560) conswrite16(a,v);
    else if((a & 0777700) == 0777400) rkwrite16(a,v);
    else if((a & 0777600) == 0772200 || (a & 0777600) == 0777600) mmuwrite16(a,v);
    else raise_trap(INTBUS);
}

static int32_t read8(int32_t a)
{
    return physread8(decode(a, false, curuser));
}

static int32_t read16(int32_t a)
{
    return physread16(decode(a, false, curuser));
}

static void write8(int32_t a, int32_t v)
{
    physwrite8(decode(a, true, curuser),v);
}

static void write16(int32_t a, int32_t v)
{
    physwrite16(decode(a, true, curuser),v);
}

static int32_t fetch16(void)
{
    int32_t val;
    val = read16(R[7]);
    R[7] += 2;
    return val;
}

static void push(int32_t v)
{
    R[6] -= 2;
    write16(R[6], v);
}

static int32_t pop(void)
{
    int32_t val;
    val = read16(R[6]);
    R[6] += 2;
    return val;
}

static int32_t aget(int32_t v, int32_t l)
{
    int32_t addr;
    if((v & 7) >= 6 || (v & 010)) l = 2;
    if((v & 070) == 000) {
        return -(v + 1);
    }
    switch(v & 060) {
    case 000:
        v &= 7;
        addr = R[v & 7];
        break;
    case 020:
        addr = R[v & 7];
        R[v & 7] += l;
        break;
    case 040:
        R[v & 7] -= l;
        addr = R[v & 7];
        break;
    case 060:
        addr = fetch16();
        addr += R[v & 7];
        break;
    }
    addr &= 0xFFFF;
    if(v & 010) {
        addr = read16(addr);
    }
    return addr;
}

static int32_t memread(int32_t a, int32_t l)
{
    if(a < 0) {
        if(l == 2)
            return R[-(a + 1)];
        else
            return R[-(a + 1)] & 0xFF;
    }
    if(l == 2)
        return read16(a);
    return read8(a);
}

static void memwrite(int32_t a, int32_t l, int32_t v)
{
    if(a < 0) {
        if(l == 2)
            R[-(a + 1)] = v;
        else {
            R[-(a + 1)] &= 0xFF00;
            R[-(a + 1)] |= v & 0xff;
        }
    } else if(l == 2)
        write16(a, v);
    else
        write8(a, v);
}

static void branch(int32_t o)
{
    if(o & 0x80) {
        o = -(((~o)+1)&0xFF);
    }
    o <<= 1;
    R[7] += o;
}

static void step(void)
{
    int32_t val, val1, val2, ia, da, sa, d, s, l, o, max, maxp, msb;

    if(waiting) return;
    curPC = R[7];
    ia = decode(R[7], false, curuser);
    R[7] += 2;


    instr = physread16(ia);
    d = instr & 077;
    s = (instr & 07700) >> 6;
    l = 2 - (instr >> 15);
    o = instr & 0xFF;
    if(l == 2) {
        max = 0xFFFF;
        maxp = 0x7FFF;
        msb = 0x8000;
    }
    else {
        max = 0xFF;
        maxp = 0x7F;
        msb = 0x80;
    }
    switch(instr & 0070000) {
    case 0010000: // MOV
        sa = aget(s, l); val = memread(sa, l);
        da = aget(d, l);
        PS &= 0xFFF1;
        if(val & msb) PS |= FLAGN;
        if(val == 0) PS |= FLAGZ;
        if(da < 0 && l == 1) {
            l = 2;
            if(val & msb) val |= 0xFF00;
        }
        memwrite(da, l, val);
        return;
    case 0020000: // CMP
        sa = aget(s, l); val1 = memread(sa, l);
        da = aget(d, l); val2 = memread(da, l);
        val = (val1 - val2) & max;
        PS &= 0xFFF0;
        if(val == 0) PS |= FLAGZ;
        if(val & msb) PS |= FLAGN;
        if(((val1 ^ val2) & msb) && !((val2 ^ val) & msb)) PS |= FLAGV;
        if(val1 < val2) PS |= FLAGC;
        return;
    case 0030000: // BIT
        sa = aget(s, l); val1 = memread(sa, l);
        da = aget(d, l); val2 = memread(da, l);
        val = val1 & val2;
        PS &= 0xFFF1;
        if(val == 0) PS |= FLAGZ;
        if(val & msb) PS |= FLAGN;
        return;
    case 0040000: // BIC
        sa = aget(s, l); val1 = memread(sa, l);
        da = aget(d, l); val2 = memread(da, l);
        val = (max ^ val1) & val2;
        PS &= 0xFFF1;
        if(val == 0) PS |= FLAGZ;
        if(val & msb) PS |= FLAGN;
        memwrite(da, l, val);
        return;
    case 0050000: // BIS
        sa = aget(s, l); val1 = memread(sa, l);
        da = aget(d, l); val2 = memread(da, l);
        val = val1 | val2;
        PS &= 0xFFF1;
        if(val == 0) PS |= FLAGZ;
        if(val & msb) PS |= FLAGN;
        memwrite(da, l, val);
        return;
    }
    switch(instr & 0170000) {
    case 0060000: // ADD
        sa = aget(s, 2); val1 = memread(sa, 2);
        da = aget(d, 2); val2 = memread(da, 2);
        val = (val1 + val2) & 0xFFFF;
        PS &= 0xFFF0;
        if(val == 0) PS |= FLAGZ;
        if(val & 0x8000) PS |= FLAGN;
        if(!((val1 ^ val2) & 0x8000) && ((val2 ^ val) & 0x8000)) PS |= FLAGV;
        if(val1 + val2 > 0xFFFF) PS |= FLAGC;
        memwrite(da, 2, val);
        return;
    case 0160000: // SUB
        sa = aget(s, 2); val1 = memread(sa, 2);
        da = aget(d, 2); val2 = memread(da, 2);
        val = (val2 - val1) & 0xFFFF;
        PS &= 0xFFF0;
        if(val == 0) PS |= FLAGZ;
        if(val & 0x8000) PS |= FLAGN;
        if(((val1 ^ val2) & 0x8000) && !((val2 ^ val) & 0x8000)) PS |= FLAGV;
        if(val1 > val2) PS |= FLAGC;
        memwrite(da, 2, val);
        return;
    }
    switch(instr & 0177000) {
    case 0004000: // JSR
        val = aget(d, l);
        if(val < 0) break;
        push(R[s & 7]);
        R[s & 7] = R[7];
        R[7] = val;
        return;
    case 0070000: // MUL
        val1 = R[s & 7];
        if(val1 & 0x8000) val1 = -((0xFFFF^val1)+1);
        da = aget(d, l); val2 = memread(da, 2);
        if(val2 & 0x8000) val2 = -((0xFFFF^val2)+1);
        val = val1 * val2;
        R[s & 7] = (val & 0xFFFF0000) >> 16;
        R[(s & 7)|1] = val & 0xFFFF;
        PS &= 0xFFF0;
        if(val & 0x80000000) PS |= FLAGN;
        if((val & 0xFFFFFFFF) == 0) PS |= FLAGZ;
        if(val < -32768 || val > 32767) PS |= FLAGC;
        return;
    case 0071000: // DIV
        val1 = (int32_t)(((uint32_t)R[s & 7] << 16) | R[(s & 7) | 1]);
        da = aget(d, 2);
        val2 = (int16_t)memread(da, 2);
        PS &= 0xfff0;
        if (val2 == 0) {
            PS |= FLAGV | FLAGC;
            return;
        }
        if (val1 == INT32_MIN && val2 == -1) {
            PS |= FLAGV;
            return;
        }
        val = val1 / val2;
        if (val < -32768 || val > 32767) {
            PS |= FLAGV;
            return;
        }
        R[s & 7] = val;
        R[(s & 7) | 1] = val1 % val2;
        if (val == 0) PS |= FLAGZ;
        if (val < 0) PS |= FLAGN;
        return;
    case 0072000: // ASH
        da = aget(d, 2);
        val = shift_signed(R[s & 7], memread(da, 2), 16);
        R[s & 7] = val;
        return;
    case 0073000: // ASHC
        da = aget(d, 2);
        val = shift_signed(((uint32_t)R[s & 7] << 16) | R[(s & 7) | 1],
                           memread(da, 2), 32);
        R[s & 7] = (uint32_t)val >> 16;
        R[(s & 7) | 1] = val;
        return;
    case 0074000: // XOR
        val1 = R[s & 7];
        da = aget(d, 2); val2 = memread(da, 2);
        val = val1 ^ val2;
        PS &= 0xFFF1;
        if(val == 0) PS |= FLAGZ;
        if(val & 0x8000) PS |= FLAGN;
        memwrite(da, 2, val);
        return;
    case 0077000: // SOB
        if(--R[s & 7]) {
            o &= 077;
            o <<= 1;
            R[7] -= o;
        }
        return;
    }
    switch(instr & 0077700) {
    case 0005000: // CLR
        PS &= 0xFFF0;
        PS |= FLAGZ;
        da = aget(d, l);
        memwrite(da, l, 0);
        return;
    case 0005100: // COM
        da = aget(d, l);
        val = memread(da, l) ^ max;
        PS &= 0xFFF0; PS |= FLAGC;
        if(val & msb) PS |= FLAGN;
        if(val == 0) PS |= FLAGZ;
        memwrite(da, l, val);
        return;
    case 0005200: // INC
        da = aget(d, l);
        val = (memread(da, l) + 1) & max;
        PS &= 0xFFF1;
        if(val & msb) PS |= FLAGN;
        if(val == msb) PS |= FLAGV;
        if(val == 0) PS |= FLAGZ;
        memwrite(da, l, val);
        return;
    case 0005300: // DEC
        da = aget(d, l);
        val = (memread(da, l) - 1) & max;
        PS &= 0xFFF1;
        if(val & msb) PS |= FLAGN;
        if(val == maxp) PS |= FLAGV;
        if(val == 0) PS |= FLAGZ;
        memwrite(da, l, val);
        return;
    case 0005400: // NEG
        da = aget(d, l);
        val = (-memread(da, l)) & max;
        PS &= 0xFFF0;
        if(val & msb) PS |= FLAGN;
        if(val == 0) PS |= FLAGZ;
        else PS |= FLAGC;
        if(val == msb) PS |= FLAGV;
        memwrite(da, l, val);
        return;
    case 0005500: // ADC
        da = aget(d, l);
        val = memread(da, l);
        if(PS & FLAGC) {
            PS &= 0xFFF0;
            if((val + 1) & msb) PS |= FLAGN;
            if(val == max) PS |= FLAGZ;
            if(val == maxp) PS |= FLAGV;
            if(val == max) PS |= FLAGC;
            memwrite(da, l, (val+1) & max);
        } else {
            PS &= 0xFFF0;
            if(val & msb) PS |= FLAGN;
            if(val == 0) PS |= FLAGZ;
        }
        return;
    case 0005600: // SBC
        da = aget(d, l);
        val = memread(da, l);
        if(PS & FLAGC) {
            PS &= 0xFFF0;
            if((val - 1) & msb) PS |= FLAGN;
            if(val == 1) PS |= FLAGZ;
            if(val) PS |= FLAGC;
            if(val == msb) PS |= FLAGV;
            memwrite(da, l, (val-1) & max);
        } else {
            PS &= 0xFFF0;
            if(val & msb) PS |= FLAGN;
            if(val == 0) PS |= FLAGZ;
            if(val == msb) PS |= FLAGV;
            PS |= FLAGC;
        }
        return;
    case 0005700: // TST
        da = aget(d, l);
        val = memread(da, l);
        PS &= 0xFFF0;
        if(val & msb) PS |= FLAGN;
        if(val == 0) PS |= FLAGZ;
        return;
    case 0006000: // ROR
        da = aget(d, l);
        val = memread(da, l);
        if(PS & FLAGC) val |= max+1;
        PS &= 0xFFF0;
        if(val & 1) PS |= FLAGC;
        if(val & (max+1)) PS |= FLAGN;
        if(!(val >> 1)) PS |= FLAGZ;
        if(xor(val & 1, val & (max+1))) PS |= FLAGV;
        val >>= 1;
        memwrite(da, l, val);
        return;
    case 0006100: // ROL
        da = aget(d, l);
        val = memread(da, l) << 1;
        if(PS & FLAGC) val |= 1;
        PS &= 0xFFF0;
        if(val & (max+1)) PS |= FLAGC;
        if(val & msb) PS |= FLAGN;
        if(!(val & max)) PS |= FLAGZ;
        if((val ^ (val >> 1)) & msb) PS |= FLAGV;
        val &= max;
        memwrite(da, l, val);
        return;
    case 0006200: // ASR
        da = aget(d, l);
        val = memread(da, l);
        PS &= 0xFFF0;
        if(val & 1) PS |= FLAGC;
        if(val & msb) PS |= FLAGN;
        if(xor(val & msb, val & 1)) PS |= FLAGV;
        val = (val & msb) | (val >> 1);
        if(val == 0) PS |= FLAGZ;
        memwrite(da, l, val);
        return;
    case 0006300: // ASL
        da = aget(d, l);
        val = memread(da, l);
        PS &= 0xFFF0;
        if(val & msb) PS |= FLAGC;
        if(val & (msb >> 1)) PS |= FLAGN;
        if((val ^ (val << 1)) & msb) PS |= FLAGV;
        val = (val << 1) & max;
        if(val == 0) PS |= FLAGZ;
        memwrite(da, l, val);
        return;
    case 0006700: // SXT
        da = aget(d, l);
        if(PS & FLAGN) {
            memwrite(da, l, max);
        } else {
            PS |= FLAGZ;
            memwrite(da, l, 0);
        }
        return;
    }
    switch(instr & 0177700) {
    case 0000100: // JMP
        val = aget(d, 2);
        if(val < 0) {
            break;
        }
        R[7] = val;
        return;
    case 0000300: // SWAB
        da = aget(d, l);
        val = memread(da, l);
        val = ((val >> 8) | (val << 8)) & 0xFFFF;
        PS &= 0xFFF0;
        if((val & 0xFF) == 0) PS |= FLAGZ;
        if(val & 0x80) PS |= FLAGN;
        memwrite(da, l, val);
        return;
    case 0006400: // MARK
        R[6] = R[7] + ((instr & 077) << 1);
        R[7] = R[5];
        R[5] = pop();
        return;
    case 0006500: // MFPI
        da = aget(d, 2);
        if(da == -7)
            val = (curuser == prevuser) ? R[6] : (prevuser ? USP : KSP);
        else if(da < 0)
            raise_trap(INTINVAL);
        else
            val = physread16(decode(da, false, prevuser));
        push(val);
        PS &= 0xFFF0; PS |= FLAGC;
        if(val == 0) PS |= FLAGZ;
        if(val & 0x8000) PS |= FLAGN;
        return;
    case 0006600: // MTPI
        da = aget(d, 2);
        val = pop();
        if(da == -7) {
            if(curuser == prevuser) R[6] = val;
            else if(prevuser) USP = val;
            else KSP = val;
        } else if(da < 0)
            raise_trap(INTINVAL);
        else {
            sa = decode(da, true, prevuser);
            physwrite16(sa, val);
        }
        PS &= 0xFFF0; PS |= FLAGC;
        if(val == 0) PS |= FLAGZ;
        if(val & 0x8000) PS |= FLAGN;
        return;
    }
    if((instr & 0177770) == 0000200) { // RTS
        R[7] = R[d & 7];
        R[d & 7] = pop();
        return;
    }
    switch(instr & 0177400) {
    case 0000400: branch(o); return;
    case 0001000: if(!(PS & FLAGZ)) branch(o); return;
    case 0001400: if(PS & FLAGZ) branch(o); return;
    case 0002000: if(!xor(PS & FLAGN, PS & FLAGV)) branch(o); return;
    case 0002400: if(xor(PS & FLAGN, PS & FLAGV)) branch(o); return;
    case 0003000: if(!xor(PS & FLAGN, PS & FLAGV) && !(PS & FLAGZ)) branch(o); return;
    case 0003400: if(xor(PS & FLAGN, PS & FLAGV) || (PS & FLAGZ)) branch(o); return;
    case 0100000: if(!(PS & FLAGN)) branch(o); return;
    case 0100400: if(PS & FLAGN) branch(o); return;
    case 0101000: if(!(PS & FLAGC) && !(PS & FLAGZ)) branch(o); return;
    case 0101400: if((PS & FLAGC) || (PS & FLAGZ)) branch(o); return;
    case 0102000: if(!(PS & FLAGV)) branch(o); return;
    case 0102400: if(PS & FLAGV) branch(o); return;
    case 0103000: if(!(PS & FLAGC)) branch(o); return;
    case 0103400: if(PS & FLAGC) branch(o); return;
    }
    if((instr & 0177000) == 0104000 || instr == 3 || instr == 4) { // EMT TRAP IOT BPT
        int32_t vec;
        if((instr & 0177400) == 0104000) vec = 030;
        else if((instr & 0177400) == 0104400) vec = 034;
        else if(instr == 3) vec = 014;
        else vec = 020;
        raise_trap(vec);
    }
    if((instr & 0177740) == 0240) { // CL?, SE?
        if(instr & 020) {
            PS |= instr & 017;
        } else {
            PS &= ~(instr & 017);
        }
        return;
    }
    switch(instr) {
    case 0000000: // HALT
        if(curuser) break;
        platform_halt();
        return;
    case 0000001: // WAIT
//        stop();
//        setTimeout('LKS |= 0x80; interrupt(INTCLOCK, 6); run();', 20); // FIXME, really
        if(curuser) break;
        waiting = true;
        return;
    case 0000002: // RTI
    case 0000006: // RTT
        R[7] = pop();
        val = pop();
        if(curuser) {
            val &= 047;
            val |= PS & 0177730;
        }
        physwrite16(0777776, val);
        return;
    case 0000005: // RESET
        if(curuser) return;
        rkreset();
        return;
    case 0170011: // SETD ; not needed by UNIX, but used; therefore ignored
        return;
    }
    raise_trap(INTINVAL);
}

static void raise_trap(unsigned vector)
{
    resume_context(trap_target, vector);
}

static int32_t decode(int32_t a, int32_t write, int32_t user)
{
    a &= 0xffff;
    if (!(SR0 & 1))
        return a >= 0170000 ? a + 0600000 : a;
    unsigned page = (a >> 13) + (user ? 8 : 0);
    unsigned pdr = pdrs[page], block = (a >> 6) & 127, length = (pdr >> 8) & 127;
    unsigned fault = 0;
    if (!(pdr & 2))
        fault = 0100000;
    else if (write && (pdr & 6) != 6)
        fault = 0020000;
    else if ((pdr & 8) ? block < length : block > length)
        fault = 0040000;
    if (fault) {
        SR0 = fault | 1 | ((a >> 12) & 14) | (user ? 96 : 0);
        SR2 = curPC;
        raise_trap(INTFAULT);
    }
    if (write)
        pdrs[page] |= 64;
    return ((((pars[page] & 4095) + block) << 6) + (a & 63)) & 0x3ffff;
}

static uint16_t mmuread16(unsigned a)
{
    unsigned page = ((a & 15) >> 1) + (a >= 0777600 ? 8 : 0);
    switch (a & 0760) {
    case 0300: case 0600: return pdrs[page];
    case 0340: case 0640: return pars[page];
    default: raise_trap(INTBUS);
    }
}

static void mmuwrite16(unsigned a, uint16_t value)
{
    unsigned page = ((a & 15) >> 1) + (a >= 0777600 ? 8 : 0);
    switch (a & 0760) {
    case 0300: case 0600: pdrs[page] = value; return;
    case 0340: case 0640: pars[page] = value; return;
    default: raise_trap(INTBUS);
    }
}

static uint16_t consread16(unsigned a)
{
    switch (a) {
    case 0777560: return TKS;
    case 0777562: TKS &= ~128u; irqRX = 0; return keyboard;
    case 0777564: return TPS;
    default: return 0;
    }
}

static void conswrite16(unsigned a, uint16_t value)
{
    switch (a) {
    case 0777560:
        if ((value & 64) && TKS == 128) irqRX = 1;
        if (!(value & 64)) irqRX = 0;
        TKS = (TKS & 128) | (value & 64);
        break;
    case 0777564:
        if ((value & 64) && !(TPS & 64)) irqTX = 1;
        if (!(value & 64)) irqTX = 0;
        TPS = 128 | (value & 64);
        break;
    case 0777566:
#ifdef N32_TRACE_TTY
        n32_write(N32_DEBUG_CHAR, value & 127);
#endif
        terminal_put(value & 127);
        if (TPS & 64) irqTX = 1;
        break;
    }
}

static void rkreset(void)
{
    RKDS = 2240;
    RKER = RKWC = RKBA = RKDA = 0;
    RKCS = 128;
    irqRK = 0;
}

static uint16_t rkread16(unsigned a)
{
    switch (a) {
    case 0777400: return RKDS;
    case 0777402: return RKER;
    case 0777404: return RKCS | ((RKBA & 0x30000) >> 12);
    case 0777406: return RKWC;
    case 0777410: return RKBA;
    case 0777412: return RKDA;
    default: return 0;
    }
}

static void rk_complete(unsigned error)
{
    RKER = error;
    if (error)
        RKCS |= 0xc000;
    if (RKCS & 64)
        irqRK = 1;
}

static void rkwrite16(unsigned a, uint16_t value)
{
    switch (a) {
    case 0777406: RKWC = value; return;
    case 0777410: RKBA = (RKBA & 0x30000) | value; return;
    case 0777412: RKDA = value; return;
    case 0777404: break;
    default: return;
    }
    RKBA = (RKBA & 0xffff) | ((value & 48) << 12);
    RKCS = 128 | (value & 017516);
    if (!(value & 1)) return;
    unsigned command = (value >> 1) & 7;
    if (!command) {
        rkreset();
        return;
    }
    unsigned sector = RKDA & 15, surface = (RKDA >> 4) & 1, cylinder = (RKDA >> 5) & 255;
    if ((command != 1 && command != 2) || sector >= 12 || cylinder >= 203 || (RKDA >> 13)) {
        rk_complete(32);
        return;
    }
    unsigned block = cylinder * 24 + surface * 12 + sector;
    unsigned requested = (uint16_t)(-RKWC);
    unsigned moved = platform_disk(command == 1, block, RKBA >> 1, requested);
    RKBA = (RKBA + moved * 2) & 0x3ffff;
    RKWC += moved;
    block += (moved + 255) / 256;
    RKDA = ((block / 24) << 5) | (((block / 12) & 1) << 4) | (block % 12);
    rk_complete(moved == requested ? 0 : 02000);
}

static uint32_t shift_signed(uint32_t value, unsigned count, unsigned width)
{
    unsigned left = !(count & 32), carry = PS & FLAGC, overflow = 0;
    uint32_t sign = 1u << (width - 1), mask = sign | (sign - 1);
    unsigned steps = left ? count & 31 : 64 - (count & 63);
    value &= mask;
    for (unsigned i = 0; i < steps; i++) {
        uint32_t old = value;
        if (left) {
            carry = !!(old & sign);
            value = (old << 1) & mask;
            overflow |= !!((old ^ value) & sign);
        } else {
            carry = old & 1;
            value = (old >> 1) | (old & sign);
        }
    }
    PS = (PS & 0xfff0) | (value & sign ? FLAGN : 0) | (!value ? FLAGZ : 0)
        | (overflow ? FLAGV : 0) | (carry ? FLAGC : 0);
    return value;
}

static void enter_vector(unsigned vector)
{
    const uint16_t old_ps = PS, old_pc = R[7];
    const unsigned was_user = curuser;
    unsigned fault = save_context(&vector_context);
    if (!fault) {
        trap_target = &vector_context;
        switchmode(false);
        push(old_ps);
        push(old_pc);
    } else {
        // A fault while saving the trap frame routes through the physical bus
        // error vector, preserving the interrupted PC and PS on the red stack.
        memory[0] = old_pc;
        memory[1] = old_ps;
        vector = INTBUS;
    }
    trap_target = &instruction_context;
    R[7] = memory[vector >> 1];
    PS = (memory[(vector >> 1) + 1] & 07777) | (was_user ? 030000 : 0);
    prevuser = was_user;
    waiting = 0;
}

static void events(void)
{
    platform_poll();
    uint32_t tick = n32_vblanks;
    if (tick != last_tick) {
        last_tick = tick;
        LKS |= 128;
        if (LKS & 64) irqClock = 1;
    }
    if (!(TKS & 128)) {
        int key = next_key();
        if (key >= 0) {
            keyboard = key;
            TKS |= 128;
            if (TKS & 64) irqRX = 1;
        }
    }
    unsigned priority = (PS >> 5) & 7;
    if (irqClock && priority < 6) {
        irqClock = 0;
        enter_vector(INTCLOCK);
    } else if (irqRK && priority < 5) {
        irqRK = 0;
        enter_vector(INTRK);
    } else if (irqRX && priority < 4) {
        irqRX = 0;
        enter_vector(INTRX);
    } else if (irqTX && priority < 4) {
        irqTX = 0;
        enter_vector(INTTX);
    }
}

void pdp_run(void)
{
    static const uint16_t bootstrap[] = {
        0042113, 0012706, 02000, 0012700, 0, 0010003, 0000303,
        0006303, 0006303, 0006303, 0006303, 0006303, 0012701, 0177412,
        0010311, 0005041, 0012741, 0177000, 0012741, 0000005, 0005002,
        0005003, 0012704, 02020, 0005005, 0105711, 0100376, 0105011, 0005007
    };
    for (unsigned i = 0; i < sizeof(bootstrap) / sizeof(bootstrap[0]); i++)
        memory[01000 + i] = bootstrap[i];
    TPS = LKS = 128;
    R[7] = 02002;
    rkreset();

    // Resume only at the outer instruction boundary. Side effects already
    // applied by the faulting instruction remain in PDP registers and memory.
    trap_target = &instruction_context;
    unsigned vector = save_context(&instruction_context);
    if (vector)
        enter_vector(vector);
    unsigned iterations = 0;
    for (;;) {
        if (!waiting)
            step();
        if (waiting || !(++iterations & 15)) {
            events();
            if (waiting)
                platform_idle();
        }
    }
}
