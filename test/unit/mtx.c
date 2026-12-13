#include "test/jemalloc_test.h"

#include "jemalloc/internal/mutex.h"

#define NTHREADS 2
#define NINCRS 2000000

TEST_BEGIN(test_mtx_basic) {
	mtx_t mtx;

	expect_false(mtx_init(&mtx), "Unexpected mtx_init() failure");
	mtx_lock(&mtx);
	mtx_unlock(&mtx);
	mtx_fini(&mtx);
}
TEST_END

typedef struct {
	mtx_t    mtx;
	unsigned x;
} thd_start_arg_t;

static void *
thd_start(void *varg) {
	thd_start_arg_t *arg = (thd_start_arg_t *)varg;
	unsigned         i;

	for (i = 0; i < NINCRS; i++) {
		mtx_lock(&arg->mtx);
		arg->x++;
		mtx_unlock(&arg->mtx);
	}
	return NULL;
}

TEST_BEGIN(test_mtx_race) {
	thd_start_arg_t arg;
	thd_t           thds[NTHREADS];
	unsigned        i;

	expect_false(mtx_init(&arg.mtx), "Unexpected mtx_init() failure");
	arg.x = 0;
	for (i = 0; i < NTHREADS; i++) {
		thd_create(&thds[i], thd_start, (void *)&arg);
	}
	for (i = 0; i < NTHREADS; i++) {
		thd_join(thds[i], NULL);
	}
	expect_u_eq(
	    arg.x, NTHREADS * NINCRS, "Race-related counter corruption");
}
TEST_END

TEST_BEGIN(test_mutex_prof_reset) {
	malloc_mutex_t mtx;
	tsdn_t *tsdn = tsdn_fetch();
	assert_false(malloc_mutex_init(&mtx, "test", WITNESS_RANK_OMIT,
	    malloc_mutex_rank_exclusive), "Mutex initialization failed");

	malloc_mutex_lock(tsdn, &mtx);
	mutex_prof_data_t *data = &mtx.prof_data;
	/* Model a waiter between the two atomic updates in lock_slow. */
	atomic_fetch_add_u32(&data->n_waiting_thds, 1, ATOMIC_RELAXED);
	data->max_n_thds = 3;
	data->n_wait_times = 7;
	malloc_mutex_prof_data_reset(tsdn, &mtx);
	expect_u32_eq(data->max_n_thds, 0, "Peak waiter count not reset");
	expect_u64_eq(data->n_wait_times, 0, "Wait count not reset");
	malloc_mutex_unlock(tsdn, &mtx);

	expect_u32_eq(atomic_fetch_sub_u32(&data->n_waiting_thds, 1,
	    ATOMIC_RELAXED), 1, "Reset lost an outstanding waiter");
}
TEST_END

int
main(void) {
	return test(test_mtx_basic, test_mtx_race, test_mutex_prof_reset);
}
