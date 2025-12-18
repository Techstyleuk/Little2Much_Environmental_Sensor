// Little too Much Environmental Sensor

#include <memory>
#include "sensesp.h"
#include "sensesp/sensors/analog_input.h"
#include "sensesp/sensors/digital_input.h"
#include "sensesp/sensors/sensor.h"
#include "sensesp/signalk/signalk_output.h"
#include "sensesp/system/lambda_consumer.h"
#include "sensesp_app_builder.h"
#include <Adafruit_BME280.h>
#include <Wire.h>
#include <Arduino.h>
#include "sensesp/transforms/linear.h"
#include <ActisenseReader.h>
#include <N2kMessages.h>
#include <NMEA2000_esp32.h>
#include <N2kMsg.h>
#include <ReactESP.h>
#include <Wire.h>
//#include <esp_int_wdt.h>
//#include <esp_task_wdt.h>

#define CAN_RX_PIN GPIO_NUM_17
#define CAN_TX_PIN GPIO_NUM_16

using namespace sensesp;
//using namespace reactesp::EventLoop

// BME280

    Adafruit_BME280 bme280;

  float read_temp_callback() { return (bme280.readTemperature() + 273.15);}
  float read_pressure_callback() { return (bme280.readPressure());}
  float read_humidity_callback() { return (bme280.readHumidity());}

double BME280Temp = N2kDoubleNA;
double BME280RH = N2kDoubleNA;
double BME280BP = N2kDoubleNA;

Stream *read_stream = &Serial;
Stream *forward_stream = &Serial;

tActisenseReader actisense_reader;

tNMEA2000 *nmea2000;

void ToggleLed() {
  static bool led_state = false;
  digitalWrite(LED_BUILTIN, led_state);
  led_state = !led_state;
}

int num_n2k_messages = 0;
void HandleStreamN2kMsg(const tN2kMsg &message) {
  //N2kMsg.Print(&Serial);
  num_n2k_messages++;
  ToggleLed();
}

int num_actisense_messages = 0;
void HandleStreamActisenseMsg(const tN2kMsg &message) {
  //N2kMsg.Print(&Serial);
  num_actisense_messages++;
  ToggleLed();
  nmea2000->SendMsg(message);
}

// setup the time interval.
tN2kSyncScheduler EnvScheduler(false,1500,10000);

// *****************************************************************************
// Call back for NMEA2000 open. This will be called, when library starts bus communication.
// See NMEA2000.SetOnOpen(OnN2kOpen); on setup()
void OnN2kOpen() {
  // Start schedulers now.
  EnvScheduler.UpdateNextTime();
}

String can_state;

void SendN2kEnvironmental() {
//This will setup the calculations for PGN130311 which combines Temp/Humidity/Pressure into one PGN
  tN2kMsg N2kMsg;

  //double BME280Temp = read_temp_callback();
  //double BME280RH = read_humidity_callback();
  //double BME280BP = read_pressure_callback();

  if ( EnvScheduler.IsTime() ) {
    EnvScheduler.UpdateNextTime();
    SetN2kEnvironmentalParameters(N2kMsg,0,N2kts_OutsideTemperature,BME280Temp,N2khs_OutsideHumidity,BME280RH,BME280BP);
    nmea2000->SendMsg(N2kMsg);
    }

}

