/* Ventalator Controlled by PID - Talles Santos 5/10/25
*  Using ESP32 Devkit V4 (Arduino board name: "ESP32 Dev Module")
*  Drew Federspiel - Valve Testing
*/

#include <SPI.h>
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <PID_v1.h>

// Define SPI pins
#define SCK  18   // SPI Clock
#define MISO 19   // SPI MISO
#define MOSI 23   // SPI MOSI
#define TANK_PRESSURE_CS  5    // Chip Select for Sensor 1 (0-100 PSI)
#define LUNG_PRESSURE_CS  4    // Chip Select for Sensor 2 (0-100 mbar differential)

// Define Valve Pins
#define OXYGEN_VALVE 32 //GPIO Oxygen valve
#define AIR_VALVE 33    //GPIO Air Valve
#define LUNG_INHALE_VALVE 26 //PWM (GPIO) Valve for air into lungs
#define LUNG_EXHALE_VALVE 25 //PWM (GPIO) Valve for air out of lungs

float tankPressure = 0;
float lungPressure = 0;

// Target air tank Pressure
float TankPSISet = 15;

unsigned long startTime, currTime;
double target=0, prevTarget=0;


//Define Variables we'll be connecting to
double inhaleSetpoint, inhaleInput, inhaleOutput; // desired pressure, measured pressure, PWM val 0-255
double exhaleOutput;

double timeProfile[] = { // in milliseconds
  0,250,500,750,1000,1250,1500,1750,2000,2250,2500,2750,3000,
  3250,3500,3750,4000,4250,4500,4750,5000,5250,5500,5750,6000,
  6250,6500,6750,7000,7250,7500,7750,8000,8250,8500,8750,9000
};
double pressureProfile[] = {
  6,6,6,6,6,6,6,6,6,6,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,6,6,6,6,6,6,6
};

double elapsed=0.0;

const int profileCount = sizeof(timeProfile) / sizeof(timeProfile[0]);

int profileTime = timeProfile[profileCount-1];

double profile[profileCount][2] = {0};

//Specify the links and initial tuning parameters
double iKp=0.5, iKi=0.0, iKd=0.0;

PID inhalePID(&inhaleInput, &inhaleOutput, &inhaleSetpoint, iKp, iKi, iKd, DIRECT);  //direct for inhale, otherwise valve won't open for inhalation

SPIClass spi(SPI);
SemaphoreHandle_t spiMutex;

void getPressure();
double getTargetPressure(double time);

const float pressureThreshold = 40.0; // in cmH2O (adjust to your needs)


// to take the mean of the last 10 pressure values
#define BUFFER_SIZE 10
double pressureBuffer[BUFFER_SIZE] = {0};  // Initialize with zeros
int bufferIndex = 0;
bool bufferFilled = false;



void setup()
{
  //Set up Serial Monitor
  Serial.begin(115200);

  //Wait for Serial Monitor to be set up
  while (!Serial)
  {
    delay(100);
  }

  // Initialize SPI
  spi.begin(SCK, MISO, MOSI);

  // Configure Chip Select pins
  pinMode(TANK_PRESSURE_CS, OUTPUT);
  pinMode(LUNG_PRESSURE_CS, OUTPUT);
  digitalWrite(TANK_PRESSURE_CS, HIGH);
  digitalWrite(LUNG_PRESSURE_CS, HIGH);

  // Configure GPIO for valves
  pinMode(OXYGEN_VALVE, OUTPUT);
  pinMode(AIR_VALVE, OUTPUT);
  pinMode(LUNG_INHALE_VALVE, OUTPUT);
  pinMode(LUNG_EXHALE_VALVE, OUTPUT);

  spiMutex = xSemaphoreCreateMutex();

  xTaskCreate(readPressures, "Pressures", 2048, NULL, 1, NULL);
  xTaskCreate(controlTank, "Tank", 2048, NULL, 1, NULL);
  xTaskCreate(PIDBreath, "PID_Breath", 2048, NULL, 1, NULL);


  //set up pid
  inhalePID.SetMode(AUTOMATIC);
  
  //set limits on inhale output, might not be necessary
  // default is (0, 255)
  inhalePID.SetOutputLimits(-255, 255);
  
  // calculate profile
  getProfile();

  startTime = millis();

}

void loop()
{
  vTaskDelete(NULL);
}

// Interpolates the target temperature from the profile
double getTargetPressure(double time) {
  for (int i = 1; i < profileCount; i++) {
    double t0 = profile[i - 1][0], t1 = profile[i][0];
    double y0 = profile[i - 1][1], y1 = profile[i][1];
    if (time <= t1) {
      double slope = ((y1 - y0) / (t1 - t0));
      return y0 + slope * (time - t0);
    }
  }
  return profile[profileCount - 1][1];
}

void getProfile()
{
  for (int i = 0; i < profileCount; i++)
  {
    profile[i][0] = timeProfile[i];
    profile[i][1] = pressureProfile[i];

  }
}

