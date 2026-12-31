## Tests
This directory contains simplified versions of Joystick.c to test implemented features. 
To compile one of those test:
```bash
docker run -it --rm -v $(pwd):/work gccavr make -f test/makefile01_TimerTest  clean all
# docker run -it --rm -v $(pwd):/work gccavr make -f test/makefile02_DecodeTest  clean all
# docker run -it --rm -v $(pwd):/work gccavr make -f test/makefile03_QueueTest  clean all
# docker run -it --rm -v $(pwd):/work gccavr make -f test/makefile04_CommandQueueTest  clean all
```