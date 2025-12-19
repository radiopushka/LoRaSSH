package com.vostoktcom.lorassh;

public class LoraSSH{
     static {
        System.loadLibrary("native");
    }
    private native int getMaxFrameSize();
    private native boolean sendFrame(char[] frame,char[] uart_tty);
    private native int rxFrame(char[] frame, int frameSize,char[] uart_tty);
    private native boolean checkUartFile(char* file);
}
