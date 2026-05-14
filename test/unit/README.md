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
## Remote-Testing via THM-VPN (Labor-PC)

Um Hardware-Tests von zu Hause aus durchzuführen, muss eine Verbindung zum Labor-PC (10.20.5.118) hergestellt werden.

### 1. Verbindung und Zugriff
- **VPN:** Eine aktive THM-VPN-Verbindung ist zwingend erforderlich.
- **Zugangsdaten:** 
  - Host: `10.20.5.118`
  - User: `astfes-group1`
  - Passwort: `astfes-group1` (gilt auch für `sudo`)

### 2. Workflow für Remote-Tests (PowerShell empfohlen)
Da WSL oft Routing-Probleme mit dem VPN hat, wird empfohlen, Netzwerkbefehle (scp/ssh) direkt aus der Windows PowerShell auszuführen.

1. **Binaire übertragen:**
   ```powershell
   scp "build/tests/unit/target/test/unit/weather_station_target_unit_tests.bin" astfes-group1@10.20.5.118:/home/astfes-group1/weather-station-augsburg/
   ```
2. **Flashen:**
   Es wird empfohlen, die Seriennummer anzugeben, falls mehrere Boards angeschlossen sind:
   ```powershell
   ssh astfes-group1@10.20.5.118 "st-flash --serial 0676FF504955857567160736 --reset write /home/astfes-group1/weather-station-augsburg/weather_station_target_unit_tests.bin 0x08000000"
   ```
3. **Testergebnisse lesen (UART):**
   Die STM32-Boards sind meist an `/dev/ttyACM1` (oder ACM2) gebunden. ACM0 ist oft der CAN-Adapter.
   ```powershell
   ssh -t astfes-group1@10.20.5.118 "echo astfes-group1 | sudo -S cat /dev/ttyACM1"
   ```

### 3. Troubleshooting: WSL-Netzwerkprobleme
Falls `ping 10.20.5.118` in WSL fehlschlägt, obwohl das VPN in Windows aktiv ist:

- **Option A (Beste Lösung): Mirrored Mode (Win 11)**
  Erstelle/Bearbeite `C:\Users\<User>\.wslconfig`:
  ```ini
  [wsl2]
  networkingMode=mirrored
  ```
  Danach in PowerShell: `wsl --shutdown`.

- **Option B: MTU Anpassung**
  In WSL: `sudo ip link set dev eth0 mtu 1350`.

- **Option C: Manuelle Route**
  In WSL:
  ```bash
  GW_IP=$(grep nameserver /etc/resolv.conf | awk '{print $2}')
  sudo ip route add 10.20.0.0/16 via $GW_IP
  ```

## Writing a new test

