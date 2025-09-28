#include "uhf_reader.h"

void setup() {
  // put your setup code here, to run once:
  serial_init();
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);
  delay(1000);                       // wait for a second
  digitalWrite(LED_BUILTIN, LOW);
}

void loop() {
  // put your main code here, to run repeatedly:
  serial_run();
}

static void serial_write(unsigned char *msg, unsigned char msgLen) {
  unsigned char count;                              // Number of received chars
  if (!msgLen)                                      // Is msgLen not greater than 0
    return ;                                        // If yes then OK
  for (count = 0; count < msgLen; count++) {
    Serial.write(msg[count]);                            //Serial port sending function
  }
}

void serial_read(void) {
  while (Serial.available() > 0) {
    int inChar = Serial.read();
    //Serial.print(inChar,HEX);
    uhf_reader_receive_input(inChar);
  }
}

void serial_init(void) {
  Serial.begin(57600);
  uhf_reader_init();
  register_uhf_reader_send_output_cb(&serial_write);
}

void serial_run(void) {
  serial_read();
  uhf_reader_service();
}

