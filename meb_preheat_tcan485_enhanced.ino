/*
 * VW MEB Battery Preheating for LILYGO T-CAN485 - Enhanced Version
 * 
 * Features:
 * - WiFi web interface for remote monitoring
 * - OTA updates
 * - Historical data logging
 * - Configurable heating parameters
 * 
 * Based on: https://github.com/jagheterfredrik/meb-preheat
 */

#include <Arduino.h>
#include "driver/twai.h"
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>

// ==================== CONFIGURATION ====================
// WiFi Configuration (change these!)
const char* WIFI_SSID = "YourWiFiSSID";
const char* WIFI_PASSWORD = "YourWiFiPassword";
const char* HOSTNAME = "meb-preheat";

// Enable/disable WiFi (set to false for standalone operation)
#define ENABLE_WIFI true

// Pin definitions
#define CAN_TX          27
#define CAN_RX          26
#define CAN_SPEED_MODE  23
#define ME2107_EN       16
#define WS2812_LED      4

// CAN IDs
#define CAN_ID_DIAG_REQUEST    0x17fc007b
#define CAN_ID_DIAG_RESPONSE   0x17fe007b
#define CAN_ID_HEATING_STATUS  0x12DD54D2
#define CAN_ID_CHARGING_OPT    0x1A5555B2
#define CAN_ID_DYNAMIC         0x12DD54D0
#define CAN_ID_TEMP            0x16A954A6

#define TEMPERATURE_STATUS_UNDER_OPTIMAL 1

// ==================== GLOBAL VARIABLES ====================
// Battery status
struct BatteryStatus {
    uint8_t heating_active = 0;
    uint8_t heating_request = 0;
    uint8_t cooling_request = 0;
    uint8_t power_watt = 0;
    uint8_t power_req_watt = 0;
    uint8_t temp_status = 0;
    double max_power_kw = 0.0;
    double max_current_amp = 0.0;
    double min_temp = 0.0;
    double max_temp = 0.0;
    unsigned long last_update = 0;
} battery;

// Statistics
struct Statistics {
    unsigned long heating_cycles = 0;
    unsigned long total_heating_time = 0;
    unsigned long session_start = 0;
    unsigned long last_heating_start = 0;
    float max_temp_reached = -40.0;
    float min_temp_seen = 100.0;
} stats;

// Session management
bool session_error = false;
bool wifi_connected = false;
unsigned long last_state_machine = 0;
unsigned long last_debug = 0;
unsigned long led_blink_time = 0;
bool led_state = false;

// Manual control
enum ControlMode {
    MODE_AUTO,      // Automatic based on temperature
    MODE_MANUAL_ON, // Forced heating on
    MODE_MANUAL_OFF // Forced heating off
};
ControlMode control_mode = MODE_AUTO;
unsigned long manual_mode_start = 0;
const unsigned long MANUAL_TIMEOUT = 3600000; // 1 hour timeout for safety

// Web server
WebServer server(80);

// ==================== FUNCTION DECLARATIONS ====================
void setup_can();
void setup_wifi();
void setup_web_server();
void setup_ota();
void process_can_messages();
void send_diag_session();
void send_heat_request();
void state_machine();
void debug_output();
void blink_led();
void handle_root();
void handle_status();
void handle_stats();
String get_html_page();

