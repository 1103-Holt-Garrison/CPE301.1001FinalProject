//Garrison Holt
//libary
#include <LiquidCrystal.h>
#include <Servo.h>

#include <RTClib.h>

//UART
 #define RDA 0x80
 #define TBE 0x20  
 volatile unsigned char *myUCSR0A = (unsigned char *)0x00C0;
 volatile unsigned char *myUCSR0B = (unsigned char *)0x00C1;
 volatile unsigned char *myUCSR0C = (unsigned char *)0x00C2;
 volatile unsigned int  *myUBRR0  = (unsigned int *) 0x00C4;
 volatile unsigned char *myUDR0   = (unsigned char *)0x00C6;
//buttons
 volatile unsigned char* ddrb = (unsigned char*) 0x24;
 volatile unsigned char* portb = (unsigned char*) 0x25;
 volatile unsigned char* pinb = (unsigned char*) 0x23;

//LEDs
 volatile unsigned char* ddrg = (unsigned char*) 0x33;
 volatile unsigned char* portg = (unsigned char*) 0x34;
 volatile unsigned char* ping = (unsigned char*) 0x32;
 volatile unsigned char* ddrh = (unsigned char*) 0x101;
 volatile unsigned char* porth = (unsigned char*) 0x102;
 volatile unsigned char* ddre = (unsigned char*) 0x2D;
 volatile unsigned char* porte = (unsigned char*) 0x2E;
//interrupts
 volatile unsigned char* pcicr =(unsigned char*) 0x68;
 volatile unsigned char* pcmsk0 = (unsigned char*) 0x6B;
 volatile unsigned char* pcifr = (unsigned char*) 0x3B;
//waterSensor
 volatile unsigned char* my_ADMUX = (unsigned char*) 0x7C;
 volatile unsigned char* my_ADCSRB = (unsigned char*) 0x7B;
 volatile unsigned char* my_ADCSRA = (unsigned char*) 0x7A;
 volatile unsigned int* my_ADC_DATA = (unsigned int*) 0x78;
//LCD
 const int RS = 23, EN = 25, D4 = 33, D5 = 31, D6 = 29, D7 = 27;
 int right=0,up=0;
 int dir1=0,dir2=0;
 LiquidCrystal lcd(RS, EN, D4, D5, D6, D7);
//servo
 Servo servo;
 bool servoActive = false;
 unsigned long previousServoMillis = 0;
 const unsigned long servoInterval = 5000;
//gobal varriables
 volatile int stage = 0;
 int laststage = 5;
 int level;
 int duration;
 int inches;

unsigned long previousMillis = 0;
unsigned long previousWMillis = 0;
unsigned long previousMicros = 0;
//intervals( needs clean up)
const long interval1 = 200;
const long interval2 = 1000;

volatile bool petin = true;
volatile bool ONpressed = false;
//RTC
RTC_DS1307 rtc;
unsigned long previousRTCMillis = 0;
const unsigned long RTCinterval = 1000;


