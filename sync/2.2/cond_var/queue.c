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

	err = pthread_mutex_init(&(q->lock),NULL);
	if (err) {
		printf("pthread_mutex_init failed: %s\n", strerror(err));
		abort();
	}
	
	err = pthread_cond_init(&(q->can_read) ,NULL);
	if (err) {
		printf("pthread_cond_init failed: %s\n", strerror(err));
		abort();
	}
	err = pthread_cond_init(&(q->can_write) ,NULL);
	if (err) {
		printf("pthread_cond_init failed: %s\n", strerror(err));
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
	pthread_mutex_destroy(&(q->lock));
	pthread_cond_destroy(&(q->can_write));
	pthread_cond_destroy(&(q->can_read));

	free(q);
	printf("memory freed\n");
}

int queue_add(queue_t *q, int val) {
	int err;
	err = pthread_mutex_lock(&(q->lock));
	if (err) {
		printf("pthread_mutex_lock failed: %s\n", strerror(err));
		abort();
	}
	

	q->add_attempts++;

	assert(q->count <= q->max_count);

	while (q->count == q->max_count){ //в мане while в примере
		pthread_cond_wait(&(q->can_write),&(q->lock));
	}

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

	pthread_cond_signal(&(q->can_read));
	err = pthread_mutex_unlock(&(q->lock));
	if (err) {
		printf("pthread_mutex_unlock failed: %s\n", strerror(err));
		abort();
	}

	return 1;
}

int queue_get(queue_t *q, int *val) {
	int err;
	err = pthread_mutex_lock(&(q->lock));
	if (err) {
		printf("pthread_mutex_lock failed: %s\n", strerror(err));
		abort();
	}
	

	q->get_attempts++;

	assert(q->count >= 0);

	while (q->count == 0){
		pthread_cond_wait(&(q->can_read),&(q->lock));
	}
	qnode_t *tmp = q->first;

	*val = tmp->val;
	q->first = q->first->next;

	free(tmp);
	q->count--;
	q->get_count++;

	pthread_cond_signal(&(q->can_write));

	err = pthread_mutex_unlock(&(q->lock));
	if (err) {
			printf("pthread_mutex_unlock failed: %s\n", strerror(err));
			abort();
		}
	return 1;
}

void queue_print_stats(queue_t *q) {
	int err;
	err = pthread_mutex_lock(&(q->lock));
	if (err) {
		printf("pthread_mutex_lock failed: %s\n", strerror(err));
		abort();
	}
	int count = q->count;
	long add_attempts = q->add_attempts;
	long get_attempts = q->get_attempts;
	long diff1 = add_attempts - get_attempts;
	long add_count = q->add_count;
	long get_count = q->get_count;
	long diff2 = add_count - get_count;

	err = pthread_mutex_unlock(&(q->lock));
	if (err) {
			printf("pthread_mutex_unlock failed: %s\n", strerror(err));
			abort();
		}
	

	printf("queue stats: current size %d; attempts: (add_attempts:%ld; get_attempts:%ld; add_attempts-get_attempts:%ld ); \n counts (add_count:%ld; get_count:%ld; add_count-get_count:%ld )\n",
		count,
		add_attempts, get_attempts, diff1,
		add_count, get_count, diff2);
	
}

