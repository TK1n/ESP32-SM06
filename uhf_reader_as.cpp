#include "uhf_reader_as.h"

#define AS_UHFR_ON_FULL_RX  2

unsigned short AS_UHFR_InpLen;                  // Length of input buffer's content
unsigned char *AS_UHFR_InpPtrR;                  // Pointer for reading from input buffer
unsigned char *AS_UHFR_InpPtrW;                 // Pointer for writing to input buffer
unsigned char AS_UHFR_InpBuffer[AS_UHFR_BUFWORD];   // Input buffer for SCI commmunication

unsigned char AS_UHFR_DataStartFlag;            //Receive a frame of data start flag bit
unsigned short AS_UHFR_DataByteLen;             // Length of data to be received for receiving a frame

unsigned char AS_UHFR_DataFrameFlag;            //Data flag bit after receiving one frame
unsigned short AS_UHFR_DataFramLen;             // Data length of received frame data
unsigned char AS_UHFR_RxBufUart[AS_UHFR_BUFWORD_PROTOCOL];   //Data receive buffer
unsigned short AS_UHFR_RevLen;                  //Actual data length received

//Initialize receive cache
void AS_UHFR_ClearRxBuf(void)
{
  AS_UHFR_InpLen = 0;                          // Set number of chars in the transmit buffer to 0
  AS_UHFR_InpPtrR = AS_UHFR_InpPtrW = AS_UHFR_InpBuffer;    // Set pointers on the first item in the transmit buffer
}

//Initialize data cache
void AS_UHFR_Init(void)
{
  AS_UHFR_ClearRxBuf();
}

//Return number of chars in receive buffer
unsigned short AS_UHFR_GetCharsInRxBuf(void)
{
  return AS_UHFR_InpLen;                                // Return number of chars in receive buffer
}
//Get single byte from receive cache
void AS_UHFR_RecvChar(unsigned char *Chr)
{
  if (AS_UHFR_InpLen > 0)
  {
    AS_UHFR_InpLen--;                                 // Decrease number of received chars
    *Chr = *(AS_UHFR_InpPtrR++);                    // Received char
    if (AS_UHFR_InpPtrR >= AS_UHFR_InpBuffer + AS_UHFR_BUFWORD)     // Is the pointer out of the receive buffer?
      AS_UHFR_InpPtrR = AS_UHFR_InpBuffer;                // Set pointer to the first item into the receive buffer
  }
}

//Get multiple bytes from receive cache
void AS_UHFR_RecvBlock(unsigned char *Ptr, unsigned short Size, unsigned short *Rcv)
{
  unsigned short count;                           // Number of received chars
  if (!Size)                            // Is size not greater than 0
    return ;                          // If yes then OK
  for (count = 0; count < Size; count++)
  {
    AS_UHFR_RecvChar(Ptr++);        // Receiving given number of chars
  }
  *Rcv = count;                         // Return number of received chars
}
//Interrupt receiving data
void AS_UHFR_InterruptRx(unsigned char iData)
{
  unsigned char OnFlags = 0;                            // Temporary variable for flags//

  if (AS_UHFR_InpLen < AS_UHFR_BUFWORD)
  {
    // Is number of bytes in the receive buffer lower than size of buffer? //
    if (iData == AS_UHFR_SOI) AS_UHFR_DataStartFlag = 1;
    if (AS_UHFR_DataStartFlag)
    {
      AS_UHFR_InpLen++;                                   // Increse number of chars in the receive buffer //
      if (AS_UHFR_InpLen == AS_UHFR_LEN_INDEX)
        AS_UHFR_DataByteLen = iData;
      //If the frame end character is received
      if (AS_UHFR_InpLen == AS_UHFR_LEN_BASE + AS_UHFR_DataByteLen)
      {
        //One frame data length
        AS_UHFR_DataFramLen =  AS_UHFR_GetCharsInRxBuf();
        //The data length of a frame is not less than the length to be received
        if (AS_UHFR_DataFramLen == AS_UHFR_DataByteLen + AS_UHFR_LEN_BASE)
        {
          AS_UHFR_DataFrameFlag = 1;
          AS_UHFR_DataStartFlag = 0;
        }
      }
      //The total data length is greater than the length to be received. Restart receiving
      *(AS_UHFR_InpPtrW++) = iData;                       // Save received char to the receive buffer
      if (AS_UHFR_InpPtrW >= AS_UHFR_InpBuffer + AS_UHFR_BUFWORD)         // Is the pointer out of the receive buffer
        AS_UHFR_InpPtrW = AS_UHFR_InpBuffer;                    // Set pointer on the first item into the receive buffer
      if ((!AS_UHFR_DataFrameFlag) && (AS_UHFR_InpLen >= AS_UHFR_DataByteLen + AS_UHFR_LEN_BASE))
      {
        AS_UHFR_DataStartFlag = 0;
        OnFlags = AS_UHFR_ON_FULL_RX;
      }
      if (AS_UHFR_InpLen >= AS_UHFR_BUFWORD)
        OnFlags = AS_UHFR_ON_FULL_RX;
    }
  }
  if (OnFlags & AS_UHFR_ON_FULL_RX)
    AS_UHFR_ClearRxBuf();                 // If yes then invoke user event
}

