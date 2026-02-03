
// TEST ADC 5V KIT OK CHO 36 VA 39

//34 chua nôi
//only test 35 va 32
const int potPin = 35;

// variable for storing the potentiometer value
int potValue = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);
}

void loop() {
  // Reading potentiometer value
  potValue = analogRead(potPin);
  Serial.println(potValue);
  delay(500);
}