#include <Arduino.h>
#include <esp_mac.h>
#include <esp_now.h>
#include <WiFi.h>

#define ANALOG_PIN 33

int analogValue = 0;
float voltage = 0.0;

const int ADC_RESOLUTION = 4095;
const float ADC_REF_VOLTAGE = 3.3;

uint8_t peerAddress[] = {0x34, 0x85, 0x18, 0x71, 0xC8, 0x18};

typedef struct struct_message
{
  float pressure;
} struct_message;

struct_message sentData;
esp_now_peer_info_t peerInfo;

void printMACAddress();

void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status)
{
  Serial.print("Status do envio ESP-NOW: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Sucesso" : "Falha");
}

void setup()
{
  Serial.begin(115200);
  delay(100);

  printMACAddress();

  // Setup analog pin
  pinMode(ANALOG_PIN, INPUT);
  analogSetAttenuation(ADC_11db); // Allows reading up to ~3.9V
  analogReadResolution(12);       // 12-bit resolution (0-4095)

  WiFi.mode(WIFI_STA);

  if (esp_now_init() != ESP_OK)
  {
    Serial.println("Erro ao inicializar o ESP-NOW");
    return;
  }

  esp_now_register_send_cb(OnDataSent);

  memcpy(peerInfo.peer_addr, peerAddress, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK)
  {
    Serial.println("Falha ao adicionar o outro ESP");
    return;
  }

  Serial.println("=== Sensor Inicializado e Pareado com Sucesso ===");
  Serial.println();
}

void loop()
{
  analogValue = analogRead(ANALOG_PIN);
  voltage = (analogValue * ADC_REF_VOLTAGE) / ADC_RESOLUTION;

  float pressureValue = (float(analogValue) / ADC_RESOLUTION) * 100.0;

  sentData.pressure = pressureValue;

  Serial.print("ADC Value: ");
  Serial.print(analogValue);
  Serial.print("\t|\tVoltage: ");
  Serial.print(voltage, 3);
  Serial.print(" V\t|\tPressure: ");
  Serial.print(pressureValue, 1);
  Serial.println(" PSI");

  esp_err_t result = esp_now_send(peerAddress, (uint8_t *)&sentData, sizeof(sentData));

  if (result != ESP_OK)
  {
    Serial.println("Erro na camada ESP-NOW ao enviar o dado");
  }

  // Imprime o próprio MAC e status no serial a cada 3 segundos
  Serial.print("Meu MAC (Sensor): ");
  Serial.print(WiFi.macAddress());
  Serial.println(" | Aguardando conexao / Enviando dados...");
  Serial.println("----------------------------------------");

  delay(50); // Envia e atualiza a cada 3 segundos
}

void printMACAddress()
{
  uint8_t mac[6];

  esp_read_mac(mac, ESP_MAC_WIFI_STA);

  Serial.println("========================================");
  Serial.print("ESP32 MAC Address: ");
  Serial.printf("%02X:%02X:%02X:%02X:%02X:%02X\n",
                mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  Serial.println("========================================");
}