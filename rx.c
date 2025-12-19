#include "lora.h"
#include <stdio.h>

int main(int argn,char* argv[]){

    if(argn < 2){
        printf("specify the tty for the LoRa module\n");
        return 0;
    }

    if(!check_uart_file(argv[1])){
        printf("unable to access UART\n");
        return 0;
    }

    char data[256];
    while(1){
        get_data(argv[1],data,256);
        printf("%s\n",data);
    }

}
