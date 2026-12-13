#include "test/jemalloc_test.h"

static uint64_t
deallocated(void) {
	if (!config_stats) {
		return 0;
	}
	uint64_t deallocated;
	size_t   sz = sizeof(deallocated);
	expect_d_eq(
	    mallctl("thread.deallocated", (void *)&deallocated, &sz, NULL, 0),
	    0, "Unexpected mallctl failure");
	return deallocated;
}

TEST_BEGIN(test_realloc_free) {
	void *ptr = mallocx(42, 0);
	expect_ptr_not_null(ptr, "Unexpected mallocx error");
	uint64_t deallocated_before = deallocated();
	ptr = realloc(ptr, 0);
	uint64_t deallocated_after = deallocated();
	expect_ptr_null(ptr, "Realloc didn't free");
	if (config_stats) {
		expect_u64_gt(deallocated_after, deallocated_before,
		    "Realloc didn't free");
	}
}
TEST_END

static bool junked;

static void
junk_set_errno(void *ptr, size_t size) {
	junked = true;
	set_errno(EINVAL);
}

TEST_BEGIN(test_realloc_free_errno) {
	test_skip_if(!config_fill || !opt_junk_free);
	void *ptr = mallocx(42, 0);
	assert_ptr_not_null(ptr, "Unexpected mallocx error");

	void (*saved)(void *, size_t) = junk_free_callback;
	junk_free_callback = junk_set_errno;
	junked = false;
	set_errno(EAGAIN);
	ptr = realloc(ptr, 0);
	int err = get_errno();
	junk_free_callback = saved;
	expect_true(junked, "Expected to run the deallocation callback");
	expect_ptr_null(ptr, "Expected a deallocation");
	expect_d_eq(err, EAGAIN, "realloc(ptr, 0) changed errno");
}
TEST_END

int
main(void) {
	return test(test_realloc_free, test_realloc_free_errno);
}
