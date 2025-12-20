#!/bin/bash

if [ -z $1 ]; then
    echo "please provide the uart port, ex:"
    echo "server /dev/ttyUSB0"
    exit 0
fi



echo "this is your key:"
KEY=$(uuidgen)
echo "$KEY"

while [ 1 -lt 2 ]; do

    echo -n "" > ./._tmp_cmd_s

    RD=""
    while [[ $RD == "" ]];do
        ERROR=$(binsend "$1" s ./._tmp_cmd_s)
        RD=$(cat ./._tmp_cmd_s)
        if [[ $ERROR == "unable to access UART" ]]; then
         echo "UART failure"
         rm ./._tmp_cmd_s
         exit 1
        fi

    done



    openssl enc -d -aes-256-cbc -salt -pbkdf2 -iter 100000 -pass pass:"$KEY" -in ./._tmp_cmd_s -out ./._tmp_cmd_s_
    mv ./._tmp_cmd_s_ ./._tmp_cmd_s

    RD=$(cat ./._tmp_cmd_s)


    if [[ $RD == "cd"* ]];then
        LOC=$(echo "$RD" | cut -d " " -f2-)
        cd "$LOC"
        output="OK  "
    else
        output=$(timeout 5 $RD 2>&1)
        output="$output    "
    fi

    echo "$output" | cut -c 1-256 > ./._tmp_cmd_s


    openssl enc -aes-256-cbc -salt -pbkdf2 -iter 100000 -pass pass:"$KEY" -in ./._tmp_cmd_s -out ./._tmp_cmd_s_
    mv ./._tmp_cmd_s_ ./._tmp_cmd_s

    binsend "$1" t ./._tmp_cmd_s



    rm ./._tmp_cmd_s

done
