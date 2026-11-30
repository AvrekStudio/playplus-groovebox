/* guest/lxr02/syscalls.c : le strict nécessaire de « système » pour la newlib (libc de la chaîne arm-none-eabi) liée au
 * firmware de la LXR-02 sur le Play+. Remplace Core/Src/syscalls.c et sysmem.c du firmware (exclus du build : ils
 * supposent la mémoire de la STM32). Code à nous (AvrekStudio). Rien n'écrit nulle part : pas de console. */
#include <errno.h>
#include <stdint.h>
#include <sys/stat.h>

#define HEAP_BYTES (64u * 1024u)
static uint8_t heap[HEAP_BYTES] __attribute__((aligned(8)));
static uint32_t heap_used;

void *_sbrk(ptrdiff_t incr)
{
    void *p;
    if (incr < 0 || heap_used + (uint32_t)incr > HEAP_BYTES) {
        errno = ENOMEM;
        return (void *)-1;
    }
    p = heap + heap_used;
    heap_used += (uint32_t)incr;
    return p;
}
int _write(int f, const char *p, int n) { (void)f; (void)p; return n; }
int _read(int f, char *p, int n) { (void)f; (void)p; (void)n; return 0; }
int _close(int f) { (void)f; return -1; }
int _lseek(int f, int o, int w) { (void)f; (void)o; (void)w; return 0; }
int _fstat(int f, struct stat *st) { (void)f; st->st_mode = S_IFCHR; return 0; }
int _isatty(int f) { (void)f; return 1; }
int _getpid(void) { return 1; }
int _kill(int p, int s) { (void)p; (void)s; errno = EINVAL; return -1; }
void _exit(int s) { (void)s; for (;;) {} }
