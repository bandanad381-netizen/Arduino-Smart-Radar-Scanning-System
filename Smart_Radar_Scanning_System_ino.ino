#include <Servo.h>
#include <Wire.h>
#include <hd44780.h>
#include <hd44780ioClass/hd44780_I2Cexp.h>

Servo radarServo;
hd44780_I2Cexp lcd;

const int ULTRASONIC_TRIGGER_PIN = 12;
const int ULTRASONIC_ECHO_PIN    = 11;

const int SERVO_PIN = 2;

const int RED_LED_PIN   = 5;
const int GREEN_LED_PIN = 4;
const int BUZZER_PIN    = 8;

const int MIN_SCAN_ANGLE = 0;
const int MAX_SCAN_ANGLE = 180;

const int SERVO_STEP_DEGREES = 1;
const unsigned long SERVO_UPDATE_INTERVAL_MS = 15;

const int MAX_DETECTION_DISTANCE_CM = 20;

const int REQUIRED_DETECTION_READINGS = 3;
const int REQUIRED_CLEAR_READINGS     = 3;

int currentServoAngle = MIN_SCAN_ANGLE;

int servoScanDirection = 1;

int detectionReadingCount = 0;
int clearReadingCount = 0;

bool objectDetected = false;
unsigned long previousServoUpdateTime = 0;
 
void updateServoPosition();
int measureObjectDistance();
void updateDetectionStatus(int measuredDistance);
void updateAlertIndicators();
void displayRadarStatus(int measuredDistance);


void setup()
{
    pinMode(ULTRASONIC_TRIGGER_PIN, OUTPUT);
    pinMode(ULTRASONIC_ECHO_PIN, INPUT);

    pinMode(RED_LED_PIN, OUTPUT);
    pinMode(GREEN_LED_PIN, OUTPUT);
    pinMode(BUZZER_PIN, OUTPUT);

    digitalWrite(ULTRASONIC_TRIGGER_PIN, LOW);

    radarServo.attach(SERVO_PIN);
    radarServo.write(currentServoAngle);
    lcd.begin(16, 2);
    lcd.backlight();

    
    lcd.clear();
    lcd.setCursor(1, 0);
    lcd.print("Smart Radar");
    lcd.setCursor(1, 1);
    lcd.print("Initializing");

    delay(1500);

    lcd.clear();
}


void loop()
{
    updateServoPosition();

   
   int measuredDistance = measureObjectDistance();
   updateDetectionStatus(measuredDistance);
  
   updateAlertIndicators();

    displayRadarStatus(measuredDistance);
}


void updateServoPosition()
{
    if (millis() - previousServoUpdateTime < SERVO_UPDATE_INTERVAL_MS)
    {
        return;
    }

    previousServoUpdateTime = millis();

    radarServo.write(currentServoAngle);

    currentServoAngle += SERVO_STEP_DEGREES * servoScanDirection;

    if (currentServoAngle >= MAX_SCAN_ANGLE)
    {
        currentServoAngle = MAX_SCAN_ANGLE;
        servoScanDirection = -1;
    }
    else if (currentServoAngle <= MIN_SCAN_ANGLE)
    {
        currentServoAngle = MIN_SCAN_ANGLE;
        servoScanDirection = 1;
    }
}


int measureObjectDistance()
{
    digitalWrite(ULTRASONIC_TRIGGER_PIN, LOW);
    delayMicroseconds(2);

    digitalWrite(ULTRASONIC_TRIGGER_PIN, HIGH);
    delayMicroseconds(10);

    digitalWrite(ULTRASONIC_TRIGGER_PIN, LOW);
    unsigned long echoDuration = pulseIn(
        ULTRASONIC_ECHO_PIN,
        HIGH,
        30000
    );

    if (echoDuration == 0)
    {
        return -1;
    }
    int distanceCM = echoDuration * 0.0343 / 2.0;

    if (distanceCM <= 0 || distanceCM > 400)
    {
        return -1;
    }

    return distanceCM;
}


void updateDetectionStatus(int measuredDistance)
{
    
    bool currentReadingDetected =
        (measuredDistance > 0 &&
         measuredDistance <= MAX_DETECTION_DISTANCE_CM);

    if (currentReadingDetected)
    {
        detectionReadingCount++;
        clearReadingCount = 0;

        if (detectionReadingCount >= REQUIRED_DETECTION_READINGS)
        {
            objectDetected = true;
                detectionReadingCount = REQUIRED_DETECTION_READINGS;
        }
    }
    else
    {
        clearReadingCount++;
        detectionReadingCount = 0;

        if (clearReadingCount >= REQUIRED_CLEAR_READINGS)
        {
            objectDetected = false;
            clearReadingCount = REQUIRED_CLEAR_READINGS;
        }
    }
}


void updateAlertIndicators()
{
    if (objectDetected)
    {
        digitalWrite(GREEN_LED_PIN, LOW);
        digitalWrite(RED_LED_PIN, HIGH);
        digitalWrite(BUZZER_PIN, HIGH);
    }
    else
    {
        digitalWrite(GREEN_LED_PIN, HIGH);
        digitalWrite(RED_LED_PIN, LOW);
        digitalWrite(BUZZER_PIN, LOW);
    }
}


void displayRadarStatus(int measuredDistance)
{
    if (!objectDetected)
    {
        
        lcd.setCursor(0, 0);
        lcd.print("Area Is Empty   ");

        
        lcd.setCursor(0, 1);
        lcd.print("Angle : ");

    
        if (currentServoAngle < 100)
        {
            lcd.print(" ");
        }

        if (currentServoAngle < 10)
        {
            lcd.print(" ");
        }

        lcd.print(currentServoAngle);
        lcd.print((char)223);
        lcd.print("    ");
    }
    else
    {
        lcd.setCursor(0, 0);
        lcd.print("OBJECT DETECTED!");

        lcd.setCursor(0, 1);
        lcd.print("Dist  : ");

        if (measuredDistance < 100)
        {
            lcd.print(" ");
        }

        if (measuredDistance < 10)
        {
            lcd.print(" ");
        }

        lcd.print(measuredDistance);
        lcd.print(" cm  ");
    }
}
