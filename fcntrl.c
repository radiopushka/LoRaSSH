#include "rxtx.c"
#include <string.h>


//flow control C
//LoRa Protocol Vostok Telecom
//soon coming to slow versions of 66FSK
//66FSK will already be fast enough for TCP/UDP transport control

int tsize = 12;//the size of each packet in bytes
//how long it takes the lora module to send 1 such packet in us:
unsigned long long send_time_us = 7e5;
unsigned long long rx_wait_time_tenth = 10;
int rx_attempts = 5;

int redundant = 2;//send each packet twice

void psleep(int packets){

    for(int i = 0;i<packets;i++){
        usleep(send_time_us);
    }
}
int _get_ack_bit(unsigned char* ack1,int location){
    unsigned char* ack = ack1;
    int min = 0;

    int bit_loc = location-min;
    int char_loc = bit_loc>>3;
    bit_loc = bit_loc%8;
    return (ack[char_loc]>>bit_loc)&1;

}

int get_max_frame_size(){
    int packet_size = tsize+2;
    return tsize*(packet_size<<3)-1;
}
int send_frame(unsigned char* frame,int fsize,char* uart_file){

    int packet_size = tsize+2;
//partition the packet into LoRa data fragments
    int tpackets = fsize/tsize;
    if(fsize%tsize!=0 && fsize > tsize){
        tpackets++;
    }
    //if the packet size exceeds frame size, throw error
    if(tpackets > (packet_size<<3)-1){
        return 0;
    }
    tpackets--;

    unsigned char ack1v[packet_size];
    memset(ack1v,0,packet_size);

    unsigned char data[packet_size];
    int rsize;
    int packets;
    int sent;
    int attempts;
    int tx_attempts = 0;


retx:

    packets = 0;
    rsize = 0;
    sent = 0;
    tx_attempts++;

    while(packets<=tpackets){
        *data = packets;
        *(data+1) = tpackets;
        if(!_get_ack_bit(ack1v, packets)){
            //send all the packets which were not acked by the receiver
            int pend = tsize*(packets);
            int tlim = fsize - pend;//size of the final packet
            int psize = (tlim<tsize)?tlim:tsize;
            memmove(data+2, frame + packets*tsize, psize);
            put_data_bin(data, psize+2, uart_file);
            psleep(1);
            sent++;
        }
        packets++;
    }


    rsize = 0;
    attempts = 0;
    memset(ack1v,0,packet_size);
    while(rsize != 14){
        rsize = get_data_bin(uart_file,ack1v,packet_size,rx_wait_time_tenth);
        if(rsize !=14){
            attempts++;
            if(attempts>rx_attempts){
            //failed to send file
            sent = 0;
            break;
            }

        }
    }
    if(tx_attempts>rx_attempts){
        sent = 0;
    }


    int missing = 0;
    for(int i = 0;i<tpackets+1;i++){
        if(!_get_ack_bit(ack1v,i)){
            missing++;
            break;
        }
    }


    if(sent&&missing){
        psleep(1+redundant);
        goto retx;
    }


    return !missing;
}

void _put_ack_bit(unsigned char* ack1,int bit,int location){
    //of 14 bytes, the bit at location
    //where each byte is LSB first in code but MSB first in a straight print
    unsigned char* ack = ack1;
    int min = 0;

    int bit_loc = location-min;
    int char_loc = bit_loc>>3;
    bit_loc = bit_loc%8;
    ack[char_loc] &= ~(1<<bit_loc);
    ack[char_loc] |= (bit<<bit_loc);

}
int check_frame_full(unsigned char* ack1,int size){
    for(int i = 0;i<size+1;i++){
        if(!_get_ack_bit(ack1,i)){
            return 0;
        }
    }
    return 1;
}

//outframe is the data, returned value is the data size
int rx_frame(unsigned char** outframe,char* uart_file){

    unsigned char* frame = calloc(1,get_max_frame_size());

    int packet_size = tsize+2;


    unsigned char data[packet_size];

    unsigned char ack1[packet_size];
    memset(ack1,0,packet_size);


    int rsize;//read size
    int next_frag;//fragment tracker
    int packet;// read index location
    int size = 0; // read # of fragments

    int attempts = 0;//if reception is not possible, do not waste time

    unsigned char* f;

rerx:

    rsize = 0;
    next_frag = 0;
    packet = 0;
    attempts++;
    f = frame;


    while((rsize = get_data_bin(uart_file,data,packet_size,rx_wait_time_tenth))!=0){
        packet = *data;//index location
        size = *(data+1);//total fragments

        if(packet != next_frag){
            //received a fragment out of order
            f = frame + tsize*packet;
            //move to the new pointer location and write the fragment
            memmove(f,data+2,rsize-2);
            f = f + tsize;
            _put_ack_bit(ack1,1,packet);



            //printf("->%d/%d\n",packet,size);
            //packets remanining tracker
            //removes the need to wait for a timeout after all of the packets were received

            next_frag = packet+1;

        }else if(packet >= next_frag){
            //received fragment in order
            //put the fragment in the array
            //update the ack fragment frame
            _put_ack_bit(ack1,1,packet);
            memmove(f,data+2,rsize-2);
            f = f + tsize;
            next_frag = packet+1;
            //printf("->%d/%d\n",packet,size);
        }


              //do not wait for timeout if all packets were received at first transmission cycle
        if(check_frame_full(ack1, size)){
            break;
        }
    }

    if(!size){//if there was no transmission
        free(frame);
        frame = 0;
        return 0;
    }


    //send the ack map of all the fragments that were processed
    //tell the transmitter what needs to be re-sent.
    psleep(1);
    put_data_bin(ack1, packet_size, uart_file);
    for(int i = 0;i<redundant;i++){
        psleep(1);
        put_data_bin(ack1, packet_size, uart_file);

    }

    if((!check_frame_full(ack1, size)) && attempts<=rx_attempts){
        //go back to receiving the missing fragments

        goto rerx;
    }

    if(attempts > rx_attempts){//if we were unable to receive the data
        *outframe = 0;
        free(frame);
        return 0;
    }


    *outframe = frame;
    return size*tsize;
}

