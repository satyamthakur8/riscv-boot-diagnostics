#include <stdint.h>
#include <stdbool.h>

#define UART ((volatile uint8_t *)0x10000000UL)
#define FINISH (*(volatile uint32_t *)0x100000UL)
#define MTIME (*(volatile uint64_t *)0x0200bff8UL)
#define MTIMECMP (*(volatile uint64_t *)0x02004000UL)
#define MTIE (1UL << 7)
enum { DATA = 0, MCR = 4, LSR = 5, RX_READY = 1, LOOPBACK = 16, TX_READY = 32 };

static volatile uint32_t scratch[256];
static volatile uint32_t interrupt_count;
static volatile uint32_t initialized = 0xabcddcba;

static void print(const char *text) {
    while (*text) {
        while (!(UART[LSR] & TX_READY)) {}
        UART[DATA] = (uint8_t)*text++;
    }
}

static __attribute__((noreturn)) void finish(bool ok) {
    FINISH = ok ? 0x5555 : 0x13333;
    for (;;) __asm__ volatile("wfi");
}

__attribute__((interrupt("machine"), aligned(4)))
void machine_trap(void) {
    uint64_t cause;
    __asm__ volatile("csrr %0, mcause" : "=r"(cause));
    if (cause != ((1UL << 63) | 7UL)) {
        print("[FAIL] unexpected trap\n");
        finish(false);
    }
    MTIMECMP = UINT64_MAX;
    interrupt_count++;
}

static bool test_ram(void) {
    if (interrupt_count || initialized != 0xabcddcba) return false;
    for (unsigned i = 0; i < 256; i++)
        if (scratch[i] != 0) return false;
    const uint32_t patterns[] = {0, 0xffffffff, 0x55555555, 0xaaaaaaaa};
    for (unsigned p = 0; p < 4; p++) {
        for (unsigned i = 0; i < 256; i++) scratch[i] = patterns[p] ^ i;
#ifdef INJECT_RAM_ERROR
        scratch[17] ^= 1;
#endif
        for (unsigned i = 0; i < 256; i++)
            if (scratch[i] != (patterns[p] ^ i)) return false;
    }
    return true;
}

static bool test_uart(void) {
    uint8_t saved = UART[MCR];
    UART[MCR] = saved | LOOPBACK;
    UART[DATA] = 0x5a;
    uint64_t start = MTIME;
    while (!(UART[LSR] & RX_READY) && MTIME - start < 100000) {}
    bool ok = (UART[LSR] & RX_READY) && UART[DATA] == 0x5a;
    UART[MCR] = saved;
    return ok;
}

static bool test_timer(void) {
    uint64_t start = MTIME;
    MTIMECMP = start + 10000;
    __asm__ volatile("csrs mie, %0" :: "r"(MTIE) : "memory");
    __asm__ volatile("csrsi mstatus, 8" ::: "memory");
    while (!interrupt_count && MTIME - start < 1000000) {}
    __asm__ volatile("csrci mstatus, 8" ::: "memory");
    __asm__ volatile("csrc mie, %0" :: "r"(MTIE) : "memory");
    return interrupt_count == 1;
}

int main(void) {
    print(" [BOOT] stack ready, BSS cleared, entered C\n");
    const struct { const char *name; bool (*run)(void); } tests[] = {
        {"RAM", test_ram}, {"UART loopback", test_uart}, {"timer interrupt", test_timer}
    };
    bool all_ok = true;
    for (unsigned i = 0; i < sizeof tests / sizeof tests[0]; i++) {
        bool ok = tests[i].run();
        print(ok ? "[PASS] " : "[FAIL] ");
        print(tests[i].name);
        print("\n");
        all_ok &= ok;
    }
    print(all_ok ? "RESULT PASS\n" : "RESULT FAIL\n");
    finish(all_ok);
}
