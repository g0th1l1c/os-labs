#include "uthread.h"

#include <errno.h>
#include <stdbool.h>
#include <stdlib.h>
#include <ucontext.h>

enum { UTHREAD_STACK_SIZE = 64 * 1024 };

typedef enum {
    READY,
    RUNNING,
    IS_OVER
} State;

struct uthread_impl {
    ucontext_t ctx;
    State s;
    void *(*start_routine)(void *);
    void *arg;
};

static ucontext_t main_ctx;
static struct uthread_impl *current;

static void wrapper(void) {
    struct uthread_impl *thread = current;
    thread->start_routine(thread->arg);
    thread->s = IS_OVER;
}

int uthread_create(uthread_t thread, void *(*start_routine)(void *), void *arg) {
    if (thread == NULL || start_routine == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (thread->impl != NULL) {
        errno = EBUSY;
        return -1;
    }

    struct uthread_impl *impl = malloc(sizeof *impl);
    if (impl == NULL) {
        return -1;
    }
    void *stack = malloc(UTHREAD_STACK_SIZE);
    if (stack == NULL || getcontext(&impl->ctx) == -1) {
        int error = errno;
        free(stack);
        free(impl);
        errno = error;
        return -1;
    }

    impl->ctx.uc_stack.ss_sp = stack;
    impl->ctx.uc_stack.ss_size = UTHREAD_STACK_SIZE;
    impl->ctx.uc_stack.ss_flags = 0;
    impl->ctx.uc_link = &main_ctx;
    impl->start_routine = start_routine;
    impl->arg = arg;
    impl->s = READY;
    makecontext(&impl->ctx, wrapper, 0);

    thread->impl = impl;
    return 0;
}

static int uthread_resume(struct uthread_impl *thread) {
    current = thread;
    thread->s = RUNNING;

    int result = swapcontext(&main_ctx, &thread->ctx);
    current = NULL;

    if (result == -1) {
        thread->s = READY;
    }
    return result;
}

int uthread_run(uthread_t const threads[], size_t count) { //планировщик
    if (current != NULL) {
        errno = EBUSY;
        return -1;
    }
    if (threads == NULL && count != 0) {
        errno = EINVAL;
        return -1;
    }
    for (size_t i = 0; i < count; ++i) {
        if (threads[i] == NULL || threads[i]->impl == NULL) {
            errno = EINVAL;
            return -1;
        }
    }

    bool ran_thread; //запущен ли хотя бы один поток за этот проход
    do {
        ran_thread = false;
        for (size_t i = 0; i < count; ++i) {
            struct uthread_impl *thread = threads[i]->impl;
            if (thread->s != READY) {
                continue;
            }
            if (uthread_resume(thread) == -1) {
                return -1;
            }
            ran_thread = true;
        }
    } while (ran_thread);

    return 0;
}

int uthread_yield(void) { //добровольно передаем управление планировщику
    struct uthread_impl *thread = current;
    if (thread == NULL) {
        errno = EINVAL;
        return -1;
    }

    thread->s = READY;
    if (swapcontext(&thread->ctx, &main_ctx) == -1) {
        thread->s = RUNNING;
        return -1;
    }
    return 0;
}

int uthread_destroy(uthread_t thread) {
    if (thread == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (current != NULL) {
        errno = EBUSY;
        return -1;
    }

    if (thread->impl != NULL) {
        free(thread->impl->ctx.uc_stack.ss_sp);
        free(thread->impl);
        thread->impl = NULL;
    }
    return 0;
}
