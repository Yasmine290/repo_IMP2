/*  Lynxmotion 4WD Rover driving
Using Botboarduino and Sabertooth dual motor drive
*/

#include <Servo.h>

//Variable definition
  int Yaxis = A1;
  int Xaxis = A2;
  int Yval;
  int Xval;
  
  Servo FWD;        // Create servo objects
  Servo Turn;  
  
   int bootSong[] =            // Notes of the BootSong in order
  { 294,349,587 };
  const int noteCount = 3;
  int noteLengts[] = 
  { 125,125,500 };
  
void setup() 
{
  FWD.attach(8);      // Attaches servo objects to output pins
  Turn.attach(9);

  
//♫BootSong♫
  for (int thisNote = 0; thisNote < noteCount; thisNote++)
  {
    int noteLengt = noteLengts[thisNote];
    tone(5, bootSong[thisNote],noteLengt);
    int pause = noteLengt;
    delay(pause);
    noTone(5);
  }
}

void loop() 
{
    FWD.write(93); //Don't move

   Turn.write(92); //Don't move
}