void setup() {
  // put your setup code here, to run once:

  // initialize the serial port on USART0:
  U0init(9600);
  //clear LCD
  lcd.begin(16,2);
  lcd.clear();
  updateDisplay(0, 0, 0);
  //initialize servo
  servo.attach(39);
  servo.write(90);
  //initialize RTC
  if(!rtc.begin()){
    U0printString("Couldn't find RTC");
    U0putchar('\n');
    while(1);
  }
  if(!rtc.isrunning()){
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
  //set buttons to input
  *ddrb &= 0x7F;
  *ddrb &= 0xBF;
  *ddrb &= 0XDF;
  *ddrb &= 0xEF;
  //set up input and output for ECHO
  *ddrb |= 0x01; //trig - out
  *ddrb &= 0xFB; //echo - in
  //i don't remember what this is for maybe RFID
  cli();
  *pcmsk0 = 0x40;
  *pcifr = 0x01;
  *pcicr |= 0x01;
  sei();

  //set LEDs to output
  *ddrh |= 0X10;
  *ddrh |= 0X08;
  *ddre |= 0X08;
  *ddrg |= 0X20;

  //turn all leds off
  *porth &= 0xEF;
  *porth &= 0xF7;
  *porte &= 0xf7;
  *portg &= 0xDF;

 adc_init();
}

void loop() {
  // put your main code here, to run repeatedly:

 unsigned long currentMillis = millis();
 unsigned long currentMicros = micros();
 
 if(ONpressed == true){
  ONpressed = false;
  displayTime();
  U0printString(" ON Button Pressed");
  U0putchar('\n'); 
 }

 if(stage != laststage){
  displayTime();
  switch(stage){
    case 0:
      U0printString(" OFF Stage Entered");
      break;
    case 1:
      U0printString(" IDLE Stage Entered");
      break;
    case 2:
      U0printString(" RAIN Stage Entered");
      break;
    case 3:
      U0printString(" ACTION Stage Entered");
      break;
  } 
  U0putchar('\n');
  }

 laststage = stage;
 //stages 
 //stage 0 = off
  if(stage == 0){
    *porth |= 0x10;
    *porth &= 0xF7;
    *porte &= 0xF7;
    *portg &= 0xDF;
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("OFF");
    while(stage == 0);
  }
  //stage 1 = idle
  if(stage == 1){
    *porth &= 0xEF;
    *porth |= 0x08;
    *porte &= 0xF7;
    *portg &= 0xDF;
    //read water level
    if(currentMillis - previousWMillis >= interval1){
      previousWMillis = currentMillis;
      level = adc_read(0);}
    //read Distance
    *portb &= 0xFE;
    if(micros() - previousMicros >= 2){
      previousMicros = currentMicros;
      *portb |= 0x01;
      if(micros() - previousMicros >= 10){
        *portb &= 0xFE;}
    }
    duration = pulseIn(51, HIGH);
    inches = microsecondsToInches(duration);
    
    //change stage based on measurements
    if(duration > 0 && inches <= 5){
      stage = 3;
      displayTime();
      U0printString(" Distance Threshold Reached");
      U0putchar('\n');
    }
    if(level > 50){
      stage = 2;
      displayTime();
      U0printString(" Water Level Threshold Reached");
      U0putchar('\n');
    }
  }
  //stage 2 = rain
  if(stage == 2){
    *porth &= 0xEF;
    *porth &= 0xF7;
    *porte |= 0x08;
    *portg &= 0xDF;
    }

  //stage 3 = action
  if(stage == 3){
    currentMillis = millis();
    *porth &= 0xEF;
    *porth &= 0xF7;
    *porte &= 0xF7;
    *portg |= 0x20;
    // Open the door once
    if(servoActive == false){
      if(petin == true){
        servo.write(0);
      }
      else{
        servo.write(180);
      }
      displayTime();
      U0printString(" Door Open");
      U0putchar('\n');
      petin = !petin;
      previousServoMillis = currentMillis;
      servoActive = true;
    }
    // Wait five seconds before closing
    if(currentMillis - previousServoMillis >= servoInterval){
      servo.write(90);
      displayTime();
      U0printString(" Door Close");
      U0putchar('\n');
      servoActive = false;
      stage = 1;
    }
  }
  //button presses
  //off
  if((*pinb & 0x80) != 0){
    stage = 0;
    displayTime();
    U0printString(" OFF Button Pressed");
    U0putchar('\n');
  }
//override
 if((*pinb & 0x20) != 0){
    if(stage == 2){
      stage= 3;
      level = 0;
    }
    displayTime();
    U0printString(" OVERRIDE Button Pressed");
    U0putchar('\n');
  }
  //reset
  if((*pinb & 0x10) !=0){
    stage = 1;
    level = 0;
    inches = 10;
    displayTime();
    U0printString(" RESET Button Pressed");
    U0putchar('\n');
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("RESET");
    
  }
  if(currentMillis - previousMillis > 1500){
    previousMillis = currentMillis;
    updateDisplay(stage, level, inches);
  }
}

ISR(PCINT0_vect){
  if((*pinb & 0x40) != 0 ){
    if(stage == 0){
      stage = 1;
      ONpressed = true;
    }
  }
}

void U0init(unsigned long U0baud){
  unsigned long FCPU = 16000000;
  unsigned int tbaud;
  tbaud = (FCPU / 16 / U0baud - 1);
  *myUCSR0A = 0x20;
  *myUCSR0B = 0x18;
  *myUCSR0C = 0x06;
  *myUBRR0  = tbaud;
}
unsigned char U0kbhit() {
  return(*myUCSR0A & RDA);
}
unsigned char U0getchar() {
  return *myUDR0;
}
void U0putchar(unsigned char U0pdata) {
  while(!(*myUCSR0A & TBE));
  *myUDR0 = U0pdata;
}
void U0printString(const char* msg){
  for(int i = 0; msg[i] != '\0'; i++){
    U0putchar(msg[i]);
  }
}

void U0printNumber(unsigned char num){
    U0putchar((num / 10) + '0');
    U0putchar((num % 10) + '0');
}
void displayTime(){
    DateTime now = rtc.now();
    U0printNumber(now.hour());
    U0putchar(':');
    U0printNumber(now.minute());
    U0putchar(':');
    U0printNumber(now.second());
}


void adc_init(){
  // setup the A register 
 // set bit 7 to 1 to enable the ADC
*my_ADCSRA |= 0b10000000;
 // clear bit 5 to 0 to disable the ADC trigger mode
*my_ADCSRA &= 0b11011111;
 // clear bit 3 to 0 to disable the ADC interrupt 
*my_ADCSRA &= 0b11110111;
 // clear bit 0-2 to 0 to set prescaler selection to slow reading
*my_ADCSRA |=0b00000111;
  // setup the B register
// clear bit 3 to 0 to reset the channel and gain bits
*my_ADCSRB &= 0b11110111;
 // clear bit 2-0 to 0 to set free running mode
*my_ADCSRB &= 0b11111000;
  // setup the MUX Register
 // clear bit 7 to 0 for AVCC analog reference
*my_ADMUX &= 0b01111111;
// set bit 6 to 1 for AVCC analog reference
*my_ADMUX |=0b01000000;
  // clear bit 5 to 0 for right adjust result
*my_ADMUX &= 0b11011111;
 // clear bit 4-0 to 0 to reset the channel and gain bits
*my_ADMUX &= 0b11100000;
}
unsigned int adc_read(unsigned char adc_channel_num){
  // clear the channel selection bits (MUX 4:0)
*my_ADMUX &= 0b11100000;
  // clear the channel selection bits (MUX 5) hint: it's not in the ADMUX register
*my_ADCSRB &= 0b11110111;
  // set the channel selection bits for channel 0
*my_ADMUX |= (adc_channel_num & 0b00011111);
  // set bit 6 of ADCSRA to 1 to start a conversion
*my_ADCSRA |= 0b01000000;
  // wait for the conversion to complete
  while((*my_ADCSRA & 0x40) != 0);
  // return the result in the ADC data register and format the data based on right justification (check the lecture slide)
  unsigned int val = (*my_ADC_DATA & 0x03ff);
  return val;
}

long microsecondsToInches(long microseconds){
  return microseconds/74/2;
}

void updateDisplay(int stage, int level, int inches){
  if(stage == 0){
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("OFF");
  }
  if(stage == 1){
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("water:");
    lcd.print(level);
    lcd.setCursor(8,0);
    lcd.print("dis:");
    lcd.print(inches);
    lcd.setCursor(0,1);
    lcd.print("IDLE");
  }
  if(stage == 2){
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("water threshold");
    lcd.setCursor(0, 1);
    lcd.print("passed");
  }
  if(stage == 3){
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("door open");
  }
}