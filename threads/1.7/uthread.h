#ifndef UTHREAD_H
#define UTHREAD_H

#include <stddef.h>

typedef struct uthread {
    struct uthread_impl *impl;
} uthread;

typedef uthread *uthread_t;

int uthread_create(uthread_t thread, void *(*start_routine)(void *), void *arg);
int uthread_run(uthread_t const threads[], size_t count);
int uthread_yield(void);
int uthread_destroy(uthread_t thread);

#endif
