// Para conectarse al wifi
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

// Como no hay sensor BME280 en Wokwi, se usan DHT22 y BMP180 para simular sus mediciones.
// Se añaden las librerias
#include "DHT.h"
#include <Wire.h>
#include <Adafruit_BMP085.h>

#define DHTPIN 5 // Pin digital para el DHT22
#define DHTTYPE DHT22  // Tipo de sensor
DHT dht(DHTPIN, DHTTYPE);

Adafruit_BMP085 bmp;


//Como el ky-026 tampoco está en wokwi, este se va a representar en un interruptor
const int switchSensor = 19; //Pin digital para el interruptor, 

//Sensor MQ-2
const int pinMQ2 = 35; // Pin analógico para el sensor MQ-2

// Actuadores
const int ledR = 27; //Pin digital para el led rojo
const int ledA = 26; //Pin digital para el led amarillo
const int ledV = 25; //Pin digital para el led verde 
const int buzzer = 18; //Pin digital para el buzzer

// Datos de los sensores
struct DatosSensores {
    float temperatura;
    float humedad;
    float presion;
    int humo;
    bool llama;
};
DatosSensores datos;

// Estados para usar en las respuestas a los datos de los sensores
enum Estado {
  NORMAL,
  PRECAUCION,
  CRITICO,
  DIAGNOSTICO
};
Estado estadoActual = NORMAL; //estado por default

Estado estadoAnterior = NORMAL;


//Valores elegidos para identificar el estado
const float TEMP_PRECAUCION = 30.0;
const float TEMP_CRITICA = 35.0;

const float HUMEDAD_PRECAUCION = 40.0;
const float HUMEDAD_CRITICA = 30.0;

const int HUMO_PRECAUCION = 2500;
const int HUMO_CRITICO = 3000;



// Conexión simulada a internet
const char* ssid = "Wokwi-GUEST";
const char* password = "";

//Datos para acceder al bot de telegram
const char* botToken = "8859849657:AAHuPc5hNJlakVwsh5GUJd6ip29DIuxepxo";
const char* chatID = "6994029373";

String mensaje;



void setup() {
  //Inicializar la comunicación
  Serial.begin(115200); 

  // Inicializar sensores
  dht.begin();
  Wire.begin();

  // Iniciar la conexión a la red WiFi usando las credenciales guardadas
  WiFi.begin(ssid, password, 6);
  while (WiFi.status() != WL_CONNECTED) {
    delay(100);
    Serial.print("."); //Se imprimen puntos mientras se espera la conexión para un mejor seguimiento
  }
  //Si la conexión es exitosa, se avisa por el monitor serie
  Serial.println("Conectado!");

  if (!bmp.begin()) {
    Serial.println("Error: No se encontró el BMP180.");
    estadoActual = DIAGNOSTICO;
  }

 Serial.println("Inicializando sensores...");

  // Salidas
  pinMode(ledR, OUTPUT);
  pinMode(ledA, OUTPUT);
  pinMode(ledV, OUTPUT);
  pinMode(buzzer, OUTPUT);

  // Apagar actuadores al iniciar
  digitalWrite(ledR, LOW);
  digitalWrite(ledA, LOW);
  digitalWrite(ledV, LOW);
  noTone(buzzer);

  //Realiza una primera lectura para estasbilizar analógicamente el sensor MQ-2
  analogRead(pinMQ2);

  // Entradas
  pinMode(switchSensor, INPUT_PULLUP);
 
  Serial.println("Sistema iniciado correctamente.");

}


 //Capturar y procesar las señales de los sensores para actuar en consecuencia
void loop() {
  leerSensores();

  evaluarEstado();

  //Se envía una notificación si la situación actual se cambia
  if (estadoActual != estadoAnterior) {
    // Actualiza el registro para no repetir el mensaje
    estadoAnterior = estadoActual;
    // Arma el reporte y lo envía a Telegram
    generarMensaje();
  }

  actualizarActuadores();

  mostrarMonitorSerie();

  delay(500);
}

