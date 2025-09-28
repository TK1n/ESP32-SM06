#include "uhf_reader.h"
#include "uhf_reader_as.h"
#include "string.h"

/******************************************************************************
                                移植须知:
  1:MCU必须在while中直接调用uhf_reader.c内的uhf_reader_service()函数
  2:程序正常初始化完成后,建议不进行关串口中断,如必须关中断,关中断时间必须短,关中断会引起串口数据包丢失
  3:请勿在中断/定时器中断内调用上报函数
  Transplant instructions:
  1: MCU must directly call the UHF reader service() function in UHF reader. C in while
  2: After the normal initialization of the program is completed, it is recommended not to interrupt the serial port. If the interrupt must be turned off, the interrupt time must be short, and the interrupt in the process of turning off will cause the loss of the serial port data package
  3: Do not call escalation function within interrupt / timer interrupt
******************************************************************************/

/******************************************************************************
                              第一步:初始化
  1:在需要使用到uhf_reader相关文件的文件中include "uhf_reader.h"
  2:在MCU初始化中调用uhf_reader.c文件中的uhf_reader_init()函数
  3:将MCU串口多字节发送函数填入uhf_reader.c文件中uhf_reader_send_output函数内,并删除#error
  4:在MCU串口接收函数中调用uhf_reader.c文件内的uhf_reader_receive_input函数,并将接收到的字节作为参数传入
  5:单片机进入while循环后调用uhf_reader.c文件内的uhf_reader_service()函数
  Step 1: initialization
  1: Include "UHF reader. H" in files that need to be used for UHF reader related files
  2: invokes the uhf_reader_init () function in the uhf_reader.c file in the MCU initialization.
  3: Fill the multibyte sending function of MCU serial port into the UHF reader send data function in the UHF reader. C file, and delete the error
  4: calls the uhf_reader_receive_data function in the uhf_reader.c file in the MCU serial port receive function, and receives the bytes as parameters.
  5: microcontroller enters the while loop, the uhf_reader_service () function in the uhf_reader.c file is called.
******************************************************************************/
//get protocol checksum
static unsigned char uhf_reader_checksum(unsigned char *uBuff, unsigned char uBuffLen)
{
  unsigned char i, uSum = 0;
  for (i = 0; i < uBuffLen; i++)
  {
    uSum = uSum + uBuff[i];
  }
  uSum = (~uSum) + 1;
  return uSum;
}

//get codelen
static unsigned char uhf_reader_get_codelen(unsigned char iData)
{
  return (((iData >> 3) + 1) * 2);
}

//deal response for Read Type C UII
static unsigned char deal_read_c_uii(unsigned char rtn, unsigned char *msg, unsigned char msgLen)
{
  unsigned char pcepclen = 0;
  unsigned char epclen = 0;
  unsigned char datalen = 0;

  unsigned char ant = 0;
  unsigned char rssi = 0;
  unsigned char pc[2];
  unsigned char epc[32];
  unsigned char data[32];
  switch (rtn)
  {
    case RCP_MSG_NOTI:
    case RCP_MSG_AUTO:
      //ant
      ant = *msg++;
      //pc
      memcpy(pc, msg, 2);
      msg += 2;
      //check pc+epc length
      pcepclen = uhf_reader_get_codelen(pc[0]);
      //get epc length
      epclen = pcepclen - 2;
      //get data length
      datalen = msgLen - pcepclen - 2;
      //epc
      memcpy(epc, msg, epclen);
      msg += epclen;

      //data
      if (datalen > 0)
      {
        memcpy(data, msg, datalen);
        msg += datalen;
      }
      //rssi
      rssi = *msg;

      //identify tag succeed.
      digitalWrite(LED_BUILTIN, HIGH);
      delay(200);                       // wait for a second
      digitalWrite(LED_BUILTIN, LOW);
      return 1;
    case RCP_MSG_OK:
      //have some tag,and identify tag complete.
      return 1;
    case RCP_MSG_ERR:
    default:
      //have not tag.
      return 0;
  }
}

//deal response for Read Type C Tag Data
static unsigned char deal_read_c_dt(unsigned char rtn, unsigned char *msg, unsigned char msgLen)
{
  unsigned char pcepclen = 0;
  unsigned char epclen = 0;
  unsigned char datalen = 0;

  unsigned char ant = 0;
  unsigned char pc[2];
  unsigned char epc[32];
  unsigned char data[32];

  switch (rtn)
  {
    case RCP_MSG_OK:
      //ant
      ant = *msg++;
      //pc
      memcpy(pc, msg, 2);
      msg += 2;
      //check pc+epc length
      pcepclen = uhf_reader_get_codelen(pc[0]);
      //get epc length
      epclen = pcepclen - 2;
      //get data length
      datalen = msgLen - pcepclen - 1;
      //epc
      memcpy(epc, msg, epclen);
      msg += epclen;

      //data
      if (datalen > 0)
      {
        memcpy(data, msg, datalen);
        msg += datalen;
      }
      //read tag data succeed.
      return 1;
    case RCP_MSG_ERR:
    default:
      //read tag data error,please read again.
      return 0;
  }
}

