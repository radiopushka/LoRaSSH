all:
	gcc ./mconfig.c -o loraconfig
	gcc ./rx.c -o rx
	gcc ./binsend.c -o binsend
	gcc ./tx.c -o tx