// Función para leer los datos de los sensores
void leerSensores() {

  datos.temperatura = dht.readTemperature(); //Temperatura actual, se mide en °C por defecto
  datos.humedad = dht.readHumidity(); //Humedad actual

  datos.presion = bmp.readPressure() / 100.0;  //Presión atmosferica actual

  datos.humo = analogRead(pinMQ2); //Humo en el ambiente

  datos.llama = digitalRead(switchSensor) == LOW; //Simula la aparición de una llama

}

//Función para evaluar los datos recolectados y decidir el estado actual de la zona
void evaluarEstado(){
  //Verifica que los sensores más relevantes estén funcionando
  if (isnan(datos.temperatura) || isnan(datos.humedad)) {
    estadoActual = DIAGNOSTICO;
    return;
  }
  
  //Si hay aparición de llamas o humo se cambia el estado a crítico
  if (datos.llama || datos.humo > HUMO_CRITICO) {
    estadoActual = CRITICO;
    return;
  }

  //Comprueba si los datos indican posible riesgo de incendio
  if (datos.temperatura >= TEMP_PRECAUCION || 
      datos.humedad <= HUMEDAD_PRECAUCION || 
      datos.humo > HUMO_PRECAUCION) {
    
    estadoActual = PRECAUCION;
    return;
  }

  //El estado es normal si las condiciones anteriores no se cumplen
  estadoActual = NORMAL;
}

//Función para actualizar los leds y el buzzer dependiendo el estado actual
void actualizarActuadores() {
  switch(estadoActual){

    //Solo el led verde se enciende
    case NORMAL:
         digitalWrite (ledR, LOW);
         digitalWrite (ledA, LOW);
         digitalWrite (ledV, HIGH); 
         noTone(buzzer);
    break;

    //Solo el led amarillo se enciende
    case PRECAUCION:
         digitalWrite (ledR, LOW);
         digitalWrite (ledA, HIGH);
         digitalWrite (ledV, LOW);
         noTone(buzzer);
    break;

    //El led rojo se enciende y el buzzer suena
    case CRITICO:
         digitalWrite (ledR, HIGH);
         digitalWrite (ledA, LOW);
         digitalWrite (ledV, LOW);
         tone(buzzer, 1000);
    break;

    //Solo el led rojo se enciende
    case DIAGNOSTICO:
         digitalWrite(ledR, HIGH);
         digitalWrite(ledA, LOW);
         digitalWrite(ledV, LOW);
         noTone(buzzer);
    break;
  }
}

//Ver datos en el monitor serie y el estado actual
void mostrarMonitorSerie() {
  //Primero se imprimen los datos de los sensores
Serial.println("---------------------------");
Serial.print("Datos recolectados: ");
Serial.println();
Serial.print("Temperatura: ");
Serial.print(datos.temperatura);
Serial.println(" °C");

Serial.print("Humedad: ");
Serial.print(datos.humedad);
Serial.println(" %");


Serial.print("Presión atmosferica: ");
Serial.print(datos.presion);
Serial.println(" hPa");


Serial.print("Humo: ");
Serial.println(datos.humo);

Serial.print("Llama: ");
Serial.println(datos.llama ? "SI" : "NO");

//Separador para resaltar el estado actual de la zona
Serial.print("**** ");  
Serial.print("Estado: ");

switch (estadoActual) {
    case NORMAL:
         Serial.println("NORMAL");
    break;

    case PRECAUCION:
         Serial.println("PRECAUCION");
    break;

    case CRITICO:
         Serial.println("CRITICO");
    break;

    case DIAGNOSTICO:
         Serial.println("DIAGNOSTICO");
    break;
}
}

