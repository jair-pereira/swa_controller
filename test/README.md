## Tests
This directory contains simplified versions of `Joystick.c`.
Each file introduces one feature at a time which is an incremental step in the implementation process.

| Test                    | What it adds                                                                          |
|-------------------------|---------------------------------------------------------------------------------------|
| `01_timer`              | implement Timer1 and play a fixed list of commands                                    |
| `02_decode`             | build each command from bytes                                                         |
| `03_queue`              | implement the circular queue to store incoming RX packets                             |
| `04_command_queue`      | implement the command queue to store the timed commands                               |
| `05_message_decoder`    | implement the message parser and decode it (COBS) before storing in the command queue |
| `06_joycon`             | separation of concerns: joycon state on its own module                                |
| `07_command_processing` | implement the batch dispatch logic and update joycon state                            |

To compile one of those test:
```bash
docker run -it --rm -v $(pwd):/work gccavr make -f test/makefile TEST=01_timer
# docker run -it --rm -v $(pwd):/work gccavr make -f test/makefile TEST=02_decode
# docker run -it --rm -v $(pwd):/work gccavr make -f test/makefile TEST=03_queue
# docker run -it --rm -v $(pwd):/work gccavr make -f test/makefile TEST=04_command_queue
# docker run -it --rm -v $(pwd):/work gccavr make -f test/makefile TEST=05_message_decoder
# docker run -it --rm -v $(pwd):/work gccavr make -f test/makefile TEST=06_joycon
# docker run -it --rm -v $(pwd):/work gccavr make -f test/makefile TEST=07_command_processing
```