// Uses ATmega4808  (Thunder Magnum dev board)
#include <Arduino.h>
#include <CircularBuffer.hpp>

CircularBuffer<int, 50> buffer_House;
CircularBuffer<int, 50> buffer_Porch;

#define HOUSELEDPIN PIN_PF5
#define PORCHLEDPIN PIN_PD6
#define HOUSE_SWITCH PIN_PF1
#define PORCH_SWITCH PIN_PF0
#define PORCH_LEVEL_ADC PIN_PD1
#define HOUSE_LEVEL_ADC PIN_PD0
#define LED_DELAY 50

int sensorValue;
int newsensorValue;
int readHouseSwitch, readPorchSwitch;
int houseLEDflag = 0;
int porchLEDflag = 0;
int PorchRelaySerial = 0;
int HouseRelaySerial = 0;
int ADC_ScaledValue = 0;
int House_Scaled_ADC = 0;
int Porch_Scaled_ADC = 0;
int SendNewMessageFlag = 0;

// const byte max_scaled_value = 31;
byte Porch_Scaled_ADC_previous = 0;
byte House_Scaled_ADC_previous = 0;
byte startMarker = 0x3C; // 60  DEC
byte endMarker = 0x3E;   // 62 DEC
unsigned long _time = 0;
int House_AVG_Int = 0;
byte House_AVG_Int_previous = 0;
int Porch_AVG_Int_previous = 0;
int Porch_AVG_Int = 0;

#define MONITOR_SPEED 115200

void HouseLEDUpdate();
void PorchLEDUpdate();
void AttachAllInterrupts();
void DetachAllInterrupts();
float LowPassFilter(float input);

void setup()
{
  // put your setup code here, to run once:
  pinMode(HOUSELEDPIN, OUTPUT);
  pinMode(PORCHLEDPIN, OUTPUT);

  pinMode(HOUSE_SWITCH, INPUT);
  pinMode(PORCH_SWITCH, INPUT);

  // Setup serial with 2nd ucontroller
  Serial1.begin(MONITOR_SPEED); // PA0 is tx and PA1 is rx
  // delay(1500);

  // Setup serial with computer
  Serial.begin(MONITOR_SPEED); // PC0 is tx.   PC1 is rx.
  Serial.print("..........");

  // Setup initial conditions for LED lights
  readHouseSwitch = digitalRead(HOUSE_SWITCH);
  digitalWrite(HOUSELEDPIN, readHouseSwitch);

  readPorchSwitch = digitalRead(PORCH_SWITCH);
  digitalWrite(PORCHLEDPIN, readPorchSwitch);

  Serial.print("Startup");

  AttachAllInterrupts();

  houseLEDflag = 1; // Update on startup.
  Serial.print("..........");

  _time = millis();
}

void loop()
{
  int House_SerialByteOut;
  int Porch_SerialByteOut;
  unsigned long PreviousTime;
  unsigned long CurrentTime = millis();


  if (houseLEDflag == 1)
  {
    Serial.println("houseLEDflag = 1");

    delay(LED_DELAY);
    readHouseSwitch = digitalRead(HOUSE_SWITCH);
    Serial.print(readHouseSwitch);
    Serial.println("  is readHouseSwitch");

    // turn LED on/off
    digitalWrite(HOUSELEDPIN, readHouseSwitch);
    houseLEDflag = 0;
    HouseRelaySerial = readHouseSwitch; // HouseRelaySerial is used to generate the serial message.

    Serial.print(HouseRelaySerial);
    Serial.println("  is HouseRelaySerial");

    AttachAllInterrupts();

    SendNewMessageFlag = 1; //  There was a change and it needs to be sent to Brain
  }

  if (porchLEDflag == 1)
  {
    Serial.println("porchLEDflag = 1");
    delay(LED_DELAY);
    readPorchSwitch = digitalRead(PORCH_SWITCH);
    digitalWrite(PORCHLEDPIN, readPorchSwitch);
    porchLEDflag = 0;
    PorchRelaySerial = readPorchSwitch; // PorchRelaySerial is used to generate the serial message.

    AttachAllInterrupts();

    SendNewMessageFlag = 1; //  There was a change and it needs to be sent to Brain
  }


  House_Scaled_ADC = (analogRead(HOUSE_LEVEL_ADC) >> 5);
  Porch_Scaled_ADC = (analogRead(PORCH_LEVEL_ADC) >> 5);

  buffer_House.push(House_Scaled_ADC);  // Add new 
  buffer_Porch.push(Porch_Scaled_ADC);  //

  if (millis() - _time >= 100)
  {
    _time = millis();
    float House_avg = 0.0;

    // the following ensures using the right type for the index variable
    using index_t = decltype(buffer_House)::index_t;
    for (index_t i = 0; i < buffer_House.size(); i++)
    {
      House_avg += buffer_House[i] / (float)buffer_House.size();
    }

    House_AVG_Int = int(House_avg);

    if (House_AVG_Int != House_AVG_Int_previous)
    {
      // If the value didn't change, I didn't need to send this.  I can check for this later when I want to put this thing to sleep.
      SendNewMessageFlag = 1;
      House_AVG_Int_previous = House_AVG_Int;
    }

    float Porch_avg = 0.0;

    // the following ensures using the right type for the index variable
    using index_t = decltype(buffer_Porch)::index_t;
    for (index_t i = 0; i < buffer_Porch.size(); i++)
    {
      Porch_avg += buffer_Porch[i] / (float)buffer_Porch.size();
    }

    Porch_AVG_Int = int(Porch_avg);


    if (Porch_AVG_Int != Porch_AVG_Int_previous)
    {
      // If the value didn't change, I didn't need to send this.  I can check for this later when I want to put this thing to sleep.
      SendNewMessageFlag = 1;
      Porch_AVG_Int_previous = Porch_AVG_Int;
    }
  }


  // Send serial message to brain board.
  if (SendNewMessageFlag == 1)
  {

    // Construct messages to be sent
    // Tells brain board which relays to turn on and the ADC value ( scaled down to 5 bits )

    House_SerialByteOut = HouseRelaySerial << 7 | House_AVG_Int;
    Porch_SerialByteOut = PorchRelaySerial << 7 | Porch_Scaled_ADC;

    // Send data to Brain Board.
    Serial1.write(startMarker);
    Serial1.write(House_SerialByteOut);
    Serial1.write(Porch_SerialByteOut);
    Serial1.write(endMarker);
    Serial1.write("");

    // Debug
    Serial.print("");
    Serial.print(House_SerialByteOut, BIN);
    Serial.println(" is House_SerialByteOut");

    SendNewMessageFlag = 0; 
  }

  PreviousTime = CurrentTime;
}

// A change in the house switch causes this interrupt to trigger.
void HouseLEDUpdate()
{
  // delay(50);
  DetachAllInterrupts();
  houseLEDflag = 1;
  Serial.print("House Update");
}

// A change in the porch  pot causes this interrupt to trigger.
void PorchLEDUpdate()
{
  DetachAllInterrupts();
  porchLEDflag = 1;

  Serial.print("Porch Update");
}

void DetachAllInterrupts()
{
  detachInterrupt(HOUSE_SWITCH);
  detachInterrupt(PORCH_SWITCH);
  Serial.println("DetachAllInterrupts");
}

void AttachAllInterrupts()
{
  // delay(400);
  attachInterrupt(HOUSE_SWITCH, HouseLEDUpdate, CHANGE);
  attachInterrupt(PORCH_SWITCH, PorchLEDUpdate, CHANGE);
  Serial.println("AttachAllInterrupts");
}

