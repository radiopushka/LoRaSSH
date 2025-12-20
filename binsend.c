#include "lora.h"
#include <stdio.h>
#include <stdlib.h>

int send_file(char* filename,char* uart_file){
    FILE* f = fopen(filename,"rb");

    fseek(f,0,SEEK_END);
    long size = ftell(f);
    fseek(f,0,SEEK_SET);


    int frames = get_max_frame_size();

    unsigned char* frame = malloc(sizeof(char)*frames);

    long lc = frames - 4;
    long tsize = size+4;
    long framen = tsize/lc;
    if(tsize%lc !=0 ){
        framen++;
    }



    int* sizeptr = (int*)frame;
    int tsizel = fread(frame+8,1,frames-8,f);

    if(!tsizel){
        free(frame);
        fclose(f);
        return 0;
    }

    *sizeptr = tsizel;
    *(sizeptr+1) = framen;
    if(!send_frame(frame,tsizel+8,uart_file)){
        free(frame);
        fclose(f);
        return 0;
    }

    while((tsizel = fread(frame+4,1,frames-4,f))!=0){
        *sizeptr = tsizel;
        if(!send_frame(frame,tsizel+4,uart_file)){
            free(frame);
            fclose(f);
            return 0;
        }
        printf("transmission success\n");
    }



    free(frame);
    fclose(f);
    return 1;
}

int save_file(char* filename,char* uart_file){


    FILE* f = fopen(filename,"wb");


    int rsize = 0;

    unsigned char* data = NULL;
    int* dptr;

    int frames = 100;
    int frmc = 0;

    while(rx_frame(&data,uart_file)){
        dptr = (int*)data;
        rsize = *dptr;
        if(frmc == 0){
            frames = *(dptr+1);
            fwrite(data+8,1,rsize,f);
        }else{
            fwrite(data+4,1,rsize,f);
        }

        free(data);
        frmc++;
        if(frmc >= frames){
            break;
        }


    }
    fclose(f);

    return 1;
}


int main(int argn,char* argv[]){
    if(argn < 4){
        printf("send binary files via LoRa UART\n");
        printf("expects:\n");
        printf("%s /dev/ttyUSB<X> t,s ./file.bin\n",argv[0]);
        printf("where t is for transmit and s is for store\n");
        return 0;
    }

    if(!check_uart_file(argv[1])){
        printf("unable to access UART\n");
        return -1;
    }

    if(argv[2][0] == 's'){
       int success = save_file(argv[3], argv[1]);
       if(!success){
           printf("failed to save file\n");
       }
    }else{
        send_file(argv[3], argv[1]);
    }

    return 0;

}
