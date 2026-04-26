cd "$(dirname "$0")/../.."

sudo docker build -t astfes_image -f Dockerfiles/astfes_file .
sudo docker build -t dumpster_image -f Dockerfiles/dumpster_file .
sudo docker run -d -p 2222:22 -p 3333:3333 --name=astfes-pc -v /dev:/dev -v /home/astfes-group1/.ssh:/home/astfes-pc/.ssh dumpster_image
