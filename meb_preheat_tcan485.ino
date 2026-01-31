/*
 * VW MEB Battery Preheating for LILYGO T-CAN485
 * 
 * Ported from: https://github.com/jagheterfredrik/meb-preheat
 * Original code by Fredrik Gustafsson for Zephyr RTOS
 * 
 * This version adapted for LILYGO T-CAN485 board with ESP32 and Arduino framework
 * Uses ESP32 TWAI (Two-Wire Automotive Interface) driver
 * 
 * Hardware: LILYGO T-CAN485
 * - ESP32 with CAN-FD support
 * - WS2812 RGB LED on GPIO4
 * - CAN TX: GPIO27
 * - CAN RX: GPIO26
 * - CAN Speed Mode: GPIO23 (LOW = high speed)
 * - Power Enable: GPIO16 (ME2107_EN)
 */

#include <Arduino.h>
#include "driver/twai.h"

// ==================== PIN DEFINITIONS ====================
// Based on LILYGO T-CAN485 hardware
#define CAN_TX          27
#define CAN_RX          26
#define CAN_SPEED_MODE  23    // LOW = high speed mode
#define ME2107_EN       16    // Power enable for CAN transceiver
#define WS2812_LED      4     // RGB LED

// ==================== GLOBAL VARIABLES ====================
// Battery heating status
uint8_t battery_heating_active = 0;
uint8_t heating_request = 0;
uint8_t cooling_request = 0;
uint8_t power_battery_heating_watt = 0;
uint8_t power_battery_heating_req_watt = 0;

// Temperature and charging status
uint8_t temperature_status_charge = 0;
#define TEMPERATURE_STATUS_UNDER_OPTIMAL 1

// Charging parameters
double max_charge_power_kw = 0.0;
double max_charge_current_amp = 0.0;
double battery_min_temp = 0.0;
double battery_max_temp = 0.0;

// Session management
bool session_error = false;

// Timing variables
unsigned long last_state_machine_time = 0;
unsigned long last_debug_time = 0;
unsigned long led_blink_time = 0;
bool led_state = false;
bool tx_led_state = false;

// ==================== CAN MESSAGE IDS ====================
// Extended CAN IDs used by VW MEB platform
#define CAN_ID_DIAG_REQUEST    0x17fc007b
#define CAN_ID_DIAG_RESPONSE   0x17fe007b
#define CAN_ID_HEATING_STATUS  0x12DD54D2
#define CAN_ID_CHARGING_OPT    0x1A5555B2
#define CAN_ID_DYNAMIC         0x12DD54D0
#define CAN_ID_TEMP            0x16A954A6

// ==================== FUNCTION DECLARATIONS ====================
void setup_can();
void process_can_messages();
void send_diag_session();
void send_heat_request();
void state_machine();
void debug_output();
void setup_led();
void blink_led();

// ==================== SETUP ====================
void setup() {
    Serial.begin(115200);
    delay(100);
    Serial.println("\n\n=================================");
    Serial.println("VW MEB Battery Preheating");
    Serial.println("LILYGO T-CAN485 Edition");
    Serial.println("=================================\n");

    // Configure power enable pin
    pinMode(ME2107_EN, OUTPUT);
    digitalWrite(ME2107_EN, HIGH);
    Serial.println("✓ Power enabled");

    // Configure CAN speed mode (LOW = high speed)
    pinMode(CAN_SPEED_MODE, OUTPUT);
    digitalWrite(CAN_SPEED_MODE, LOW);
    Serial.println("✓ CAN high-speed mode enabled");

    // Setup LED (if using WS2812, you'd need a library like FastLED or NeoPixel)
    // For now, we'll just use it as a simple digital output
    pinMode(WS2812_LED, OUTPUT);
    digitalWrite(WS2812_LED, HIGH);
    Serial.println("✓ LED initialized");

    // Initialize CAN bus
    setup_can();

    Serial.println("\n=================================");
    Serial.println("System ready. Monitoring CAN bus...");
    Serial.println("=================================\n");
}

// ==================== MAIN LOOP ====================
void loop() {
    // Process incoming CAN messages
    process_can_messages();

    // Run state machine every 500ms
    if (millis() - last_state_machine_time >= 500) {
        last_state_machine_time = millis();
        state_machine();
    }

    // Debug output every 1000ms
    if (millis() - last_debug_time >= 1000) {
        last_debug_time = millis();
        debug_output();
    }

    // Blink main LED
    blink_led();
}

