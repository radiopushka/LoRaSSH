#include <stdio.h>
#include<stdlib.h>
#include<string.h>

int main(int argn, char* argv[]){

    if(argn < 2){
        printf("specify the tty for the LoRa module\n");
        return 0;
    }

    FILE* f = fopen(argv[1],"rw");
    if(!f ){
        printf("unable to open %s\n",argv[1]);
        return 0;
    }

    char* line = NULL;
    size_t len = 0;
    ssize_t read;


    fclose(f);
    while((read = getline(&line,&len,stdin)) != -1){
        if(strcmp(line,"exit\n")== 0)
            break;

        f = fopen(argv[1],"wb");
        line[read-1]=0x0a;
        fwrite(line,read,sizeof(char),f);
        fclose(f);
        f = fopen(argv[1],"rb");
        if(strcmp(line,"AT+HELP\n")== 0){

            int count = 0;
            char c,prev;
            while((c = fgetc(f))!=0){
                if(c == '\n')
                    count++;
                if(prev !=10 || c!= 10)
                    printf("%c",c);
                prev = c;
                if(count >=31)
                    break;
            }


        }else{
            char c;
            while((c = fgetc(f))!=10){
                if(c == 0)
                    break;
                printf("%c",c);
            }
            if(c!=0)
                fgetc(f);
        }
        printf("\n");

       fclose(f);

    }

    return 0;

}
