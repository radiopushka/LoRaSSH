LORA="./fcntrl.c"
tools:
	$(CC) ./mconfig.c -o loraconfig
	$(CC) ./rx.c $(LORA) -o rx
	$(CC) ./binsend.c $(LORA) -o binsend
	$(CC) ./tx.c $(LORA) -o tx
java:
	$(CC) -c -fPIC -I${JAVA_HOME}/include -I${JAVA_HOME}/include/linux $(LORA) -o lora.o

