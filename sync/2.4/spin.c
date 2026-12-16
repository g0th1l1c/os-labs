#include <stdio.h>
#include <pthread.h>


int counter = 0;

typedef struct spinlock{
    int locked; //0 - свободен
} custom_spinlock_t;

custom_spinlock_t lock;

void custom_spinlock_init(custom_spinlock_t *lock){
    lock->locked = 0;
}

void custom_spinlock_lock(custom_spinlock_t *lock){
    while(1){
        if(__sync_bool_compare_and_swap(&lock->locked,0,1)){
            return;
        }
    }
}

void custom_spinlock_unlock(custom_spinlock_t *lock){
    __sync_bool_compare_and_swap(&lock->locked, 1, 0);
}

void* worker(void* arg){
    for(int i =0;i<100000000;i++){
        custom_spinlock_lock(&lock);
        counter++;
        custom_spinlock_unlock(&lock);
    }
}

int main(){
    pthread_t t1,t2;

    custom_spinlock_init(&lock);

    pthread_create(&t1,NULL,worker,NULL);
    pthread_create(&t2,NULL, worker, NULL);

    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    printf("cntr: %d\n", counter);
    return 0;
}