// ==================== SETUP ====================
void setup() {
    Serial.begin(115200);
    delay(100);
    
    Serial.println("\n\n╔════════════════════════════════════════╗");
    Serial.println("║   VW MEB Battery Preheating v2.0      ║");
    Serial.println("║   LILYGO T-CAN485 Enhanced Edition    ║");
    Serial.println("╚════════════════════════════════════════╝\n");

    // Hardware setup
    pinMode(ME2107_EN, OUTPUT);
    digitalWrite(ME2107_EN, HIGH);
    pinMode(CAN_SPEED_MODE, OUTPUT);
    digitalWrite(CAN_SPEED_MODE, LOW);
    pinMode(WS2812_LED, OUTPUT);
    digitalWrite(WS2812_LED, HIGH);

    // Initialize systems
    setup_can();
    
    #if ENABLE_WIFI
    setup_wifi();
    if (wifi_connected) {
        setup_web_server();
        setup_ota();
    }
    #endif

    stats.session_start = millis();
    
    Serial.println("\n╔════════════════════════════════════════╗");
    Serial.println("║          System Ready!                 ║");
    Serial.println("╚════════════════════════════════════════╝\n");
}

// ==================== MAIN LOOP ====================
void loop() {
    // Core functionality
    process_can_messages();
    
    if (millis() - last_state_machine >= 500) {
        last_state_machine = millis();
        state_machine();
    }
    
    if (millis() - last_debug >= 1000) {
        last_debug = millis();
        debug_output();
    }
    
    blink_led();

    // WiFi features
    #if ENABLE_WIFI
    if (wifi_connected) {
        server.handleClient();
        ArduinoOTA.handle();
    }
    #endif
}

// ==================== CAN FUNCTIONS ====================
void setup_can() {
    Serial.println("🔧 Initializing CAN-FD...");

    twai_general_config_t g_config = TWAI_GENERAL_CONFIG_DEFAULT(
        (gpio_num_t)CAN_TX, (gpio_num_t)CAN_RX, TWAI_MODE_NORMAL
    );
    twai_timing_config_t t_config = TWAI_TIMING_CONFIG_500KBITS();
    twai_filter_config_t f_config = TWAI_FILTER_CONFIG_ACCEPT_ALL();

    if (twai_driver_install(&g_config, &t_config, &f_config) != ESP_OK) {
        Serial.println("❌ CAN driver install failed!");
        return;
    }

    if (twai_start() != ESP_OK) {
        Serial.println("❌ CAN start failed!");
        return;
    }

    uint32_t alerts = TWAI_ALERT_TX_SUCCESS | TWAI_ALERT_TX_FAILED | 
                      TWAI_ALERT_RX_DATA | TWAI_ALERT_ERR_PASS | 
                      TWAI_ALERT_BUS_ERROR;
    
    twai_reconfigure_alerts(alerts, NULL);
    Serial.println("✅ CAN initialized (500 kbps)");
}

void process_can_messages() {
    twai_message_t rx_message;
    
    while (twai_receive(&rx_message, 0) == ESP_OK) {
        if (!(rx_message.flags & TWAI_MSG_FLAG_EXTD)) continue;

        battery.last_update = millis();

        switch (rx_message.identifier) {
            case CAN_ID_DIAG_RESPONSE:
                if (rx_message.data_length_code >= 4 &&
                    rx_message.data[0] == 0x03 && rx_message.data[1] == 0x7F &&
                    rx_message.data[2] == 0x2F && rx_message.data[3] == 0x7F) {
                    session_error = true;
                }
                break;

            case CAN_ID_HEATING_STATUS:
                if (rx_message.data_length_code >= 8) {
                    bool was_active = battery.heating_active;
                    battery.heating_active = (rx_message.data[4] & 0x40) >> 6;
                    battery.heating_request = (rx_message.data[5] & 0xE0) >> 5;
                    battery.cooling_request = (rx_message.data[5] & 0x1C) >> 2;
                    battery.power_watt = rx_message.data[6];
                    battery.power_req_watt = rx_message.data[7];
                    
                    // Track heating cycles
                    if (!was_active && battery.heating_active) {
                        stats.heating_cycles++;
                        stats.last_heating_start = millis();
                    } else if (was_active && !battery.heating_active && stats.last_heating_start > 0) {
                        stats.total_heating_time += (millis() - stats.last_heating_start) / 1000;
                    }
                }
                break;

            case CAN_ID_CHARGING_OPT:
                if (rx_message.data_length_code >= 3) {
                    battery.temp_status = (((rx_message.data[2] & 0x03) << 1) | 
                                          (rx_message.data[1] >> 7));
                }
                break;

            case CAN_ID_DYNAMIC:
                if (rx_message.data_length_code >= 8) {
                    battery.max_power_kw = ((rx_message.data[7] << 5) | 
                                           (rx_message.data[6] >> 3)) * 0.1;
                    battery.max_current_amp = (((rx_message.data[4] & 0x3F) << 7) | 
                                              (rx_message.data[3] >> 1)) * 0.2;
                }
                break;

            case CAN_ID_TEMP:
                if (rx_message.data_length_code >= 5) {
                    battery.max_temp = rx_message.data[3] * 0.5 - 40.0;
                    battery.min_temp = rx_message.data[4] * 0.5 - 40.0;
                    
                    // Track temperature extremes
                    if (battery.max_temp > stats.max_temp_reached) {
                        stats.max_temp_reached = battery.max_temp;
                    }
                    if (battery.min_temp < stats.min_temp_seen) {
                        stats.min_temp_seen = battery.min_temp;
                    }
                }
                break;
        }
    }
}

