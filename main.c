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

void die(const char *name) {
  perror(name);
  exit(-1);
}

int main(void) {
  int webcamFD = open("/dev/video0", O_RDWR);
  if (webcamFD == -1) {
    die("webcanFD open");
  }

  struct v4l2_capability capabilities = {0};

  if (ioctl(webcamFD, VIDIOC_QUERYCAP, &capabilities) == -1) {
    die("ioctl VIDIOC_QUERYCAP");
  }
  // Thank you linux docs
  printf("Version: %u.%u.%u\n", (capabilities.version >> 16) & 0xFF,
         (capabilities.version >> 8) & 0xFF, capabilities.version & 0xFF);

  struct v4l2_format fmt = {0};
  // Grayscale = 0.299R + 0.587G + 0.114B
  fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
  fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV;

  if (ioctl(webcamFD, VIDIOC_S_FMT, &fmt) == -1) {
    die("ioctl VIDIOC_S_FMT");
  }

  uint32_t pixel_format = fmt.fmt.pix.pixelformat;

  printf("Format 4 Char code: %c%c%c%c\n", (pixel_format & 0xFF),
         ((pixel_format >> 8) & 0xFF), ((pixel_format >> 16) & 0xFF),
         ((pixel_format >> 24) & 0xFF));

  int width = fmt.fmt.pix.width;
  int height = fmt.fmt.pix.height;
  const char *characters = ".:-=+*#%@";
  uint8_t character_num = 10;
  printf("Width: %d\n", width);
  printf("Height: %d\n", height);

  struct {
    void *start;
    size_t length;
  } *buffers;

  struct v4l2_requestbuffers reqbuf = {0};
  reqbuf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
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
    buffer.reserved2 = 0;
    buffer.reserved = 0;
    buffer.flags = 0;

    if (ioctl(webcamFD, VIDIOC_QUERYBUF, &buffer) == -1) {
      die("ioctl VIDIOC_QUERYBUF");
    }

    buffers[i].length = buffer.length;
    buffers[i].start = mmap(NULL, buffer.length, PROT_READ | PROT_WRITE,
                            MAP_SHARED, webcamFD, buffer.m.offset);
    if (buffers[i].start == MAP_FAILED) {
      die("mmap");
    }

    if (ioctl(webcamFD, VIDIOC_QBUF, &buffer) == -1) {
      die("ioctl VIDIOC_QBUF");
    }
  }

  __u32 type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

  if (ioctl(webcamFD, VIDIOC_STREAMON, &type) == -1) {
    die("ioctl VIDIOC_STREAMON");
  }

  for (;;) {
    struct v4l2_buffer readBuf = {0};
    readBuf.type = type;
    readBuf.memory = V4L2_MEMORY_MMAP;
    readBuf.reserved2 = 0;
    readBuf.reserved = 0;
    readBuf.flags = 0;

    if (ioctl(webcamFD, VIDIOC_DQBUF, &readBuf) == -1) {
      die("ioctl VIDIOC_DQBUF");
    }

    printf("Bytes used: %u\n", readBuf.bytesused);
    printf("length: %u\n", readBuf.length);

    uint8_t *bytes = (uint8_t *)buffers[readBuf.index].start;

    // 640 x 360 because bytes:pixels is 4:2

    for (int i = 0; i < height * 2; i += 10) {
      for (int j = 0; j < width * 2; j += 10) {
        uint8_t grey = bytes[(i * width) + j]; // Y of first byte

        printf("%c", characters[(uint8_t)((((float)grey) / 255.0) * 10)]);
      }
      printf("\n");
    }

    if (ioctl(webcamFD, VIDIOC_QBUF, &readBuf) == -1) {
      die("ioctl VIDIOC_QBUF");
    }
  }

  close(webcamFD);

  return 0;
}
