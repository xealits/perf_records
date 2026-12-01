run_ctest:
	ctest --test-dir build/ -VV

run_ctest_script:
	ctest -S workflow.ctest -VV -DSRC_DIR=./
