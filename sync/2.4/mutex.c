#include <stdio.h>
#include <pthread.h>
#include <linux/futex.h>
#include <sys/syscall.h>
#include <unistd.h>

int counter = 0;

typedef struct mutex {
    int locked;
} custom_mutex_t;

custom_mutex_t mutex;

void custom_mutex_init(custom_mutex_t *mutex){
    mutex->locked = 0;
}

void custom_mutex_lock(custom_mutex_t *lock){
    while(1){
        if(__sync_bool_compare_and_swap(&lock->locked,0,1)){
            return;
        }
        syscall(SYS_futex, &lock->locked, FUTEX_WAIT, 1, //1-ожидаемое значение,мьютекс занят,спим
         NULL);
    }
}

void custom_mutex_unlock(custom_mutex_t *lock){
    __sync_bool_compare_and_swap(&lock->locked, 1, 0);
    syscall(SYS_futex, &lock->locked, FUTEX_WAKE, 1);
}

void* worker(void* arg){
    for(int i =0;i<100000000;i++){
        custom_mutex_lock(&mutex);
        counter++;
        custom_mutex_unlock(&mutex);
    }
}


int main(){
    pthread_t t1,t2;

    custom_mutex_init(&mutex);

    pthread_create(&t1,NULL,worker,NULL);
    pthread_create(&t2,NULL, worker, NULL);

    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    printf("cntr: %d\n", counter);
    return 0;
}