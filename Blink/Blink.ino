// test Spare pin: 5,17,16,4


// 22 tx--- SEND DATA UART
// 23 RX----Receive data

const int s1 = 4;  // Buzzer
const int s2 = 5; 
const int s3 = 16; 
const int s4 = 17; 

//const int FET = 27;  // Temp1

// the setup function runs once when you press reset or power the board
void setup() 
{
  // initialize digital pin LED_BUILTIN as an output.
  pinMode(s1, OUTPUT); pinMode(s2, OUTPUT); pinMode(s3, OUTPUT); pinMode(s4, OUTPUT);
  Serial.begin(9600);
}

// the loop function runs over and over again forever
void loop() 
{
  digitalWrite(s1, HIGH);   digitalWrite(s2, HIGH);  digitalWrite(s3, HIGH);  digitalWrite(s4, HIGH); // turn the LED on (HIGH is the voltage level)
  Serial.println("fet HIGH");
  delay(2000); 
                       // wait for a second
  digitalWrite(s1, LOW);    digitalWrite(s2, LOW);    digitalWrite(s3, LOW);    digitalWrite(s4, LOW);   // turn the LED off by making the voltage LOW
  Serial.println("Fet LOW");
  delay(2000);                      // wait for a second
}
