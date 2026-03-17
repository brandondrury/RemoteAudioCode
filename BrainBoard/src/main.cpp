// Uses ATmega4808  (Thunder Magnum dev board)
#include <Arduino.h>
#include <Wire.h>
#include <SoftwareSerial.h>

#define RELAY_PORCH PIN_PD0 // PD0
#define RELAY_HOUSE PIN_PD1 // PD1

#define PORCH_POT_ACTIVATE PIN_PA4 // CE1
#define HOUSE_POT_ACTIVATE PIN_PA5 // CE2

#define SERIAL_MAIN_OUT_PIN PIN_PD4
#define SERIAL_MAIN_IN_PIN PIN_PD6

#define MONITOR_SPEED 115200
#define DIGITAL_POT_ADDRESS 0x28  // I2C

// software serial #1: TX = digital PIN_PD4, RX = digital pin PIN_PD6
SoftwareSerial portOne(SERIAL_MAIN_IN_PIN, SERIAL_MAIN_OUT_PIN); 

void showNewData();
void recvBytesWithStartEndMarkers();
void requestEvent();
void UpdatePotI2C(int, byte);
void GetPotInfo();
void UpdateConfigI2C(int, byte);



const byte numBytes = 32;
byte receivedBytes[numBytes];
byte numReceived = 0;
int relayon = 0;
int incomingFlag = 0;
int HouseRelay;
byte House_Scaled_ADC;
int PorchRelay;
byte Porch_Scaled_ADC;
int ReadValues[2];

boolean newData = false;



void setup()
{

  pinMode(SERIAL_MAIN_OUT_PIN, OUTPUT);

  portOne.begin(MONITOR_SPEED);
  portOne.println("Startup Test");

  // Setup relay control pins.
  pinMode(RELAY_PORCH, OUTPUT);
  pinMode(RELAY_HOUSE, OUTPUT);

  // Setup CE pins on I2C pots
  pinMode(PORCH_POT_ACTIVATE, OUTPUT);
  pinMode(HOUSE_POT_ACTIVATE, OUTPUT);

  Serial1.begin(MONITOR_SPEED); // PC0 is tx.   PC1 is rx.  // Talks to Panel

  Wire.begin();


  // Wait for serial connection.
  while (!Serial1) ;


  Serial1.print("Starting");
  portOne.print("Starting");

  byte configure_byte = 0b10000011; // we want 0b10000111 probably
  UpdateConfigI2C(HOUSE_POT_ACTIVATE, configure_byte);
  UpdateConfigI2C(PORCH_POT_ACTIVATE, configure_byte);
  GetPotInfo();


}



void loop()
{

  byte TransmittedByte;

  if (Serial1.available() > 0)
  {
    // read the incoming byte:
    byte incomingByte = Serial1.read();

    portOne.print(incomingByte);
    portOne.println(" is incomingByte");

    if (incomingFlag == 1)
    {
      // Set House Relay On/Off
      HouseRelay = incomingByte >> 7;
      digitalWrite(RELAY_HOUSE, HouseRelay);

      portOne.println(HouseRelay);
      portOne.print("  is HouseRelay");

      // See DS1881Z-050+ Datasheet.  Only 6 bits are needed for audio output contorl.
      House_Scaled_ADC = incomingByte >> 1 & 0b00111111; 
      UpdatePotI2C(HOUSE_POT_ACTIVATE, House_Scaled_ADC);

      incomingByte = 0b00101010;  // clear this variable so porch doesn't grab the house value
      incomingFlag = 2;
    }



    if (incomingFlag == 2  && incomingByte != 0b00101010)
    {

      // Set Porch Relay on/off
      PorchRelay = incomingByte >> 7;  
      digitalWrite(RELAY_PORCH, PorchRelay);

      portOne.print(PorchRelay);
      portOne.println("  is PorchRelay");

      // See DS1881Z-050+ Datasheet.  Only 6 bits are needed for audio output contorl.
      Porch_Scaled_ADC = incomingByte >> 1 & 0b00111111;  

      UpdatePotI2C(PORCH_POT_ACTIVATE, Porch_Scaled_ADC);

      incomingFlag = 0;

      GetPotInfo(); // print digital pot info to serial
    }


    if (incomingByte == 0x3C) // starting bit from serial.
    {
      portOne.println(".......starting marker found");
      incomingFlag = 1;
    }

    if (incomingByte == 0x3E) // closing bit from serial
    {
       portOne.println(".........ending marker found");
    }
  }

  // Reset the red/white pot commandbytes so they can be set in the next iteration
  byte Pot1RedCommandByte = 0b00000000;
  byte Pot1WhiteComandByte = 0b00000000;
}


void GetPotInfo()
{

  digitalWrite(HOUSE_POT_ACTIVATE, LOW);

  Wire.requestFrom(DIGITAL_POT_ADDRESS, 3);

  portOne.println("");
  portOne.println(Wire.available());
  portOne.println("");

  byte redpotvalue = Wire.read();
  byte whitepotvalue = Wire.read();
  byte configvalue = Wire.read();

  portOne.println("----------------------");

  // HIGH turns chip off
  digitalWrite(HOUSE_POT_ACTIVATE, HIGH);
}


void UpdateConfigI2C(int pot_to_update, byte config_value)
{

  digitalWrite(pot_to_update, LOW); /// low turns chip on
  Wire.beginTransmission(DIGITAL_POT_ADDRESS);

  portOne.println("Config valuee");
  portOne.println(config_value);

  Wire.write(config_value); // programs red
 
  int result = Wire.endTransmission(false);

  if (result == 0)
  {
    Serial1.println("I2C communication worked");
    portOne.println("I2C communication worked");
  }
  else
  {
    Serial1.println("********I2C communication failed");
    portOne.println("********I2C communication failed");
  }

  portOne.println("----------------------");

  digitalWrite(pot_to_update, HIGH); /// high turns chip on
}

void UpdatePotI2C(int pot_to_update, byte pot_value)
{

  digitalWrite(pot_to_update, LOW); /// low turns chip on
  Wire.beginTransmission(DIGITAL_POT_ADDRESS);

  Wire.write(0b00000000 | pot_value); // programs red
  Wire.write(0b01000000 | pot_value); // programs white

  int result = Wire.endTransmission(false);

  if (result == 0)
  {
    Serial1.println("I2C communication worked");
    portOne.println("I2C communication worked");
  }
  else
  {
    Serial1.println("********I2C communication failed");
    portOne.println("********I2C communication failed");
  }

  portOne.println("----------------------");

  digitalWrite(pot_to_update, HIGH); /// high turns chip on
}
