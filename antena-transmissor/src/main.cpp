#include <Arduino.h>
#include <Preferences.h> // Biblioteca para salvar dados na Flash do ESP32

// Configura a HardwareSerial secundária
HardwareSerial LoRaSerial(2); // Usa a UART2 do ESP32
#define RX_PIN 16
#define TX_PIN 17

// Instancia a classe Preferences
Preferences preferences;

// Estrutura do pacote de dados
struct Pacote {
  char tag[4];      // Identificador do pacote
  uint32_t numero;  // Número sequencial do pacote ou valor do reboot
};

uint32_t contadorPacotes = 0;
uint32_t contadorReboot = 0;

void setup() {
  Serial.begin(115200);
  
  // Inicializa a serial do LoRa configurada para 115200 bps
  LoRaSerial.begin(115200, SERIAL_8N1, RX_PIN, TX_PIN);

  // Abre o espaço de armazenamento chamado "sistema" em modo leitura/escrita
  preferences.begin("sistema", false);

  // Lê o valor atual do contador de reboot. Se não existir, assume 0.
  contadorReboot = preferences.getUInt("reboots", 0);
  
  // Incrementa o contador devido ao reboot atual (count + 1)
  contadorReboot++;
  
  // Salva o novo valor de volta na memória Flash
  preferences.putUInt("reboots", contadorReboot);
  
  // Fecha o armazenamento
  preferences.end();

  Serial.println("Transmissor LoRa Inicializado.");
  Serial.print("Contador de Reboot Atual: ");
  Serial.println(contadorReboot);

  // Envia o pacote inicial de reboot para notificar o receptor imediatamente
  Pacote pacoteReboot;
  strcpy(pacoteReboot.tag, "REB"); // Tag específica para identificar evento de reboot
  pacoteReboot.numero = contadorReboot;
  
  LoRaSerial.write((uint8_t*)&pacoteReboot, sizeof(Pacote));
  Serial.println("Pacote de aviso de Reboot enviado.");
}

void loop() {
  contadorPacotes++;
  
  Pacote meuPacote;
  strcpy(meuPacote.tag, "LOR"); // Tag normal para pacotes de rotina
  meuPacote.numero = contadorPacotes;

  // Envia a estrutura como um bloco de bytes binários
  LoRaSerial.write((uint8_t*)&meuPacote, sizeof(Pacote));

  Serial.print("Pacote enviado #");
  Serial.println(meuPacote.numero);

  delay(200); // Intervalo entre envios (200ms)
}