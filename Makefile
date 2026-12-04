run_ctest:
	ctest --test-dir build/ -VV

run_ctest_script:
	ctest -S workflow.cmake -VV -DSRC_DIR=./
