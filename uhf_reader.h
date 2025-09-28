#ifndef __UHF_READER_H__
#define __UHF_READER_H__
#include "Arduino.h"

#define UHFR_SOI_TX                           0x7C
#define UHFR_SOI_RX                           0xCC

////////////////////////// RCP Message Type
#define RCP_MSG_CMD                           0x00 // Command Type
#define RCP_MSG_NOTI                          0x02 // Notification Type
#define RCP_MSG_AUTO                          0x05 // Cap Type

#define RCP_MSG_SET                           0x31 // Set Type
#define RCP_MSG_GET                           0x32 // Get Type

#define RCP_MSG_OK                            0x00 // Get Type
#define RCP_MSG_ERR                           0x01 // Get Type

//CID1
#define RCP_MM_READ_C_UII                       0x20 // Read Type C UII
#define RCP_MM_READ_C_DT                        0x21 // Read Type C Tag Data
#define RCP_MM_WRITE_C_DT                           0x22

#define RCP_MM_LOCK_C                         0x26 // Lock Type C Tag
#define RCP_MM_KILL_RECOM_C                       0x28 // Kill/Recom Type C Tag
#define RCP_MM_SECRET_C_DT                        0x2A // 

#define RCP_MM_GET_ACCESS_EPC_MATCH                   0x2C
#define RCP_MM_SET_ACCESS_EPC_MATCH                   0x2D

#define RCP_MM_GET_TX_PWR                         0x50
#define RCP_MM_SET_TX_PWR                         0x51
#define RCP_MM_GET_REGION                       0x52 // Get Region
#define RCP_MM_SET_REGION                       0x53 // Set Resion
#define RCP_MM_GET_CH                         0x54 // Set Frequency Channel
#define RCP_MM_SET_CH                         0x55 // Set Frequency Channel
#define RCP_MM_GET_HOPPING_TBL                      0x56
#define RCP_MM_SET_HOPPING_TBL                      0x57
#define RCP_MM_GET_MODULATION                     0x58
#define RCP_MM_SET_MODULATION                     0x59
#define RCP_MM_GET_FH_LBT                         0x5A
#define RCP_MM_SET_FH_LBT                         0x5B

#define RCP_MM_PARA                           0x81
#define RCP_MM_INFO                           0x82
#define RCP_MM_ANT                            0x83
#define RCP_MM_EPT                            0x84
#define RCP_MM_ADDR                           0x85
#define RCP_MM_UART                           0x86
#define RCP_MM_OUTCARD                          0x87

#define RCP_MM_RESET                          0xD0 // Reset Reader
#define RCP_MM_UPDATE_REGISTRY                      0xD2
#define RCP_MM_ERASE_REGISTRY                     0xD3
#define RCP_GET_GPIO                          0xD6
#define RCP_SET_GPIO                          0xD7

// RSP NACK Param
#define FAIL_INVALID_PARM                       0x0E
#define FAIL_CHECKSUM                         0x1F

#ifndef _NULL_
#define _NULL_  ((void*)0)
#endif
typedef void (*uart_pf_type)(unsigned char * dat, unsigned char len);
extern void register_uhf_reader_send_output_cb(uart_pf_type cb);

void uhf_reader_init(void);
void uhf_reader_receive_input(unsigned char idata);
void uhf_reader_service(void);

void uhf_reader_identify_tag(void);
void uhf_reader_read_data(unsigned char *ap, unsigned char mem, unsigned char start, unsigned char len);
void uhf_reader_write_data(unsigned char *ap, unsigned char mem, unsigned char start, unsigned char len, unsigned char *iDat);
#endif /* end __UHF_READER_H__ */

