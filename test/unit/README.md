# Unit testing

## Running tests on the host

- Check that the `scripts/run_host_unit_tests.sh` script is executable
- Run the `scripts/run_host_unit_tests.sh`script using the command line

## Creating a coverage report on the host

- Install gcovr (if not already installed)
  - On Ubuntu `sudo apt install gcovr`
- Check that the `scripts/run_host_unit_tests_with_coverage.sh` script is executable
- Run the `scripts/run_host_unit_tests_with_coverage.sh` script
  - The script builds the tests and needed source files, then runs the tests and creates a coverage report (HTML)
    - The file path of the created coverage report is shown in the console

## Writing a new test

- Add a new test file in the folder `test/unit`
  - Needs to contain `{register_prefix}_register_tests` function which contains the Unity `RUN_TEST` calls
  - Needs to contain a `{register_prefix}_setUp` function (can be empty) that contains everything that should done in the `setUp` function from Unity
  - Needs to contain a `{register_prefix}_tearDown` function (can be empty) that contains everything that should done in the `tearDown` function from Unity
  - Needs to contain `{register_prefix}_register_hooks` function which calls `unity_set_hooks` with the `{register_prefix}_setUp` and `{register_prefix}_tearDown` functions as parameters
- Host-based Unity tests
  - Add new `add_unity_test` block inside the `test/unit/CMakeLists.txt` file in the `Host-based Unity tests` section
    - Block needs to contain the following
      - test file
      - {register_prefix}
      - source file that is tested by this unit test
- Target-based Unity tests
  - Add the test files and source files under test to the `Target-based Unity tests` section
  - In the `target.c` file add a `run_test_group` call to the main function with the following parameters
    - Name of the test group (can be freely chosen)
    - `{register_prefix}_register_hooks` function of the test file
    - `{register_prefix}_register_tests` function of the test file
  - Note: When trying to build and run the unit tests for on target testing it could be necessary to add some adjustments because the target test build includes some HAL drivers which could lead to some problems which need to be resolved when writing the corresponding tests (e.g. HAL driver is needed to run the target test build but at the same time needs to be mocked for the test)

## Building tests for the target

- Check that the `scripts/build_target_unit_tests.sh` script is executable
- Run the `scripts/build_target_unit_tests.sh`script using the command line

## Manually run the tests on target (when directly connected to the device and only one device is present)

- Check that the `scripts/flash_target_unit_tests.sh` script is executable
- Run the `scripts/flash_target_unit_tests.sh` script using the command line
- The results of the target tests can be received via UART

## Manually run the tests on target (when not directly connected to the device and several devices are present)

- Noramlly build the target tests using the `scripts/build_target_unit_tests.sh` script
- Connect to the remote PC from where the target tests should be flashed to the device
- Transfer the target unit test build to the remote PC (e.g. using the `scripts/transfer_files.sh` script)
- Manually flash the build to the device e.g. using the following command:
  ```sh
  st-flash --serial 0676FF504955857567160736 --reset write weather_station_target_unit_tests.bin 0x08000000
  ```
- The results of the target tests can be received via UART e.g. using the following command:
  ```sh
  screen /dev/serial/by-id/usb-STMicroelectronics_STM32_STLink_0676FF504955857567160736-if02 115200
  ```
