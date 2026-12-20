#pragma once
#define IS_ENABLED(value) (value)
#define ARRAY_SIZE(value) (sizeof(value) / sizeof((value)[0]))
struct k_spinlock { int unused; };
typedef int k_spinlock_key_t;
static inline int k_spin_lock(struct k_spinlock *lock) { (void)lock; return 0; }
static inline void k_spin_unlock(struct k_spinlock *lock, int key) { (void)lock; (void)key; }
