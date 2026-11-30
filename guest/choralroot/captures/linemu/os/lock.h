/* bouchon Linux de <os/lock.h> (macOS) : un mutex pthread */
#pragma once
#include <pthread.h>
typedef pthread_mutex_t os_unfair_lock;
#define OS_UNFAIR_LOCK_INIT PTHREAD_MUTEX_INITIALIZER
#define os_unfair_lock_lock(l) pthread_mutex_lock(l)
#define os_unfair_lock_unlock(l) pthread_mutex_unlock(l)
#define os_unfair_lock_trylock(l) (pthread_mutex_trylock(l) == 0)