// Función auxiliar para codificar los caracteres especiales en la URL
String urlEncode(String text) {
    String encoded = ""; // Variable para ir armando el texto final seguro para web

    // Recorre el mensaje caracter por caracter
    for (size_t i = 0; i < text.length(); i++) {
        char c = text.charAt(i);// Toma el caracter actual de la posición 'i'

        // Si el caracter es una letra o un número, lo deja tal cual (es seguro)
        if (isalnum(c)) {
            encoded += c;
        }
        // Si encuentra un espacio vacío, lo traduce al código web "%20" 
        else if (c == ' ') {
            encoded += "%20";
        } 
        // Si encuentra un salto de línea (\n), lo traduce al código web "%0A"
        else if (c == '\n') {
            encoded += "%0A";
        } 
        // Para cualquier otro caracter especial (como %, :, ?, á, etc.)
        else {
            char hex[4]; // Buffer temporal para guardar el código hexadecimal
            snprintf(hex, sizeof(hex), "%%%02X", c); // Convierte el caracter a su equivalente en formato hexadecimal web
            encoded += hex; // Lo suma al texto final
        }
    }
    // Devuelve el mensaje completamente traducido y seguro para Telegram
    return encoded;
}


//Genera el mensaje que debe enviar telegram
void generarMensaje() {
  //A partir del estado actual el contenido del mensaje se genera
  switch (estadoActual) {

  case CRITICO:
        mensaje = "¡Incendio detectado!\n\n";
  break;

  case PRECAUCION:
      mensaje = "Estado de Precaución Ambiental\n";
      if (datos.temperatura >= TEMP_CRITICA) {
        //Mensaje para avisar qué ocurre especificamente sin tener que leer los datos uno por uno
        mensaje += "¡ATENCIÓN! El calor en la zona ha aumentado demasiado.\n";
      }
      if (datos.humedad <= HUMEDAD_CRITICA) {
        // Mensaje para avisar qué ocurre especificamente sin tener que leer los datos uno por uno
        mensaje += "¡ATENCIÓN! La sequedad del aire es crítica.\n";
      }
      mensaje += "\n"; // Espacio extra
  break;
  
  //Si el estado regresa a la normalidad se avisa al usuario
  case NORMAL:
      mensaje = "El sistema ha regresado al Estado Normal.\n";
      mensaje += "Situación bajo control y estabilizada.\n\n";
  break;
  //Si hay fallos de sensores, se avisa
  case DIAGNOSTICO:
      mensaje = "Sistema en Modo Diagnóstico.\n";
      mensaje += "Revisar sensores, lecturas inválidas detectadas.\n\n";
  break;

  }

//Datos actuales recolectados para el informe
  mensaje += "Temperatura: " + String(datos.temperatura) + " C\n";
  mensaje += "Humedad: " + String(datos.humedad) + " %\n";
  mensaje += "Humo: " + String(datos.humo) + "\n";
  mensaje += "Llama: ";
  mensaje += (datos.llama ? "SI" : "NO");
  enviarTelegram(mensaje);
  
}  

//Función encargada de mandar el mensaje generado a la API de Telegram
void enviarTelegram(String mensaje) {
  // Verifica si el ESP32 sigue conectado a internet antes de intentar enviar
    if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Sin conexión WiFi");
    return;
    }

    // Crea un cliente seguro para conexiones HTTPS
    WiFiClientSecure client;
    // Ignora la verificación estricta del certificado SSL para agilizar la simulación
    client.setInsecure();

    // Crea el objeto para gestionar la petición web
    HTTPClient http;

    // Construye la URL completa
    String url = "https://api.telegram.org/bot";
    url += botToken;
    url += "/sendMessage?chat_id=";
    url += chatID;
    url += "&text=";
    url += urlEncode(mensaje); // Aplica el filtro para que los espacios y saltos de línea sean válidos

    // Inicializa la conexión HTTP con la URL armada y el cliente seguro
    http.begin(client, url);
    
    // Realiza la petición GET al servidor de Telegram y guarda la respuesta
    int codigo = http.GET();

    // Muestra en el Monitor Serie el resultado de la petición para poder hacer seguimiento
    Serial.print("Código HTTP: ");

    //Verifica si el servidor respondió o hubo problemas
    if (codigo > 0) {
        Serial.println(http.getString());
    } else {
        Serial.print("Error en la petición: ");
        Serial.println(http.errorToString(codigo).c_str());
    }

    // Cierra la conexión HTTP de forma segura para liberar memoria del ESP32
    http.end();
}
