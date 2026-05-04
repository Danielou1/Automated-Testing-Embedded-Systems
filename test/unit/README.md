# Unit testing

## Running tests on the host

- Check that the `scripts/run_host_unit_test.sh` script is executable
- Run the `scripts/run_host_unit_test.sh`script using the command line

## Creating a coverage report on the host

- Install gcovr
  - On Ubuntu `sudo apt install gcovr`
- Check that the `scripts/run_host_unit_tests_with_coverage.sh` script is executable
- Run the `scripts/run_host_unit_tests_with_coverage.sh` script
  - The script builds the tests and needed source files, then runs the tests and creates a coverage report (HTML)
    - The file path of the created coverage report is shown in the console

## Writing a new test

- Add a new test file in the folder `tests/unit`
  - Needs to contain `register_tests` function which contains the Unity `RUN_TEST` calls
- Add new `add_unity_test` block inside the `tests/unit/CMakeLists.txt` file
  - Block needs to contain the test file and the source file that is tested by this unit test

## Building tests for the target

- Check that the `scripts/build_target_unit_test.sh` script is executable
- Run the `scripts/build_target_unit_test.sh`script using the command line
