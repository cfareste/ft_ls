#include "identity_cache.h"
#include "suites.h"
#include "CUnit/CUnit.h"
#include "CUnit/Basic.h"

int	main(void)
{
	if (CU_initialize_registry() != CUE_SUCCESS)
		return 1;

	register_application_suite();
	register_file_entry_suite();
	register_directory_suite();
	register_date_suite();
	register_renderer_suite();
	register_scanner_suite();
	register_sorter_suite();
	register_file_stats_suite();
	register_path_builder_suite();
	register_parsed_arguments_suite();
	register_options_suite();
	register_file_operands_suite();
	register_error_reporter_suite();
	register_result_suite();

	CU_basic_set_mode(CU_BRM_NORMAL);
	CU_basic_run_tests();
	const unsigned int failures = CU_get_number_of_failures();
	CU_cleanup_registry();
	identity_cache_clear();

	return failures ? 1 : 0;
}
