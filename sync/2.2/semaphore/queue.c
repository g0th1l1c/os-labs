#define _GNU_SOURCE
#include <pthread.h>
#include <assert.h>

#include "queue.h"

void *qmonitor(void *arg) {
	queue_t *q = (queue_t *)arg;

	printf("qmonitor: [%d %d %d]\n", getpid(), getppid(), gettid());

	while (1) {
		queue_print_stats(q);
		sleep(1);
	}

	return NULL;
}

queue_t* queue_init(int max_count) {
	int err;

	queue_t *q = malloc(sizeof(queue_t));
	if (!q) {
		printf("Cannot allocate memory for a queue\n");
		abort();
	}

	q->first = NULL;
	q->last = NULL;
	q->max_count = max_count;
	q->count = 0;

	if (sem_init(&(q->lock), 0, 1) == -1) { //свободен
    	perror("sem_init lock failed");
    	abort();
	}

	if (sem_init(&(q->empty), 0, q->max_count) == -1) {
   		perror("sem_init empty failed");
    	abort();
	}

	if (sem_init(&(q->full), 0, 0) == -1) {
    	perror("sem_init full failed");
    	abort();
	}
	
	q->add_attempts = q->get_attempts = 0;
	q->add_count = q->get_count = 0;

	err = pthread_create(&q->qmonitor_tid, NULL, qmonitor, q);
	if (err) {
		printf("queue_init: pthread_create() failed: %s\n", strerror(err));
		abort();
	}

	return q;
}

void queue_destroy(queue_t *q) {
	if(q == NULL){
		printf("queue_destroy: NULL pointer\n");
		return;
	}
	if (pthread_cancel(q->qmonitor_tid) !=0){
		printf("pthread_cancel error\n");
		return;
	}
	if(pthread_join(q->qmonitor_tid,NULL)!=0){
		printf("pthread_join error\n");
		return;
	}

    while(q->first!=NULL){
		qnode_t* current = q->first;
		q->first = current->next;
		free(current);
	}
	sem_destroy(&(q->lock));
	sem_destroy(&(q->empty));
	sem_destroy(&(q->full));

	free(q);
	printf("memory freed\n");
}

int queue_add(queue_t *q, int val) {
	if ((sem_wait(&(q->empty))) == -1) { 
    	perror("sem_wait lock failed");
    	abort();
	}

	if ((sem_wait(&(q->lock))) == -1) { 
    	perror("sem_wait lock failed");
    	abort();
	}
	
	q->add_attempts++;

	qnode_t *new = malloc(sizeof(qnode_t));
	if (!new) {
		printf("Cannot allocate memory for new node\n");
		abort();
	}

	new->val = val;
	new->next = NULL;

	if (!q->first)
		q->first = q->last = new;
	else {
		q->last->next = new;
		q->last = q->last->next;
	}

	q->count++;
	q->add_count++;

	if ((sem_post(&(q->lock))) == -1) { 
    	perror("sem_post lock failed");
    	abort();
	}

	if ((sem_post(&(q->full))) == -1) { 
    	perror("sem_post lock failed");
    	abort();
	}

	return 1;
}

int queue_get(queue_t *q, int *val) {
	if ((sem_wait(&(q->full))) == -1) { 
    	perror("sem_wait lock failed");
    	abort();
	}

	if ((sem_wait(&(q->lock))) == -1) { 
    	perror("sem_wait lock failed");
    	abort();
	}
	

	q->get_attempts++;

	qnode_t *tmp = q->first;

	*val = tmp->val;
	q->first = q->first->next;

	free(tmp);
	q->count--;
	q->get_count++;

	if ((sem_post(&(q->lock))) == -1) { 
    	perror("sem_post lock failed");
    	abort();
	}

	if ((sem_post(&(q->empty))) == -1) { 
    	perror("sem_post lock failed");
    	abort();
	}
	return 1;
}

void queue_print_stats(queue_t *q) {
	if ((sem_wait(&(q->lock))) == -1) { 
    	perror("sem_init lock failed");
    	abort();
	}
	int count = q->count;
	long add_attempts = q->add_attempts;
	long get_attempts = q->get_attempts;
	long diff1 = add_attempts - get_attempts;
	long add_count = q->add_count;
	long get_count = q->get_count;
	long diff2 = add_count - get_count;

	if ((sem_post(&(q->lock))) == -1) { 
    	perror("sem_init lock failed");
    	abort();
	}
	

	printf("queue stats: current size %d; attempts: (add_attempts:%ld; get_attempts:%ld; add_attempts-get_attempts:%ld ); \n counts (add_count:%ld; get_count:%ld; add_count-get_count:%ld )\n",
		count,
		add_attempts, get_attempts, diff1,
		add_count, get_count, diff2);
	
}

