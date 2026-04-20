#include <stdio.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <time.h>

#define ITERATIONS 5

atomic_bool flag[2];
atomic_int turn;
int shared_counter = 0;

void tiny_pause(long nanoseconds) {
    struct timespec ts;
    ts.tv_sec = 0;
    ts.tv_nsec = nanoseconds;
    nanosleep(&ts, NULL);
}

void enter_critical_section(int self) {
    int other = 1 - self;

    atomic_store_explicit(&flag[self], true, memory_order_seq_cst);
    atomic_store_explicit(&turn, other, memory_order_seq_cst);

    while (atomic_load_explicit(&flag[other], memory_order_seq_cst) &&
           atomic_load_explicit(&turn, memory_order_seq_cst) == other) {
    }
}

void leave_critical_section(int self) {
    atomic_store_explicit(&flag[self], false, memory_order_seq_cst);
}

void* process(void* arg) {
    int id = *(int*)arg;

    int i = 0;
    for (; i < ITERATIONS; i++) {
        enter_critical_section(id);

        int local = shared_counter;
        printf("process - %d entering critical section, shared_counter - %d\n", id, local);
        tiny_pause(100000000L);
        shared_counter = local + 1;
        printf("process - %d leaving critical section, shared_counter - %d\n", id, shared_counter);

        leave_critical_section(id);
        tiny_pause(50000000L);
    }

    return NULL;
}

int main(void) {
    pthread_t t0, t1;
    int id0 = 0;
    int id1 = 1;

    atomic_init(&flag[0], false);
    atomic_init(&flag[1], false);
    atomic_init(&turn, 0);

    pthread_create(&t0, NULL, process, &id0);
    pthread_create(&t1, NULL, process, &id1);

    pthread_join(t0, NULL);
    pthread_join(t1, NULL);

    printf("final shared_counter - %d\n", shared_counter);
    return 0;
}

