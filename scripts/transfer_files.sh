# default settings
host=astfes-group1
ip_address=10.20.5.118
port_number=22
while getopts "h:i:p:" opt; do
  case $opt in
    h) host=$OPTARG ;;
    i) ip_address=$OPTARG ;;
    p) port_number=$OPTARG ;;
    *) echo "Usage: $0 [-h host] [-i ip] [-p port]"
       exit 1 ;;
  esac
done

options=(-ra -e "ssh -p $port_number")

echo "transfer scripts"
rsync "${options[@]}" "$(pwd)/scripts/"* "$host@$ip_address:/home/$host/weather-station-augsburg/scripts"
echo "transfer dockerfiles"
rsync "${options[@]}" "$(pwd)/Dockerfiles/"* "$host@$ip_address:/home/$host/weather-station-augsburg/Dockerfiles"
echo "transfer mcu files"
rsync "${options[@]}" --exclude="CMakeFiles/" --exclude="*/CMakeFiles/*" --exclude="_deps/" --exclude="*/_deps/*" --exclude="st_tree/" --exclude="*/st_tree/*" --exclude="bosch_include/" --exclude="*/bosch_include/*" --include="*/" --include="*.bin" --include="*.hex" --include="*.elf" --exclude="*" "$(pwd)/build/" "$host@$ip_address:/home/$host/weather-station-augsburg/build"

echo "transfer python test files"
rsync "${options[@]}" --exclude="*/src/*" --exclude="*/include/*" --exclude="CMakeLists.txt" --include="*/" --include="*.py" --exclude="*" "$(pwd)/test/"* "$host@$ip_address:/home/$host/weather-station-augsburg/test"

echo "transfer c or cpp test files"
rsync "${options[@]}" --exclude="CMakeFiles/" --exclude="*/CMakeFiles/*" --exclude="_deps/" --exclude="*/_deps/*" --include="*/" --include="*.bin" --include="*.so" --exclude="*" "$(pwd)/build/" "$host@$ip_address:/home/$host/weather-station-augsburg/build"
