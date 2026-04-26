cd "$(dirname "$0")/../.."

sudo docker build -t astfes_image -f Dockerfiles/astfes_file .
sudo docker build -t dumpster_image -f Dockerfiles/dumpster_file --build-arg COMPUTER_NAME=$1 .
sudo docker run -d -p 2222:22 --name=$1 -v /home/astfes-group1/.ssh:/home/$1/.ssh dumpster_image
