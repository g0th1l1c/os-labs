#include "uthread.h"

#include <stdio.h>
#include <stdlib.h>

struct Args {
    int a;
    int b;
    int yield_result;
};

static void *castom_func1(void *arg) {
    struct Args *args = arg;

    printf("vsem zdraste ya perviy potok\n");
    args->yield_result = uthread_yield();
    if (args->yield_result == -1) {
        perror("uthread_yield");
        return NULL;
    }

    printf("%d\n%d\n", args->a, args->b);
    return NULL;
}

static void *castom_func2(void *arg) {
    const struct Args *args = arg;

    printf("vsem zdraste ya vtoroi potok\n");
    printf("%d\n%d\n", args->a, args->b);
    return NULL;
}

int main(void) {
    uthread t1 = {0};
    uthread t2 = {0};
    struct Args args1 = { .a = 1, .b = 2 };
    struct Args args2 = { .a = 3, .b = 4 };

    printf("my name is main 1\n");

    if (uthread_create(&t1, castom_func1, &args1) == -1) {
        perror("uthread_create: first thread");
        return EXIT_FAILURE;
    }
    if (uthread_create(&t2, castom_func2, &args2) == -1) {
        perror("uthread_create: second thread");
        uthread_destroy(&t1);
        return EXIT_FAILURE;
    }

    printf("my name is main,im calling my child thread custom 1\n");

    uthread_t threads[] = { &t1, &t2 };
    int result = uthread_run(threads, sizeof threads / sizeof threads[0]);
    if (result == -1) {
        perror("uthread_run");
    }

    uthread_destroy(&t1);
    uthread_destroy(&t2);

    if (result == -1 || args1.yield_result == -1) {
        return EXIT_FAILURE;
    }

    printf("my name is main and bye bye\n");
    return EXIT_SUCCESS;
}