// ==================== CAN SETUP ====================
void setup_can() {
    Serial.println("Initializing CAN-FD...");

    // Configure CAN timing for 500kbps (standard for automotive)
    // For CAN-FD, we could use faster data phase, but VW MEB uses 500k
    twai_general_config_t g_config = TWAI_GENERAL_CONFIG_DEFAULT(
        (gpio_num_t)CAN_TX, 
        (gpio_num_t)CAN_RX, 
        TWAI_MODE_NORMAL
    );
    
    // Set CAN timing to 500kbps
    twai_timing_config_t t_config = TWAI_TIMING_CONFIG_500KBITS();
    
    // Accept all messages (we'll filter in software)
    twai_filter_config_t f_config = TWAI_FILTER_CONFIG_ACCEPT_ALL();

    // Install TWAI driver
    if (twai_driver_install(&g_config, &t_config, &f_config) == ESP_OK) {
        Serial.println("✓ CAN driver installed");
    } else {
        Serial.println("✗ Failed to install CAN driver");
        return;
    }

    // Start TWAI driver
    if (twai_start() == ESP_OK) {
        Serial.println("✓ CAN driver started");
    } else {
        Serial.println("✗ Failed to start CAN driver");
        return;
    }

    // Configure alerts
    uint32_t alerts = TWAI_ALERT_TX_SUCCESS | TWAI_ALERT_TX_FAILED | 
                      TWAI_ALERT_RX_DATA | TWAI_ALERT_ERR_PASS | 
                      TWAI_ALERT_BUS_ERROR;
    
    if (twai_reconfigure_alerts(alerts, NULL) == ESP_OK) {
        Serial.println("✓ CAN alerts configured");
    } else {
        Serial.println("✗ Failed to configure alerts");
    }
}

// ==================== CAN MESSAGE PROCESSING ====================
void process_can_messages() {
    twai_message_t rx_message;
    uint32_t alerts;
    
    // Check for alerts
    twai_read_alerts(&alerts, 0);
    
    // Process received messages
    while (twai_receive(&rx_message, 0) == ESP_OK) {
        // Only process extended format messages
        if (!(rx_message.flags & TWAI_MSG_FLAG_EXTD)) {
            continue;
        }

        // Process based on message ID
        switch (rx_message.identifier) {
            case CAN_ID_DIAG_RESPONSE:
                // Check for session error response
                if (rx_message.data_length_code >= 4 &&
                    rx_message.data[0] == 0x03 &&
                    rx_message.data[1] == 0x7F &&
                    rx_message.data[2] == 0x2F &&
                    rx_message.data[3] == 0x7F) {
                    session_error = true;
                    Serial.println("! Session error detected");
                }
                break;

            case CAN_ID_HEATING_STATUS:
                if (rx_message.data_length_code >= 8) {
                    battery_heating_active = (rx_message.data[4] & 0x40) >> 6;
                    heating_request = (rx_message.data[5] & 0xE0) >> 5;
                    cooling_request = (rx_message.data[5] & 0x1C) >> 2;
                    power_battery_heating_watt = rx_message.data[6];
                    power_battery_heating_req_watt = rx_message.data[7];
                }
                break;

            case CAN_ID_CHARGING_OPT:
                if (rx_message.data_length_code >= 3) {
                    // 0=init, 1=temp under optimal, 2=temp optimal, 3=temp over optimal, 7=fault
                    temperature_status_charge = (((rx_message.data[2] & 0x03) << 1) | 
                                                 (rx_message.data[1] >> 7));
                }
                break;

            case CAN_ID_DYNAMIC:
                if (rx_message.data_length_code >= 8) {
                    max_charge_power_kw = ((rx_message.data[7] << 5) | 
                                          (rx_message.data[6] >> 3)) * 0.1;
                    max_charge_current_amp = (((rx_message.data[4] & 0x3F) << 7) | 
                                             (rx_message.data[3] >> 1)) * 0.2;
                }
                break;

            case CAN_ID_TEMP:
                if (rx_message.data_length_code >= 5) {
                    battery_max_temp = rx_message.data[3] * 0.5 - 40.0;
                    battery_min_temp = rx_message.data[4] * 0.5 - 40.0;
                }
                break;
        }
    }
}

