// test buzzer, temp and FET

// ok
const int FET = 33;  // Buzzer

//const int FET = 27;  // Temp1

// the setup function runs once when you press reset or power the board
void setup() 
{
  // initialize digital pin LED_BUILTIN as an output.
  pinMode(FET, OUTPUT);
  Serial.begin(9600);
}

// the loop function runs over and over again forever
void loop() 
{
  digitalWrite(FET, HIGH);  // turn the LED on (HIGH is the voltage level)
  Serial.println("fet HIGH");
  delay(200); 
                       // wait for a second
  digitalWrite(FET, LOW);   // turn the LED off by making the voltage LOW
  Serial.println("Fet LOW");
  delay(50);                      // wait for a second
}