void send_diag_session() {
    twai_message_t msg = {0};
    msg.identifier = CAN_ID_DIAG_REQUEST;
    msg.flags = TWAI_MSG_FLAG_EXTD;
    msg.data_length_code = 8;
    msg.data[0] = 0x02;
    msg.data[1] = 0x10;
    msg.data[2] = 0x03;
    
    twai_transmit(&msg, pdMS_TO_TICKS(100));
}

void send_heat_request() {
    twai_message_t msg = {0};
    msg.identifier = CAN_ID_DIAG_REQUEST;
    msg.flags = TWAI_MSG_FLAG_EXTD;
    msg.data_length_code = 8;
    msg.data[0] = 0x07;
    msg.data[1] = 0x2F;
    msg.data[2] = 0x80;
    msg.data[3] = 0x37;
    msg.data[4] = 0x03;
    msg.data[5] = 0x00;
    msg.data[6] = 0x05;
    msg.data[7] = 0x32;
    
    twai_transmit(&msg, pdMS_TO_TICKS(100));
}

void state_machine() {
    // Check for manual mode timeout (safety feature)
    if (control_mode != MODE_AUTO && 
        (millis() - manual_mode_start > MANUAL_TIMEOUT)) {
        control_mode = MODE_AUTO;
        Serial.println("⚠️ Manual mode timeout - returning to AUTO");
    }

    bool should_heat = false;

    // Determine if heating should be active
    switch (control_mode) {
        case MODE_AUTO:
            // Automatic mode - heat when battery is cold
            should_heat = (battery.temp_status == TEMPERATURE_STATUS_UNDER_OPTIMAL);
            break;
        
        case MODE_MANUAL_ON:
            // Manual ON - always heat (unless battery too hot for safety)
            should_heat = (battery.temp_status != 3); // Don't heat if already too hot
            break;
        
        case MODE_MANUAL_OFF:
            // Manual OFF - never heat
            should_heat = false;
            break;
    }

    // Send commands if heating is needed
    if (should_heat) {
        if (session_error) {
            send_diag_session();
            session_error = false;
        } else {
            send_heat_request();
        }
    }
}

void debug_output() {
    Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
    Serial.printf("🔋 Heating: %s | Power: %d%% (%d%%)\n",
                  battery.heating_active ? "ACTIVE ⚡" : "OFF",
                  battery.power_watt, battery.power_req_watt);
    
    Serial.printf("🌡️  Temp: %.1f°C - %.1f°C | Status: ", 
                  battery.min_temp, battery.max_temp);
    
    switch (battery.temp_status) {
        case 0: Serial.println("Init"); break;
        case 1: Serial.println("Cold ❄️"); break;
        case 2: Serial.println("Optimal ✅"); break;
        case 3: Serial.println("Hot 🔥"); break;
        case 7: Serial.println("Fault ⚠️"); break;
        default: Serial.println("Unknown");
    }
    
    Serial.printf("⚡ Charge: %.1f kW / %.1f A\n", 
                  battery.max_power_kw, battery.max_current_amp);
    
    #if ENABLE_WIFI
    if (wifi_connected) {
        Serial.printf("🌐 WiFi: http://%s.local\n", HOSTNAME);
    }
    #endif
}