//deal response for Write Type C Tag Data
static unsigned char deal_write_c_dt(unsigned char rtn, unsigned char *msg, unsigned char msgLen)
{
  unsigned char pcepclen = 0;
  unsigned char epclen = 0;

  unsigned char ant = 0;
  unsigned char pc[2];
  unsigned char epc[32];
  switch (rtn)
  {
    case RCP_MSG_OK:
      //ant
      ant = *msg++;
      //pc
      memcpy(pc, msg, 2);
      msg += 2;
      //check pc+epc length
      pcepclen = uhf_reader_get_codelen(pc[0]);
      //get epc length
      epclen = pcepclen - 2;
      //epc
      memcpy(epc, msg, epclen);
      msg += epclen;
      //write tag succeed.
      return 1;
    case RCP_MSG_ERR:
    default:
      //write tag error,please write again.
      return 0;
  }
}

//deal response for receive data
static unsigned char uhf_reader_handle(unsigned char port, unsigned char *msg, unsigned char msgLen)
{
  unsigned char * ptr       = msg;
  unsigned char m_addrl     = 0;
  unsigned char m_addrh     = 0;
  unsigned char   m_cid1      = 0;
  unsigned char m_rtn       = 0;
  unsigned char   m_len     = 0;
  unsigned char   m_data[64];
  unsigned char   m_checksum    = 0;

  //起始位
  if (*ptr++ != UHFR_SOI_RX) return 0;
  //地址
  m_addrl = *ptr++;
  m_addrh = *ptr++;
  //命令码1
  m_cid1 = *ptr++;
  //返回码
  m_rtn = *ptr++;
  //数据长度
  m_len = *ptr++;
  //数据
  memset(m_data, 0, sizeof(m_data));
  memcpy(m_data, ptr, m_len);
  ptr += m_len;

  //校验码
  m_checksum = *ptr++;
  //校验码检测
  if (m_checksum != uhf_reader_checksum(msg, (ptr - msg) - 1))
    return 0;

  switch (m_cid1)
  {
    case RCP_MM_READ_C_UII:
      return deal_read_c_uii(m_rtn, m_data, m_len);
    case RCP_MM_READ_C_DT:
      return deal_read_c_dt(m_rtn, m_data, m_len);
    case RCP_MM_WRITE_C_DT:
      return deal_write_c_dt(m_rtn, m_data, m_len);
    default:
      return 0;
  }
}

//deal receive data
static void uhf_reader_rx_handle(void)
{
  //若接收到完整的一帧数据
  //If a complete frame of data is received
  if (AS_UHFR_DataFrameFlag)
  {
    //调用块接收函数，接收一帧数据
    //Call the block receive function to receive a frame of data
    AS_UHFR_RecvBlock(AS_UHFR_RxBufUart, AS_UHFR_DataFramLen, &AS_UHFR_RevLen);

    //对接收到的数据进行处理
    //Process received data
    uhf_reader_handle(0, AS_UHFR_RxBufUart, AS_UHFR_DataFramLen);
    AS_UHFR_DataFrameFlag = 0;
  }
}
/*****************************************************************************
  函数名称 :  uhf_reader_init
  功能描述 :  协议串口初始化函数
  输入参数 :  无
  返回参数 :  无
  使用说明 :  必须在MCU初始化代码中调用该函数
*****************************************************************************/
void uhf_reader_init(void)
{
  AS_UHFR_Init();
}

/*****************************************************************************
  函数名称 :  uhf_reader_receive_input
  功能描述 :  收数据处理
  输入参数 :  value:串口收到字节数据
  返回参数 :  无
  使用说明 :  在MCU串口接收函数中调用该函数,并将接收到的数据作为参数传入
*****************************************************************************/
void uhf_reader_receive_input(unsigned char idata)
{
  //  #error "Please call uhf_reader_receive_data (IData) in the receiving interrupt of the serial port, the serial port data is processed by MCU_SDK, the user will not deal with it separately, and delete the row after completion"
  AS_UHFR_InterruptRx(idata);
}


static uart_pf_type uhf_reader_send_output_cb = _NULL_;
void register_uhf_reader_send_output_cb(uart_pf_type cb)
{
  uhf_reader_send_output_cb = cb;
}
/*****************************************************************************
  函数名称 :  uhf_reader_send_output
  功能描述 :  发数据处理
  输入参数 :  value:串口收到字节数据
  返回参数 :  无
  使用说明 :  请将MCU串口发送函数填入该函数内,并将接收到的数据作为参数传入串口发送函数
*****************************************************************************/
static void uhf_reader_send_output(unsigned char *msg, unsigned char msgLen)
{
  //  #error "Please fill in MCU serial port sending function and delete this line"
  if (uhf_reader_send_output_cb != _NULL_)(uhf_reader_send_output_cb)(msg, msgLen);
  /*
    //Example1:
    extern void uart0_sendstring(unsigned char *msg,unsigned char msgLen);
    uart0_sendstring(msg,msgLen);                                 //Serial port sending function

    //Example2:
    extern void Uart_PutChar(unsigned char value);
    unsigned char count;                              // Number of received chars
    if(!msgLen)                                       // Is msgLen not greater than 0
      return ;                                        // If yes then OK
    for(count = 0; count < msgLen; count++)
    {
      Uart_PutChar(msg++);                            //Serial port sending function
    }
  */
}

