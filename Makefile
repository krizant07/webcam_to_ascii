webcam_ascii: main.o
	gcc -o webcam_ascii main.o -lv4l2

main.o: main.c
	gcc -c main.c
