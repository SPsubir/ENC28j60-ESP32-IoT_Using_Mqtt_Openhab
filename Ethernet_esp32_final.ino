#include <EthernetENC.h>
#include <SPI.h>
#include "Adafruit_MQTT.h"
#include "Adafruit_MQTT_Client.h"

#define SERVER      "192.168.0.105" // The hostname of the server where the MQTT broker is installed
#define SERVERPORT  1883 // The port of the MQTT broker
#define USER        "subir"
#define PASS        "Lumia430"

#define Fan_pin        25
#define Light_pin      26
#define Plug_pin       27
#define Manual_pin     14
#define Indicator      2
#define RON            0
#define ROFF           1
#define ledPin         22


// Enter a MAC address and IP address for your controller beROFF.
// The IP address will be dependent on your local network:
byte mac[] = {0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED};
int fan=0,light=0,plug=0,fan_dim=0,manual=1;


// Initialize the Ethernet server library
// with the IP address and port you want to use
// (port 80 is default for HTTP):
void MQTT_Connect ();

EthernetClient client;
Adafruit_MQTT_Client mqtt(&client, SERVER, SERVERPORT, USER, PASS);

Adafruit_MQTT_Publish Light_Status = Adafruit_MQTT_Publish(&mqtt,USER "/MyRoom/Light/Status/");
Adafruit_MQTT_Publish Fan_Status = Adafruit_MQTT_Publish(&mqtt,USER "/MyRoom/Fan/Status/");
Adafruit_MQTT_Publish Fan_Dim_Status = Adafruit_MQTT_Publish(&mqtt,USER "/MyRoom/Fan/Dim/Status/");
Adafruit_MQTT_Publish Plug_Status = Adafruit_MQTT_Publish(&mqtt,USER "/MyRoom/Plug/Status/");
Adafruit_MQTT_Publish Manual_Status = Adafruit_MQTT_Publish(&mqtt,USER "/MyRoom/Manual/Status/");

Adafruit_MQTT_Subscribe Light = Adafruit_MQTT_Subscribe(&mqtt,USER "/MyRoom/Light/");
Adafruit_MQTT_Subscribe Fan = Adafruit_MQTT_Subscribe(&mqtt,USER "/MyRoom/Fan/");
Adafruit_MQTT_Subscribe Fan_Dim = Adafruit_MQTT_Subscribe(&mqtt,USER "/MyRoom/Fan/Dim/");
Adafruit_MQTT_Subscribe Plug = Adafruit_MQTT_Subscribe(&mqtt,USER "/MyRoom/Plug/");
Adafruit_MQTT_Subscribe Manual = Adafruit_MQTT_Subscribe(&mqtt,USER "/MyRoom/Manual/");

void setup() {
  
  pinMode(Fan_pin,OUTPUT);
  pinMode(Light_pin,OUTPUT);
  pinMode(Plug_pin,OUTPUT);
  pinMode(Manual_pin,OUTPUT);
  pinMode(Indicator,OUTPUT);
  digitalWrite(Indicator,HIGH);
  ledcSetup(0, 5000, 8);
  
  // attach the channel to the GPIO to be controlled
  ledcAttachPin(ledPin, 0);
  Ethernet.init(5);  // ESP32 with Adafruit Featherwing Ethernet

  // Open serial communications and wait for port to open:
  Serial.begin(115200);
 
  // start the Ethernet connection and the server:
  Ethernet.begin(mac);

  // Check for Ethernet hardware present
  if (Ethernet.hardwareStatus() == EthernetNoHardware) {
    Serial.println("Ethernet shield was not found.  Sorry, can't run without hardware. :(");
    while (true) {
      digitalWrite(Indicator,HIGH);
      delay(500); // do nothing, no point running without Ethernet hardware
      digitalWrite(Indicator,LOW);
    }
  }
  if (Ethernet.linkStatus() == LinkOFF) {
    Serial.println("Ethernet cable is not connected.");
  }

  Serial.print("localIP: ");
  Serial.println(Ethernet.localIP());
  Serial.print("subnetMask: ");
  Serial.println(Ethernet.subnetMask());
  Serial.print("gatewayIP: ");
  Serial.println(Ethernet.gatewayIP());
  Serial.print("dnsServerIP: ");
  Serial.println(Ethernet.dnsServerIP());

  digitalWrite(Indicator,LOW);
  
  mqtt.subscribe(&Light);
  mqtt.subscribe(&Fan);
  mqtt.subscribe(&Fan_Dim);
  mqtt.subscribe(&Plug);
  mqtt.subscribe(&Manual);

  digitalWrite(Fan_pin,ROFF);
  digitalWrite(Light_pin,ROFF);
  digitalWrite(Plug_pin,ROFF);
  digitalWrite(Manual_pin,ROFF);
  MQTT_Connect();

  
  Light_Status.publish(light);
  Fan_Status.publish(fan);
  Fan_Dim_Status.publish(fan_dim);
  Plug_Status.publish(plug);
  Manual_Status.publish(manual);
  
}

  