/*****************************************************************************
  函数名称 :  uhf_reader_service
  功能描述 :  串口处理服务
  输入参数 :  无
  返回参数 :  无
  使用说明 :  在MCU主函数while循环中调用该函数
*****************************************************************************/
void uhf_reader_service(void)
{
  uhf_reader_rx_handle();
}
/*****************************************************************************
  函数名称 :  uhf_reader_write_string
  功能描述 :  向uhf_reader串口发送一帧数据
  输入参数 :  cmd_code:命令类型
      msg_type:动作方式
      payload:数据内容
            len:数据长度
  返回参数 :  无
*****************************************************************************/
static void uhf_reader_write_string(const unsigned char cmd_code, const unsigned char msg_type, const unsigned char *payload, const unsigned short payload_size)
{
  static unsigned char AS_UHFR_TxBufUart[136];
  static unsigned short localAddress[2] = {0xff, 0xff};

  unsigned char   *ptr = AS_UHFR_TxBufUart;
  unsigned char   *input = AS_UHFR_TxBufUart;
  unsigned short  msgLen = 0;

  //发送数据帧头
  *ptr++ = UHFR_SOI_TX;
  //板编号地址
  *ptr++ = localAddress[1];
  *ptr++ = localAddress[0];
  //CID1
  *ptr++ = cmd_code;
  //CID2
  *ptr++ = msg_type;
  //数据长度
  *ptr++ = payload_size;
  if (payload_size > 0) {
    memcpy(ptr, payload, payload_size);
    ptr += payload_size;
  }

  //校验和,调用系统的生成校验和函数
  *ptr = uhf_reader_checksum(input, (unsigned char)(ptr - input));
  ptr++;
  msgLen = ptr - input;

  uhf_reader_send_output(AS_UHFR_TxBufUart, msgLen);
}

/*****************************************************************************
  函数名称 :  uhf_reader_identify_tag
  功能描述 :  Read Type C UII
  输入参数 :  无
  返回参数 :  无
*****************************************************************************/
void uhf_reader_identify_tag(void)
{
  uhf_reader_write_string(RCP_MM_READ_C_UII, RCP_MSG_CMD, NULL, 0);
}

/*****************************************************************************
  函数名称 :  uhf_reader_read_data
  功能描述 :  Read Type C Tag Data
  输入参数 :  ap (4-byte): Access Password if target memory bank was password protected. Otherwise, set AP filed to 0x00000000
      mem (1-byte): Target memory bank; RFU (0x00), EPC (0x01), TID (0x02), User (0x03)
      start (1-byte): Starting Address word pointer (Word)
      len (1-byte): Data Length (Word Count)
  返回参数 :  无
*****************************************************************************/
void uhf_reader_read_data(unsigned char *ap, unsigned char mem, unsigned char start, unsigned char len)
{
  unsigned char param[7];
  param[0] = *ap++;
  param[1] = *ap++;
  param[2] = *ap++;
  param[3] = *ap;
  param[4] = mem;
  param[5] = start;
  param[6] = len;
  uhf_reader_write_string(RCP_MM_READ_C_DT, RCP_MSG_CMD, param, 7);
}

/*****************************************************************************
  函数名称 :  uhf_reader_write_data
  功能描述 :  Write Type C Tag Data
  输入参数 :  ap (4-byte): Access Password if target memory bank was password protected. Otherwise, set AP filed to 0x00000000
      mem (1-byte): Target memory bank; RFU (0x00), EPC (0x01), TID (0x02), User (0x03)
      start (1-byte): Starting Address word pointer (Word)
      len (1-byte): Data Length (Word Count)
      iDat (variable): Data to write
  返回参数 :  无
*****************************************************************************/
void uhf_reader_write_data(unsigned char *ap, unsigned char mem, unsigned char start, unsigned char len, unsigned char *iDat)
{
  unsigned char i;
  unsigned char param[7 + len];
  param[0] = *ap++;
  param[1] = *ap++;
  param[2] = *ap++;
  param[3] = *ap;
  param[4] = mem;
  param[5] = start;
  param[6] = len;
  for (i = 0; i < len; i++)
  {
    param[7 + i] = *iDat++;
  }
  uhf_reader_write_string(RCP_MM_READ_C_DT, RCP_MSG_CMD, param, 7 + len);
}

