
#define BLYNK_PRINT Serial

/* Fill in information from Blynk Device Info here */
#define BLYNK_TEMPLATE_ID "TMPL3_CbTWiNY"
#define BLYNK_TEMPLATE_NAME "IOT Based Water Quality Monitoring In Network"
#define BLYNK_AUTH_TOKEN "YOUR_TOKEN"

#include <EEPROM.h> // to store last calibration value (blank, Vclear)
#include <EEPROM.h> // to store last calibration value (blank, Vclear)
#include <OneWire.h>

int sensor = 0; // variable for averaging
int n = 25; // number of samples to average
int sensorValue = 0;
float voltage = 0.00;
float turbidity = 0.00;
float Vclear = 3.3; // Output voltage to calibrate (with clear water).


#define Tds_Sensor 34
//#define Turbidity_Sensor 33

const int numReadings = 100; // Number of readings to average
int TDS_value[numReadings];   // Array to store TDS readings
int TDSIndex = 0; // Index for the current TDS reading

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <SimpleTimer.h> 

// Your WiFi credentials.
// Set password to "" for open networks.
char ssid[] = "YOUR_WIFI";
char pass[] = "YOUR_PASSWORD";
SimpleTimer timer;

void setup()
{
	// Debug console
	Serial.begin(115200);
	pinMode(Tds_Sensor, INPUT);
	//pinMode(Turbidity_Sensor, INPUT);
	EEPROM.get(0, Vclear); // recovers the last Vclear calibration value stored in ROM.
	delay(3000); // Pause for 3 seconds

	// Connect to WiFi
	WiFi.begin(ssid, pass);
	while (WiFi.status() != WL_CONNECTED) {
		delay(1000);
		Serial.println("Connecting to WiFi..");
	}
	Serial.println("Connected to WiFi");


	timer.setInterval(10000L,delay1); // Update sensor data every 10 seconds
	Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
}

void loop()
{
	float EC;

	for (int i = 0; i < numReadings; i++) {
		TDS_value[i] = (1000.0 / 4095.0) * analogRead(Tds_Sensor);
		delay(7);
	}

	int averageTDS = 0;
	for (int i = 0; i < numReadings; i++) {
		averageTDS += TDS_value[i];
	}
	averageTDS /= numReadings;

	// Sensing routine:
	for (int i = 0; i < n; i++) {
		sensor += analogRead(33); // read the input on analog pin 3 (turbidity sensor analog output)
		delay(10);
	}
	sensorValue = sensor / n; // average the n values
	voltage = sensorValue * (3.300 / 4095.000); // Convert analog (0-4095) to voltage (0 - 3.3V)

	turbidity = (20.00 * (100.00 - (voltage / Vclear) * 100.00))/1000; // as relative percentage of 2000 NTU; 0% = clear water; // Factor 20 at the front instead of 100 to limit the result to 2000

	Serial.print("Turbidity: ");
	Serial.print(turbidity, 3);
	Serial.println(" NTU");

	sensor = 0; // resets for averaging

	EC = averageTDS * (2.0 / 1000.0);

	//server.handleClient(); 

	// Update Blynk widgets
	Blynk.virtualWrite(V1, averageTDS);
	Blynk.virtualWrite(V2, EC);
	Blynk.virtualWrite(V3, turbidity);

	if (averageTDS < 300 && EC < 0.8 && turbidity <= 5) {
		Blynk.virtualWrite(V4, "Water is Safe to drink in this area");
		digitalWrite(26,HIGH);
	} else {
		Blynk.virtualWrite(V4, "Water is not Safe to drink in this area");
	}

	Blynk.run();
	timer.run();
}

void delay1()
{
	// Your code here
	Serial.println("Hello, Blynk!");
	delay(1000); // Delay for 1 second
}
