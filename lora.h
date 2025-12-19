#ifndef H_LORA
#define H_LORA
#include <stdlib.h>

//maximum frame size
int get_max_frame_size();

//send receive frames
int send_frame(unsigned char* frame,int frame_size,char* uart_tty);
int rx_frame(unsigned char** frame,char* uart_tty);

//check if the uart file is accesable
int check_uart_file(char* file);

int get_data(char* file,char* data,size_t size);
int get_data_timeout(char* file,char* data,size_t size,long sec, int attempts);
void put_data(char* file,char* data,int size);
#endif
