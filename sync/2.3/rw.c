#include <stdio.h>
#include <pthread.h>
#include <string.h>
#include <stdlib.h>
#include <stdatomic.h>
#include <unistd.h>

typedef enum {
    INCREASING,
    DECREASING,
    EQUAL
} CompareType;

typedef struct _Node {
    char value[100];
    struct _Node* next;
    pthread_rwlock_t sync;
} Node;

typedef struct _Storage {
    Node* first;
    pthread_rwlock_t sync; //ЗАЩИТА ПЕРВОГО ЭЛЕМЕНТА ОЧЕРЕДИ
} Storage;

typedef struct {
    Storage* storage;
    CompareType type;
    atomic_int* iterations;
} ThreadArgs;

typedef struct {
    Storage* storage;
    atomic_int* swaps;
} SwapThreadArgs;

atomic_int increasing_iters= 0;
atomic_int decreasing_iters= 0;
atomic_int equal_iters =0;

atomic_int swap1_count = 0;
atomic_int swap2_count = 0;
atomic_int swap3_count = 0;

Node* create(char* s){
    if(s == NULL){
        printf("incorrect string");
        return NULL;
    }
    if ((strlen(s) >99)){
        printf("string too long");
        return NULL;
    }
    Node* p = malloc(sizeof(Node));
    if (!p){
        printf("malloc err");
        return NULL;
    }
    
    strcpy(p->value,s);
    p->next=NULL;
    if  (pthread_rwlock_init(&(p->sync),NULL)!=0){
        free(p);
        return NULL;
    }
    return p;
}

void destroy(Node* p){
    if (p == NULL) {
        return;
    }
    if  (pthread_rwlock_destroy(&(p->sync))!=0){
        return;
    }
    free(p);
}

void append(Storage* storage, Node* node){
    if((storage == NULL) || (node==NULL)){
        return;
    }
    node->next = storage->first; // добавляем ноду в НАЧАЛО списка
    storage->first = node;
}

Storage* storage_create(void){
    Storage* p = malloc(sizeof(Storage));
    if(!p){
        return NULL;
    }
    if(pthread_rwlock_init(&(p->sync), NULL) != 0){
        free(p);
        return NULL;
    }
    p->first = NULL;
    return p;
}

void storage_destroy(Storage* storage){
    if(storage==NULL){
        return;
    }
    while(1){
        if(storage->first == NULL){
            pthread_rwlock_destroy(&(storage->sync));
            free(storage);
            return;
        }
        Node* tmp = storage->first;
        storage->first = storage->first->next;
        destroy(tmp);
    }
}

void generate_string(char* str){
    int r = rand()%99 +1;
    for(int i =0; i<r; i++){
        str[i] = 'a' + rand() % 26;
    }
    str[r]='\0';
}

void storage_fill(Storage* storage, int count){
    if(storage == NULL){
        return;
    }
    char str[100];
    for(int i =0 ;i<count;i++){
        generate_string(str);
        Node* node = create(str);
        if(node == NULL){
            return;
        }
        append(storage,node);
    }
}

void storage_print(Storage* storage){
    if(storage == NULL){
        return;
    }
    Node* p = storage->first;
    while(p!=NULL){
        printf("%s | length: %zu\n",p->value,strlen(p->value));
        p = p->next;
    }
}

int count_something(Storage* storage,CompareType type){
    if (storage == NULL){
        printf("count_something: storage is NULL");
        return -1;
    }
    int count = 0;

    if (pthread_rwlock_rdlock(&(storage->sync)) != 0){ //захват указателя на первый элемент списка
        printf("pthread_rwlock_rdlock: could not capture rwlock");
        return -1;
    }
    
    Node* node = storage->first; //указатель на первый элемент списка - защищен!
    if(node == NULL){
        printf("count_something: storage is empty");
        pthread_rwlock_unlock(&(storage->sync));
        return 0;
    }

     //захватываем мьютекс первого элемента
     if (pthread_rwlock_rdlock(&(node->sync)) != 0){
        printf("pthread_rwlock_rdlock: could not capture rwlock");
        pthread_rwlock_unlock(&(storage->sync));
        return -1;
    }
    if (pthread_rwlock_unlock(&(storage->sync)) != 0){ //освобождаем указатель на первый элемент списка 
        printf("pthread_rwlock_unlock: could not release rwlock");
        return -1;
    }   

    while(node->next != NULL){
        //захватываем мьютекс второго элемента
        if (pthread_rwlock_rdlock(&(node->next->sync)) != 0){
            pthread_rwlock_unlock(&(node->sync));
            printf("pthread_rwlock_wrlock: could not capture rwlock");
            return -1;
        }   
        size_t len1 = strlen(node->value);
        size_t len2 = strlen(node->next->value);
        if(type == INCREASING){
            if(len1< len2){
                count++;
            }
        }
         else if(type == DECREASING){
            if(len1>len2){
                count++;
            }
        }
        else if(type == EQUAL){
            if(len1== len2){
                count++;
            }
        }
        Node* next = node->next;
        if (pthread_rwlock_unlock(&(node->sync)) != 0){
            printf("pthread_rwlock_unlock: could not release rwlock");
            return -1;
        }   
        node = next;
    }
    if (pthread_rwlock_unlock(&(node->sync)) != 0){
            printf("pthread_rwlock_unlock: could not release rwlock");
            return -1;
        }   
    return count;
}


void* counting_thread(void* arg){
    ThreadArgs* s = (ThreadArgs* )(arg);
    CompareType type = s->type;
    while(count_something(s->storage, type) >=0){
        *(s->iterations)+=1;
    }
     return NULL;
}

