#include <fcntl.h>
#include <linux/videodev2.h>
#include <memory.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

void die(const char* name) {
  perror(name);
  exit(-1);
}

int main(int argc, char** argv) {
  if (argc <= 1) {
    printf("\nUsage: %s /dev/video*\n", argv[0]);
    printf("To list possible video devices:\n$ls /dev | grep video\n");
    return 1;
  }

  const char* webcamPath = argv[1];
  struct v4l2_capability capabilities = {0};
  struct v4l2_format fmt = {0};
  struct v4l2_requestbuffers reqbuf = {0};
  int webcamFD;
  int height;
  int width;

  int resolution_divisor = 1;

  struct {
    void* start;
    size_t length;
  }* buffers;

  const char* characters = " .:-=+*#%@";
  uint8_t character_num = strlen(characters);

  __u32 type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

  char* output_buffer;

  webcamFD = open(webcamPath, O_RDWR);
  if (webcamFD == -1) {
    die("webcanFD open");
  }

  if (ioctl(webcamFD, VIDIOC_QUERYCAP, &capabilities) == -1) {
    die("ioctl VIDIOC_QUERYCAP");
  }

  fmt.type = type;
  fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV;
  fmt.fmt.pix.width = 640;
  fmt.fmt.pix.height = 480;

  if (ioctl(webcamFD, VIDIOC_S_FMT, &fmt) == -1) {
    die("ioctl VIDIOC_S_FMT");
  }

  width = fmt.fmt.pix.width;
  height = fmt.fmt.pix.height;
  printf("Width: %d\n", width);
  printf("Height: %d\n", height);

  output_buffer = malloc((height / resolution_divisor) * (width * 2) / resolution_divisor);

  reqbuf.type = type;
  reqbuf.memory = V4L2_MEMORY_MMAP;
  reqbuf.count = 20;

  if (ioctl(webcamFD, VIDIOC_REQBUFS, &reqbuf) == -1) {
    die("ioctl VIDIOC_REQBUFS");
  }

  buffers = calloc(reqbuf.count, sizeof(*buffers));

  for (int i = 0; i < reqbuf.count; ++i) {
    struct v4l2_buffer buffer = {0};
    buffer.type = reqbuf.type;
    buffer.memory = V4L2_MEMORY_MMAP;
    buffer.index = i;

    if (ioctl(webcamFD, VIDIOC_QUERYBUF, &buffer) == -1) {
      die("ioctl VIDIOC_QUERYBUF");
    }

    buffers[i].length = buffer.length;
    buffers[i].start = mmap(NULL, buffer.length, PROT_READ | PROT_WRITE, MAP_SHARED, webcamFD, buffer.m.offset);
    if (buffers[i].start == MAP_FAILED) {
      die("mmap");
    }

    if (ioctl(webcamFD, VIDIOC_QBUF, &buffer) == -1) {
      die("ioctl VIDIOC_QBUF");
    }
  }

  if (ioctl(webcamFD, VIDIOC_STREAMON, &type) == -1) {
    die("ioctl VIDIOC_STREAMON");
  }

  // No quit, i dont wanna just for this.
  for (int i = 0; i < 300; ++i) {
    struct v4l2_buffer readBuf = {0};
    readBuf.type = type;
    readBuf.memory = V4L2_MEMORY_MMAP;

    if (ioctl(webcamFD, VIDIOC_DQBUF, &readBuf) == -1) {
      die("ioctl VIDIOC_DQBUF");
    }

    uint8_t* bytes = (uint8_t*)buffers[readBuf.index].start;
    char* p = output_buffer;

    for (int i = 0; i < height; i += resolution_divisor * 2) {
      int line_skip = i * width * 2;
      for (int j = 0; j < width * 2; j += resolution_divisor * 2) {
        uint8_t grey = bytes[(line_skip) + j]; // Y = Greyscale

        *p++ = characters[(uint8_t)((grey / 255.0) * character_num)];
      }
      *p++ = '\n';
    }

    fwrite(output_buffer, 1, p - output_buffer, stdout);

    if (ioctl(webcamFD, VIDIOC_QBUF, &readBuf) == -1) {
      die("ioctl VIDIOC_QBUF");
    }
  }

  if (ioctl(webcamFD, VIDIOC_STREAMOFF, &type) == -1) {
    die("ioctl VIDIOC_STREAMOFF");
  }

  close(webcamFD);

  return 0;
}
