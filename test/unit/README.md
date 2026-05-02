# Unit testing

## Running tests on the host

* Check that the `scripts/test.sh` script is executable
* Run the `scripts/test.sh`script using the command line

## Creating a coverage report on the host
* Install gcovr 
    * On Ubuntu `sudo apt install gcovr`
* Check that the `scripts/coverage.sh` script is executable
* Run the `scripts/coverage.sh` script
    * The script builds the tests and needed source files, then runs the tests and creates a coverage report (HTML)
        * The file path of the created coverage report is shown in the console

## Writing a new test
* Add a new test file in the folder `tests/unit`
* Add test file in the `tests/unit/CMakeLists.txt` file
* If the tests coveres a source file that is not yet included in the `tests/unit/CMakeLists.txt` file add it inside the file