void blink_led() {
    if (millis() - led_blink_time >= (led_state ? 800 : 200)) {
        led_blink_time = millis();
        led_state = !led_state;
        digitalWrite(WS2812_LED, led_state);
    }
}

// ==================== WIFI FUNCTIONS ====================
void setup_wifi() {
    Serial.println("\n🌐 Connecting to WiFi...");
    WiFi.mode(WIFI_STA);
    WiFi.setHostname(HOSTNAME);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
        delay(500);
        Serial.print(".");
        attempts++;
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        wifi_connected = true;
        Serial.println("\n✅ WiFi connected!");
        Serial.printf("📡 IP: %s\n", WiFi.localIP().toString().c_str());
        
        if (MDNS.begin(HOSTNAME)) {
            Serial.printf("🔍 mDNS: http://%s.local\n", HOSTNAME);
        }
    } else {
        Serial.println("\n⚠️  WiFi connection failed - continuing in standalone mode");
    }
}

void setup_web_server() {
    server.on("/", handle_root);
    server.on("/status", handle_status);
    server.on("/stats", handle_stats);
    server.on("/control", HTTP_POST, handle_control);
    server.on("/mode", handle_mode);
    server.begin();
    Serial.println("🌍 Web server started");
}

void setup_ota() {
    ArduinoOTA.setHostname(HOSTNAME);
    ArduinoOTA.setPassword("admin"); // Change this!
    
    ArduinoOTA.onStart([]() {
        Serial.println("🔄 OTA Update Starting...");
    });
    
    ArduinoOTA.onEnd([]() {
        Serial.println("\n✅ OTA Update Complete!");
    });
    
    ArduinoOTA.onError([](ota_error_t error) {
        Serial.printf("❌ OTA Error[%u]: ", error);
    });
    
    ArduinoOTA.begin();
    Serial.println("🔄 OTA enabled");
}

// ==================== WEB HANDLERS ====================
void handle_root() {
    server.send(200, "text/html", get_html_page());
}

void handle_status() {
    String json = "{";
    json += "\"heating_active\":" + String(battery.heating_active) + ",";
    json += "\"power_watt\":" + String(battery.power_watt) + ",";
    json += "\"temp_status\":" + String(battery.temp_status) + ",";
    json += "\"min_temp\":" + String(battery.min_temp, 1) + ",";
    json += "\"max_temp\":" + String(battery.max_temp, 1) + ",";
    json += "\"max_power_kw\":" + String(battery.max_power_kw, 1) + ",";
    json += "\"max_current\":" + String(battery.max_current_amp, 1);
    json += "}";
    server.send(200, "application/json", json);
}

void handle_stats() {
    unsigned long uptime = (millis() - stats.session_start) / 1000;
    String json = "{";
    json += "\"uptime\":" + String(uptime) + ",";
    json += "\"heating_cycles\":" + String(stats.heating_cycles) + ",";
    json += "\"total_heating_time\":" + String(stats.total_heating_time) + ",";
    json += "\"max_temp_reached\":" + String(stats.max_temp_reached, 1) + ",";
    json += "\"min_temp_seen\":" + String(stats.min_temp_seen, 1);
    json += "}";
    server.send(200, "application/json", json);
}

