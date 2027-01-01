## Tests
This directory contains simplified versions of `Joystick.c`.
Each file introduces one feature at a time which is an incremental step in the implementation process.

To compile one of those test:
```bash
docker run -it --rm -v $(pwd):/work gccavr make -f test/makefile TEST=01_timer
# docker run -it --rm -v $(pwd):/work gccavr make -f test/makefile TEST=02_decode
# docker run -it --rm -v $(pwd):/work gccavr make -f test/makefile TEST=03_queue
# docker run -it --rm -v $(pwd):/work gccavr make -f test/makefile TEST=04_command_queue
# docker run -it --rm -v $(pwd):/work gccavr make -f test/makefile TEST=05_command_processing
```