// The setup function performs one-time application initialization.
void setup() {
  SetupLogging(ESP_LOG_DEBUG);

  Wire.begin(21,22);                // join i2c bus (address optional for master)

  // Construct the global SensESPApp() object
  SensESPAppBuilder builder;
  sensesp_app = (&builder)
                    // Set a custom hostname for the app.
                    ->set_hostname("L2M Environmental Sensor")
                    // Optionally, hard-code the WiFi and Signal K server
                    // settings. This is normally not needed.
                    //->set_wifi_client("My WiFi SSID", "my_wifi_password")
                    //->set_wifi_access_point("My AP SSID", "my_ap_password")
                    //->set_sk_server("192.168.10.3", 80)
                    ->get_app();

/// BME280 SENSOR CODE - Temp/Humidity/Pressure Sensor ////

  // 0x77 is the default address. Some chips use 0x76, which is shown here.
  // If you need to use the TwoWire library instead of the Wire library, there
  // is a different constructor: see bmp280.h

  bme280.begin();
  // Create a RepeatSensor with float output that reads the temperature
  // using the function defined above.
  auto* bme280_temp =
      new RepeatSensor<float>(10000, read_temp_callback);

  auto* bme280_pressure =
      new RepeatSensor<float>(10000, read_pressure_callback);

  auto* bme280_humidity =
      new RepeatSensor<float>(10000, read_humidity_callback);

  // Send the temperature to the Signal K server as a Float
  bme280_temp->connect_to(new SKOutputFloat("environment.inside.engineBay.temperature"));

  bme280_pressure->connect_to(new SKOutputFloat("environment.inside.engineBay.pressure"));

  bme280_humidity->connect_to(new SKOutputFloat("environment.inside.engineBay.relativeHumidity"));
// instantiate the NMEA2000 object
  nmea2000 = new tNMEA2000_esp32(CAN_TX_PIN, CAN_RX_PIN);

  // input the NMEA 2000 messages

  // Reserve enough buffer for sending all messages. This does not work on small
  // memory devices like Uno or Mega
  nmea2000->SetN2kCANSendFrameBufSize(250);
  nmea2000->SetN2kCANReceiveFrameBufSize(250);

  // Set Product information
  nmea2000->SetProductInformation(
      "20250930",  // Manufacturer's Model serial code (max 32 chars)
      100,         // Manufacturer's product code
      "L2M_Environment_Sensor",  // Manufacturer's Model ID (max 33 chars)
      "0.1.0.0 (2025-09-30)",  // Manufacturer's Software version code (max 40
                               // chars)
      "0.1.0.0 (2025-09-30)"   // Manufacturer's Model version (max 24 chars)
  );
  // Set device information
  nmea2000->SetDeviceInformation(
      1,    // Unique number. Use e.g. Serial number.
      130,  // Device function=Analog to NMEA 2000 Gateway. See codes on
            // http://www.nmea.org/Assets/20120726%20nmea%202000%20class%20&%20function%20codes%20v%202.00.pdf
      25,   // Device class=Inter/Intranetwork Device. See codes on
           // http://www.nmea.org/Assets/20120726%20nmea%202000%20class%20&%20function%20codes%20v%202.00.pdf
      122  // Just choosen free from code list on
            // http://www.nmea.org/Assets/20121020%20nmea%202000%20registration%20list.pdf
  );

  nmea2000->SetForwardStream(forward_stream);
  nmea2000->SetMode(tNMEA2000::N2km_ListenAndNode);
  nmea2000->SetForwardType(tNMEA2000::fwdt_Text); // Show bus data in clear
  // text
  nmea2000->SetForwardOwnMessages(false);  // do not echo own messages.
  nmea2000->SetMsgHandler(HandleStreamN2kMsg);
  nmea2000->SetOnOpen(OnN2kOpen);
  nmea2000->Open();

  actisense_reader.SetReadStream(read_stream);
  actisense_reader.SetDefaultSource(75);
  actisense_reader.SetMsgHandler(HandleStreamActisenseMsg);

  // No need to parse the messages at every single loop iteration; 1 ms will do
  //event_loop()->onRepeat(1, []() { nmea2000->ParseMessages(); });

    bme280_temp->connect_to(
      new LambdaConsumer<float>([](float temperature) {
        BME280Temp = temperature;
        SendN2kEnvironmental();
      }));
    bme280_humidity->connect_to(
      new LambdaConsumer<float>([](float humidity) {
        BME280RH = humidity;
        SendN2kEnvironmental();
      }));
    bme280_pressure->connect_to(
      new LambdaConsumer<float>([](float pressure) {
        BME280BP = pressure;
        SendN2kEnvironmental();
      }));
  // Start networking, SK server connections and other SensESP internals
  sensesp_app->start();
}
void loop() { event_loop()->tick(); }
