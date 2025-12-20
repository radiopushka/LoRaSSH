LORA="./fcntrl.c"
tools:
	$(CC) ./mconfig.c -o loraconfig
	$(CC) ./rx.c $(LORA) -o rx
	$(CC) ./binsend.c $(LORA) -o binsend
	$(CC) ./tx.c $(LORA) -o tx
lib:
	$(CC) -c -fPIC $(LORA) -o lora.o

