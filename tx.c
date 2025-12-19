#include "lora.h"
#include <stdio.h>
#include <string.h>

int main(int argn,char* argv[]){

    if(argn < 2){
        printf("specify the tty for the LoRa module\n");
        return 0;
    }

    if(!check_uart_file(argv[1])){
        printf("unable to access UART\n");
        return 0;
    }

    if(argn>2){
        put_data(argv[1],argv[2],strlen(argv[2]));
        return 0;
    }

    char* line = NULL;
    size_t len;
    ssize_t read;
    while((read = getline(&line,&len,stdin)) != -1){
           put_data(argv[1],line,read);
    }
    return 0;

}