void handle_mode() {
    String mode_str;
    switch (control_mode) {
        case MODE_AUTO: mode_str = "auto"; break;
        case MODE_MANUAL_ON: mode_str = "manual_on"; break;
        case MODE_MANUAL_OFF: mode_str = "manual_off"; break;
    }
    
    String json = "{";
    json += "\"mode\":\"" + mode_str + "\",";
    json += "\"manual_timeout\":" + String((MANUAL_TIMEOUT - (millis() - manual_mode_start)) / 1000);
    json += "}";
    server.send(200, "application/json", json);
}

void handle_control() {
    if (!server.hasArg("mode")) {
        server.send(400, "application/json", "{\"error\":\"Missing mode parameter\"}");
        return;
    }

    String mode = server.arg("mode");
    
    if (mode == "auto") {
        control_mode = MODE_AUTO;
        Serial.println("🔄 Control mode: AUTO");
    } else if (mode == "on") {
        control_mode = MODE_MANUAL_ON;
        manual_mode_start = millis();
        Serial.println("🔥 Control mode: MANUAL ON");
    } else if (mode == "off") {
        control_mode = MODE_MANUAL_OFF;
        manual_mode_start = millis();
        Serial.println("❄️ Control mode: MANUAL OFF");
    } else {
        server.send(400, "application/json", "{\"error\":\"Invalid mode\"}");
        return;
    }
    
    String json = "{\"success\":true,\"mode\":\"" + mode + "\"}";
    server.send(200, "application/json", json);
}

