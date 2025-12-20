#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <termios.h>
#include <fcntl.h>
#include <sys/select.h>
//configure these based on your device settings
unsigned long data_rate = 800;//bps
unsigned long pre_amble = 8 + 4.25;
unsigned long c = 4;
unsigned long r = 6;

unsigned char ident1 = 0x6e;
unsigned char ident2 = 0xf5;
unsigned char channel = 0x01;

//----


int get_data_timeout(char* file,char* data,size_t size,long sec,int attempts){
    /*while(!f){
        f = fopen(file,"r");

    }*/

    int fd = open(file,O_RDONLY|O_NOCTTY);
    fd_set read_fds;
    FD_ZERO(&read_fds);
    FD_SET(fd, &read_fds);

    //set tty to not block
    struct termios tty;
    struct termios ttyb;

    tcgetattr(fd, &tty);
    tcgetattr(fd, &ttyb);
    tty.c_lflag &= ~ICANON ;
    tty.c_cc[VMIN] = 0;   //return when data
    tty.c_cc[VTIME] = sec; // sec timeout data

    tcsetattr(fd, TCSANOW, &tty);
    tcflush(fd, TCIFLUSH);



    //now read data
    char c;
    char* end = data+size;
    char* start = data;
    char buf[1];
    buf[0]=0;
    int ret = read(fd,buf,1);
    while(buf[0]!=2){

        if(!ret)
            attempts--;
        if(attempts <= 0){
            tcsetattr(fd, TCSANOW, &ttyb);
            close(fd);

            return 0;
        }
       ret = read(fd,buf,1);
    }

    read(fd,buf,1);
    while(buf[0]!='\n'){
        c = buf[0];
        if(c == 0){
            break;
        }
        if(data>=end){
            tcsetattr(fd, TCSANOW, &ttyb);
            close(fd);
            return size;
        }
        *data = c;
        data++;


        if(!read(fd,buf,1)){
            buf[0] = 0;
        }
    }
    if(data<end)
        *data = 0;
    data++;
    tcsetattr(fd, TCSANOW, &ttyb);
    close(fd);
    return data-start;

}
int get_data(char* file,char* data,size_t size){

    FILE* f = fopen(file,"r");
    /*while(!f){
        f = fopen(file,"r");

    }*/


    //now read data
    char c;
    char* end = data+size;
    char* start = data;

    while(fgetc(f)!=2){

    }

    while((c = fgetc(f))!='\n'){
        if(c == 0){
            break;
        }
        if(data>=end){
            fclose(f);
            return size;
        }
        *data = c;
        data++;

    }
    if(data<end)
        *data = 0;
    data++;
    fclose(f);
    return data-start;

}


//terminated by EOF
void put_data(char* file,char* data,int size){

    FILE* f = fopen(file,"wb");
    /*while(!f){
         f = fopen(file,"w");

    }*/
    //for addressable mode
    //not working with LR03 in NA
    //fputc(ident1, f);
    //fputc(ident2, f);
    //fputc(channel, f);
    fputc(2, f);
    if(data[size-1]== '\n'){
        fwrite(data,sizeof(char),size,f);

    }else{
        char cpd[size+1];
        memmove(cpd,data,size);
        cpd[size]='\n';
        fwrite(cpd,sizeof(char),size+1,f);
    }

    fclose(f);

}

int check_uart_file(char* file){
    FILE* f = fopen(file,"rw");
    if(!f ){
        return 0;
    }
    fclose(f);

    return 1;
}
void put_next_bit(unsigned char** packet_p,int bit,int* itterator){
    **packet_p |= (bit)<<*itterator;
    *itterator = *itterator+1;
    if(*itterator>6){
        *itterator = 0;
        *packet_p = *packet_p+1;
    }
}
int get_next_bit(unsigned char** packet_p,int* itterator){
    int bit= ((**packet_p)>>*itterator)&1;
    *itterator = *itterator+1;
    if(*itterator>6){
        *itterator = 0;
        *packet_p = *packet_p+1;
    }
    return bit;
}
int estimate_data_tx_size(int size){
  int tx_size = (size<<3)/7;
    if(size % 7 !=0)
        tx_size++;
  return tx_size;
}
long lora_sleep_us(int data_size){

    long tx_size = estimate_data_tx_size(data_size) + 1;
    unsigned long extra_bits = (tx_size/c)*(r-c);
    return((tx_size + pre_amble + extra_bits + 2)*8000000)/data_rate;


}

void lora_sleep(int data_size){

    usleep(lora_sleep_us(data_size));

}
char prev_ack_size = -1;
//encode
//size can be from 0-127
int put_data_bin(unsigned char* input,int size,char* file){
    if(size > 127)
        return 0;

    unsigned char* in_end = input+size;

    int tx_size = estimate_data_tx_size(size) + 1;

    unsigned char packet[tx_size];
    memset(packet,128,tx_size);

    int fshift_cnt = 0;
    unsigned char* packet_d = packet+1;
    for(unsigned char* i=input;i<in_end;i++){
        char val = *i;
        for(int ib = 0;ib<8;ib++){
            int bit = (val>>ib)&1;
            put_next_bit(&packet_d, bit, &fshift_cnt);
        }


    }

    *packet = size|128;

    put_data(file,(char*)packet,tx_size);
    return 1;

}

//decode
//size is from 0 to 127
int get_data_bin(char* file,unsigned char* data,int size,long timeout){
    if(size >127)
        return 0;

    int tx_size = estimate_data_tx_size(size) + 2;
    unsigned char packet[tx_size];


    memset(packet,0,tx_size);



    int size_rx;




    size_rx = get_data_timeout(file,(char*)packet,tx_size,timeout,10);
    if(!size_rx)
        return 0;

    int char_size = (*packet)&127;
    //if the data does not contain the correct number of bytes
    int data_size = estimate_data_tx_size(char_size) + 2;
    if(data_size != size_rx){
        return 0;
    }
    //packet too big
    if(char_size>size){
        return 0;
    }

    memset(data,0,char_size);

    int shifter = 0;
    unsigned char* itterator = packet+1;
    unsigned char* output = data;
    unsigned char* end = data+char_size;


    //begin decode;
    for(;output<end;output++){
        for(int ib = 0;ib<8;ib++){
            if(*itterator == 0){//corrupted but AES will fail
                break;
            }
            int bit = get_next_bit(&itterator, &shifter);
            *output |= (bit<<ib);
        }

    }



    return char_size;
}
