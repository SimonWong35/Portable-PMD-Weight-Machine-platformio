HX711Manager scale(2, 3); // DOUT=2, SCK=3

void setup() 
{
    scale.begin(420.5); // Provide your known calibration scale here
}

void loop() 
{
    float weight = scale.getWeight(5);
    Serial.print("Current Weight: ");
    Serial.println(weight);
    delay(500);
}