// ==================== UDS DIAGNOSTIC COMMANDS ====================
void send_diag_session() {
    twai_message_t tx_message = {0};
    
    // Configure message for extended CAN-FD
    tx_message.identifier = CAN_ID_DIAG_REQUEST;
    tx_message.flags = TWAI_MSG_FLAG_EXTD;  // Extended ID
    tx_message.data_length_code = 8;
    
    // UDS Diagnostic Session Control - Extended Diagnostic Session
    tx_message.data[0] = 0x02;  // Length
    tx_message.data[1] = 0x10;  // Diagnostic Session Control
    tx_message.data[2] = 0x03;  // Extended Diagnostic Session
    tx_message.data[3] = 0x00;
    tx_message.data[4] = 0x00;
    tx_message.data[5] = 0x00;
    tx_message.data[6] = 0x00;
    tx_message.data[7] = 0x00;

    if (twai_transmit(&tx_message, pdMS_TO_TICKS(100)) == ESP_OK) {
        Serial.println("→ Diagnostic session request sent");
    } else {
        Serial.println("✗ Failed to send diagnostic session request");
    }
}

void send_heat_request() {
    twai_message_t tx_message = {0};
    
    // Configure message for extended CAN-FD
    tx_message.identifier = CAN_ID_DIAG_REQUEST;
    tx_message.flags = TWAI_MSG_FLAG_EXTD;  // Extended ID
    tx_message.data_length_code = 8;
    
    // UDS Write Data By Identifier - Battery heating control
    tx_message.data[0] = 0x07;  // Length
    tx_message.data[1] = 0x2F;  // Write Data By Identifier
    tx_message.data[2] = 0x80;  // Data Identifier (high byte)
    tx_message.data[3] = 0x37;  // Data Identifier (low byte)
    tx_message.data[4] = 0x03;  // Control parameter
    tx_message.data[5] = 0x00;
    tx_message.data[6] = 0x05;  // Heating parameters
    tx_message.data[7] = 0x32;

    if (twai_transmit(&tx_message, pdMS_TO_TICKS(100)) == ESP_OK) {
        Serial.println("→ Heat request sent");
        tx_led_state = true;
    } else {
        Serial.println("✗ Failed to send heat request");
        tx_led_state = false;
    }
}

// ==================== STATE MACHINE ====================
void state_machine() {
    if (temperature_status_charge == TEMPERATURE_STATUS_UNDER_OPTIMAL) {
        if (session_error) {
            send_diag_session();
            Serial.println("⚠ Session error - re-establishing diagnostic session");
            session_error = false;
        } else {
            send_heat_request();
        }
        tx_led_state = true;
    } else {
        tx_led_state = false;
    }
}

// ==================== DEBUG OUTPUT ====================
void debug_output() {
    Serial.println("──────────────────────────────────");
    Serial.printf("Heating Status: %s | Request: %d | %d%% (%d%%)\n",
                  battery_heating_active ? "ACTIVE" : "OFF",
                  heating_request,
                  power_battery_heating_watt,
                  power_battery_heating_req_watt);
    
    Serial.printf("Thermal Status: ");
    switch (temperature_status_charge) {
        case 0: Serial.println("Init"); break;
        case 1: Serial.println("Under Optimal ❄"); break;
        case 2: Serial.println("Optimal ✓"); break;
        case 3: Serial.println("Over Optimal 🔥"); break;
        case 7: Serial.println("Fault ✗"); break;
        default: Serial.println("Unknown");
    }
    
    Serial.printf("Predicted Power: %.1f kW (%.1f A)\n", 
                  max_charge_power_kw, 
                  max_charge_current_amp);
    Serial.printf("Battery Temp: %.1f°C (min) / %.1f°C (max)\n",
                  battery_min_temp,
                  battery_max_temp);
    Serial.println();
}

// ==================== LED CONTROL ====================
void blink_led() {
    // Main LED blinks at 1Hz (800ms on, 200ms off)
    if (millis() - led_blink_time >= (led_state ? 800 : 200)) {
        led_blink_time = millis();
        led_state = !led_state;
        digitalWrite(WS2812_LED, led_state ? HIGH : LOW);
    }
}
