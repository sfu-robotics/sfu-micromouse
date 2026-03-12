### Мне под Linux на всякий случай

**Makefile**

```bash
PROJECT = micromouse
UF2 = src/$(PROJECT).uf2

run:
	cd build && cmake .. && make -j$$(nproc) && \
	picotool load -xf $(UF2) && \
	sleep 1 && \
	sudo minicom -D /dev/ttyACM0 -b 115200

disp:
	sudo minicom -D /dev/ttyACM0 -b 115200
```