void loop() {
  MQTT_Connect();
  Adafruit_MQTT_Subscribe *subscription;
  while ((subscription = mqtt.readSubscription(5000))) {
    digitalWrite(Indicator,HIGH);
    if(subscription == &Fan_Dim){
      Serial.print("Fan_Dim_Got: ");
      fan_dim=atoi((char*)Fan_Dim.lastread);
      if(fan_dim>255) fan_dim=255;
      else if (fan_dim<0) fan_dim=0;
      Serial.println(fan_dim);
      ledcWrite(0, fan_dim);
      Fan_Dim_Status.publish(fan_dim);
    } else if(subscription == &Fan){
      Serial.print("Fan Got: ");
      Serial.println(fan=atoi((char*)Fan.lastread));
      switch (fan) {
        case 1:
        digitalWrite(Fan_pin,RON);
        break;
        case 0:
        digitalWrite(Fan_pin,ROFF);
        break;
      }
      Fan_Status.publish(fan);
    } else if(subscription == &Light) {
      Serial.print("Light Got: ");
      Serial.println(light=atoi((char*)Light.lastread));
      switch (light) {
        case 1:
        digitalWrite(Light_pin,RON);
        break;
        case 0:
        digitalWrite(Light_pin,ROFF);
        break;
      }
      Light_Status.publish(light);
    } else if(subscription == &Plug) {
      Serial.print("Plug Got: ");
      Serial.println(plug=atoi((char*)Plug.lastread));;
      switch (plug) {
        case 1:
        digitalWrite(Plug_pin,RON);
        break;
        case 0:
        digitalWrite(Plug_pin,ROFF);
        break;
      }
      Plug_Status.publish(plug);
    } else if(subscription == &Manual) {
      Serial.print("Manual Got: ");
      Serial.println(manual=atoi((char*)Manual.lastread));;
      switch (manual) {
        case 1:
        digitalWrite(Manual_pin,ROFF);
        light=0,fan=0,fan_dim=0,plug=0;
        Light_Status.publish(light);
        Fan_Status.publish(fan);
        Fan_Dim_Status.publish(fan_dim);
        Plug_Status.publish(plug);
        digitalWrite(Fan_pin,ROFF);
        digitalWrite(Light_pin,ROFF);
        digitalWrite(Plug_pin,ROFF);
        break;
        case 0:
        light=0,fan=0,fan_dim=0,plug=0;
        Light_Status.publish(light);
        Fan_Status.publish(fan);
        Fan_Dim_Status.publish(fan_dim);
        Plug_Status.publish(plug);
        digitalWrite(Fan_pin,ROFF);
        digitalWrite(Light_pin,ROFF);
        digitalWrite(Plug_pin,ROFF);
        digitalWrite(Manual_pin,RON);
        break;
      }
      
      Manual_Status.publish(manual);
    }
    digitalWrite(Indicator,LOW);
  }
}

void MQTT_Connect () {
  int8_t ret;
  if (mqtt.connected()) {
    return;
  }
 
  while ((ret = mqtt.connect()) != 0) { // connect will return 0 for connected
    Serial.println(mqtt.connectErrorString(ret));
      Serial.println(F("Retrying MQTT connection in 5 seconds..."));
    mqtt.disconnect();
    digitalWrite(Indicator,HIGH);
    delay(5000);  // wait 5 seconds
    digitalWrite(Indicator,LOW);
    ret--;
      // basically die and wait for WDT to reset me
  }
    Serial.println(F("MQTT Connected!"));
}
