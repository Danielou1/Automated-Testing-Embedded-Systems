# source: https://www.baeldung.com/ops/docker-access-host-devices

cd "$(dirname "$0")/../.."

sudo docker build -t astfes_image -f Dockerfiles/astfes_file .
sudo docker build -t dumpster_image -f Dockerfiles/dumpster_file .
sudo docker run --device=/dev/bus/usb --privileged -d -p 2222:22 -p 6666:6666 -p 4444:4444 -p 3333:3333 -p 3334:3334 -p 3335:3335 -p 3336:3336 -p 3337:3337 -p 3338:3338 -p 3339:3339 -p 3340:3340 -p 3341:3341 -p 3342:3342 --name=astfes-pc -v /dev:/dev -v /home/astfes-group1/.ssh:/home/astfes-pc/.ssh dumpster_image
