# Webcam to ascii
This uses the Video 4 Linux 2 Api, consequently it only works on linux.

You will need to input the path to the video device you wish to use.

It only runs for 60 frames, i didn't feel like doing terminal crap to detect input and quit accordingly.

## Build
```
make
```

## Run
```
./webcam_ascii /dev/video*
```

## List video devices
```
ls /dev | grep video
```
