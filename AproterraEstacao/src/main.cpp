#include <Arduino.h>
#include <HardwareSerial.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// --- Configurações de Pinos ---
#define ONE_WIRE_BUS 4 // Pino para o sensor de temperatura DS18B20
#define PINO_PLUVIOMETRO 18 // Sensor de chuva
//const int pinoVento = 34; // Sensor de vento
const int pinoUmidadeSolo = 34; // Sensor de umidade do solo
int umidadeSolo = 0;

// --- Instâncias e Objetos ---
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

HardwareSerial LoRaSerial(1); // Usa a UART1 do ESP32

// --- Variáveis Globais e Interrupção ---
volatile int contagemPulsos = 0;
volatile unsigned long lastPulseTime = 0;
const unsigned long DEBOUNCE_INTERVAL = 30000; // 30ms em microssegundos
const float mlPorPulso = 13.2;

// Função de interrupção (armazenada na IRAM para maior velocidade)
void IRAM_ATTR contarPulso() {
    unsigned long now = micros();
    if (now - lastPulseTime >= DEBOUNCE_INTERVAL) {
        contagemPulsos++;
        lastPulseTime = now;
    }
}

void setup() {
    // Inicializa Serial de monitoramento
    Serial.begin(115200);
    
    // Inicializa Sensor DS18B20
    sensors.begin();
    
    // Inicializa Serial LoRa (TX=17, RX=16)
    LoRaSerial.begin(115200, SERIAL_8N1, 16, 17);

    // Configura Pluviômetro
    pinMode(PINO_PLUVIOMETRO, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(PINO_PLUVIOMETRO), contarPulso, FALLING);

    Serial.println("Estação Meteorológica ESP32 Pronta.");
}

void loop() {
    // --- Leitura Sensor de Vento (Anemômetro) ---
    //int leituraADC = analogRead(pinoVento);
    //float tensao = (leituraADC / 4095.0) * 3.3;
    float vento = 00;

    // --- Leitura Sensor de Umidade do Solo ---
    int umidadeSolo = analogRead(pinoUmidadeSolo);
    umidadeSolo = map(umidadeSolo, 0, 4095, 100, 0);

    int umidadeAr = 00;

    // --- Leitura DS18B20 ---
    sensors.requestTemperatures(); 
    float temperatura = sensors.getTempCByIndex(0);

    // Validação de leitura do DS18B20 (retorna -127 em caso de erro)
    if (temperatura == DEVICE_DISCONNECTED_C) {
        Serial.println("Erro ao ler o DS18B20!");
    } else {
        // --- Processamento Pluviômetro (Seção Crítica) ---
        noInterrupts();
        int pulsos = contagemPulsos;
        contagemPulsos = 0;
        interrupts();

        float chuva = pulsos * mlPorPulso;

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
    }

    delay(10000); // Intervalo de 10 segundos
}