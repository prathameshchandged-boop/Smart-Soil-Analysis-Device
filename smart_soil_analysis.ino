/*
  ESP32 + Auto-Flow RS485 + NPK Soil Sensor (SN-3002-TR-THNPKPH-N01)
  Includes: Approximate EC calculation + Soil Condition Classification
*/

#include <ModbusMaster.h>
#include "BluetoothSerial.h"

// ---------- USER CONFIG ----------
#define RS485_RX_PIN       16
#define RS485_TX_PIN       17
#define MODBUS_SLAVE_ID    0x01
#define MODBUS_BAUD        4800
#define READ_INTERVAL_MS   2000
#define BT_DEVICE_NAME     "ESP32_NPK_Sensor"

// Register Map (0x0000 - 0x0006)
#define REG_START          0x0000
#define REG_COUNT          7

#define IDX_MOISTURE       0       // % RH, scale 0.1
#define IDX_TEMP           1       // C, signed int16, scale 0.1
#define IDX_EC             2       // uS/cm (0 if sensor has no EC probe)
#define IDX_PH             3       // pH, scale 0.1
#define IDX_NITROGEN       4       // mg/kg
#define IDX_PHOSPHORUS     5       // mg/kg
#define IDX_POTASSIUM      6       // mg/kg
// ----------------------------------

ModbusMaster node;
HardwareSerial RS485Serial(2);
BluetoothSerial SerialBT;

String classifyPH(float ph) {
  if (ph < 5.5)       return "Strongly Acidic";
  else if (ph < 6.5)  return "Slightly Acidic";
  else if (ph <= 7.5) return "Neutral (Optimal)";
  else if (ph <= 8.5) return "Slightly/Moderately Alkaline";
  else                return "Strongly Alkaline (Sodic Risk)";
}

String classifySalinity(float ec_uS) {
  float ec_dSm = ec_uS / 1000.0f; // 1000 uS/cm = 1 dS/m
  if (ec_dSm < 2.0)       return "Non-Saline";
  else if (ec_dSm < 4.0)  return "Very Slightly Saline";
  else if (ec_dSm < 8.0)  return "Slightly Saline";
  else                    return "Moderately/Strongly Saline";
}

String classifyMoisture(float m) {
  if (m <= 0.1)       return "Dry / In Open Air";
  else if (m < 20.0)  return "Dry Soil";
  else if (m <= 50.0) return "Moist (Good)";
  else                return "Wet / Saturated";
}

String classifyFertility(uint16_t n, uint16_t p, uint16_t k) {
  uint32_t totalNPK = n + p + k;
  if (totalNPK == 0)       return "No Nutrient Signal";
  else if (totalNPK < 100) return "Low Fertility (Depleted)";
  else if (totalNPK < 300) return "Moderate Fertility";
  else                     return "High Fertility (Nutrient-Rich)";
}

void setup() {
  Serial.begin(115200);
  delay(500);

  RS485Serial.begin(MODBUS_BAUD, SERIAL_8N1, RS485_RX_PIN, RS485_TX_PIN);
  node.begin(MODBUS_SLAVE_ID, RS485Serial);
  SerialBT.begin(BT_DEVICE_NAME);

  Serial.println("\nESP32 NPK Soil Analyzer starting...");
}

void loop() {
  uint8_t result = node.readHoldingRegisters(REG_START, REG_COUNT);

  if (result == node.ku8MBSuccess) {
    float moisture      = node.getResponseBuffer(IDX_MOISTURE) / 10.0f;
    float temp          = (int16_t)node.getResponseBuffer(IDX_TEMP) / 10.0f;
    uint16_t rawEC      = node.getResponseBuffer(IDX_EC);
    float ph            = node.getResponseBuffer(IDX_PH) / 10.0f;
    uint16_t nitrogen   = node.getResponseBuffer(IDX_NITROGEN);
    uint16_t phosphorus = node.getResponseBuffer(IDX_PHOSPHORUS);
    uint16_t potassium  = node.getResponseBuffer(IDX_POTASSIUM);

    // Use hardware EC if present; otherwise estimate from NPK ions with 25 C temp compensation
    bool ecEstimated = (rawEC == 0);
    float ec_uS = rawEC;
    if (ecEstimated) {
      float totalNPK = nitrogen + phosphorus + potassium;
      float ec25 = totalNPK / 0.64f; // ~0.64 TDS-to-EC factor
      ec_uS = ec25 * (1.0f + 0.02f * (temp - 25.0f));
      if (ec_uS < 0) ec_uS = 0;
    }

    String out = "---- Soil Analysis ----\n";
    out += "Moisture:    " + String(moisture, 1) + " %RH\n";
    out += "Temperature: " + String(temp, 1) + " C\n";
    out += "pH:          " + String(ph, 1) + "\n";
    out += "N / P / K:   " + String(nitrogen) + " / " + String(phosphorus) + " / " + String(potassium) + " mg/kg\n";
    out += String(ecEstimated ? "Est. EC:     " : "EC:          ")
        + String(ec_uS, 0) + " uS/cm (" + String(ec_uS / 1000.0f, 2) + " dS/m)\n";
    out += "Soil Type:   " + classifyPH(ph) + " | " + classifySalinity(ec_uS) + "\n";
    out += "Condition:   " + classifyMoisture(moisture) + " | " + classifyFertility(nitrogen, phosphorus, potassium) + "\n";
    out += "-----------------------\n";

    Serial.print(out);
    SerialBT.print(out);
  } else {
    String err = "Modbus read failed. Error code: 0x" + String(result, HEX) + "\n";
    Serial.print(err);
    SerialBT.print(err);
  }

  delay(READ_INTERVAL_MS);
}
