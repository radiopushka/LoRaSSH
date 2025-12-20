#!/bin/bash

if [ -z $1 ]; then
    echo "please provide the uart port, ex:"
    echo "client /dev/ttyUSB0 uuid-uuid-uuid "
    exit 0
fi
if [ -z $2 ]; then
    echo "please provide the communication key, ex:"
    echo "client $1 uuid-uuid-uuid "
    exit 0
fi

echo -n "> "
read CMD
while [[ $CMD != "exit" ]]; do
    LEN=${#CMD}
    if [ $LEN -lt 4 ]; then
        CMD="$CMD    "
    fi
    echo -n "$CMD" > ./._tmp_cmd

    openssl enc -aes-256-cbc -salt -pbkdf2 -iter 100000 -pass pass:"$2" -in ./._tmp_cmd -out ./._tmp_cmd_
    mv ./._tmp_cmd_ ./._tmp_cmd

    binsend "$1" t ./._tmp_cmd
    echo -n "" > ./._tmp_cmd
    RD=""
    while [[ $RD == "" ]]; do
        ERROR=$(binsend "$1" s ./._tmp_cmd)
        RD=$(cat ./._tmp_cmd)
        if [[ $ERROR == "unable to access UART" ]]; then
         echo "UART failure"
         rm ./._tmp_cmd
         exit 1
        fi

    done

    openssl enc -d -aes-256-cbc -salt -pbkdf2 -iter 100000 -pass pass:"$2" -in ./._tmp_cmd -out ./._tmp_cmd_
    mv ./._tmp_cmd_ ./._tmp_cmd

    cat ./._tmp_cmd

    rm ./._tmp_cmd

    echo -n "> "
    read CMD
done