// Reads raw data of pressure sensors given the CS pin
uint16_t readRawPressure(uint8_t csPin)
{
    if (xSemaphoreTake(spiMutex, pdMS_TO_TICKS(100)) == pdTRUE)
    {
      digitalWrite(csPin, LOW); //Select Pin
      delayMicroseconds(10);  // small delay for stability

      spi.beginTransaction(SPISettings(800000, MSBFIRST, SPI_MODE0));

      uint8_t highByte = spi.transfer(0x00);
      uint8_t lowByte = spi.transfer(0x00);

      spi.endTransaction();

      digitalWrite(csPin, HIGH); // deselect pin
      xSemaphoreGive(spiMutex);

      return (highByte << 8) | lowByte;
    }
  return 0;
}

// Obtain both Tank pressure -> 100PGSA3 and Lung pressure -> 100MDSA3
void readPressures(void *pvParameters)
{
  while (1)
  {
    //equations from Honeywell datasheet
    tankPressure = (readRawPressure(TANK_PRESSURE_CS) / 16383.0) * 100.0;//PSI conversion for 0-100 sensor
    double lungPressure_raw = ((readRawPressure(LUNG_PRESSURE_CS) / 16383.0) * 202.0) - 101.0;// cmH2O conversion for -101 to 101 sensor
   

    lungPressure = readFilteredPressure(lungPressure_raw);     // Smoothed pressure input


    // Delay for stability
    vTaskDelay(10 / portTICK_PERIOD_MS);

    // debugging output
    Serial.print("(");
    Serial.print(millis());
    Serial.print(",");
    Serial.print(target);
    Serial.print(",");
    Serial.print(lungPressure);
    Serial.print(",");
    Serial.print(lungPressure_raw);
    Serial.print(",");
    Serial.print(inhaleOutput);
    Serial.print(",");
    Serial.print(exhaleOutput);
    Serial.print(",");
    Serial.print(tankPressure);
    Serial.println(")");
  }
}

// Ensures Tank Pressure is at Max PSI (set above)
// NOTE: This assumes only air in both tank input valves
//       another function will need to be created to control oxygen
void controlTank(void *pvParameter)
{
  while (1)
  {
    if (tankPressure < TankPSISet)
      digitalWrite(AIR_VALVE, HIGH);
    else
      digitalWrite(AIR_VALVE, LOW);
    vTaskDelay(500 / portTICK_PERIOD_MS);
  }
}


// Create a function that maps your control signal so that PWM only spans the responsive range of the valve
double applyValvePWM(double pwm_raw , int pwmMin, int pwmMax) {
  double pwm = pwmMin + (double)( (pwmMax - pwmMin) * pwm_raw/pwmMax ) ;
  return pwm;
}

double readFilteredPressure(double raw) {
  pressureBuffer[bufferIndex] = raw;
  bufferIndex = (bufferIndex + 1) % BUFFER_SIZE;

  if (bufferIndex == 0) bufferFilled = true;

  double sum = 0;
  int count = bufferFilled ? BUFFER_SIZE : bufferIndex;

  for (int i = 0; i < count; i++) {
    sum += pressureBuffer[i];
  }

  return sum / count;
}



// Breathing function
// NOTE: This state machine goes in a set order without variation
void PIDBreath(void *pvParameter)
{

  while (1)
  {
    //prevTarget = lungPressure;
    currTime = millis();
    elapsed = currTime - startTime;
   
    target = getTargetPressure(elapsed); // desired pressure

    // set inhale PID setpoint
      inhaleSetpoint = target;
      // input lung pressure PID
      inhaleInput = lungPressure;
      // computes output for valve (PWM Signal)
     // inhalePID.Compute();

     
    
    if (target == 15) {

      if (lungPressure < target) { // Add pressure

        inhaleOutput = 150;    // manually set inhale value to test valve operation
        exhaleOutput = 0 ;
        analogWrite(LUNG_EXHALE_VALVE, exhaleOutput);
        analogWrite(LUNG_INHALE_VALVE, inhaleOutput);

      } else { // maintain pressure until target drops to 6 cmH2O

        exhaleOutput = 0;    
        inhaleOutput = 0;
        analogWrite(LUNG_EXHALE_VALVE, exhaleOutput);
        analogWrite(LUNG_INHALE_VALVE, inhaleOutput );

      }
        

    } else { // release pressure

      exhaleOutput = 100;    // manually set exhale value to test valve operation
      inhaleOutput = 0;
      analogWrite(LUNG_EXHALE_VALVE, exhaleOutput);
      analogWrite(LUNG_INHALE_VALVE, inhaleOutput );
    }



    if((elapsed) > profileTime){
      // reset timeStart
      startTime = millis();
      // repeat profile
    }

    // safety
    //while (lungPressure > pressureThreshold ){
    //analogWrite(LUNG_EXHALE_VALVE, 255 );
    //analogWrite(LUNG_INHALE_VALVE, 0 );  
    //vTaskDelay(1000);
    //}

    
    //vTaskDelay(10 / portTICK_PERIOD_MS);
  }
}
