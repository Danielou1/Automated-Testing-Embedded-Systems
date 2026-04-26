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

options=(-a -e "ssh -p $port_number")

rsync "${options[@]}" "$(pwd)/scripts/"* "$host@$ip_address:/home/$host/weather-station-augsburg/scripts"
rsync "${options[@]}" "$(pwd)/Dockerfiles/"* "$host@$ip_address:/home/$host/weather-station-augsburg/Dockerfiles"