String get_html_page() {
    // Returns minified HTML - see dashboard.html for readable version
    return R"(<!DOCTYPE html><html lang="en"><head><meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>MEB Preheat Monitor</title><style>*{margin:0;padding:0;box-sizing:border-box}body{font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,"Helvetica Neue",Arial,sans-serif;background:linear-gradient(135deg,#0f172a 0%,#1e293b 50%,#0f172a 100%);color:#f1f5f9;min-height:100vh;padding:20px;position:relative;overflow-x:hidden}.ambient-bg{position:fixed;width:400px;height:400px;border-radius:50%;filter:blur(80px);opacity:.1;pointer-events:none;z-index:0}.ambient-bg-1{top:-100px;left:10%;background:#06b6d4;animation:float 8s ease-in-out infinite}.ambient-bg-2{bottom:-100px;right:10%;background:#3b82f6;animation:float 10s ease-in-out infinite reverse}@keyframes float{0%,100%{transform:translateY(0)}50%{transform:translateY(-30px)}}.container{max-width:1200px;margin:0 auto;position:relative;z-index:1}header{margin-bottom:30px;animation:slideDown .6s ease-out}@keyframes slideDown{from{opacity:0;transform:translateY(-20px)}to{opacity:1;transform:translateY(0)}}.header-content{display:flex;align-items:center;gap:20px;flex-wrap:wrap;justify-content:space-between}.logo-section{display:flex;align-items:center;gap:15px}.logo{width:60px;height:60px;background:linear-gradient(135deg,#06b6d4,#3b82f6);border-radius:12px;display:flex;align-items:center;justify-content:center;box-shadow:0 8px 20px rgba(6,182,212,.3)}.logo svg{width:32px;height:32px;color:#fff}h1{font-size:2.5rem;font-weight:700;background:linear-gradient(135deg,#06b6d4,#3b82f6);-webkit-background-clip:text;-webkit-text-fill-color:transparent;background-clip:text}.subtitle{color:#94a3b8;font-size:.9rem;margin-top:5px}.header-stats{display:flex;gap:15px}.header-badge{display:flex;align-items:center;gap:8px;padding:10px 16px;background:rgba(30,41,59,.5);border:1px solid rgba(71,85,105,.5);border-radius:8px;font-size:.875rem;backdrop-filter:blur(10px)}.status-card{background:linear-gradient(135deg,rgba(30,41,59,.6),rgba(15,23,42,.8));border:1px solid rgba(71,85,105,.5);border-radius:16px;padding:40px;margin-bottom:30px;backdrop-filter:blur(20px);position:relative;overflow:hidden;animation:fadeInUp .6s ease-out .1s both}@keyframes fadeInUp{from{opacity:0;transform:translateY(20px)}to{opacity:1;transform:translateY(0)}}.status-indicator{position:absolute;top:0;left:0;right:0;height:3px;background:linear-gradient(90deg,transparent,#06b6d4,transparent);opacity:0;transition:opacity .3s}.status-card.active .status-indicator{opacity:1;animation:pulse 2s ease-in-out infinite}@keyframes pulse{0%,100%{opacity:.5}50%{opacity:1}}.status-content{display:flex;align-items:center;justify-content:space-between;flex-wrap:wrap;gap:30px}.status-left{display:flex;align-items:center;gap:30px}.heating-icon{width:100px;height:100px;border-radius:16px;display:flex;align-items:center;justify-content:center;position:relative;transition:all .5s cubic-bezier(.4,0,.2,1)}.heating-icon.inactive{background:#1e293b;border:2px solid #334155}.heating-icon.active{background:linear-gradient(135deg,#06b6d4,#3b82f6);box-shadow:0 0 40px rgba(6,182,212,.4)}.heating-icon.active::before{content:'';position:absolute;inset:-2px;border-radius:16px;background:linear-gradient(135deg,#06b6d4,#3b82f6);opacity:.2;filter:blur(10px);animation:pulse 2s ease-in-out infinite}.heating-icon svg{width:48px;height:48px;position:relative;z-index:1;transition:all .5s}.heating-icon.inactive svg{color:#475569}.heating-icon.active svg{color:#fff;animation:zap .5s ease-in-out infinite}@keyframes zap{0%,100%{transform:scale(1)}50%{transform:scale(1.1)}}.status-text h2{font-size:2.5rem;font-weight:700;margin-bottom:10px;transition:color .5s}.status-text h2.inactive{color:#64748b}.status-text h2.active{color:#06b6d4}.status-badges{display:flex;gap:12px;align-items:center;flex-wrap:wrap}.badge{padding:6px 14px;border-radius:20px;font-size:.75rem;font-weight:500}.badge-cold{background:rgba(6,182,212,.1);color:#06b6d4}.badge-optimal{background:rgba(16,185,129,.1);color:#10b981}.badge-hot{background:rgba(251,146,60,.1);color:#fb923c}.power-indicator{display:flex;align-items:center;gap:8px;color:#94a3b8;font-size:.875rem}.power-dot{width:8px;height:8px;border-radius:50%;background:#06b6d4;animation:blink 1s ease-in-out infinite}@keyframes blink{0%,100%{opacity:1}50%{opacity:.3}}.temperature-display{display:flex;gap:30px;align-items:center}.temp-box{text-align:center}.temp-value{font-size:3.5rem;font-weight:700;background:linear-gradient(135deg,#06b6d4,#3b82f6);-webkit-background-clip:text;-webkit-text-fill-color:transparent;background-clip:text;line-height:1}.temp-label{color:#94a3b8;font-size:.875rem;margin-top:8px}.temp-divider{width:1px;height:60px;background:#334155}.stats-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(250px,1fr));gap:20px;margin-bottom:30px}.stat-card{background:rgba(30,41,59,.5);border:1px solid rgba(71,85,105,.5);border-radius:12px;padding:24px;backdrop-filter:blur(10px);transition:all .3s;position:relative;overflow:hidden}.stat-card:hover{border-color:rgba(100,116,139,.5);transform:translateY(-2px)}.stat-card::before{content:'';position:absolute;inset:0;background:linear-gradient(135deg,transparent,rgba(6,182,212,.05));opacity:0;transition:opacity .3s}.stat-card:hover::before{opacity:1}.stat-header{display:flex;justify-content:space-between;align-items:center;margin-bottom:20px}.stat-icon{width:40px;height:40px;border-radius:8px;display:flex;align-items:center;justify-content:center;background:linear-gradient(135deg,rgba(6,182,212,.1),rgba(59,130,246,.1))}.stat-icon svg{width:20px;height:20px;color:#fff}.stat-value{font-size:2rem;font-weight:700;line-height:1;margin-bottom:8px}.stat-unit{color:#94a3b8;font-size:.875rem;margin-left:6px}.stat-label{color:#94a3b8;font-size:.875rem}.stat-card:nth-child(1){animation:fadeInUp .6s ease-out .2s both}.stat-card:nth-child(2){animation:fadeInUp .6s ease-out .3s both}.stat-card:nth-child(3){animation:fadeInUp .6s ease-out .4s both}.stat-card:nth-child(4){animation:fadeInUp .6s ease-out .5s both}footer{text-align:center;color:#64748b;font-size:.875rem;margin-top:40px;animation:fadeInUp .6s ease-out .8s both}footer a{color:#06b6d4;text-decoration:none;transition:color .2s}footer a:hover{color:#3b82f6}@media (max-width:768px){h1{font-size:1.75rem}.status-content{flex-direction:column}.temperature-display{flex-direction:column;gap:20px}.temp-divider{width:60px;height:1px}.header-content{flex-direction:column;align-items:flex-start}}</style></head><body><div class="ambient-bg ambient-bg-1"></div><div class="ambient-bg ambient-bg-2"></div><div class="container"><header><div class="header-content"><div class="logo-section"><div class="logo"><svg fill="none" stroke="currentColor" viewBox="0 0 24 24"><path stroke-linecap="round" stroke-linejoin="round" stroke-width="2" d="M13 10V3L4 14h7v7l9-11h-7z"/></svg></div><div><h1>MEB Preheat Monitor</h1><div class="subtitle">LILYGO T-CAN485 • Real-time Battery Management</div></div></div><div class="header-stats"><div class="header-badge"><svg width="16" height="16" fill="none" stroke="currentColor" viewBox="0 0 24 24"><path stroke-linecap="round" stroke-linejoin="round" stroke-width="2" d="M12 8v4l3 3m6-3a9 9 0 11-18 0 9 9 0 0118 0z"/></svg><span id="uptime">0h 0m</span></div></div></div></header><div class="status-card" id="statusCard"><div class="status-indicator"></div><div class="status-content"><div class="status-left"><div class="heating-icon inactive" id="heatingIcon"><svg fill="none" stroke="currentColor" viewBox="0 0 24 24"><path stroke-linecap="round" stroke-linejoin="round" stroke-width="2" d="M13 10V3L4 14h7v7l9-11h-7z"/></svg></div><div class="status-text"><h2 class="inactive" id="statusText">STANDBY</h2><div class="status-badges"><div class="badge badge-cold" id="tempBadge">Below Optimal</div><div class="power-indicator" id="powerIndicator" style="display:none"><div class="power-dot"></div><span>Power: <span id="powerValue">0</span>%</span></div></div></div></div><div class="temperature-display"><div class="temp-box"><div class="temp-value" id="minTemp">--</div><div class="temp-label">Minimum</div></div><div class="temp-divider"></div><div class="temp-box"><div class="temp-value" id="maxTemp">--</div><div class="temp-label">Maximum</div></div></div></div></div><div class="stats-grid"><div class="stat-card"><div class="stat-header"><div class="stat-icon"><svg fill="none" stroke="currentColor" viewBox="0 0 24 24"><path stroke-linecap="round" stroke-linejoin="round" stroke-width="2" d="M13 10V3L4 14h7v7l9-11h-7z"/></svg></div></div><div class="stat-value"><span id="maxPower">--</span><span class="stat-unit">kW</span></div><div class="stat-label">Charge Power</div></div><div class="stat-card"><div class="stat-header"><div class="stat-icon"><svg fill="none" stroke="currentColor" viewBox="0 0 24 24"><path stroke-linecap="round" stroke-linejoin="round" stroke-width="2" d="M13 7h8m0 0v8m0-8l-8 8-4-4-6 6"/></svg></div></div><div class="stat-value"><span id="maxCurrent">--</span><span class="stat-unit">A</span></div><div class="stat-label">Max Current</div></div><div class="stat-card"><div class="stat-header"><div class="stat-icon"><svg fill="none" stroke="currentColor" viewBox="0 0 24 24"><path stroke-linecap="round" stroke-linejoin="round" stroke-width="2" d="M4 4v5h.582m15.356 2A8.001 8.001 0 004.582 9m0 0H9m11 11v-5h-.581m0 0a8.003 8.003 0 01-15.357-2m15.357 2H15"/></svg></div></div><div class="stat-value"><span id="cycles">--</span></div><div class="stat-label">Heating Cycles</div></div><div class="stat-card"><div class="stat-header"><div class="stat-icon"><svg fill="none" stroke="currentColor" viewBox="0 0 24 24"><path stroke-linecap="round" stroke-linejoin="round" stroke-width="2" d="M12 8v4l3 3m6-3a9 9 0 11-18 0 9 9 0 0118 0z"/></svg></div></div><div class="stat-value"><span id="heatTime">--</span><span class="stat-unit">min</span></div><div class="stat-label">Total Heat Time</div></div></div><footer><p>MEB Battery Preheating System • ESP32 TWAI Interface</p><p style="margin-top:8px">Ported from <a href="https://github.com/jagheterfredrik/meb-preheat" target="_blank">meb-preheat</a> by Fredrik Gustafsson</p></footer></div><script>function updateStatus(){fetch('/status').then(r=>r.json()).then(data=>{const statusCard=document.getElementById('statusCard');const heatingIcon=document.getElementById('heatingIcon');const statusText=document.getElementById('statusText');const powerIndicator=document.getElementById('powerIndicator');if(data.heating_active){statusCard.classList.add('active');heatingIcon.classList.remove('inactive');heatingIcon.classList.add('active');statusText.classList.remove('inactive');statusText.classList.add('active');statusText.textContent='HEATING ACTIVE';powerIndicator.style.display='flex';document.getElementById('powerValue').textContent=data.power_watt}else{statusCard.classList.remove('active');heatingIcon.classList.remove('active');heatingIcon.classList.add('inactive');statusText.classList.remove('active');statusText.classList.add('inactive');statusText.textContent='STANDBY';powerIndicator.style.display='none'}document.getElementById('minTemp').textContent=data.min_temp.toFixed(1)+'°';document.getElementById('maxTemp').textContent=data.max_temp.toFixed(1)+'°';document.getElementById('maxPower').textContent=data.max_power_kw.toFixed(1);document.getElementById('maxCurrent').textContent=data.max_current.toFixed(1);const tempBadge=document.getElementById('tempBadge');const statuses={0:{text:'Initializing',class:'badge-cold'},1:{text:'Below Optimal',class:'badge-cold'},2:{text:'Optimal',class:'badge-optimal'},3:{text:'Above Optimal',class:'badge-hot'},7:{text:'Fault',class:'badge-hot'}};const status=statuses[data.temp_status]||statuses[0];tempBadge.textContent=status.text;tempBadge.className='badge '+status.class});fetch('/stats').then(r=>r.json()).then(data=>{const hours=Math.floor(data.uptime/3600);const minutes=Math.floor((data.uptime%3600)/60);document.getElementById('uptime').textContent=`${hours}h ${minutes}m`;document.getElementById('cycles').textContent=data.heating_cycles;document.getElementById('heatTime').textContent=Math.floor(data.total_heating_time/60)})}setInterval(updateStatus,1000);updateStatus()</script></body></html>)";
}
