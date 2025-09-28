#ifndef __UHF_READER_AS_H__
#define __UHF_READER_AS_H__

#define AS_UHFR_BUFWORD                  128   //Buffer byte width
#define AS_UHFR_BUFWORD_PROTOCOL        64    //Buffer byte width

#define AS_UHFR_SOI             0xCC          //first protocol byte for receive data
#define AS_UHFR_LEN_INDEX       0x06          //Data length position
#define AS_UHFR_LEN_BASE        0x07          //base protocol length

extern unsigned short AS_UHFR_InpLen;                           // Length of input buffer's content
extern unsigned char *AS_UHFR_InpPtrR;                          // Pointer for reading from input buffer
extern unsigned char *AS_UHFR_InpPtrW;                          // Pointer for writing to input buffer
extern unsigned char AS_UHFR_InpBuffer[AS_UHFR_BUFWORD];        // Input buffer for SCI commmunication

extern unsigned char AS_UHFR_DataStartFlag;                       //Receive a frame of data start flag bit
extern unsigned short AS_UHFR_DataByteLen;                        //Length of data to be received for receiving a frame

extern unsigned char AS_UHFR_DataFrameFlag;                       // Data flag bit after receiving one frame
extern unsigned short AS_UHFR_DataFramLen;                        // Data length of received frame data
extern unsigned char AS_UHFR_RxBufUart[AS_UHFR_BUFWORD_PROTOCOL];         //Data receive buffer
extern unsigned short AS_UHFR_RevLen;                             //Actual data length received

extern void AS_UHFR_Init(void);
extern void AS_UHFR_RecvBlock(unsigned char *Ptr, unsigned short Size, unsigned short *Rcv);
extern void AS_UHFR_InterruptRx(unsigned char AS_UHFRdata);

#endif /* end __UHF_READER_AS_H__ */

