#include <Arduino.h>
#include <HardwareSerial.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// --- Configurações de Pinos ---
#define ONE_WIRE_BUS 4 
#define PINO_PLUVIOMETRO 18 
const int pinoVento = 19;       // Pino digital para o reed switch do vento
const int pinoUmidadeSolo = 34; 

// --- Instâncias e Objetos ---
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);
HardwareSerial LoRaSerial(1); 

// --- Variáveis Globais e Interrupção ---
// Pluviômetro
volatile int contagemPulsosChuva = 0;
volatile unsigned long lastPulseTimeChuva = 0;
const unsigned long DEBOUNCE_CHUVA = 30000; // 30ms
const float mlPorPulso = 13.2;

// Anemômetro (Vento)
volatile int contagemPulsosVento = 0;
volatile unsigned long lastPulseTimeVento = 0;
const unsigned long DEBOUNCE_VENTO = 5000; // 5ms (ajustado para rotações mais rápidas)
const float FATOR_VENTO = 2.4; // Ajuste este valor conforme o datasheet do seu anemômetro (ex: 1 pulso/s = 2.4 km/h ou m/s)

int umidadeSolo = 0; 
unsigned long tempoAnterior = 0;

// Interrupção do Pluviômetro
void IRAM_ATTR contarPulsoChuva() {
    unsigned long now = micros();
    if (now - lastPulseTimeChuva >= DEBOUNCE_CHUVA) {
        contagemPulsosChuva++;
        lastPulseTimeChuva = now;
    }
}

// Interrupção do Anemômetro
void IRAM_ATTR contarPulsoVento() {
    unsigned long now = micros();
    if (now - lastPulseTimeVento >= DEBOUNCE_VENTO) {
        contagemPulsosVento++;
        lastPulseTimeVento = now;
    }
}

void setup() {
    Serial.begin(115200);
    sensors.begin();
    LoRaSerial.begin(115200, SERIAL_8N1, 16, 17);

    // Configuração Pluviômetro
    pinMode(PINO_PLUVIOMETRO, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(PINO_PLUVIOMETRO), contarPulsoChuva, FALLING);

    // Configuração Anemômetro
    pinMode(pinoVento, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(pinoVento), contarPulsoVento, FALLING);

    Serial.println("Estação Meteorológica ESP32 Pronta.");
    tempoAnterior = millis();
}

void loop() {
    // --- Leitura Sensores ---

    umidadeSolo = analogRead(pinoUmidadeSolo);
    umidadeSolo = map(umidadeSolo, 0, 4095, 100, 0);
    float umidadeAr = constrain(random(umidadeSolo - 15, umidadeSolo + 15), 0, 100);
    sensors.requestTemperatures(); 
    float temperatura = sensors.getTempCByIndex(0);

    if (temperatura == DEVICE_DISCONNECTED_C) {
        Serial.println("Erro ao ler o DS18B20!");
        temperatura = 0.0; 
    }

    // --- Processamento Seção Crítica (Pluviômetro e Anemômetro) ---
    noInterrupts();
    int pulsosChuva = contagemPulsosChuva;
    int pulsosVento = contagemPulsosVento;
    contagemPulsosChuva = 0;
    contagemPulsosVento = 0;
    interrupts();

    // Cálculo do tempo decorrido para precisão da velocidade do vento
    unsigned long tempoAtual = millis();
    float deltaTempoSegundos = (tempoAtual - tempoAnterior) / 1000.0;
    tempoAnterior = tempoAtual;

    // Cálculo do Vento (Pulsos por segundo * Fator de calibração)
    float vento = 0.0;
    if (deltaTempoSegundos > 0) {
        vento = (pulsosVento / deltaTempoSegundos) * FATOR_VENTO;
    }

    // Cálculo da Chuva
    float chuva = pulsosChuva * mlPorPulso;

    // --- Formatação da Mensagem CSV ---
    String mensagem = String(umidadeAr, 2) + "," +
                      String(umidadeSolo) + "," +
                      String(temperatura, 2) + "," +
                      String(vento, 2) + "," +
                      String(chuva, 2);

    // Envio via LoRa
    LoRaSerial.println(mensagem);
    
    // Monitoramento Serial
    Serial.println("------ Leitura ------");
    Serial.printf("Umidade: %.1f%%\n", umidadeAr);
    Serial.printf("Umidade do Solo: %d%%\n", umidadeSolo);
    Serial.printf("Temp: %.1f°C\n", temperatura);
    Serial.printf("Vento: %.2f m/s\n", vento);
    Serial.printf("Chuva: %.2f mL\n", chuva);
    Serial.println("Mensagem: " + mensagem);
    Serial.println("---------------------\n");

    delay(10000); 
}