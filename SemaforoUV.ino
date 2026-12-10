#include <ESP8266WiFi.h>
#include "Adafruit_MQTT.h"
#include "Adafruit_MQTT_Client.h"

/************************* CONFIGURACIÓN WIFI *********************************/
//#define WLAN_SSID       "INGENIOM -2.4G"
//#define WLAN_PASS       "sagravnomis"
#define WLAN_SSID       "Movil_Cristian"
#define WLAN_PASS       "Veneno76&&"

/************************* CONFIGURACIÓN ADAFRUIT IO **************************/
#define AIO_SERVER      "io.adafruit.com"
#define AIO_SERVERPORT  1883                   
#define AIO_USERNAME    "fremencl"
#define AIO_KEY         "aio_mkhI98bJFXMj9PVcJ5yKxYyIj9Gi"

/************************* ASIGNACIÓN DE PINES ********************************/
const int pinVerde    = D1; // Bajo (<= 5)
const int pinAmarillo = D2; // Medio (6 a 8)
const int pinRojo     = D6; // Alto / Extremo (9 o más)

// Objetos de conexión
WiFiClient client;
Adafruit_MQTT_Client mqtt(&client, AIO_SERVER, AIO_SERVERPORT, AIO_USERNAME, AIO_KEY);

// 1. Suscripción normal para recibir cambios en tiempo real
Adafruit_MQTT_Subscribe uv_feed = Adafruit_MQTT_Subscribe(&mqtt, AIO_USERNAME "/feeds/indice-uv");

// 2. Publicador especial para SOLICITAR el último dato guardado (/get)
Adafruit_MQTT_Publish uv_get = Adafruit_MQTT_Publish(&mqtt, AIO_USERNAME "/feeds/indice-uv/get");

void setup() {
  Serial.begin(115200);
  delay(10);
  
  pinMode(pinVerde, OUTPUT);
  pinMode(pinAmarillo, OUTPUT);
  pinMode(pinRojo, OUTPUT);
  
  apagarTodo(); // Empezar con LEDs apagados

  // Conexión WiFi
  Serial.println();
  Serial.print("Conectando a "); Serial.println(WLAN_SSID);
  WiFi.begin(WLAN_SSID, WLAN_PASS);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); Serial.print(".");
  }
  Serial.println("\n¡WiFi conectado!");

  // Configurar la suscripción
  mqtt.subscribe(&uv_feed);

  // --- Lógica de arranque inmediato ---
  MQTT_connect(); // Nos aseguramos de estar conectados a MQTT
  
  Serial.println("Solicitando último valor guardado a Adafruit IO...");
  // Al publicar un caracter nulo o vacío en /get, Adafruit nos responderá 
  // enviando el último valor del feed a nuestra suscripción uv_feed.
  uv_get.publish("\0"); 
}

void loop() {
  // Asegurar que la conexión MQTT se mantenga viva
  MQTT_connect();

  Adafruit_MQTT_Subscribe *subscription;
  // Escuchar mensajes (espera hasta 5 segundos por uno)
  while ((subscription = mqtt.readSubscription(5000))) {
    if (subscription == &uv_feed) {
      Serial.print(F("Dato recibido: "));
      char *valorRecibido = (char *)uv_feed.lastread;
      Serial.println(valorRecibido);
      
      // Convertir el texto a número decimal
      float valorUV = atof(valorRecibido);
      actualizarSemaforo(valorUV);
    }
  }

  // Ping al servidor para no perder la conexión
  if(! mqtt.ping()) {
    mqtt.disconnect();
  }
}

void actualizarSemaforo(float valor) {
  apagarTodo();
  
  Serial.print("Actualizando LEDs para UV: "); Serial.println(valor);

  if (valor <= 5) {
    digitalWrite(pinVerde, HIGH);
    Serial.println("Estado: BAJO (Verde)");
  } 
  else if (valor <= 8) {
    digitalWrite(pinAmarillo, HIGH);
    Serial.println("Estado: MEDIO (Amarillo)");
  } 
  else {
    digitalWrite(pinRojo, HIGH);
    Serial.println("Estado: ALTO/EXTREMO (Rojo)");
  }
}

void apagarTodo() {
  digitalWrite(pinVerde, LOW);
  digitalWrite(pinAmarillo, LOW);
  digitalWrite(pinRojo, LOW);
}

void MQTT_connect() {
  int8_t ret;
  if (mqtt.connected()) return;

  Serial.print("Conectando a Adafruit MQTT... ");
  uint8_t retries = 3;
  while ((ret = mqtt.connect()) != 0) { 
    Serial.println(mqtt.connectErrorString(ret));
    Serial.println("Reintentando en 5 segundos...");
    mqtt.disconnect();
    delay(5000);
    retries--;
    if (retries == 0) {
      Serial.println("Error fatal: No se pudo conectar al broker.");
      while (1); // Bloqueo de seguridad
    }
  }
  Serial.println("¡Conectado con éxito!");
}
