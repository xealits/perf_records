set(CTEST_PROJECT_NAME perf_records)
set(CTEST_NIGHTLY_START_TIME 00:00:00 UTC)

if(CMAKE_VERSION VERSION_GREATER 3.14)
  set(CTEST_SUBMIT_URL https://my.cdash.org/submit.php?project=perf_records)
else()
  set(CTEST_DROP_METHOD "https")
  set(CTEST_DROP_SITE "my.cdash.org")
  set(CTEST_DROP_LOCATION "/submit.php?project=perf_records")
endif()

set(CTEST_DROP_SITE_CDASH TRUE)

set(_cdash_token "$ENV{CDASH_TOKEN}")
if(NOT _cdash_token)
    message(FATAL_ERROR "CDASH_TOKEN is not set; cannot submit to CDash.")
endif()

if(DEFINED ENV{GITHUB_RUN_NUMBER})
    set(CTEST_BUILD_NAME "Coverage-PR$ENV{GITHUB_RUN_NUMBER}")
endif()

include("${CTEST_SCRIPT_DIRECTORY}/CTestCoverage.cmake")

ctest_submit(
    HTTPHEADER "Authorization: Bearer ${_cdash_token}"
    RETRY_COUNT 3
    RETRY_DELAY 30
)
