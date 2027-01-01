CC     = gcc
CFLAGS = -Wall -Wextra -std=c99 -Iinclude

ecg: src/*.c include/*.h
	$(CC) $(CFLAGS) src/*.c -o ecg -lm -lws2_32

clean:
	rm -f ecg ecg.exe