void swap_nodes(Storage* storage,Node* prev, Node* current, Node* next){
    if(prev == NULL){ //когда меняем первые два элемента
        storage->first = next;
    }
    else{
        prev->next = next;
    }
        Node* nextnext = next->next;
        next->next = current;
        current->next = nextnext;
}

int swap_something(Storage* s){
    if(s == NULL){
        return -1;
    }

    int count =0;
    Node* prev = NULL;
    Node* current;
    Node* next;
    if (pthread_rwlock_wrlock(&(s->sync)) != 0){ 
        printf("pthread_rwlock_wrlock: could not capture rwlock");
        return -1;
    }

    current = s->first;
    if(current == NULL){
        printf("список пуст");
        pthread_rwlock_unlock(&(s->sync));
        return 0;
    }
    if (pthread_rwlock_wrlock(&(current->sync)) != 0){ 
        printf("pthread_rwlock_wrlock: could not capture rwlock");
        pthread_rwlock_unlock(&(s->sync));
        return -1;
    }
    next = current->next;
    if(next == NULL){
        printf("в списке недостаточно элементов");
        pthread_rwlock_unlock(&(s->sync));
        pthread_rwlock_unlock(&(current->sync));
        return 0;
    }
    
    if (pthread_rwlock_wrlock(&(next->sync)) != 0){ 
        printf("pthread_rwlock_wrlock: could not capture rwlock");
        pthread_rwlock_unlock(&(s->sync));
        pthread_rwlock_unlock(&(current->sync));
        return -1;
    }
    while(1){
        if(rand() % 2 == 0){ //надо ли переставлять
            swap_nodes(s, prev, current, next);
            count++;
            Node* tmp = current;
            current = next;
            next = tmp;
        }
        if(prev == NULL){
            if (pthread_rwlock_unlock(&(s->sync)) != 0){
            printf("pthread_rwlock_unlock: could not release rwlock");
            return -1;
            }   
        }
        else{
            if (pthread_rwlock_unlock(&(prev->sync)) != 0){
                printf("pthread_rwlock_unlock: could not release rwlock");
                return -1;
            }   
        }
        prev =current;
        current = next;
        next = current->next;
        if(next == NULL){
            pthread_rwlock_unlock(&(prev->sync));
            pthread_rwlock_unlock(&(current->sync));
            return count;
        }
        if (pthread_rwlock_wrlock(&(next->sync)) != 0){ 
            printf("pthread_rwlock_wrlock: could not capture rwlock");
            pthread_rwlock_unlock(&(prev->sync));
            pthread_rwlock_unlock(&(current->sync));
            return -1;
        }
    }
}

void* swapping_thread(void* arg){
    SwapThreadArgs* args = (SwapThreadArgs*)arg;
    while(1){
        int count =swap_something(args->storage);
        if(count<0){
            return NULL;
        }
        else{
            *(args->swaps)+=count;
        }
    }
}

int main(void) {
    Storage* s = storage_create();
    if(s == NULL){
        return -1;
    }
    printf("i am filling storage...\n");
    storage_fill(s,100000);
    printf("storage is filled.\n");
    ThreadArgs args1 = {
        .storage = s,
        .type = INCREASING,
        .iterations = &increasing_iters
    };
    ThreadArgs args2 = {
        .storage = s,
        .type = DECREASING,
        .iterations = &decreasing_iters
    };
    ThreadArgs args3 = {
        .storage = s,
        .type = EQUAL,
        .iterations = &equal_iters
    };
    SwapThreadArgs args4 = {
        .storage=s,
        .swaps = &swap1_count
    };
    SwapThreadArgs args5 = {
        .storage=s,
        .swaps = &swap2_count
    };
    SwapThreadArgs args6 = {
        .storage=s,
        .swaps = &swap3_count
    };

    // storage_print(s);

    pthread_t t1,t2,t3;//читатели
    pthread_t t4,t5,t6;//переставлятели
    if (pthread_create(&t1, NULL, counting_thread, &args1) !=0){
        printf("pthread_create: could not create a thread1");
        return -1;
    }
    if (pthread_create(&t2, NULL, counting_thread, &args2) !=0){
        printf("pthread_create: could not create a thread2");
        return -1;
    }
    if (pthread_create(&t3, NULL, counting_thread, &args3) !=0){
        printf("pthread_create: could not create a thread3");
        return -1;
    }

    if (pthread_create(&t4, NULL, swapping_thread, &args4) !=0){
        printf("pthread_create: could not create a thread4");
        return -1;
    }
    if (pthread_create(&t5, NULL, swapping_thread, &args5) !=0){
        printf("pthread_create: could not create a thread5");
        return -1;
    }
    if (pthread_create(&t6, NULL, swapping_thread, &args6) !=0){
        printf("pthread_create: could not create a thread6");
        return -1;
    }

    while(1){
       printf("iterations of counting INCREASING pairs thread: %d\n", atomic_load(&increasing_iters));
       printf("iterations of counting DECREASING pairs thread: %d\n", atomic_load(&decreasing_iters));
       printf("iterations of counting EQUAL pairs thread: %d\n", atomic_load(&equal_iters));
       printf("swaps of replacing thread1: %d\n", atomic_load(&swap1_count));
       printf("swaps of replacing thread2: %d\n", atomic_load(&swap2_count));
       printf("swaps of replacing thread3: %d\n", atomic_load(&swap3_count));
       sleep(1);
    }
    storage_destroy(s);
}